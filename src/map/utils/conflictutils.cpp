/*
===========================================================================

  Copyright (c) 2021 Eden Dev Teams

  This program is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program.  If not, see http://www.gnu.org/licenses/

===========================================================================
*/

#include "conflictutils.h"

#include "common/database.h"
#include "common/logging.h"
#include "common/settings.h"
#include "common/vana_time.h"

#include "conflict_timeline.h"
#include "data/datasets/ballista/dataset.h"
#include "lua/luautils.h"
#include "utils/dataset_loader.h"
#include "utils/zoneutils.h"
#include "zone.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <utility>

namespace
{

using BallistaDataset = xi::data::datasets::ballista::Dataset;

// One match on each even day of a block.
constexpr auto kDaysPerBlock = static_cast<int32>(xi::data::datasets::ballista::kRotationSlots) * 2;

auto isConflictProcess = false;
auto scheduleUpdate    = timer::time_point::max();

// Asked for on every Herald visit, so the answer is cached per match.
auto nextBallistaSettingsStart = uint32{ 0 };
auto nextBallistaSettings      = ConflictSettings{};

auto ballistaData() -> const xi::data::Ballista&
{
    static const auto data = xi::data::loadDataset<BallistaDataset>();
    return data;
}

struct VanaDate
{
    int32 year  = 0; // Years since 886, matching vanadiel_time::get_year()
    uint8 month = 1;
    uint8 day   = 1;
};

auto currentVanaDate() -> VanaDate
{
    const auto now = vanadiel_time::now();

    return VanaDate{
        .year  = vanadiel_time::get_year(now),
        .month = static_cast<uint8>(vanadiel_time::get_month(now)),
        .day   = static_cast<uint8>(vanadiel_time::get_monthday(now)),
    };
}

auto isConflictZoneLoaded() -> bool
{
    for (const auto& slot : ballistaData().rotation)
    {
        const auto zoneId = slot.zoneId;
        if (zoneutils::GetZone(zoneId) != nullptr)
        {
            return true;
        }
    }

    return false;
}

// Scoped to this process's zones, or a sharded server would reap another process's matches.
void cleanupFinishedMatches(const uint32 vanaTimestamp)
{
    for (const auto& slot : ballistaData().rotation)
    {
        const auto zoneId = slot.zoneId;
        if (zoneutils::GetZone(zoneId) == nullptr)
        {
            continue;
        }

        if (!db::preparedStmt("DELETE FROM conflict_instances WHERE zoneid = ? AND start + length + ? < ?",
                              std::to_underlying(zoneId),
                              kCleanupGraceVanaMinutes,
                              vanaTimestamp))
        {
            ShowErrorFmt("Failed to clean up finished Conflict matches in zone {}.", std::to_underlying(zoneId));
        }
    }
}

// 06:00 tomorrow, when the scheduler next looks ahead.
auto nextScheduleUpdate() -> timer::time_point
{
    return conflict::GetTimePointFromVanaTimestamp(conflict::GetVanaTimestampAt(6, 0, 1));
}

// The day can fall outside the month. An odd day returns settings with no zone.
auto getBallistaSettingsFromDate(const int32 dayOfMonth, const uint8 month, const int32 year) -> ConflictSettings
{
    const auto date       = conflict::VanaYears{ year } + conflict::VanaMonths{ month - 1 } + conflict::VanaDays{ dayOfMonth - 1 };
    const auto monthStart = std::chrono::floor<conflict::VanaMonths>(date);
    const auto yearStart  = std::chrono::floor<conflict::VanaYears>(date);
    const auto day        = static_cast<int32>((date - monthStart) / conflict::VanaDays{ 1 }) + 1;
    const auto thisMonth  = static_cast<int32>((monthStart - yearStart) / conflict::VanaMonths{ 1 }) + 1;

    if (day % 2 == 1)
    {
        return {};
    }

    // Decode guarantees a slot per even day, a cap per block, a fee per cap and a pairing through month 12.
    const auto& data    = ballistaData();
    const auto& slot    = data.rotation[static_cast<std::size_t>((day - 1) % kDaysPerBlock / 2)];
    const auto& pairing = *std::ranges::find_if(
        slot.pairings,
        [&](const xi::data::BallistaPairing& candidate)
        {
            return thisMonth <= candidate.throughMonth;
        });

    const auto levelCap = data.levelCaps[static_cast<std::size_t>((day - 1) / kDaysPerBlock)];

    return ConflictSettings{
        .zoneId              = slot.zoneId,
        .team1               = pairing.team1,
        .team2               = pairing.team2,
        .type                = slot.type,
        .levelCap            = levelCap,
        .restrictNormalItems = slot.restrictNormalItems,
        .tempItemSize        = conflictutils::GetTempItemSlots(conflictutils::RestrictNormalItems{ slot.restrictNormalItems }),
        .initialTempItems    = slot.initialTempItems,
        .signupFee           = data.entryFees.at(levelCap),
        .isScheduled         = true,
        .matchStart          = conflict::ToVanaTimestamp(date),
        .matchLength         = conflictutils::kMatchLengthVanaMinutes,
    };
}

void seedMatch(const ConflictSettings& settings)
{
    if (settings.zoneId == xi::ZoneId::Unknown)
    {
        return;
    }

    // The three zones can be spread across map processes, and only the one holding this zone seeds it.
    if (zoneutils::GetZone(settings.zoneId) == nullptr)
    {
        return;
    }

    if (conflictutils::CreateConflictInstance(settings) == nullptr)
    {
        ShowErrorFmt("Could not seed the scheduled Conflict match in zone {}.", std::to_underlying(settings.zoneId));
    }
}

} // namespace

namespace conflictutils
{

auto CreateConflictInstance(ConflictSettings settings) -> ConflictInstance*
{
    if (!settings::get<bool>("main.ENABLE_BALLISTA"))
    {
        ShowWarningFmt("Ballista is disabled, refusing to start a Conflict match in zone {}.", std::to_underlying(settings.zoneId));
        return nullptr;
    }

    auto* zone = zoneutils::GetZone(settings.zoneId);
    if (zone == nullptr)
    {
        ShowErrorFmt("Zone {} is not loaded on this process, cannot start a Conflict match.", std::to_underlying(settings.zoneId));
        return nullptr;
    }

    if (zone->conflict() != nullptr && zone->conflict()->IsTicking())
    {
        ShowErrorFmt("Refusing to replace the match in zone {} from inside its own tick.", std::to_underlying(settings.zoneId));
        return nullptr;
    }

    // Torn down first, or the old match's Lua cleanup would hide the new match's NPCs.
    zone->setConflict(nullptr);

    auto instance = ConflictInstance::Create(settings, zone);
    if (!instance)
    {
        ShowErrorFmt("Could not create a Conflict match in zone {}: {}", std::to_underlying(zone->GetID()), instance.error());
        return nullptr;
    }

    zone->setConflict(std::move(*instance));

    luautils::ConflictSetup(zone->conflict());

    return zone->conflict();
}

auto GetTempItemSlots(const RestrictNormalItems restrictNormalItems) -> uint8
{
    const auto& data = ballistaData();
    if (restrictNormalItems)
    {
        return data.restrictedTempItemSlots;
    }

    return data.openTempItemSlots;
}

auto GetNextBallistaSettings() -> const ConflictSettings&
{
    const auto date = currentVanaDate();

    // Today if today is a match day, otherwise tomorrow.
    const auto nextMatchDay = static_cast<uint8>(date.day + (date.day % 2));

    // Keyed on the whole date, since a day number comes round again within a process's uptime.
    const auto nextMatchStart = conflict::GetVanaTimestampFromDate(date.year, date.month, nextMatchDay);

    if (nextBallistaSettingsStart != nextMatchStart)
    {
        nextBallistaSettings      = getBallistaSettingsFromDate(nextMatchDay, date.month, date.year);
        nextBallistaSettingsStart = nextMatchStart;
    }

    return nextBallistaSettings;
}

void Initialize()
{
    if (!settings::get<bool>("main.ENABLE_BALLISTA"))
    {
        return;
    }

    // Only scheduled matches are recovered. Each process clears only its own zones, the Diorama's included.
    auto adHocZones = std::vector<xi::ZoneId>{ xi::ZoneId::DioramaAbdhaljsGhelsba };
    for (const auto& slot : ballistaData().rotation)
    {
        adHocZones.emplace_back(slot.zoneId);
    }

    for (const auto zoneId : adHocZones)
    {
        if (zoneutils::GetZone(zoneId) == nullptr)
        {
            continue;
        }

        if (!db::preparedStmt("DELETE FROM conflict_instances WHERE scheduled = 0 AND zoneid = ?", std::to_underlying(zoneId)))
        {
            ShowErrorFmt("Failed to clean up ad hoc Conflict matches in zone {}.", std::to_underlying(zoneId));
        }
    }

    if (!isConflictZoneLoaded())
    {
        return;
    }

    isConflictProcess = true;

    const auto date = currentVanaDate();

    cleanupFinishedMatches(conflict::GetCurrentVanaTimestamp());

    // On an odd day, yesterday's match may still be in its collection window.
    if (date.day % 2 == 1)
    {
        seedMatch(getBallistaSettingsFromDate(date.day - 1, date.month, date.year));
        seedMatch(getBallistaSettingsFromDate(date.day + 1, date.month, date.year));
    }
    else
    {
        seedMatch(getBallistaSettingsFromDate(date.day, date.month, date.year));
    }

    scheduleUpdate = nextScheduleUpdate();

    ShowInfoFmt("Conflict (Ballista) scheduler initialised for this process.");
}

void Tick(const timer::time_point tick)
{
    // Only set by Initialize when Ballista is enabled and this process holds a Ballista zone.
    if (!isConflictProcess)
    {
        return;
    }

    // Reap matches whose collection window has closed.
    for (const auto& slot : ballistaData().rotation)
    {
        const auto zoneId = slot.zoneId;
        auto*      zone   = zoneutils::GetZone(zoneId);
        if (zone == nullptr || zone->conflict() == nullptr)
        {
            continue;
        }

        if (tick > zone->conflict()->GetCleanupTime())
        {
            zone->setConflict(nullptr);
        }
    }

    if (tick < scheduleUpdate)
    {
        return;
    }

    const auto date = currentVanaDate();

    // On an odd day tomorrow's match can be planned.
    if (date.day % 2 == 1)
    {
        seedMatch(getBallistaSettingsFromDate(date.day + 1, date.month, date.year));
    }

    scheduleUpdate = nextScheduleUpdate();

    cleanupFinishedMatches(conflict::GetCurrentVanaTimestamp());
}

} // namespace conflictutils
