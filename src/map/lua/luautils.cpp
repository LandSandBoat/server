/*
===========================================================================

  Copyright (c) 2010-2015 Darkstar Dev Teams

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

#include "luautils.h"

#include "common/logging_context.h"

#include <common/application.h>
#include <common/filewatcher.h>
#include <common/ipc.h>
#include <common/logging.h>
#include <common/settings.h>
#include <common/timer.h>
#include <common/types/maybe.h>
#include <common/utils.h>
#include <common/vana_time.h>
#include <common/version.h>

#include <map/lua/lua_ability.h>
#include <map/lua/lua_action.h>
#include <map/lua/lua_attack.h>
#include <map/lua/lua_base_entity.h>
#include <map/lua/lua_battlefield.h>
#include <map/lua/lua_cache.h>
#include <map/lua/lua_conflict.h>
#include <map/lua/lua_conflictentry.h>
#include <map/lua/lua_instance.h>
#include <map/lua/lua_item.h>
#include <map/lua/lua_item_puppet.h>
#include <map/lua/lua_loot.h>
#include <map/lua/lua_mobskill.h>
#include <map/lua/lua_petskill.h>
#include <map/lua/lua_spell.h>
#include <map/lua/lua_statuseffect.h>
#include <map/lua/lua_timeline.h>
#include <map/lua/lua_trade_container.h>
#include <map/lua/lua_trait.h>
#include <map/lua/lua_treasure_pool.h>
#include <map/lua/lua_trigger_area.h>
#include <map/lua/lua_weaponskill.h>
#include <map/lua/lua_zone.h>

#include "ai/ai_container.h"

#include "entities/base_entity.h"
#include "entities/char_entity.h"
#include "entities/mob_entity.h"

#include "items/item_puppet.h"

#include "packets/s2c/0x017_chat_std.h"
#include "packets/s2c/0x05a_motionmes.h"
#include "packets/s2c/0x069_chocobo_racing.h"
#include "packets/s2c/0x073_chocobo_toteboard.h"

#include "persist_batch.h"
#include "utils/battleutils.h"

#include "conflict_timeline.h"
#include "utils/charutils.h"
#include "utils/conflictutils.h"
#include "utils/instanceutils.h"
#include "utils/itemutils.h"
#include "utils/mobutils.h"
#include "utils/moduleutils.h"
#include "utils/serverutils.h"
#include "utils/synergyutils.h"
#include "utils/synthutils.h"
#include "utils/zoneutils.h"

#include "ability.h"
#include "action/action.h"
#include "battlefield.h"
#include "besieged_system.h"
#include "conflict_instance.h"
#include "conquest_system.h"
#include "daily_system.h"
#include "data/datasets/zones/mobs/dataset.h"
#include "data/datasets/zones/npcs/dataset.h"
#include "data/enums/mob_mod.h"
#include "data/enums/msg_basic.h"
#include "data/loader.h"
#include "fishingcontest.h"
#include "instance.h"
#include "ipc_client.h"
#include "items/item_furnishing.h"
#include "items/transactions/npc_trade.h"
#include "map/navmesh/navmesh.h"
#include "map_engine.h"
#include "mobskill.h"
#include "monstrosity.h"
#include "packets/s2c/0x039_mapschedulor.h"
#include "petskill.h"
#include "roe.h"
#include "spell.h"
#include "status_effect_container.h"
#include "trade_container.h"
#include "transports/elevator_handler.h"
#include "weapon_skill.h"
#include "zone.h"
#include "zone_entities.h"

#include <common/types/hash_map.h>

#include <algorithm>
#include <array>
#include <filesystem>
#include <functional>
#include <limits>
#include <ranges>
#include <string>

#include <fmt/ranges.h>

namespace
{

void ReportErrorToPlayer(CBaseEntity* PEntity, const std::string& message = "") noexcept
{
    try
    {
        if (auto* PChar = dynamic_cast<CCharEntity*>(PEntity))
        {
            if (settings::get<uint8>("map.REPORT_LUA_ERRORS_TO_PLAYER_LEVEL") <= PChar->m_GMlevel)
            {
                if (!message.empty())
                {
                    auto        channel = MESSAGE_NS_SHOUT;
                    std::string breaker = "================";
                    PChar->pushPacket<GP_SERV_COMMAND_CHAT_STD>(PChar, channel, breaker.c_str());
                    PChar->pushPacket<GP_SERV_COMMAND_CHAT_STD>(PChar, channel, "!!! Lua error !!!");
                    for (const auto& part : split(message, "\n"))
                    {
                        auto str = replace(part, "\t", "    ");
                        PChar->pushPacket<GP_SERV_COMMAND_CHAT_STD>(PChar, channel, str.c_str());
                    }
                    PChar->pushPacket<GP_SERV_COMMAND_CHAT_STD>(PChar, channel, breaker.c_str());
                }
            }
        }
    }
    catch (const std::exception& e)
    {
        ShowError(e.what());
    }
}

} // namespace

namespace luautils
{

namespace
{

std::unique_ptr<Filewatcher> filewatcher;
HashMap<uint32, sol::table>  customMenuContext;

LuaCache luaCache;

// The xi.entityData root, or nil when nothing has been stored yet. Every step is type checked:
// a script is free to leave a non-table at either name, and raising out of ~CBaseEntity() would
// take the process with it.
auto entityDataRoot() -> sol::table
{
    const auto xiTable = lua["xi"].get<sol::optional<sol::table>>();
    if (!xiTable)
    {
        return sol::lua_nil;
    }

    const auto root = (*xiTable)["entityData"].get<sol::optional<sol::table>>();
    if (!root)
    {
        return sol::lua_nil;
    }

    return *root;
}

} // namespace

namespace detail
{

// NOTE: Is safe to call on invalid tables, will ultimately return nil
// NOTE: Intentionally NOT cached - would break Mocking/Spy etc.
auto findGlobalLuaFunction(const std::string& funcName) -> sol::function
{
    const auto keys = split(funcName, ".");

    sol::table table = lua["_G"];
    for (size_t i = 0; i < keys.size(); ++i)
    {
        const auto& part = keys[i];

        if (i == keys.size() - 1)
        {
            return table[part];
        }

        table = table[part].get_or<sol::table>(sol::lua_nil);
        if (table == sol::lua_nil)
        {
            return sol::lua_nil;
        }
    }

    return sol::lua_nil;
}

auto getEntityDataTable(CBaseEntity* PEntity, CreateEntityData create) -> sol::table
{
    TracyZoneScoped;

    if (PEntity == nullptr || !lua.lua_state())
    {
        return sol::lua_nil;
    }

    if (create)
    {
        // The no-argument get_or_create only builds a table when the key is missing.
        auto xiTable = lua["xi"].get_or_create<sol::table>();
        auto root    = xiTable["entityData"].get_or_create<sol::table>();

        return root[PEntity->serial()].get_or_create<sol::table>();
    }

    const auto root = entityDataRoot();
    if (!root.valid())
    {
        return sol::lua_nil;
    }

    const auto bucket = root[PEntity->serial()].get<sol::optional<sol::table>>();
    if (!bucket)
    {
        return sol::lua_nil;
    }

    return *bucket;
}

} // namespace detail

//
// @brief Initialization of Lua user classes and global functions.
//
void init(IPP mapIPP, bool isRunningInCI)
{
    TracyZoneScoped;

    ShowInfo("luautils: Lua initializing");

    //
    // Lua docs for math.random():
    // https://www.luadocs.com/docs/functions/math/random
    //

    lua["math"]["random"] =
        sol::overload(
            []()
            {
                // Lua stock:
                // When called without arguments: a pseudo-random float in the range ([0, 1) (half-open)).
                return xirand::GetRandomNumber(1.0);
            },
            [](lua_Number upper) -> lua_Number
            {
                // Lua stock:
                // When called with a single argument: a pseudo-random integer in the range ([1, upper], (closed)).
                return static_cast<lua_Number>(xirand::GetRandomNumber<int64>(1, std::llround(upper) + 1));
            },
            [](lua_Number lower, lua_Number upper) -> lua_Number
            {
                // Lua stock:
                // When called with two integers: a pseudo-random integer in the range ([lower, upper] (closed)).
                // Fractional bounds are rounded to the nearest integer; use math.randomFloat for float ranges.
                return static_cast<lua_Number>(xirand::GetRandomNumber<int64>(std::llround(lower), std::llround(upper) + 1));
            });

    // Custom extension: a pseudo-random integer in the range [lower, upper] (closed).
    // Identical to math.random(lower, upper), but explicit about its semantics at the
    // call site. Fractional bounds are rounded to the nearest integer.
    lua["math"]["randomInt"] =
        [](lua_Number lower, lua_Number upper) -> lua_Number
    {
        return static_cast<lua_Number>(xirand::GetRandomNumber<int64>(std::llround(lower), std::llround(upper) + 1));
    };

    // Custom extension: a pseudo-random double in the range [lower, upper) (half-open),
    // regardless of whether the bounds are integral-valued. LuaJIT cannot tell 7.0
    // from 7, so this is the only way to request a float range with whole-number bounds.
    lua["math"]["randomFloat"] =
        [](lua_Number lower, lua_Number upper)
    {
        return xirand::GetRandomNumber<lua_Number>(lower, upper);
    };

    lua["math"]["randomNormal"] =
        [](lua_Number mean, lua_Number stddev, sol::optional<lua_Number> lower, sol::optional<lua_Number> upper)
    {
        constexpr double inf = std::numeric_limits<double>::infinity();
        return xirand::GetNormalNumber(mean, stddev, lower.value_or(-inf), upper.value_or(inf));
    };

    lua.set_function("GarbageCollectStep", &luautils::garbageCollectStep);
    lua.set_function("GarbageCollectFull", &luautils::garbageCollectFull);
    lua.set_function("GetZone", &luautils::GetZone);
    lua.set_function("GetItemByID", &luautils::GetItemByID);
    lua.set_function("GetItemFlagsByID", &luautils::GetItemFlagsByID);
    lua.set_function("GetItemLevelRequirementsByID", &luautils::GetItemLevelRequirementsByID);
    lua.set_function("GetNPCByID", &luautils::GetNPCByID);
    lua.set_function("GetMobByID", &luautils::GetMobByID);
    lua.set_function("GetEntityByID", &luautils::GetEntityByID);
    lua.set_function("WeekUpdateConquest", &luautils::WeekUpdateConquest);
    lua.set_function("GetRegionOwner", &luautils::GetRegionOwner);
    lua.set_function("GetRegionInfluence", &luautils::GetRegionInfluence);
    lua.set_function("GetNationRank", &luautils::GetNationRank);
    lua.set_function("GetConquestBalance", &luautils::GetConquestBalance);
    lua.set_function("AddImperialDefense", &besieged::AddImperialDefense);
    lua.set_function("IsConquestAlliance", &luautils::IsConquestAlliance);
    lua.set_function("SpawnMob", &luautils::SpawnMob);
    lua.set_function("DespawnMob", &luautils::DespawnMob);
    lua.set_function("GetPlayerByName", &luautils::GetPlayerByName);
    lua.set_function("GetPlayerByID", &luautils::GetPlayerByID);
    lua.set_function("PlayerHasValidSession", &luautils::PlayerHasValidSession);
    lua.set_function("GetPlayerIDByName", &charutils::getCharIdFromName);
    lua.set_function("SendToJailOffline", &luautils::SendToJailOffline);
    lua.set_function("DrawIn", &luautils::DrawIn);
    lua.set_function("GetSystemTime", &luautils::GetSystemTime);
    lua.set_function("LoadLinkshellConciergeSlots", &luautils::LoadLinkshellConciergeSlots);
    lua.set_function("SetLinkshellConciergeSlot", &luautils::SetLinkshellConciergeSlot);
    lua.set_function("DeleteLinkshellConciergeSlot", &luautils::DeleteLinkshellConciergeSlot);
    lua.set_function("DecrementLinkshellConciergeMembersGoal", &luautils::DecrementLinkshellConciergeMembersGoal);
    lua.set_function("LoadChocoboRaceResult", &luautils::LoadChocoboRaceResult);
    lua.set_function("SaveChocoboRaceResult", &luautils::SaveChocoboRaceResult);
    lua.set_function("GetChocoboRaceQuills", &luautils::GetChocoboRaceQuills);
    lua.set_function("AddChocoboRaceQuills", &luautils::AddChocoboRaceQuills);
    lua.set_function("JstMidnight", &luautils::JstMidnight);
    lua.set_function("JstDayOfTheYear", &luautils::JstDayOfTheYear);
    lua.set_function("JstDayOfTheMonth", &luautils::JstDayOfTheMonth);
    lua.set_function("JstDayOfTheWeek", &luautils::JstDayOfTheWeek);
    lua.set_function("JstYear", &luautils::JstYear);
    lua.set_function("JstMonth", &luautils::JstMonth);
    lua.set_function("JstHour", &luautils::JstHour);
    lua.set_function("NextConquestTally", &luautils::NextJstWeek);
    lua.set_function("NextGameTime", &luautils::NextGameTime);
    lua.set_function("NextJstDay", &luautils::JstMidnight);
    lua.set_function("NextJstWeek", &luautils::NextJstWeek);
    lua.set_function("VanadielTime", &luautils::VanadielTime);
    lua.set_function("VanadielTOTD", &luautils::VanadielTOTD);
    lua.set_function("VanadielHour", &luautils::VanadielHour);
    lua.set_function("VanadielMinute", &luautils::VanadielMinute);
    lua.set_function("VanadielDayOfTheWeek", &luautils::VanadielDayOfTheWeek);
    lua.set_function("VanadielDayOfTheMonth", &luautils::VanadielDayOfTheMonth);
    lua.set_function("VanadielDayOfTheYear", &luautils::VanadielDayOfTheYear);
    lua.set_function("VanadielYear", &luautils::VanadielYear);
    lua.set_function("VanadielMonth", &luautils::VanadielMonth);
    lua.set_function("VanadielUniqueDay", &luautils::VanadielUniqueDay);
    lua.set_function("VanadielDayElement", &luautils::VanadielDayElement);
    lua.set_function("VanadielMoonPhase", &luautils::VanadielMoonPhase);
    lua.set_function("VanadielMoonDirection", &luautils::VanadielMoonDirection);
    lua.set_function("VanadielRSERace", &luautils::VanadielRSERace);
    lua.set_function("VanadielRSELocation", &luautils::VanadielRSELocation);
    lua.set_function("SetTimeOffset", &luautils::SetTimeOffset);
    lua.set_function("RunElevator", &luautils::StartElevator);
    lua.set_function("GetElevatorState", &luautils::GetElevatorState);
    lua.set_function("GetServerVariable", &luautils::GetServerVariable);
    lua.set_function("SetServerVariable", &luautils::SetServerVariable);
    lua.set_function("GetVolatileServerVariable", &luautils::GetVolatileServerVariable);
    lua.set_function("SetVolatileServerVariable", &luautils::SetVolatileServerVariable);
    lua.set_function("GetActiveWorldPass", &luautils::GetActiveWorldPass);
    lua.set_function("IssueWorldPass", &luautils::IssueWorldPass);
    lua.set_function("GetWorldPassInvite", &luautils::GetWorldPassInvite);
    lua.set_function("SetWorldPassClaims", &luautils::SetWorldPassClaims);
    lua.set_function("CountWorldPassInvites", &luautils::CountWorldPassInvites);
    lua.set_function("GetCharVar", &luautils::GetCharVar);
    lua.set_function("SetCharVar", &luautils::SetCharVar);
    lua.set_function("ClearCharVarFromAll", &luautils::ClearCharVarFromAll);
    lua.set_function("SendEntityVisualPacket", &luautils::SendEntityVisualPacket);
    lua.set_function("GetMobRespawnTime", &luautils::GetMobRespawnTime);
    lua.set_function("DisallowRespawn", &luautils::DisallowRespawn);
    lua.set_function("GetRecentFishers", &luautils::GetRecentFishers);
    lua.set_function("NearLocation", &luautils::NearLocation);
    lua.set_function("GetFurthestValidPosition", &luautils::GetFurthestValidPosition);
    lua.set_function("Terminate", &luautils::Terminate);
    lua.set_function("GetReadOnlyItem", &luautils::GetReadOnlyItem);
    lua.set_function("GetAbility", &luautils::GetAbility);
    lua.set_function("GetSpell", &luautils::GetSpell);
    lua.set_function("SelectDailyItem", &luautils::SelectDailyItem);
    lua.set_function("GetContainerFilenamesList", &luautils::GetContainerFilenamesList);
    lua.set_function("GetCachedInstanceScript", &luautils::GetCachedInstanceScript);
    lua.set_function("GetItemIDByName", &luautils::GetItemIDByName);
    lua.set_function("SendItemToDeliveryBox", &luautils::SendItemToDeliveryBox);
    lua.set_function("SendLuaFuncStringToZone", &luautils::SendLuaFuncStringToZone);
    lua.set_function("RoeParseRecords", &roeutils::ParseRecords);
    lua.set_function("RoeParseTimed", &roeutils::ParseTimedSchedule);
    lua.set_function("GetSynergyRecipeByID", &luautils::GetSynergyRecipeByID);
    lua.set_function("GetSynergyRecipeByTrade", &luautils::GetSynergyRecipeByTrade);
    lua.set_function("ReloadSynthRecipes", &synthutils::LoadSynthRecipes);
    lua.set_function("LoadExpDifficultyCurves", &luautils::LoadExpDifficultyCurves);
    lua.set_function("ReloadExperienceData", &charutils::LoadExpTable);

    // Conflict (Ballista) Functions
    auto conflictTable = lua["xi"].get_or_create<sol::table>()["conflict"].get_or_create<sol::table>();

    conflictTable.set_function("getNextBallistaInfo", &luautils::GetNextBallistaInfo);

    // Fishing Contest Functions
    lua.set_function("GetFishingContest", &luautils::GetFishingContest);
    lua.set_function("InitNewFishingContest", &luautils::InitNewFishingContest);
    lua.set_function("SetContestParameters", &luautils::SetContestParameters);
    lua.set_function("ProgressFishingContest", &luautils::ProgressFishingContest);
    lua.set_function("InitializeFishingContestSystem", &luautils::InitializeFishingContestSystem);

    // This binding specifically exists to forcefully crash the server.
    lua.set_function(
        "ForceCrash",
        []()
        {
            crash();
        });

    lua.set_function(
        "BuildString",
        []()
        {
            return fmt::format(
                "{}-{}\n{}\n{}",
                version::GetGitBranch(),
                version::GetGitSha(),
                version::GetGitCommitSubject(),
                version::GetGitDate());
        });

    // Register Sol Bindings
    CLuaAbility::Register();
    CLuaAction::Register();
    CLuaAttack::Register();
    CLuaBaseEntity::Register();
    CLuaBattlefield::Register();
    CLuaConflict::Register();
    CLuaConflictEntry::Register();
    CLuaTimeline::Register();
    CLuaInstance::Register();
    CLuaLootContainer::Register();
    CLuaMobSkill::Register();
    CLuaPetSkill::Register();
    CLuaWeaponSkill::Register();
    CLuaTriggerArea::Register();
    CLuaSpell::Register();
    CLuaStatusEffect::Register();
    CLuaTradeContainer::Register();
    CLuaTrait::Register();
    CLuaTreasurePool::Register();
    CLuaZone::Register();
    CLuaItem::Register();
    CLuaItemPuppet::Register();

    // Load global scripts in the defined order. Directories are walked recursively.
    // Already loaded files are skipped therefore it is safe to load childrens first (i.e. combat/basic/ before combat/)
    const std::vector<std::string> globalScriptDirs{
        "./scripts/enum",
        "./scripts/utils",
        "./scripts/data",
        "./scripts/combat/basic",
        "./scripts/combat",
    };

    std::set<std::filesystem::path> loadedScripts;
    for (const auto& dir : globalScriptDirs)
    {
        for (const auto& entry : sorted_directory_iterator<std::filesystem::recursive_directory_iterator>(dir))
        {
            if (entry.extension() != ".lua" || !loadedScripts.insert(entry).second)
            {
                continue;
            }

            const auto relative_path_string = entry.relative_path().generic_string();

            ShowTrace("Loading global script %s", relative_path_string);
            if (const auto result = lua.safe_script_file(relative_path_string); !result.valid())
            {
                const sol::error err = result;
                ShowError(err.what());
            }
        }
    }

    PopulateIDLookupsByFilename();

    // Collect globals parts so we can apply overrides after modules are registered
    std::vector<std::vector<std::string>> globalsParts;
    globalsParts.reserve(64);

    // Then the rest...
    for (const auto& entry : sorted_directory_iterator<std::filesystem::recursive_directory_iterator>("./scripts/globals"))
    {
        if (entry.extension() == ".lua")
        {
            const auto relative_path_string = entry.relative_path().generic_string();

            ShowTrace("Loading global script %s", relative_path_string);

            const auto result = lua.safe_script_file(relative_path_string);
            if (!result.valid())
            {
                const sol::error err = result;
                ShowError(err.what());
            }

            std::vector<std::string> parts;
            for (auto part : entry)
            {
                part.replace_extension("");
                parts.emplace_back(part.string());
            }

            // Strip leading path components up to and including "scripts"
            // so parts match the format TryApplyLuaModules expects (same as LoadLuaObjectFromFile)
            if (const auto it = std::ranges::find(parts, std::string("scripts")); it != parts.end())
            {
                parts.erase(parts.begin(), it + 1);
            }
            globalsParts.emplace_back(std::move(parts));
        }
    }

    // Load Commands
    for (const auto& entry : sorted_directory_iterator<std::filesystem::directory_iterator>("./scripts/commands"))
    {
        if (entry.extension() == ".lua")
        {
            LoadLuaObjectFromFile(entry.relative_path().generic_string());
        }
    }

    // Load all lua files (for sanity testing, no need for during regular use)
    if (isRunningInCI)
    {
        ShowInfo("*** CI ONLY: Smoke testing by running all Lua files. ***");
        for (const auto& entry : sorted_directory_iterator<std::filesystem::recursive_directory_iterator>("./scripts"))
        {
            // Break apart path so that we can verify and ignore specific subdirectories
            std::vector<std::string> parts;
            for (auto part : entry)
            {
                part.replace_extension("");
                parts.emplace_back(part.string());
            }

            // Spec meta files should not be cached, and are only used
            // for Lua Language Server parsing
            // Test files are handled by xi_test exclusively
            if (!parts.empty() && (parts[2] == "specs" || parts[2] == "tests"))
            {
                continue;
            }

            // If we try to reload IDs.lua files, we'll wipe out the results
            // of GetFirstID() calls, so lets skip over those.
            if (entry.extension() == ".lua" && entry.filename() != "IDs.lua")
            {
                const auto result = lua.safe_script_file(entry.relative_path().generic_string());
                if (!result.valid())
                {
                    const sol::error err = result;
                    ShowError(err.what());
                }
            }
        }
    }

    moduleutils::LoadLuaModules(mapIPP);

    for (const auto& parts : globalsParts)
    {
        moduleutils::TryApplyLuaModules(parts);
    }

    moduleutils::TryApplyRemainingLuaModules();

    filewatcher = std::make_unique<Filewatcher>(std::vector<std::string>{ "scripts", "modules", "settings" });

    TracyReportLuaMemory(lua.lua_state());
}

void cleanup()
{
    luaCache.clear();

    moduleutils::CleanupLuaModules();
}

void garbageCollectStep()
{
    TracyZoneScoped;
    TracyReportLuaMemory(lua.lua_state());

    lua.step_gc(10); // LUA_GCSTEP 10 (performs an incremental step of garbage collection. Step size 10kb.)

    // NOTE: This is just requesting that an incremental step starts. There won't be a before/after change from
    //       this request!
    ShowInfo("Garbage Collected (Step)");
    ShowInfo("Current State Top: %d, Total Memory Used: %dkb", lua_gettop(lua.lua_state()), lua.memory_used() / 1024);

    TracyReportLuaMemory(lua.lua_state());
}

void garbageCollectFull()
{
    TracyZoneScoped;
    TracyReportLuaMemory(lua.lua_state());

    auto before_mem_kb = lua.memory_used() / 1024;

    lua.collect_garbage(); // LUA_GCCOLLECT (performs a full garbage-collection cycle.)

    auto after_mem_kb = lua.memory_used() / 1024;

    ShowInfo("Garbage Collected (Full)");
    ShowInfo("Current State Top: %d, Total Memory Used: %dkb -> %dkb", lua_gettop(lua.lua_state()), before_mem_kb, after_mem_kb);

    TracyReportLuaMemory(lua.lua_state());
}

void TryReloadFilewatchList()
{
    const auto changedFiles = filewatcher->popChangedLuaFilesList();

    if (changedFiles.empty())
    {
        return;
    }

    // The cache holds Lua functions resolved before the reload; drop them all so the edited
    // scripts' new functions take effect.
    luaCache.clear();

    for (const auto& [filename, action] : changedFiles)
    {
        const auto pathStr = filename.generic_string();
        if (action == Filewatcher::Action::Add || action == Filewatcher::Action::Modified)
        {
            ShowInfo("[FileWatcher] %s", pathStr.c_str());
            LoadLuaObjectFromFile(pathStr, true);
        }

        // TODO: Handle moved and deleted files
    }
}

auto GetContainerFilenamesList() -> std::vector<std::string>
{
    TracyZoneScoped;

    std::vector<std::string> outVec;

    // Scrape for files of the form:
    // "scripts/quests/(area|expansion)/(filename).lua"
    // "scripts/missions/(area|expansion)/(filename).lua"
    // "scripts/battlefields/(zone)/(filename).lua"
    auto scrapeSubdir = [&](const std::string& subFolder) -> void
    {
        for (const auto& entry : sorted_directory_iterator<std::filesystem::recursive_directory_iterator>(subFolder))
        {
            auto path = entry.relative_path();

            // TODO(compiler updates):
            // entry.depth() is not yet available in all of our compilers
            auto depth = std::distance(path.begin(), path.end());

            bool isHelpersFile = path.filename() == "helpers.lua";

            if (!std::filesystem::is_directory(path) &&
                path.extension() == ".lua" &&
                depth == 4 &&
                !isHelpersFile)
            {
                outVec.emplace_back(path.replace_extension("").make_preferred().string());
            }
        }
    };

    scrapeSubdir("scripts/battlefields");
    scrapeSubdir("scripts/missions");
    scrapeSubdir("scripts/quests");

    return outVec;
}

auto getEntityCachedFunction(CBaseEntity* PEntity, const std::string& funcName) -> sol::function
{
    TracyZoneScoped;
    TracyZoneString(PEntity->getName());

    auto& key = luaCache.keyBuffer();
    key.clear();
    switch (PEntity->objtype)
    {
        case TYPE_NPC:
            key += "n:";
            key += PEntity->loc.zone->getName();
            key += ':';
            key += PEntity->getName();
            break;
        case TYPE_MOB:
            key += "m:";
            key += PEntity->loc.zone->getName();
            key += ':';
            key += PEntity->getName();
            break;
        case TYPE_PET:
            key += "p:";
            key += static_cast<CPetEntity*>(PEntity)->GetScriptName();
            break;
        case TYPE_TRUST:
            key += "t:";
            key += PEntity->getName();
            break;
        default:
            return sol::lua_nil;
    }
    key += ':';
    key += funcName;

    return luaCache.getOrResolveFunction(
        key,
        [&]() -> sol::function
        {
            switch (PEntity->objtype)
            {
                case TYPE_NPC:
                    if (auto f = lua["xi"]["zones"][PEntity->loc.zone->getName()]["npcs"][PEntity->getName()][funcName]; f.valid())
                    {
                        return f.get<sol::function>();
                    }
                    break;
                case TYPE_MOB:
                    if (auto f = lua["xi"]["zones"][PEntity->loc.zone->getName()]["mobs"][PEntity->getName()][funcName]; f.valid())
                    {
                        return f.get<sol::function>();
                    }
                    break;
                case TYPE_PET:
                    if (auto f = lua["xi"]["pets"][static_cast<CPetEntity*>(PEntity)->GetScriptName()][funcName]; f.valid())
                    {
                        return f.get<sol::function>();
                    }
                    break;
                case TYPE_TRUST:
                    if (auto f = lua["xi"]["actions"]["spells"]["trust"][PEntity->getName()][funcName]; f.valid())
                    {
                        return f.get<sol::function>();
                    }
                    break;
                default:
                    break;
            }
            return sol::lua_nil;
        });
}

void resetEntityData(CBaseEntity* PEntity)
{
    TracyZoneScoped;

    // Runs from ~CBaseEntity(). Zone teardown frees entities before the state is closed, so the
    // state check is belt and braces rather than the thing that makes this safe.
    if (PEntity == nullptr || !lua.lua_state())
    {
        return;
    }

    // Not const: sol only exposes the assigning proxy on a mutable table.
    auto root = entityDataRoot();
    if (!root.valid())
    {
        return;
    }

    root[PEntity->serial()] = sol::lua_nil;
}

namespace
{

auto getSpellCachedFunction(CSpell* PSpell, std::string funcName) -> sol::function
{
    TracyZoneScoped;
    TracyZoneString(funcName);
    TracyZoneString(PSpell->getName());

    auto name = PSpell->getName();

    std::string switchKey = "";
    switch (PSpell->getSpellGroup())
    {
        case xi::SpellGroup::White:
        {
            switchKey = "white";
        }
        break;
        case xi::SpellGroup::Black:
        {
            switchKey = "black";
        }
        break;
        case xi::SpellGroup::Song:
        {
            switchKey = "songs";
        }
        break;
        case xi::SpellGroup::Ninjutsu:
        {
            switchKey = "ninjutsu";
        }
        break;
        case xi::SpellGroup::Summoning:
        {
            switchKey = "summoning";
        }
        break;
        case xi::SpellGroup::Blue:
        {
            switchKey = "blue";
        }
        break;
        case xi::SpellGroup::Geomancy:
        {
            switchKey = "geomancy";
        }
        break;
        case xi::SpellGroup::Trust:
        {
            switchKey = "trust";
        }
        break;
        default:
        {
            ShowError("luautils::getSpellCachedFunction: Spell %s not inside a folder or doesnt have a SpellGroup", name);
        }
        break;
    }

    auto& key = luaCache.keyBuffer();
    key.clear();
    key += "s:";
    key += switchKey;
    key += ':';
    key += name;
    key += ':';
    key += funcName;

    return luaCache.getOrResolveFunction(
        key,
        [&]() -> sol::function
        {
            if (auto f = lua["xi"]["actions"]["spells"][switchKey][name][funcName]; f.valid())
            {
                return f.get<sol::function>();
            }
            return sol::lua_nil;
        });
}

auto getEffectCachedFunction(const std::string& effectName, const std::string& funcName) -> sol::function
{
    auto& key = luaCache.keyBuffer();
    key.clear();
    key += "e:";
    key += effectName;
    key += ':';
    key += funcName;

    return luaCache.getOrResolveFunction(
        key,
        [&]() -> sol::function
        {
            sol::table effectTable = GetLuaObjectFromFilename(fmt::format("./scripts/{}.lua", effectName));
            if (effectTable.valid())
            {
                if (auto f = effectTable[funcName]; f.valid())
                {
                    return f.get<sol::function>();
                }
            }
            return sol::lua_nil;
        });
}

} // namespace

auto GetZoneScriptPath(const std::string_view zoneName) -> std::string
{
    return fmt::format("./scripts/zones/{}/Zone.lua", zoneName);
}

// Assumes filename in the form "./scripts/folder0/folder1/folder2/mob_name.lua"
// Loads (compiles + runs) that script and stores the object it returns into the Lua state at:
// xi.folder0.folder1.folder2.mob_name
void LoadLuaObjectFromFile(const std::string& filename, bool overwriteCurrentEntry /* = false*/)
{
    TracyZoneScoped;

    TracyZoneString(filename);

    // NOTE: We deliberately do NOT clear the function caches here on every (re)load. Entity/script
    // tables are reassigned on zone re-entry and pet/trust spawn, but the scripts are unchanged, so
    // a cached function is functionally identical to a freshly-resolved one -- clearing would just
    // throw away warm cache across every zone load. Genuine script *changes* are handled by the
    // filewatcher (see ReloadFilewatchList), which clears the cache when a file is edited.

    const auto path = std::filesystem::path(filename);
    if (path.empty() || path.extension().empty())
    {
        return;
    }

    std::vector<std::string> parts;
    parts.reserve(8);
    for (auto part : path)
    {
        parts.emplace_back(part.replace_extension("").string());
    }

    // Handle Lua module files, then return
    if (!parts.empty() && parts[0] == "modules")
    {
        const auto result = lua.safe_script_file(filename);
        if (!result.valid())
        {
            const sol::error err = result;
            ShowError("luautils::LoadLuaObjectFromFile: Load module error: %s: %s", filename, err.what());
            return;
        }

        // Modules self-register on execution, and the registries were drained
        // at startup, so drop this re-run's entries.
        moduleutils::ClearLuaModuleRegistries();

        ShowInfo("[FileWatcher] RE-RUNNING MODULE FILE %s", filename);
        return;
    }

    // Handle Lua settings files, then return
    if (!parts.empty() && parts[0] == "settings")
    {
        const auto result = lua.safe_script_file(filename);
        if (!result.valid())
        {
            const sol::error err = result;
            ShowError("luautils::LoadLuaObjectFromFile: Load settings error: %s: %s", filename, err.what());
            return;
        }

        ShowInfo("[FileWatcher] RELOADING ALL LUA SETTINGS FILES");

        settings::init();

        return;
    }

    const auto scriptsIt = std::ranges::find(parts, std::string("scripts"));
    if (scriptsIt == parts.end())
    {
        ShowError("luautils::LoadLuaObjectFromFile: Invalid filename: %s", filename);
        return;
    }

    // Strip "scripts" and everything before it
    parts.erase(parts.begin(), scriptsIt + 1);

    // Handle Globals
    if (!parts.empty() && parts[0] == "globals" && path.extension() == ".lua")
    {
        const auto requireName = fmt::format("scripts/globals/{}", fmt::join(parts.cbegin() + 1, parts.cend(), "/"));

        const auto result = lua.safe_script(fmt::format(R"(package.loaded["{}"] = nil; require("{}");)", requireName, requireName));
        if (!result.valid())
        {
            const sol::error err = result;
            ShowError("luautils::LoadLuaObjectFromFile: Load global error: %s: %s", filename, err.what());
            return;
        }

        moduleutils::TryApplyLuaModules(parts, true);
        ShowInfo("[FileWatcher] GLOBAL %s -> \"%s\"", filename, requireName);
        return;
    }

    // Handle IDs then return
    if (parts.size() == 3 && parts[2] == "IDs")
    {
        PopulateIDLookupsByFilename(path.parent_path().stem().generic_string());
        ShowInfo("[FileWatcher] IDs %s", filename);
        return;
    }

    // Handle Quests, Missions and Battlefields then return
    if (parts.size() == 3 && (parts[0] == "quests" || parts[0] == "missions" || parts[0] == "battlefields"))
    {
        const auto requireName = fmt::format("scripts/{}/{}/{}", parts[0], parts[1], parts[2]);

        if (parts[2] == "helpers")
        {
            lua.safe_script(
                fmt::format(
                    R"(
                    package.loaded["{0}"] = nil
                    utils.prequire("{0}")
                )",
                    requireName));
            ShowInfo("[FileWatcher] INTERACTION HELPERS %s", parts[1]);
        }
        else
        {
            const auto result = lua.safe_script(
                fmt::format(
                    R"(
                    if package.loaded["{0}"] then
                        local old = package.loaded["{0}"]
                        package.loaded["{0}"] = nil
                        if InteractionGlobal and old then
                            InteractionGlobal.lookup:removeContainer(old)
                        end
                    end

                    local res = utils.prequire("{0}")
                    if InteractionGlobal and res then
                        InteractionGlobal.lookup:addContainer(res)
                    end
                )",
                    requireName));

            if (!result.valid())
            {
                const sol::error err = result;
                ShowError("luautils::LoadLuaObjectFromFile: Load interaction error: %s: %s", filename, err.what());
                return;
            }

            ShowInfo("[FileWatcher] INTERACTION %s -> %s", requireName, parts[2]);
        }
        return;
    }

    if (!std::filesystem::exists(filename))
    {
        ShowTrace("luautils::LoadLuaObjectFromFile: Tried to load file but it does not exist: %s", filename);
        return;
    }

    const auto fileResult = lua.safe_script_file(filename);
    if (!fileResult.valid())
    {
        const sol::error err = fileResult;
        ShowError("luautils::LoadLuaObjectFromFile: Load error: %s: %s", filename, err.what());
        return;
    }

    if (!fileResult.return_count())
    {
        ShowError("luautils::LoadLuaObjectFromFile: No returned object to cache: %s", filename);
        return;
    }

    auto table = lua["xi"].get_or_create<sol::table>();
    for (size_t i = 0; i < parts.size(); ++i)
    {
        const auto& part = parts[i];
        if (i == parts.size() - 1)
        {
            if (overwriteCurrentEntry)
            {
                table[sol::override_value][part] = fileResult;
            }
            else
            {
                table[sol::update_if_empty][part] = fileResult;
            }
        }
        else
        {
            table = table[part].get_or_create<sol::table>(lua.create_table());
        }
    }

    moduleutils::TryApplyLuaModules(parts, overwriteCurrentEntry);
}

auto GetLuaObjectFromFilename(const std::string& filename) -> sol::table
{
    TracyZoneScoped;
    TracyZoneString(filename);

    if (filename.empty())
    {
        return sol::lua_nil;
    }

    // NOTE: We intentionally do NOT cache the resolved table here. This function hands back the
    // live `xi.<path>` table via get_or_create, and caching that reference is unsafe: the table is
    // reassigned whenever its script (re)loads (lazy zones, zone re-entry), and get_or_create can
    // also mint an empty placeholder table if called before the script's table exists. A cached
    // stale/empty table then persists and silently breaks NPC/mob/mission handlers (e.g. mob-kill
    // not advancing a mission). This is a player-action path, not a per-tick hot path, so always
    // re-walking the live tables is cheap and correct. (The per-tick function caches are keyed by
    // entity+name and re-resolve safely, so they remain cached.)

    // Handle filename -> path conversion
    std::filesystem::path    path(filename);
    std::vector<std::string> parts;
    for (auto part : path)
    {
        part.replace_extension("");
        parts.emplace_back(part.string());
    }

    auto it = std::ranges::find(parts, "scripts");
    if (it == parts.end())
    {
        ShowError("luautils::GetLuaObjectFromFilename: Invalid filename: %s", filename);
        return lua.create_table();
    }

    // Now that the list is verified, overwrite it with the same list; without "scripts"
    parts = std::vector<std::string>(it + 1, parts.end());

    // TODO: This is bad, this could create bad tables that persist...
    auto table = lua["xi"].get_or_create<sol::table>();
    for (auto& part : parts)
    {
        table = table[part].get_or_create<sol::table>();
    }

    // Not cached: see note above.
    return table;
}

auto getCachedFileFunction(const std::string& filename, const std::string& funcName) -> sol::function
{
    TracyZoneScoped;
    TracyZoneString(filename);

    // Cache the resolved function (not the table). Keyed by the unique script path + function name.
    // On a miss we re-walk the live xi.<path> table (GetLuaObjectFromFilename, which never caches
    // the table) and pull out the function. Mirrors getEntityCachedFunction.
    auto& key = luaCache.keyBuffer();
    key.clear();
    key += filename;
    key += ':';
    key += funcName;

    return luaCache.getOrResolveFunction(
        key,
        [&]() -> sol::function
        {
            // GetLuaObjectFromFilename returns lua_nil for an empty/invalid filename (e.g. an event
            // with no script file); indexing that nil table would crash, so guard it.
            sol::table table = GetLuaObjectFromFilename(filename);
            if (table.valid())
            {
                if (auto f = table[funcName]; f.valid())
                {
                    return f.get<sol::function>();
                }
            }
            return sol::lua_nil;
        });
}

void OnEntityLoad(CBaseEntity* PEntity)
{
    TracyZoneScoped;

    switch (PEntity->objtype)
    {
        case TYPE_NPC:
        {
            // Don't bother even trying to load the script if the NPC name is non printable,
            // and therefore impossible for a filesystem to load.
            // TODO: Change name to "0x%X" instead so non-printables could get a script?
            if (!utils::isStringPrintable(PEntity->getName(), utils::ASCIIMode::ExcludeSpace))
            {
                return;
            }

            const auto  zoneName = PEntity->loc.zone->getName();
            const auto& name     = PEntity->getName();
            LoadLuaObjectFromFile(fmt::format("./scripts/zones/{}/npcs/{}.lua", zoneName, name));
        }
        break;
        case TYPE_MOB:
        {
            const auto  zoneName = PEntity->loc.zone->getName();
            const auto& name     = PEntity->getName();
            LoadLuaObjectFromFile(fmt::format("./scripts/zones/{}/mobs/{}.lua", zoneName, name));
        }
        break;
        case TYPE_PET:
        {
            const auto name = static_cast<CPetEntity*>(PEntity)->GetScriptName();
            LoadLuaObjectFromFile(fmt::format("./scripts/globals/pets/{}.lua", name));
        }
        break;
        case TYPE_TRUST:
        {
            const auto& name = PEntity->getName();
            LoadLuaObjectFromFile(fmt::format("./scripts/actions/spells/trust/{}.lua", name));
        }
        break;
        default:
        {
            ShowError("luautils::OnEntityLoad: Unknown entity type for %s", PEntity->getName());
        }
        break;
    }
}

void LoadExpDifficultyCurves(const sol::table& expToDifficultyTable, const uint8 incrediblyEasyPreyLevel, const uint16 incrediblyEasyPreyMinExp)
{
    std::vector<std::pair<uint16, EMobDifficulty>> expDifficultyTable;

    for (auto& [expObj, difficultyObj] : expToDifficultyTable)
    {
        uint16         exp        = expObj.as<uint16>();
        EMobDifficulty difficulty = static_cast<EMobDifficulty>(difficultyObj.as<uint8>());

        expDifficultyTable.emplace_back(exp, difficulty);
    }

    // Sort highest to lowest
    std::ranges::sort(expDifficultyTable, std::greater{}, &std::pair<uint16, EMobDifficulty>::first);

    std::pair<uint16, uint8> iep = { incrediblyEasyPreyLevel, incrediblyEasyPreyMinExp };

    charutils::SetExpDifficultyCurve(expDifficultyTable, iep);
}

auto SetupExperiencePoints() -> Maybe<ExperiencePointsTable>
{
    TracyZoneScoped;

    if (!detail::findGlobalLuaFunction("xi.experiencePoints.calculate").valid())
    {
        ShowError("xi.experiencePoints.calculate function is not valid; experience points will not be calculated!");
        return std::nullopt;
    }

    const sol::table baseTable = lua["xi"]["data"]["experiencePoints"]["baseTable"];
    if (!baseTable.valid())
    {
        ShowError("xi.data.experiencePoints.baseTable is not valid; experience points will not be calculated!");
        return std::nullopt;
    }

    ExperiencePointsTable expTable{};
    for (int32 dLevel = -44; dLevel <= 15; ++dLevel)
    {
        const sol::table row = baseTable[dLevel];
        if (!row.valid() || row.size() != 20)
        {
            ShowError("xi.data.experiencePoints.baseTable is missing a valid row for level difference %d.", dLevel);
            return std::nullopt;
        }

        for (uint32 y = 0; y < 20; ++y)
        {
            expTable[dLevel + 44][y] = row[y + 1].get<uint16>();
        }
    }

    return expTable;
}

auto CalculateExperiencePoints(CCharEntity* PMember, CMobEntity* PMob, const CalcExpInput& input) -> Maybe<CalcExpResult>
{
    TracyZoneScoped;

    auto data = lua.create_table_with("baseExp", input.baseExp, "mobDifficulty", input.mobDifficulty, "memberLevel", input.memberLevel, "highestMemberLevel", input.highestMemberLevel, "partySize", input.partySize);
    data.set("memberTNL", input.memberTNL, "highestMemberTNL", input.highestMemberTNL, "regionId", input.regionId, "chainNumber", input.chainNumber, "chainActive", input.chainActive);

    const auto result = callGlobal<sol::table>("xi.experiencePoints.calculate", PMember, PMob, data);
    if (!result.valid())
    {
        return std::nullopt;
    }

    CalcExpResult calcResult{};
    calcResult.exp         = result["exp"].get_or(0);
    calcResult.wasChained  = result["chainActive"].get_or(false);
    calcResult.chainWindow = result["chainWindow"].get_or(0);
    return calcResult;
}

namespace
{

void PopulateIDLookups(const xi::ZoneId zoneId, const std::string& zoneName, const ZoneEntityRecords& preloaded)
{
    TracyZoneScoped;

    // NOTE:
    // This has an entry in zone_settings, but going there crashes the client, so don't bother loading anything for it.
    // So bail out now.
    if (zoneName == "286")
    {
        return;
    }

    // Load all Name/ID pairs from mobs and npcs
    HashMap<std::string, std::vector<uint32>> lookup;

    std::vector<uint16> effectiveZones;
    effectiveZones.push_back(static_cast<uint16>(zoneId));

    const auto overlayRset = db::preparedStmt("SELECT overlay_id FROM instance_list "
                                              "WHERE instance_zone = ? AND overlay_id IS NOT NULL AND overlay_id != 0",
                                              zoneId);
    FOR_DB_MULTIPLE_RESULTS(overlayRset)
    {
        effectiveZones.push_back(overlayRset->get<uint16>("overlay_id"));
    }

    for (auto effectiveZone : effectiveZones)
    {
        const auto zone = static_cast<xi::ZoneId>(effectiveZone);

        // startup and reloads pass no records, so they read the files
        const auto handedIn = zone == zoneId;

        const auto fallbackMobs = [&]() -> std::optional<xi::data::Mobs>
        {
            if (handedIn && preloaded.Mobs)
            {
                return std::nullopt;
            }

            return xi::data::loadZoneFile<xi::data::datasets::zones::mobs::Dataset>(zone);
        }();

        const auto fallbackNpcs = [&]() -> std::optional<xi::data::Npcs>
        {
            if (handedIn && preloaded.Npcs)
            {
                return std::nullopt;
            }

            return xi::data::loadZoneFile<xi::data::datasets::zones::npcs::Dataset>(zone);
        }();

        const auto* mobs = [&]() -> const xi::data::Mobs*
        {
            if (fallbackMobs)
            {
                return &*fallbackMobs;
            }

            return handedIn ? preloaded.Mobs : nullptr;
        }();

        const auto* npcs = [&]() -> const xi::data::Npcs*
        {
            if (fallbackNpcs)
            {
                return &*fallbackNpcs;
            }

            return handedIn ? preloaded.Npcs : nullptr;
        }();

        if (mobs)
        {
            for (const auto& spawn : mobs->Spawns)
            {
                lookup[spawn.Script].emplace_back(spawn.Id);
            }
        }

        if (npcs)
        {
            for (const auto& npc : *npcs)
            {
                lookup[npc.Script].emplace_back(npc.Id);
            }
        }
    }

    // Update GetFirstID to use this new lookup

    lua.set_function(
        "GetFirstID",
        [&](const std::string& name) -> Maybe<uint32>
        {
            if (lookup.contains(name))
            {
                return lookup[name].front();
            }
            else
            {
                ShowError(fmt::format("GetFirstID({}) in zone {}: Returning nil", name, zoneName));
                return std::nullopt;
            }
        });

    HashMap<std::string, sol::table> idLuaTables;

    lua.set_function(
        "GetTableOfIDs",
        [&](const std::string& name) -> sol::table
        {
            // Is it already built and cached: return it
            if (idLuaTables.contains(name))
            {
                return idLuaTables[name];
            }

            // If we have no entries, bail out and return nil
            if (!lookup.contains(name))
            {
                ShowError(fmt::format("GetTableOfIDs({}) in zone {}: Returning nil", name, zoneName));
                return sol::lua_nil;
            }

            // Otherwise, let's start building it and then cache it
            auto table = lua.create_table();

            auto entriesVec = lookup[name];
            if (entriesVec.empty())
            {
                ShowError(fmt::format("GetTableOfIDs({}) in zone {}: Returning empty table", name, zoneName));
                return table;
            }

            // Look up all that match name
            for (const auto& [lookupName, lookupVec] : lookup)
            {
                if (name == lookupName)
                {
                    for (const auto& entryId : lookupVec)
                    {
                        table.add(entryId);
                    }
                }
            }

            if (table.empty())
            {
                ShowError(fmt::format("GetTableOfIDs({}) in zone {}: Tried to look do ID lookup, but found nothing.", name, zoneName));
            }

            // Add to cache
            idLuaTables[name] = table;

            return table;
        });

    // Pre-require
    auto result = lua.safe_script_file(fmt::format("scripts/zones/{}/IDs.lua", zoneName.c_str()));
    if (!result.valid())
    {
        sol::error err = result;
        ShowError(err.what());
    }

    lua.set_function(
        "GetFirstID",
        [&](const std::string& name) -> void
        {
            ShowWarning("GetFirstID is designed to be used at load/reload-time only!");
        });

    lua.set_function(
        "GetTableOfIDs",
        [&](const std::string& name, Maybe<int> optRange) -> void
        {
            ShowWarning("GetTableOfIDs is designed to be used at load/reload-time only!");
        });

    // Re-publish to package.loaded. This is the same as loading the contents of a script with require("name").
    lua["package"]["loaded"][fmt::format("scripts/zones/{}/IDs", zoneName)] = lua["zones"][zoneId];
}

} // namespace

void PopulateIDLookupsByFilename(Maybe<std::string> maybeFilename)
{
    TracyZoneScoped;

    const auto handleZone = [&](const std::string& zoneName)
    {
        const auto zoneId = [&]() -> xi::ZoneId
        {
            const auto rset = db::preparedStmt("SELECT zoneid FROM zone_settings WHERE name = ? LIMIT 1", zoneName);
            if (rset && rset->rowsCount())
            {
                if (rset->next())
                {
                    return rset->get<xi::ZoneId>("zoneid");
                }
            }

            return xi::ZoneId::Unknown;
        }();

        PopulateIDLookups(zoneId, zoneName, {});
    };

    if (!maybeFilename)
    {
        // Pre-load all zone/IDs files so we can pre-populate their GetFirstID lookups
        for (const auto& zoneDirEntry : sorted_directory_iterator<std::filesystem::directory_iterator>("./scripts/zones"))
        {
            for (const auto& fileEntry : sorted_directory_iterator<std::filesystem::directory_iterator>(zoneDirEntry.relative_path().generic_string()))
            {
                if (fileEntry.stem() == "IDs")
                {
                    // Prepare which zone we're in using the file path
                    const auto zoneName = fileEntry.parent_path().stem().generic_string();

                    handleZone(zoneName);
                }
            }
        }
    }
    else
    {
        handleZone(maybeFilename.value());
    }
}

void PopulateIDLookupsByZone(Maybe<xi::ZoneId> maybeZoneId, const ZoneEntityRecords& preloaded)
{
    TracyZoneScoped;

    const auto handleZone = [&](CZone* PZone, const ZoneEntityRecords& records)
    {
        PopulateIDLookups(PZone->GetID(), PZone->getName(), records);
    };

    if (!maybeZoneId.has_value())
    {
        zoneutils::ForEachZone(
            [&](CZone* PZone)
            {
                if (PZone->GetIP() != 0)
                {
                    handleZone(PZone, {});
                }
            });
    }
    else
    {
        handleZone(zoneutils::GetZone(maybeZoneId.value()), preloaded);
    }
}

// temporary solution for geysers in Dangruf_Wadi
void SendEntityVisualPacket(const uint32 npcId, const char* command)
{
    TracyZoneScoped;

    if (CBaseEntity* PNpc = zoneutils::GetEntity(npcId, TYPE_NPC))
    {
        PNpc->loc.zone->PushPacket(PNpc, CHAR_INRANGE, std::make_unique<GP_SERV_COMMAND_MAPSCHEDULOR>(PNpc, command));
    }
}

auto GetItemByID(uint32 itemId) -> const CItem*
{
    TracyZoneScoped;

    return xi::items::lookup(itemId);
}

// GetItemByID currently fails because we can't properly guarantee the constness of `const CItem*`
// We fetch the template and then intend to return an item, but that's really just not set up to work properly
// So instead we return non-reference values from the item templates that cannot be modified
// Remove me when we come up with a better way to fetch item templates in lua
auto GetItemFlagsByID(uint32 itemId) -> xi::ItemFlag
{
    const auto* item = xi::items::lookup(itemId);
    if (item)
    {
        return item->getFlag();
    }

    return xi::ItemFlag::None;
}

// GetItemByID currently fails because we can't properly guarantee the constness of `const CItem*`
// We fetch the template and then intend to return an item, but that's really just not set up to work properly
// So instead we return non-reference values from the item templates that cannot be modified
// Remove me when we come up with a better way to fetch item templates in lua
auto GetItemLevelRequirementsByID(uint32 itemId) -> uint8
{
    const auto* item = xi::items::lookup<CItemEquipment>(itemId);
    if (item)
    {
        return item->getReqLvl();
    }

    return 0;
}

auto GetNPCByID(uint32 npcid, const sol::object& instanceObj) -> CBaseEntity*
{
    TracyZoneScoped;

    CInstance* PInstance = nullptr;
    if (instanceObj.is<CLuaInstance>())
    {
        PInstance = instanceObj.as<CLuaInstance>().GetInstance();
    }

    CBaseEntity* PNpc{ nullptr };
    if (PInstance)
    {
        PNpc = PInstance->GetEntity(npcid & 0xFFF, TYPE_NPC);
    }
    else
    {
        PNpc = zoneutils::GetEntity(npcid, TYPE_NPC);
    }

    if (!PNpc)
    {
        ShowWarning("luautils::GetNPCByID NPC doesn't exist (%d)", npcid);
        return nullptr;
    }

    return PNpc;
}

void InitInteractionGlobal()
{
    auto       initZones   = lua["InteractionGlobal"]["initZones"];
    sol::table zoneMapping = lua.create_table();

    // Build zoneId -> zoneName map
    for (const auto& [zoneId, zoneName] : zoneutils::GetManagedZones())
    {
        zoneMapping[zoneId] = zoneName;
    }

    const auto result = initZones(zoneMapping);

    if (!result.valid())
    {
        const sol::error err = result;
        ShowError("luautils::InitInteractionGlobal: %s", err.what());
    }
}

auto GetZone(const xi::ZoneId zoneId) -> CZone*
{
    TracyZoneScoped;

    return zoneutils::GetZone(zoneId);
}

auto GetMobByID(uint32 mobid, const sol::object& instanceObj) -> CBaseEntity*
{
    TracyZoneScoped;

    CInstance* PInstance = nullptr;
    if (instanceObj.is<CLuaInstance>())
    {
        PInstance = instanceObj.as<CLuaInstance>().GetInstance();
    }

    CBaseEntity* PMob{ nullptr };

    if (PInstance)
    {
        PMob = PInstance->GetEntity(mobid & 0xFFF, TYPE_MOB | TYPE_PET);
    }
    else
    {
        PMob = zoneutils::GetEntity(mobid, TYPE_MOB | TYPE_PET);
    }

    if (!PMob)
    {
        ShowWarning("luautils::GetMobByID Mob doesn't exist (%d)", mobid);
        return nullptr;
    }

    return PMob;
}

auto GetEntityByID(uint32 entityid, const sol::object& instanceObj, const sol::object& arg3) -> CBaseEntity*
{
    TracyZoneScoped;

    CInstance* PInstance = nullptr;
    if (instanceObj.is<CLuaInstance>())
    {
        PInstance = instanceObj.as<CLuaInstance>().GetInstance();
    }

    bool silenceWarning = arg3.get_type() == sol::type::boolean ? arg3.as<bool>() : false;

    CBaseEntity* PEntity{ nullptr };

    if (PInstance)
    {
        PEntity = PInstance->GetEntity(entityid & 0xFFF, TYPE_MOB | TYPE_PET | TYPE_NPC);
    }
    else
    {
        PEntity = zoneutils::GetEntity(entityid, TYPE_MOB | TYPE_PET | TYPE_NPC);
    }

    if (!PEntity)
    {
        if (!silenceWarning)
        {
            ShowWarning("luautils::GetEntityByID Mob doesn't exist (%d)", entityid);
        }
        return nullptr;
    }

    return PEntity;
}

void WeekUpdateConquest(uint8 updateType)
{
    TracyZoneScoped;

    conquest::UpdateConquestGM(static_cast<ConquestUpdate>(updateType));
}

auto GetRegionOwner(const xi::Region region) -> xi::Nation
{
    TracyZoneScoped;

    return conquest::GetRegionOwner(region);
}

auto GetRegionInfluence(const xi::Region region) -> uint8
{
    TracyZoneScoped;

    return conquest::GetInfluenceGraphics(region);
}

auto GetNationRank(const xi::Nation nation) -> uint8
{
    TracyZoneScoped;

    const uint8 balance  = conquest::GetBalance();
    const uint8 sandoria = balance & 0x3U;
    const uint8 bastok   = (balance >> 2) & 0x3U;
    const uint8 windurst = (balance >> 4) & 0x3U;

    uint8 rank = 0;
    switch (nation)
    {
        case xi::Nation::Sandoria:
            rank = sandoria;
            break;
        case xi::Nation::Bastok:
            rank = bastok;
            break;
        case xi::Nation::Windurst:
            rank = windurst;
            break;
        default:
            return 0;
    }

    // If two nations are tied for first, they are both read as second.
    // If all three nations are tied for first, they all register as third.
    if (rank == 1)
    {
        rank = static_cast<uint8>((sandoria == 1) + (bastok == 1) + (windurst == 1));
    }

    return rank;
}

auto GetConquestBalance() -> uint8
{
    TracyZoneScoped;

    return conquest::GetBalance();
}

auto IsConquestAlliance() -> bool
{
    TracyZoneScoped;

    return conquest::IsAlliance();
}

/************************************************************************
 *                                                                       *
 * SetRegionalConquestOverseers() used for updating conquest guards      *
 *                                                                       *
 ************************************************************************/

void SetRegionalConquestOverseers(uint8 regionID)
{
    TracyZoneScoped;

    callGlobal<void>("xi.conquest.setRegionalConquestOverseers", regionID);
}

void SendLuaFuncStringToZone(const xi::ZoneId requestingZoneId, const xi::ZoneId executorZoneId, const std::string& str)
{
    message::send(ipc::LuaFunction{
        .requesterZoneId = requestingZoneId,
        .executorZoneId  = executorZoneId,
        .funcString      = str,
    });
}

void UpdateSanrakusMobs()
{
    auto UpdateSanrakusMobs = lua["xi"]["znm"]["UpdateSanrakusMobs"];

    if (!UpdateSanrakusMobs.valid())
    {
        ShowError("luautils::UpdateSanrakusMobs: UpdateSanrakusMobs call into Lua failed because it was invalid.");
        return;
    }

    UpdateSanrakusMobs();
}

void ZNMPopPriceDecay()
{
    auto ZNMPopPriceDecay = lua["xi"]["znm"]["ZNMPopPriceDecay"];

    if (!ZNMPopPriceDecay.valid())
    {
        ShowError("luautils::ZNMPopPriceDecay: ZNMPopPriceDecay call into Lua failed because it was invalid.");
        return;
    }

    ZNMPopPriceDecay();
}

auto VanadielTime() -> uint32
{
    TracyZoneScoped;

    return earth_time::vanadiel_timestamp();
}

auto VanadielTOTD() -> uint8
{
    TracyZoneScoped;

    return static_cast<uint8>(vanadiel_time::get_totd());
}

auto VanadielYear() -> uint32
{
    TracyZoneScoped;

    return vanadiel_time::get_year();
}

auto VanadielMonth() -> uint32
{
    TracyZoneScoped;

    return vanadiel_time::get_month();
}

/************************************************************************
 *                                                                       *
 *   Return Vanadiel Unique Day                                          *
 *                                                                       *
 ************************************************************************/

auto VanadielUniqueDay() -> uint32
{
    TracyZoneScoped;

    return vanadiel_time::count_days(vanadiel_time::now().time_since_epoch());
}

auto VanadielDayOfTheYear() -> uint32
{
    TracyZoneScoped;

    return vanadiel_time::get_yearday();
}

auto VanadielDayOfTheMonth() -> uint32
{
    TracyZoneScoped;

    return vanadiel_time::get_monthday();
}

/************************************************************************
 *                                                                       *
 *   Return Vanadiel day of the week                                     *
 *   Note: THIS IS NOT THE SAME AS THAT DAY'S ELEMENT                    *
 *   Days of week: Fire Earth Water Wind Ice Lightning Light Dark        *
 *   Elements: Fire Ice Wind Earth Thunder Water Light Dark              *
 *                                                                       *
 ************************************************************************/

auto VanadielDayOfTheWeek() -> uint32
{
    TracyZoneScoped;

    return vanadiel_time::get_weekday();
}

auto VanadielHour() -> uint32
{
    TracyZoneScoped;

    return vanadiel_time::get_hour();
}

auto VanadielMinute() -> uint32
{
    TracyZoneScoped;

    return vanadiel_time::get_minute();
}

/************************************************************************
 *                                                                       *
 *   Return Vanadiel Day's element                                       *
 *   Note: THIS IS NOT THE SAME AS THE DAY OF THE WEEK                   *
 *   Days of week: Fire Earth Water Wind Ice Lightning Light Dark        *
 *   Elements: Fire Ice Wind Earth Thunder Water Light Dark              *
 *                                                                       *
 ************************************************************************/

auto VanadielDayElement() -> uint8
{
    TracyZoneScoped;

    return static_cast<uint8>(battleutils::GetDayElement());
}

/************************************************************************
 *                                                                       *
 * Returns current UTC timestamp                                         *
 *                                                                       *
 ************************************************************************/
auto GetSystemTime() -> uint32
{
    return earth_time::timestamp();
}

auto LoadLinkshellConciergeSlots(uint16 zoneId) -> sol::table
{
    TracyZoneScoped;

    sol::table result = lua.create_table();
    const auto rset   = db::preparedStmt("SELECT lc.slot_index, lc.linkshellid, lc.owner_char_id, lc.group_key, lc.flag, "
                                         "lc.lang, lc.members_goal, lc.active_tier, lc.characteristics, "
                                         "lc.tz, lc.days, lc.times, lc.posted_date, ls.name, ls.color "
                                         "FROM linkshell_concierge lc "
                                         "JOIN linkshells ls ON ls.linkshellid = lc.linkshellid "
                                         "WHERE lc.zone_id = ? AND ls.broken = 0",
                                         zoneId);
    if (!rset)
    {
        return result;
    }

    while (rset->next())
    {
        sol::table row         = lua.create_table();
        row["slotIndex"]       = rset->get<uint8>("slot_index");
        row["linkshellid"]     = rset->get<uint32>("linkshellid");
        row["ownerCharId"]     = rset->get<uint32>("owner_char_id");
        row["groupKey"]        = rset->get<uint16>("group_key");
        row["flag"]            = rset->get<uint8>("flag");
        row["lang"]            = rset->get<uint8>("lang");
        row["membersGoal"]     = rset->get<uint8>("members_goal");
        row["activeTier"]      = rset->get<uint8>("active_tier");
        row["characteristics"] = rset->get<uint16>("characteristics");
        row["tz"]              = rset->get<uint8>("tz");
        row["days"]            = rset->get<uint8>("days");
        row["times"]           = rset->get<uint32>("times");
        row["postedDate"]      = rset->get<uint32>("posted_date");
        row["name"]            = rset->get<std::string>("name");
        row["color"]           = rset->get<uint16>("color");
        result.add(row);
    }

    return result;
}

void SetLinkshellConciergeSlot(uint16 zoneId, uint8 slotIndex, const sol::table& data)
{
    TracyZoneScoped;

    db::preparedStmt("REPLACE INTO linkshell_concierge SET "
                     "zone_id = ?, slot_index = ?, linkshellid = ?, owner_char_id = ?, group_key = ?, "
                     "flag = ?, lang = ?, members_goal = ?, active_tier = ?, "
                     "characteristics = ?, tz = ?, days = ?, times = ?, posted_date = ?",
                     zoneId,
                     slotIndex,
                     data.get_or<uint32>("linkshellid", 0),
                     data.get_or<uint32>("ownerCharId", 0),
                     data.get_or<uint16>("groupKey", 0),
                     data.get_or<uint8>("flag", 0),
                     data.get_or<uint8>("lang", 0),
                     data.get_or<uint8>("membersGoal", 0),
                     data.get_or<uint8>("activeTier", 0),
                     data.get_or<uint16>("characteristics", 0),
                     data.get_or<uint8>("tz", 0),
                     data.get_or<uint8>("days", 0),
                     data.get_or<uint32>("times", 0),
                     data.get_or<uint32>("postedDate", 0));
}

auto LoadChocoboRaceResult(const uint32 raceNo) -> sol::object
{
    TracyZoneScoped;

    const auto rset = db::preparedStmt(
        "SELECT weather, places, run_at, intro_first, intro_second, chocobos, names, sections "
        "FROM chocobo_race_results WHERE race_no = ? LIMIT 1",
        raceNo);
    FOR_DB_SINGLE_RESULT(rset)
    {
        GP_SERV_COMMAND_CHOCOBO_RACING::Chocobos                                     chocobos{};
        std::array<std::array<char, 16>, GP_SERV_COMMAND_CHOCOBO_RACING::kNumRacers> names{};
        GP_SERV_COMMAND_CHOCOBO_RACING::Sections                                     sections{};
        db::extractFromBlob(rset, "chocobos", chocobos);
        db::extractFromBlob(rset, "names", names);
        db::extractFromBlob(rset, "sections", sections);

        const auto packed = rset->get<uint32>("places");
        sol::table places = lua.create_table();
        for (std::size_t racer = 0; racer < GP_SERV_COMMAND_CHOCOBO_RACING::kNumRacers; ++racer)
        {
            places[racer + 1] = (packed >> (racer * 4)) & 0x0F;
        }

        sol::table chocoboTable = lua.create_table();
        for (std::size_t racer = 0; racer < GP_SERV_COMMAND_CHOCOBO_RACING::kNumRacers; ++racer)
        {
            sol::table chocobo      = chocobos[racer].toLua();
            chocobo["name"]         = std::string(names[racer].data(), strnlen(names[racer].data(), names[racer].size()));
            chocoboTable[racer + 1] = chocobo;
        }

        sol::table sectionTable = lua.create_table();
        for (std::size_t section = 0; section < GP_SERV_COMMAND_CHOCOBO_RACING::kMaxSections; ++section)
        {
            sectionTable[section + 1] = sections[section].toLua();
        }

        sol::table result  = lua.create_table();
        result["raceNo"]   = raceNo;
        result["weather"]  = rset->get<uint8>("weather");
        result["places"]   = places;
        result["runAt"]    = rset->get<uint32>("run_at");
        result["intro"]    = lua.create_table_with(1, rset->get<uint8>("intro_first"), 2, rset->get<uint8>("intro_second"));
        result["chocobos"] = chocoboTable;
        result["sections"] = sectionTable;

        return result;
    }

    return sol::lua_nil;
}

void SaveChocoboRaceResult(const sol::table& data)
{
    TracyZoneScoped;

    const auto chocoboTable = data.get<sol::optional<sol::table>>("chocobos");

    const auto places = [&]() -> uint32
    {
        uint32 packed = 0;
        if (const auto placeTable = data.get<sol::optional<sol::table>>("places"))
        {
            for (std::size_t racer = 0; racer < GP_SERV_COMMAND_CHOCOBO_RACING::kNumRacers; ++racer)
            {
                packed |= (placeTable->get_or<uint32>(racer + 1, 0) & 0x0F) << (racer * 4);
            }
        }

        return packed;
    }();

    auto chocobos = [&]() -> GP_SERV_COMMAND_CHOCOBO_RACING::Chocobos
    {
        GP_SERV_COMMAND_CHOCOBO_RACING::Chocobos entries{};
        if (!chocoboTable)
        {
            return entries;
        }

        for (std::size_t racer = 0; racer < GP_SERV_COMMAND_CHOCOBO_RACING::kNumRacers; ++racer)
        {
            if (const auto chocobo = chocoboTable->get<sol::optional<sol::table>>(racer + 1))
            {
                entries[racer] = GP_SERV_COMMAND_CHOCOBO_RACING::ChocoboParam::fromLua(*chocobo);
            }
        }

        return entries;
    }();

    auto names = [&]() -> std::array<std::array<char, 16>, GP_SERV_COMMAND_CHOCOBO_RACING::kNumRacers>
    {
        std::array<std::array<char, 16>, GP_SERV_COMMAND_CHOCOBO_RACING::kNumRacers> entries{};
        if (!chocoboTable)
        {
            return entries;
        }

        for (std::size_t racer = 0; racer < GP_SERV_COMMAND_CHOCOBO_RACING::kNumRacers; ++racer)
        {
            if (const auto chocobo = chocoboTable->get<sol::optional<sol::table>>(racer + 1))
            {
                const std::string name = chocobo->get_or<std::string>("name", "");
                std::memcpy(entries[racer].data(), name.data(), std::min(name.size(), entries[racer].size() - 1));
            }
        }

        return entries;
    }();

    auto sections = [&]() -> GP_SERV_COMMAND_CHOCOBO_RACING::Sections
    {
        GP_SERV_COMMAND_CHOCOBO_RACING::Sections entries{};
        if (const auto sectionTable = data.get<sol::optional<sol::table>>("sections"))
        {
            for (std::size_t section = 0; section < GP_SERV_COMMAND_CHOCOBO_RACING::kMaxSections; ++section)
            {
                if (const auto entry = sectionTable->get<sol::optional<sol::table>>(section + 1))
                {
                    entries[section] = GP_SERV_COMMAND_CHOCOBO_RACING::SectionParam::fromLua(*entry);
                }
            }
        }

        return entries;
    }();

    const auto [introFirst, introSecond] = [&]() -> std::pair<uint8, uint8>
    {
        if (const auto intro = data.get<sol::optional<sol::table>>("intro"))
        {
            return { intro->get_or<uint8>(1, 0), intro->get_or<uint8>(2, 0) };
        }

        return { 0, 0 };
    }();

    db::preparedStmt(
        "INSERT INTO chocobo_race_results SET race_no = ?, weather = ?, places = ?, run_at = ?, "
        "intro_first = ?, intro_second = ?, chocobos = ?, names = ?, sections = ? "
        "ON DUPLICATE KEY UPDATE weather = VALUES(weather), places = VALUES(places), run_at = VALUES(run_at), "
        "intro_first = VALUES(intro_first), intro_second = VALUES(intro_second), chocobos = VALUES(chocobos), "
        "names = VALUES(names), sections = VALUES(sections)",
        data.get_or<uint32>("raceNo", 0),
        data.get_or<uint8>("weather", 0),
        places,
        data.get_or<uint32>("runAt", 0),
        introFirst,
        introSecond,
        chocobos,
        names,
        sections);
}

auto GetChocoboRaceQuills(const uint32 raceNo) -> sol::table
{
    TracyZoneScoped;

    sol::table quills = lua.create_table();
    for (std::size_t pair = 0; pair < GP_SERV_COMMAND_CHOCOBO_TOTEBOARD::kNumOdds; ++pair)
    {
        quills[pair + 1] = 0;
    }

    const auto rset = db::preparedStmt("SELECT pair, quills FROM chocobo_race_quills WHERE race_no = ?", raceNo);
    FOR_DB_MULTIPLE_RESULTS(rset)
    {
        const auto pair = rset->get<uint8>("pair");
        if (pair < GP_SERV_COMMAND_CHOCOBO_TOTEBOARD::kNumOdds)
        {
            quills[pair + 1] = rset->get<uint32>("quills");
        }
    }

    return quills;
}

void AddChocoboRaceQuills(const uint32 raceNo, const uint8 pair, const uint32 quills)
{
    TracyZoneScoped;

    if (pair >= GP_SERV_COMMAND_CHOCOBO_TOTEBOARD::kNumOdds)
    {
        ShowWarningFmt("AddChocoboRaceQuills: pair {} is not on the toteboard", pair);
        return;
    }

    db::preparedStmt(
        "INSERT INTO chocobo_race_quills (race_no, pair, quills) VALUES (?, ?, ?) "
        "ON DUPLICATE KEY UPDATE quills = quills + VALUES(quills)",
        raceNo,
        pair,
        quills);
}

void DeleteLinkshellConciergeSlot(uint16 zoneId, uint8 slotIndex)
{
    TracyZoneScoped;

    db::preparedStmt("DELETE FROM linkshell_concierge WHERE zone_id = ? AND slot_index = ?", zoneId, slotIndex);
}

void DecrementLinkshellConciergeMembersGoal(uint16 zoneId, uint32 linkshellid)
{
    TracyZoneScoped;

    db::preparedStmt("UPDATE linkshell_concierge "
                     "SET members_goal = members_goal - 1 "
                     "WHERE zone_id = ? "
                     "AND linkshellid = ? "
                     "AND members_goal > 0",
                     zoneId,
                     linkshellid);

    db::preparedStmt("DELETE FROM linkshell_concierge "
                     "WHERE zone_id = ? "
                     "AND linkshellid  = ? "
                     "AND members_goal = 0",
                     zoneId,
                     linkshellid);
}

/************************************************************************
 *                                                                       *
 * Returns UTC timestamp of upcoming JST midnight                        *
 *                                                                       *
 ************************************************************************/

auto JstMidnight() -> uint32
{
    TracyZoneScoped;

    auto jstMidnight = earth_time::jst::get_next_midnight();
    return earth_time::timestamp(jstMidnight);
}

auto JstDayOfTheYear() -> uint32
{
    TracyZoneScoped;

    return earth_time::jst::get_yearday();
}

auto JstDayOfTheMonth() -> uint32
{
    TracyZoneScoped;

    return earth_time::jst::get_monthday();
}

/************************************************************************
 *                                                                       *
 * Returns days since Sunday JST                                         *
 *                                                                       *
 ************************************************************************/

auto JstDayOfTheWeek() -> uint32
{
    TracyZoneScoped;

    return earth_time::jst::get_weekday();
}

auto JstYear() -> int32
{
    TracyZoneScoped;

    return earth_time::jst::get_year();
}

auto JstMonth() -> uint32
{
    TracyZoneScoped;

    return earth_time::jst::get_month();
}

auto JstHour() -> uint32
{
    TracyZoneScoped;

    return earth_time::jst::get_hour();
}

/************************************************************************
 *                                                                       *
 * NextGameTime - Returns System Time for the next Vana'diel interval    *
 * See: VTIME_x definitions, or xi.vanaTime for the values to pass       *
 *                                                                       *
 ************************************************************************/
auto NextGameTime(uint32 intervalSeconds) -> uint32
{
    TracyZoneScoped;

    uint32 vanaTimestamp = earth_time::vanadiel_timestamp();
    uint32 secondsMod    = vanaTimestamp % intervalSeconds;
    auto   nextInterval  = std::chrono::seconds(vanaTimestamp - secondsMod + intervalSeconds);

    return earth_time::timestamp(earth_time::time_point(nextInterval));
}

// NOTE: NextJstDay is also defined, and maps to JstMidnight

auto NextJstWeek() -> uint32
{
    TracyZoneScoped;

    return earth_time::timestamp(earth_time::get_next_game_week());
}

// NOTE: NextConquestTally exists for clarity, and is bound to the above function

auto VanadielMoonPhase() -> uint32
{
    TracyZoneScoped;

    return vanadiel_time::moon::get_phase();
}

auto VanadielMoonDirection() -> uint8
{
    TracyZoneScoped;

    return vanadiel_time::moon::get_direction();
}

auto VanadielRSERace() -> uint8
{
    TracyZoneScoped;

    return vanadiel_time::rse::get_race();
}

auto VanadielRSELocation() -> uint8
{
    TracyZoneScoped;

    return vanadiel_time::rse::get_location();
}

void SetTimeOffset(const int32 offset)
{
    TracyZoneScoped;

    earth_time::reset_offset();
    earth_time::add_offset(std::chrono::seconds(offset));
}

/************************************************************************
 *                                                                       *
 *  Spawn a mob using mob ID                                             *
 *                                                                       *
 ************************************************************************/
auto SpawnMob(uint32 mobid, const sol::object& arg2, const sol::object& arg3) -> CBaseEntity*
{
    TracyZoneScoped;

    CMobEntity* PMob = nullptr;

    if (arg2.is<CLuaInstance>())
    {
        auto PInstance = arg2.as<CLuaInstance>().GetInstance();
        auto PEntity   = PInstance->GetEntity(mobid & 0xFFF, TYPE_MOB);
        PMob           = dynamic_cast<CMobEntity*>(PEntity);
    }
    else if (((mobid >> 12) & 0x0FFF) < MAX_ZONEID)
    {
        PMob = dynamic_cast<CMobEntity*>(zoneutils::GetEntity(mobid, TYPE_MOB));
    }

    if (PMob != nullptr)
    {
        if (arg2.is<uint32>())
        {
            PMob->SetDespawnTime(std::chrono::seconds(arg2.as<uint32>()));
        }

        if (arg3.is<uint32>())
        {
            PMob->m_RespawnTime  = std::chrono::seconds(arg3.as<uint32>());
            PMob->m_AllowRespawn = true;
        }
        else
        {
            if (!PMob->PAI->IsSpawned())
            {
                PMob->Spawn();
            }
            else
            {
                ShowDebug("SpawnMob: %u <%s> is already spawned", PMob->id, PMob->getName());
            }
        }
    }
    else
    {
        ShowDebug("SpawnMob: mob <%u> not found", mobid);
        return nullptr;
    }

    return PMob;
}

/************************************************************************
 *                                                                       *
 *  DeSpawn mob using mob ID.                                            *
 *                                                                       *
 ************************************************************************/

void DespawnMob(uint32 mobid, const sol::object& arg2)
{
    TracyZoneScoped;

    CMobEntity* PMob = nullptr;

    if (arg2.is<CLuaInstance>())
    {
        auto PInstance = arg2.as<CLuaInstance>().GetInstance();
        PMob           = static_cast<CMobEntity*>(PInstance->GetEntity(mobid & 0xFFF, TYPE_MOB));
    }
    else
    {
        PMob = static_cast<CMobEntity*>(zoneutils::GetEntity(mobid, TYPE_MOB));
    }

    if (PMob != nullptr)
    {
        if (arg2.is<uint32>())
        {
            PMob->SetDespawnTime(std::chrono::seconds(arg2.as<uint32>()));
        }
        else
        {
            PMob->PAI->Despawn();
        }
    }
}

/************************************************************************
 *                                                                       *
 *  Gets a player object via the player's name (used for GM commands)    *
 *                                                                       *
 ************************************************************************/

auto GetPlayerByName(const std::string& name) -> CBaseEntity*
{
    TracyZoneScoped;

    return zoneutils::GetCharByName(name.c_str());
}

/************************************************************************
 *                                                                       *
 *  Gets a player object via the player's ID.                            *
 *                                                                       *
 ************************************************************************/

auto GetPlayerByID(uint32 pid) -> CBaseEntity*
{
    TracyZoneScoped;

    return zoneutils::GetChar(pid);
}

/************************************************************************
 *                                                                       *
 *  Indicates if a player has a valid account sessions                   *
 *                                                                       *
 ************************************************************************/

auto PlayerHasValidSession(uint32 playerId) -> bool
{
    TracyZoneScoped;

    const auto rset = db::preparedStmt("SELECT 1 FROM accounts_sessions WHERE charid = ? LIMIT 1", playerId);
    if (rset && rset->rowsCount())
    {
        return true;
    }

    return false;
}

/************************************************************************
 *                                                                       *
 *  Send a player to jail if they are offline                            *
 *                                                                       *
 ************************************************************************/

void SendToJailOffline(uint32 playerId, int8 cellId, float posX, float posY, float posZ, uint8 rot)
{
    TracyZoneScoped;

    charutils::PersistCharVar(playerId, "inJail", cellId);
    db::preparedStmt("UPDATE chars SET pos_x = ?, pos_y = ?, pos_z = ?, pos_rot = ?, pos_zone = ?, moghouse = 0 WHERE charid = ?",
                     posX,
                     posY,
                     posZ,
                     rot,
                     xi::ZoneId::MordionGaol,
                     playerId);
}

void DrawIn(CLuaBaseEntity* PLuaBaseEntity, const sol::table& table, float offset, float degrees)
{
    TracyZoneScoped;

    if (auto* PBattleEntity = dynamic_cast<CBattleEntity*>(PLuaBaseEntity->GetBaseEntity()))
    {
        position_t pos;
        pos.x        = table.get<float>("x");
        pos.y        = table.get<float>("y");
        pos.z        = table.get<float>("z");
        pos.rotation = table.get<uint8>("rot");
        battleutils::DrawIn(PBattleEntity, pos, offset, degrees);
    }
}

/************************************************************************
 *                                                                       *
 *  Load the value of the TextID variable of the specified zone          *
 *                                                                       *
 ************************************************************************/

auto GetTextIDVariable(const xi::ZoneId ZoneID, const char* variable) -> int32
{
    TracyZoneScoped;

    return lua["zones"][static_cast<uint16>(ZoneID)]["text"][variable].get_or(0);
}

/************************************************************************
 *                                                                       *
 *  Check if an something is restricted in Settings.lua                  *
 *  ENABLE_ is subject to RESTRICT_BY_EXPANSION                          *
 *  ALLOW_ is NOT subject to RESTRICT_BY_EXPANSION                       *
 *                                                                       *
 ************************************************************************/

auto IsContentEnabled(const std::string& contentTag) -> bool
{
    TracyZoneScoped;

    if (contentTag.empty())
    {
        return true;
    }

    std::string contentVariable("ENABLE_");
    contentVariable.append(contentTag);

    bool contentEnabled            = settings::get<bool>(fmt::format("main.{}", contentVariable));
    bool contentRestrictionEnabled = settings::get<bool>("main.RESTRICT_CONTENT");
    if (!contentEnabled && contentRestrictionEnabled)
    {
        return false;
    }

    return true;
}

// Use the uppercased enum slug as ENABLE_ suffix
auto IsContentEnabled(const xi::Content content) -> bool
{
    if (content == xi::Content::None)
    {
        return true;
    }

    return IsContentEnabled(to_upper(std::string{ xi::data::EnumTraits<xi::Content>::toName(content) }));
}

void OnZoneInitialize(const xi::ZoneId ZoneID)
{
    TracyZoneScoped;

    CZone* PZone = zoneutils::GetZone(ZoneID);

    if (PZone == nullptr)
    {
        ShowWarning("Skipping init for disabled zone %d.", ZoneID);
        return;
    }

    auto name     = PZone->getName();
    auto filename = GetZoneScriptPath(name);

    ShowTraceFmt("luautils::OnZoneInitialize: {}", name);

    LoadLuaObjectFromFile(filename);

    auto onInitialize = lua["xi"]["zones"][name]["Zone"]["onInitialize"];
    if (!onInitialize.valid())
    {
        return;
    }

    auto result = onInitialize(PZone);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onInitialize: %s", err.what());
    }
}

void OnZoneTick(CZone* PZone)
{
    TracyZoneScoped;

    auto name     = PZone->getName();
    auto filename = GetZoneScriptPath(name);

    ShowTraceFmt("luautils::OnZoneTick: {}", name);

    auto onZoneTick = getCachedFileFunction(filename, "onZoneTick");
    if (!onZoneTick.valid())
    {
        return;
    }

    auto result = onZoneTick(PZone);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onZoneTick: %s", err.what());
    }
}

void ConflictSetup(ConflictInstance* instance)
{
    TracyZoneScoped;

    callGlobal<void>("xi.conflict.setupConflict", CLuaConflict(instance), instance->GetSettings().isScheduled);
}

void ConflictCleanup(ConflictInstance* instance)
{
    TracyZoneScoped;

    callGlobal<void>("xi.conflict.cleanupConflict", CLuaConflict(instance));
}

void ConflictUpdateRookState(ConflictInstance* instance)
{
    TracyZoneScoped;

    callGlobal<void>("xi.conflict.updateRookState", CLuaConflict(instance), instance->HasOpenRooks());
}

auto ConflictGetRookIds(ConflictInstance* instance) -> std::vector<uint32>
{
    TracyZoneScoped;

    const auto rookIds = callGlobal<sol::table>("xi.conflict.getRookIds", CLuaConflict(instance), instance->GetRookCount());
    if (!rookIds.valid())
    {
        return {};
    }

    auto ids = std::vector<uint32>();
    ids.reserve(rookIds.size());

    for (const auto& [key, value] : rookIds)
    {
        if (value.is<uint32>())
        {
            ids.emplace_back(value.as<uint32>());
        }
    }

    return ids;
}

auto ConflictDistributeInitialItems(CCharEntity* PChar) -> bool
{
    TracyZoneScoped;

    return callGlobal<bool>("xi.conflict.distributeInitialItems", CLuaBaseEntity(PChar));
}

void ConflictGameHint(CCharEntity* PChar)
{
    TracyZoneScoped;

    callGlobal<void>("xi.conflict.showGameHint", CLuaBaseEntity(PChar));
}

void ConflictReturnToCamp(CCharEntity* PChar)
{
    TracyZoneScoped;

    callGlobal<void>("xi.conflict.onReturnToCamp", CLuaBaseEntity(PChar));
}

void OnConflictGateBreach(ConflictEntry* entry, conflict::Timeline* timeline, const ShortGateBreach shortGateBreach, const HadGateBreach alreadyHad)
{
    TracyZoneScoped;

    callGlobal<void>("xi.conflict.onConflictGateBreach",
                     CLuaConflictEntry(entry),
                     CLuaTimeline(timeline, conflict::GetCurrentVanaTimestamp()),
                     static_cast<bool>(shortGateBreach),
                     static_cast<bool>(alreadyHad));
}

void OnConflictQuarry(CCharEntity* PChar)
{
    TracyZoneScoped;

    callGlobal<void>("xi.conflict.onConflictQuarry", CLuaBaseEntity(PChar));
}

void OnGameIn(CCharEntity* PChar, bool zoning)
{
    TracyZoneScoped;

    ShowTraceFmt("luautils::OnGameIn: {}", PChar->getName());

    // game time of 0 is not reliable to determine if the char needs the starter fame/gear
    // You can DC in the intro CS when logging in and your playtime is non-zero
    // However, in charCreate, it adds NEW_ADVENTURER title. so lets check that to determine if charCreate needs to be called
    // `xi.player.onGameIn` calls `xi.player.charCreate` when the 2nd param is true
    bool needsFirstLogin = !charutils::hasTitle(PChar, xi::Title::NewAdventurer);

    callGlobal<void>("xi.player.onGameIn", PChar, needsFirstLogin, zoning);
}

void OnZoneIn(CCharEntity* PChar)
{
    TracyZoneScoped;

    CZone* destinationZone = zoneutils::GetZone(PChar->getZone());
    if (!destinationZone)
    {
        if (!PChar->inMogHouse())
        {
            ShowWarning("Attempt to Zone In player to invalid/disabled zone %d.", PChar->getZone());
        }
        return;
    }

    PChar->m_isPCHidden = false;

    CZone*      prevZone    = zoneutils::GetZone(PChar->loc.prevzone);
    std::string prevZoneStr = "Unknown";
    if (prevZone)
    {
        prevZoneStr = prevZone->getName();
    }

    auto name     = destinationZone->getName();
    auto filename = GetZoneScriptPath(name);

    ShowTraceFmt("luautils::OnZoneIn: {}: {} -> {}", PChar->getName(), prevZoneStr, name);

    auto onZoneInFramework = lua["InteractionGlobal"]["onZoneIn"];
    auto onZoneIn          = getCachedFileFunction(filename, "onZoneIn");

    auto result = onZoneInFramework(PChar, PChar->loc.prevzone, onZoneIn);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onZoneIn: %s", err.what());
        ReportErrorToPlayer(PChar, err.what());
        return;
    }

    if (result.get_type() == sol::type::table)
    {
        auto resultTable = result.get<sol::table>();

        PChar->currentEvent->eventId    = resultTable.get_or(1, -1);
        PChar->currentEvent->textTable  = resultTable.get_or(2, -1);
        PChar->currentEvent->eventFlags = resultTable.get_or(3, 0);
    }
    else if (result.get_type() == sol::type::number)
    {
        PChar->currentEvent->eventId = result.get<int32>();
    }

    // On zone-in events
    if (PChar->currentEvent->eventId >= 0)
    {
        PChar->currentEvent->type = CUTSCENE;
        PChar->m_isPCHidden       = true;
        PChar->setLocked(true);
    }
}

void AfterZoneIn(CBaseEntity* PChar)
{
    TracyZoneScoped;

    auto name     = PChar->loc.zone->getName();
    auto filename = GetZoneScriptPath(name);

    ShowTraceFmt("luautils::AfterZoneIn: {} ({})", PChar->getName(), name);

    auto afterZoneInFramework = lua["InteractionGlobal"]["afterZoneIn"];
    auto afterZoneIn          = getCachedFileFunction(filename, "afterZoneIn");

    auto result = afterZoneInFramework(PChar, afterZoneIn);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::afterZoneIn: %s", err.what());
        ReportErrorToPlayer(PChar, err.what());
    }
}

void OnZoneOut(CCharEntity* PChar)
{
    TracyZoneScoped;

    auto name     = PChar->loc.zone->getName();
    auto filename = GetZoneScriptPath(name);

    ShowTraceFmt("luautils::OnZoneOut: {} ({})", PChar->getName(), name);

    auto onZoneOutFramework = lua["InteractionGlobal"]["onZoneOut"];
    auto onZoneOut          = getCachedFileFunction(filename, "onZoneOut");

    auto result = onZoneOutFramework(PChar, onZoneOut);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onZoneOut: %s", err.what());
        ReportErrorToPlayer(PChar, err.what());
        return;
    }
}

void OnTriggerAreaEnter(CCharEntity* PChar, const std::unique_ptr<ITriggerArea>& PTriggerArea)
{
    TracyZoneScoped;

    std::string filename;
    if (PChar->PInstance)
    {
        filename =
            std::string("./scripts/zones/") + PChar->loc.zone->getName() + "/instances/" + PChar->PInstance->GetName() + ".lua";
    }
    else
    {
        filename = GetZoneScriptPath(PChar->loc.zone->getName());
    }

    // player may be entering because of an earlier event (event that changes position)
    // these should probably not call another event from onTriggerAreaEnter (use onEventFinish instead)
    if (!PChar->isInEvent())
    {
        PChar->eventPreparation->scriptFile = filename;
    }

    auto name = PChar->loc.zone->getName();

    sol::function onTriggerAreaEnter;
    if (PChar->PInstance)
    {
        auto instance_name = PChar->PInstance->GetName();
        onTriggerAreaEnter = lua["xi"]["zones"][name]["instances"][instance_name]["onTriggerAreaEnter"];
    }
    else
    {
        onTriggerAreaEnter = lua["xi"]["zones"][name]["Zone"]["onTriggerAreaEnter"];
    }

    auto onTriggerAreaEnterFramework = lua["InteractionGlobal"]["onTriggerAreaEnter"];
    auto result                      = onTriggerAreaEnterFramework(PChar, PTriggerArea.get(), PChar->PInstance, onTriggerAreaEnter);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onTriggerAreaEnter: %s", err.what());
        ReportErrorToPlayer(PChar, err.what());
    }
}

void OnTriggerAreaLeave(CCharEntity* PChar, const std::unique_ptr<ITriggerArea>& PTriggerArea)
{
    TracyZoneScoped;

    std::string filename;
    if (PChar->PInstance)
    {
        filename =
            std::string("scripts/zones/") + PChar->loc.zone->getName() + "/instances/" + PChar->PInstance->GetName() + ".lua";
    }
    else
    {
        filename = std::string("scripts/zones/") + PChar->loc.zone->getName() + "/Zone.lua";
    }

    // player may be leaving because of an earlier event (event that changes position)
    if (!PChar->isInEvent())
    {
        PChar->eventPreparation->scriptFile = filename;
    }

    auto name   = PChar->loc.zone->getName();
    auto zoneId = PChar->loc.zone->GetID();

    sol::function onTriggerAreaLeave;
    if (PChar->PInstance && zoneId == PChar->PInstance->GetZone()->GetID())
    {
        auto instance_name = PChar->PInstance->GetName();
        onTriggerAreaLeave = lua["xi"]["zones"][name]["instances"][instance_name]["onTriggerAreaLeave"];
    }
    else
    {
        onTriggerAreaLeave = lua["xi"]["zones"][name]["Zone"]["onTriggerAreaLeave"];
    }

    auto onTriggerAreaLeaveFramework = lua["InteractionGlobal"]["onTriggerAreaLeave"];
    auto result                      = onTriggerAreaLeaveFramework(PChar, PTriggerArea.get(), PChar->PInstance, onTriggerAreaLeave);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onTriggerAreaLeave: %s", err.what());
        ReportErrorToPlayer(PChar, err.what());
    }
}

auto OnTrigger(CCharEntity* PChar, CBaseEntity* PNpc) -> int32
{
    TracyZoneScoped;

    LogWith({ "npc", { { "name", PNpc->getName() }, { "id", PNpc->id } } });

    // Clicking objects does nothing if the player is mid synthesis
    if (PChar->animation == xi::Animation::Synth)
    {
        return 0;
    }

    auto        zone = PChar->loc.zone->getName();
    auto        name = PNpc->getName();
    std::string pathFormat;
    switch (PNpc->objtype)
    {
        case TYPE_NPC:
            pathFormat = "./scripts/zones/{}/npcs/{}.lua";
            break;
        case TYPE_MOB:
            pathFormat = "./scripts/zones/{}/mobs/{}.lua";
            break;
        default:
            // Should never hit this
            ShowError("Invalid objtype for entity received.");
            return -1;
    }
    auto filename = fmt::format(fmt::runtime(pathFormat), zone, name);

    ShowTraceFmt("luautils::OnTrigger: {} ({}) -> {}", name, zone, PNpc->getName());

    PChar->eventPreparation->targetEntity = PNpc;
    PChar->eventPreparation->scriptFile   = filename;

    auto onTriggerFramework = lua["InteractionGlobal"]["onTrigger"];
    auto onTrigger          = getCachedFileFunction(filename, "onTrigger");

    auto result = onTriggerFramework(PChar, PNpc, onTrigger);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onTrigger: %s", err.what());
        ReportErrorToPlayer(PChar, err.what());
        return -1;
    }

    return result.get_type() == sol::type::number ? result.get<int32>() : 0;
}

auto OnEventUpdate(CCharEntity* PChar, uint16 eventID, uint32 result) -> int32
{
    TracyZoneScoped;

    LogWith({ "event", { { "id", eventID }, { "type", "update" } } });

    ShowTraceFmt("luautils::OnEventUpdate: {} ({}), id: {}, result: {}",
                 PChar->getName(),
                 PChar->loc.zone->getName(),
                 eventID,
                 result);

    EventPrep* previousPrep = PChar->eventPreparation;
    PChar->eventPreparation = PChar->currentEvent;

    auto onEventUpdateFramework = lua["InteractionGlobal"]["onEventUpdate"];
    auto onEventUpdate          = LoadEventScript(PChar, "onEventUpdate");

    auto func_result = onEventUpdateFramework(PChar, eventID, result, PChar->currentEvent->targetEntity, onEventUpdate);

    PChar->eventPreparation = previousPrep;

    if (!func_result.valid())
    {
        sol::error err = func_result;
        ShowError("luautils::onEventUpdate: %s", err.what());
        ReportErrorToPlayer(PChar, err.what());
        return -1;
    }

    return func_result.get_type() == sol::type::number ? func_result.get<int32>() : 1;
}

auto OnEventUpdate(CCharEntity* PChar, const std::string& updateString) -> int32
{
    TracyZoneScoped;

    ShowTraceFmt("luautils::OnEventUpdate: {} ({}), string: {}",
                 PChar->getName(),
                 PChar->loc.zone->getName(),
                 updateString);

    EventPrep* previousPrep = PChar->eventPreparation;
    PChar->eventPreparation = PChar->currentEvent;

    auto onEventUpdateFramework = lua["InteractionGlobal"]["onEventUpdate"];
    auto onEventUpdate          = LoadEventScript(PChar, "onEventUpdate");

    auto result = onEventUpdateFramework(PChar, PChar->currentEvent->eventId, updateString, PChar->currentEvent->targetEntity, onEventUpdate);

    PChar->eventPreparation = previousPrep;

    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onEventUpdate: %s", err.what());
        ReportErrorToPlayer(PChar, err.what());
        return -1;
    }

    return 0;
}

auto OnEventFinish(CCharEntity* PChar, uint16 eventID, uint32 result) -> int32
{
    TracyZoneScoped;

    LogWith({ "event", { { "id", eventID }, { "type", "finish" } } });

    ShowTraceFmt("luautils::OnEventFinish: {} ({}), id: {}, result: {}",
                 PChar->getName(),
                 PChar->loc.zone->getName(),
                 eventID,
                 result);

    EventPrep* previousPrep = PChar->eventPreparation;
    PChar->eventPreparation = PChar->currentEvent;

    auto onEventFinishFramework = lua["InteractionGlobal"]["onEventFinish"];
    auto onEventFinish          = LoadEventScript(PChar, "onEventFinish");

    if (PChar->currentEvent->targetEntity)
    {
        if (PChar->currentEvent->targetEntity->objtype == TYPE_NPC)
        {
            PChar->currentEvent->targetEntity->SetLocalVar("pauseNPCPathing", 0);
        }
    }

    auto func_result = onEventFinishFramework(PChar, eventID, result, PChar->currentEvent->targetEntity, onEventFinish);

    // Restore eventPreparation before potentially bailing out of function due to errors
    PChar->eventPreparation = previousPrep;

    // a script that confirmed goods but never consumed them would keep the claim past the event
    if (auto* offer = PChar->activeTransaction<NpcTradeTransaction>())
    {
        ShowWarningFmt("luautils::OnEventFinish: {} left a trade open at the end of event {} in {}", PChar->getName(), eventID, PChar->loc.zone->getName());

        PChar->removeTransaction(offer);
        PChar->TradeContainer->Clean();
    }

    if (!func_result.valid())
    {
        sol::error err = func_result;
        ShowError("luautils::onEventFinish %s", err.what());
        ReportErrorToPlayer(PChar, err.what());
        return -1;
    }

    return 0;
}

void OnTrade(CCharEntity* PChar, CBaseEntity* PNpc)
{
    TracyZoneScoped;

    auto zone     = PChar->loc.zone->getName();
    auto name     = PNpc->getName();
    auto filename = fmt::format("./scripts/zones/{}/npcs/{}.lua", zone, name);

    ShowTrace("luautils::OnTrade: {} ({}) -> {}", PChar->getName(), zone, name);

    // An event the trade starts copies these. One it doesn't must not inherit them.
    const auto previousPrep = *PChar->eventPreparation;
    const auto restorePrep  = xi::finally(
        [PChar, previousPrep]()
        {
            *PChar->eventPreparation = previousPrep;
        });

    PChar->eventPreparation->targetEntity = PNpc;
    PChar->eventPreparation->scriptFile   = filename;

    auto onTradeFramework = lua["InteractionGlobal"]["onTrade"];
    auto onTrade          = getCachedFileFunction(filename, "onTrade");

    auto result = onTradeFramework(PChar, PNpc, CLuaTradeContainer(PChar->TradeContainer, PChar), onTrade);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onTrade: %s", err.what());
        ReportErrorToPlayer(PChar, err.what());
    }
}

void OnNpcSpawn(CBaseEntity* PNpc)
{
    TracyZoneScoped;

    if (PNpc == nullptr)
    {
        ShowError("luautils::onNpcSpawn: Npc not found!");
        return;
    }

    auto onSpawn = getEntityCachedFunction(PNpc, "onSpawn");
    if (!onSpawn.valid())
    {
        return;
    }

    auto result = onSpawn(PNpc);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onNpcSpawn: %s", err.what());
    }
}

// Used by mobs
void OnAdditionalEffect(CBattleEntity* PAttacker, CBattleEntity* PDefender, action_result_t* Action, int32 damage)
{
    TracyZoneScoped;

    sol::function onAdditionalEffect;
    if (PAttacker->objtype == TYPE_MOB)
    {
        auto zone          = PAttacker->loc.zone->getName();
        auto name          = PAttacker->getName();
        onAdditionalEffect = lua[sol::create_if_nil]["xi"]["zones"][zone]["mobs"][name]["onAdditionalEffect"];
    }
    else if (PAttacker->objtype == TYPE_PET && static_cast<CPetEntity*>(PAttacker)->getPetType() == PET_TYPE::AUTOMATON)
    {
        onAdditionalEffect = lua[sol::create_if_nil]["xi"]["pets"]["automaton"]["onAdditionalEffectAttack"];
    }

    if (!onAdditionalEffect.valid())
    {
        return;
    }

    auto result = onAdditionalEffect(PAttacker, PDefender, damage);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onAdditionalEffect: %s", err.what());
        return;
    }

    Action->additionalEffect = result.get_type(0) == sol::type::number ? result.get<ActionProcAddEffect>(0) : ActionProcAddEffect::None;
    Action->addEffectMessage = result.get_type(1) == sol::type::number ? result.get<xi::MsgBasic>(1) : xi::MsgBasic::None;
    Action->addEffectParam   = result.get_type(2) == sol::type::number ? result.get<int32>(2) : 0;
}

// Used by mobs
void OnSpikesDamage(CBattleEntity* PDefender, CBattleEntity* PAttacker, action_result_t* Action, int32 damage)
{
    TracyZoneScoped;

    auto zone = PDefender->loc.zone->getName();
    auto name = PDefender->getName();

    auto onSpikesDamage = lua["xi"]["zones"][zone]["mobs"][name]["onSpikesDamage"];
    if (!onSpikesDamage.valid())
    {
        return;
    }

    auto result = onSpikesDamage(PDefender, PAttacker, damage);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onSpikesDamage: %s", err.what());
        return;
    }

    Action->spikesEffect  = result.get_type(0) == sol::type::number ? result.get<ActionReactKind>(0) : ActionReactKind::None;
    Action->spikesMessage = result.get_type(1) == sol::type::number ? result.get<xi::MsgBasic>(1) : xi::MsgBasic::None;
    Action->spikesParam   = result.get_type(2) == sol::type::number ? result.get<int32>(2) : 0;
}

// Used by items
auto additionalEffectAttack(CBattleEntity* PAttacker, CBattleEntity* PDefender, CItemWeapon* PItem, action_result_t* Action, int32 baseAttackDamage) -> int32
{
    TracyZoneScoped;

    sol::function additionalEffectAttack;
    if (dynamic_cast<const CCharEntity*>(PAttacker) != nullptr)
    {
        additionalEffectAttack = lua[sol::create_if_nil]["xi"]["additionalEffect"]["attack"];
    }

    if (!additionalEffectAttack.valid())
    {
        return -1;
    }

    auto result = additionalEffectAttack(PAttacker, PDefender, baseAttackDamage, PItem);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::additionalEffectAttack: %s", err.what());
        return -1;
    }

    Action->additionalEffect = result.get_type(0) == sol::type::number ? result.get<ActionProcAddEffect>(0) : ActionProcAddEffect::None;
    Action->addEffectMessage = result.get_type(1) == sol::type::number ? result.get<xi::MsgBasic>(1) : xi::MsgBasic::None;
    Action->addEffectParam   = result.get_type(2) == sol::type::number ? result.get<int32>(2) : 0;

    return 0;
}

// Scripted additional effects
auto OnItemAdditionalEffect(CBattleEntity* PAttacker, CBattleEntity* PDefender, CItemWeapon* PItem, action_result_t* Action, int32 baseAttackDamage) -> int32
{
    TracyZoneScoped;

    std::string filename = fmt::format("./scripts/items/{}.lua", PItem->getName());

    sol::function onItemAdditionalEffect = getCachedFileFunction(filename, "onItemAdditionalEffect");
    if (!onItemAdditionalEffect.valid())
    {
        return -1;
    }

    auto result = onItemAdditionalEffect(PAttacker, PDefender, baseAttackDamage, PItem);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onItemAdditionalEffect: %s", err.what());
        ReportErrorToPlayer(PAttacker, err.what());
        return -1;
    }

    Action->additionalEffect = result.get_type(0) == sol::type::number ? result.get<ActionProcAddEffect>(0) : ActionProcAddEffect::None;
    Action->addEffectMessage = result.get_type(1) == sol::type::number ? result.get<xi::MsgBasic>(1) : xi::MsgBasic::None;
    Action->addEffectParam   = result.get_type(2) == sol::type::number ? result.get<int32>(2) : 0;

    return 0;
}

// NOTE: This is currently unused
// future use: migrating items to scripts\globals\additional_effects.lua
void additionalEffectSpikes(CBattleEntity* PDefender, CBattleEntity* PAttacker, CItemEquipment* PItem, action_result_t* Action, int32 baseAttackDamage)
{
    TracyZoneScoped;

    auto additionalEffectSpikes = lua["xi"]["additionalEffect"]["spikes"];
    if (!additionalEffectSpikes.valid())
    {
        return;
    }

    auto result = additionalEffectSpikes(PDefender, PAttacker, baseAttackDamage, PItem);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::additionalEffectSpikes: %s", err.what());
        return;
    }

    Action->spikesEffect  = result.get_type(0) == sol::type::number ? result.get<ActionReactKind>(0) : ActionReactKind::None;
    Action->spikesMessage = result.get_type(1) == sol::type::number ? result.get<xi::MsgBasic>(1) : xi::MsgBasic::None;
    Action->spikesParam   = result.get_type(2) == sol::type::number ? result.get<int32>(2) : 0;
}

void OnEffectGain(CBattleEntity* PEntity, CStatusEffect* PStatusEffect)
{
    TracyZoneScoped;

    sol::function onEffectGain = getEffectCachedFunction(PStatusEffect->GetName(), "onEffectGain");
    if (!onEffectGain.valid())
    {
        return;
    }

    auto result = onEffectGain(PEntity, PStatusEffect);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onEffectGain: %s", err.what());
        ReportErrorToPlayer(PEntity, err.what());
    }
}

void OnEffectTick(CBattleEntity* PEntity, CStatusEffect* PStatusEffect)
{
    TracyZoneScoped;

    sol::function onEffectTick = getEffectCachedFunction(PStatusEffect->GetName(), "onEffectTick");
    if (!onEffectTick.valid())
    {
        return;
    }

    auto result = onEffectTick(PEntity, PStatusEffect);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onEffectTick: %s", err.what());
        ReportErrorToPlayer(PEntity, err.what());
    }
}

void OnEffectLose(CBattleEntity* PEntity, CStatusEffect* PStatusEffect)
{
    TracyZoneScoped;

    sol::function onEffectLose = getEffectCachedFunction(PStatusEffect->GetName(), "onEffectLose");
    if (!onEffectLose.valid())
    {
        return;
    }

    auto result = onEffectLose(PEntity, PStatusEffect);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onEffectLose: %s", err.what());
        ReportErrorToPlayer(PEntity, err.what());
    }
}

void OnAttachmentEquip(CBattleEntity* PEntity, const CItemPuppet* attachment)
{
    TracyZoneScoped;

    auto name = attachment->getName();

    auto onEquip = lua["xi"]["actions"]["abilities"]["pets"]["attachments"][name]["onEquip"];
    if (!onEquip.valid())
    {
        return;
    }

    auto result = onEquip(PEntity, CLuaItemPuppet(attachment));
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onEquip: %s", err.what());
    }
}

void OnAttachmentUnequip(CBattleEntity* PEntity, const CItemPuppet* attachment)
{
    TracyZoneScoped;

    auto name = attachment->getName();

    auto onUnequip = lua["xi"]["actions"]["abilities"]["pets"]["attachments"][name]["onUnequip"];
    if (!onUnequip.valid())
    {
        return;
    }

    auto result = onUnequip(PEntity, CLuaItemPuppet(attachment));
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onUnequip: %s", err.what());
    }
}

void OnManeuverGain(CBattleEntity* PEntity, const CItemPuppet* attachment, uint8 maneuvers)
{
    TracyZoneScoped;

    auto name = attachment->getName();

    auto onManeuverGain = lua["xi"]["actions"]["abilities"]["pets"]["attachments"][name]["onManeuverGain"];
    if (!onManeuverGain.valid())
    {
        return;
    }

    auto result = onManeuverGain(PEntity, CLuaItemPuppet(attachment), maneuvers);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onManeuverGain: %s", err.what());
    }
}

void OnManeuverLose(CBattleEntity* PEntity, const CItemPuppet* attachment, uint8 maneuvers)
{
    TracyZoneScoped;

    auto name = attachment->getName();

    auto onManeuverLose = lua["xi"]["actions"]["abilities"]["pets"]["attachments"][name]["onManeuverLose"];
    if (!onManeuverLose.valid())
    {
        return;
    }

    auto result = onManeuverLose(PEntity, CLuaItemPuppet(attachment), maneuvers);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onManeuverLose: %s", err.what());
    }
}

void OnUpdateAttachment(CBattleEntity* PEntity, const CItemPuppet* attachment, uint8 maneuvers)
{
    TracyZoneScoped;

    auto name = attachment->getName();

    auto onUpdate = lua["xi"]["actions"]["abilities"]["pets"]["attachments"][name]["onUpdate"];
    if (!onUpdate.valid())
    {
        return;
    }

    auto result = onUpdate(PEntity, CLuaItemPuppet(attachment), maneuvers);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onUpdate: %s", err.what());
    }
}

// We check the possibility of using the item.
// If all is well, then return value - 0, in case of failure - error message number
auto OnItemCheck(CBaseEntity* PTarget, CItem* PItem, CBaseEntity* PCaster) -> std::tuple<int32, int32, int32>
{
    TracyZoneScoped;

    auto filename = fmt::format("./scripts/items/{}.lua", PItem->getName());

    sol::function onItemCheck = getCachedFileFunction(filename, "onItemCheck");
    if (!onItemCheck.valid())
    {
        return { 56, 0, 0 };
    }

    auto result = onItemCheck(PTarget, PItem, PCaster);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onItemCheck: %s", err.what());
        ReportErrorToPlayer(PTarget, err.what());
        return { 56, 0, 0 };
    }

    uint32 messageId = result.get_type(0) == sol::type::number ? result.get<int32>(0) : 0;
    uint32 param1    = result.get_type(1) == sol::type::number ? result.get<int32>(1) : 0;
    uint32 param2    = result.get_type(2) == sol::type::number ? result.get<int32>(2) : 0;

    return { messageId, param1, param2 };
}

// We use the subject. The return value is the message number or 0.
// It is also necessary to somehow pass the message parameter (for example,
// number of recovered MP)
auto OnItemUse(CBaseEntity* PUser, CBaseEntity* PTarget, CItem* PItem, action_t& action) -> int32
{
    TracyZoneScoped;

    auto filename = fmt::format("./scripts/items/{}.lua", PItem->getName());

    sol::function onItemUse = getCachedFileFunction(filename, "onItemUse");
    if (!onItemUse.valid())
    {
        return 0;
    }

    // using an item removes invisible status effect
    // TODO: This is not always true! See #8673
    if (const auto* PChar = dynamic_cast<CCharEntity*>(PUser))
    {
        charutils::RemoveInvisible(PChar);
    }

    auto result = onItemUse(PTarget, PUser, PItem, action);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onItemUse: %s", err.what());
        ReportErrorToPlayer(PUser, err.what());
    }

    return result.get_type(0) == sol::type::number ? result.get<int32>(0) : 0;
}

// Trigger Code on an item when it has been dropped
void OnItemDrop(CBaseEntity* PUser, CItem* PItem, IsRecycleBin recycleBin)
{
    TracyZoneScoped;

    auto filename = fmt::format("./scripts/items/{}.lua", PItem->getName());

    sol::function onItemDrop = getCachedFileFunction(filename, "onItemDrop");
    if (!onItemDrop.valid())
    {
        return;
    }

    auto result = onItemDrop(PUser, PItem, static_cast<bool>(recycleBin));
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onItemDrop: %s", err.what());
        ReportErrorToPlayer(PUser, err.what());
    }
}

void OnItemEquip(CBaseEntity* PUser, CItem* PItem)
{
    TracyZoneScoped;

    auto filename = fmt::format("./scripts/items/{}.lua", PItem->getName());

    sol::function onItemEquip = getCachedFileFunction(filename, "onItemEquip");
    if (!onItemEquip.valid())
    {
        return;
    }

    auto result = onItemEquip(PUser, PItem);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onItemEquip: %s", err.what());
        ReportErrorToPlayer(PUser, err.what());
    }
}

void OnItemUnequip(CBaseEntity* PUser, CItem* PItem)
{
    TracyZoneScoped;

    auto filename = fmt::format("./scripts/items/{}.lua", PItem->getName());

    sol::function onItemUnequip = getCachedFileFunction(filename, "onItemUnequip");
    if (!onItemUnequip.valid())
    {
        return;
    }

    auto result = onItemUnequip(PUser, PItem);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onItemUnequip: %s", err.what());
        ReportErrorToPlayer(PUser, err.what());
    }
}

// Check for gear sets  (e.g Set: enhances haste effect)
void CheckForGearSet(CBaseEntity* PTarget)
{
    TracyZoneScoped;

    auto checkForGearSet = lua["xi"]["gear_sets"]["checkForGearSet"];
    if (!checkForGearSet.valid())
    {
        return;
    }

    auto result = checkForGearSet(PTarget);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::CheckForGearSet: %s", err.what());
        ReportErrorToPlayer(PTarget, err.what());
    }
}

auto OnSpellCast(CBattleEntity* PCaster, CBattleEntity* PTarget, CSpell* PSpell, action_t* action) -> int32
{
    TracyZoneScoped;

    if (PSpell == nullptr)
    {
        ShowError("luautils::OnSpellCast: Spell not found!");
        return 0;
    }

    auto onSpellCast = getSpellCachedFunction(PSpell, "onSpellCast");
    if (!onSpellCast.valid())
    {
        return 0;
    }

    auto result = onSpellCast(PCaster, PTarget, PSpell, action);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onSpellCast: %s", err.what());
        ReportErrorToPlayer(PCaster, err.what());
        return 0;
    }

    int32 retVal = result.get_type(0) == sol::type::number ? result.get<int32>(0) : 0;
    return retVal;
}

void OnSpellPrecast(CBattleEntity* PCaster, CSpell* PSpell)
{
    TracyZoneScoped;

    if (dynamic_cast<const CCharEntity*>(PCaster) != nullptr)
    {
        return;
    }

    sol::function onSpellPrecast = getEntityCachedFunction(PCaster, "onSpellPrecast");
    if (!onSpellPrecast.valid())
    {
        return;
    }

    auto result = onSpellPrecast(PCaster, PSpell);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onSpellPrecast: %s", err.what());
        ReportErrorToPlayer(PCaster, err.what());
    }
}

void OnSpellCastStart(CBattleEntity* PCaster, CBattleEntity* PTarget, CSpell* PSpell)
{
    TracyZoneScoped;

    if (dynamic_cast<const CCharEntity*>(PCaster) != nullptr)
    {
        return;
    }

    sol::function onSpellCastStart = getEntityCachedFunction(PCaster, "onSpellCastStart");
    if (!onSpellCastStart.valid())
    {
        return;
    }

    auto result = onSpellCastStart(PCaster, PTarget, PSpell);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onSpellCastStart: %s", err.what());
        ReportErrorToPlayer(PCaster, err.what());
    }
}

void OnSpellInterrupted(CBattleEntity* PCaster, CSpell* PSpell)
{
    TracyZoneScoped;

    if (PCaster->objtype != TYPE_MOB)
    {
        return;
    }

    sol::function onSpellInterrupted = getEntityCachedFunction(PCaster, "onSpellInterrupted");
    if (!onSpellInterrupted.valid())
    {
        return;
    }

    auto result = onSpellInterrupted(PCaster, PSpell);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onSpellInterrupted: %s", err.what());
        ReportErrorToPlayer(PCaster, err.what());
    }
}

auto OnMobSpellChoose(CBattleEntity* PCaster, CBattleEntity* PTarget, Maybe<xi::Spell> startingSpellId) -> std::tuple<Maybe<xi::Spell>, Maybe<CBattleEntity*>>
{
    TracyZoneScoped;

    if (PCaster == nullptr)
    {
        return {};
    }

    sol::function onMobSpellChoose = getEntityCachedFunction(PCaster, "onMobSpellChoose");
    if (!onMobSpellChoose.valid())
    {
        return {};
    }

    CSpell* PSpell = nullptr;
    if (startingSpellId.has_value())
    {
        PSpell = spell::GetSpell(startingSpellId.value());
    }

    auto result = onMobSpellChoose(PCaster, PTarget, PSpell);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::OnMobSpellChoose: %s", err.what());
        ReportErrorToPlayer(PCaster, err.what());
        return {};
    }

    CBattleEntity* newTarget = nullptr;
    // change target
    if (result.get_type(1) == sol::type::userdata)
    {
        CLuaBaseEntity* PLuaBaseEntity = result.get<CLuaBaseEntity*>(1);
        if (PLuaBaseEntity)
        {
            if (auto* PBattle = dynamic_cast<CBattleEntity*>(PLuaBaseEntity->GetBaseEntity()); PBattle)
            {
                newTarget = PBattle;
            }
        }
    }

    std::tuple<Maybe<xi::Spell>, Maybe<CBattleEntity*>> retVal = {};

    if (result.get_type(0) == sol::type::number)
    {
        const auto newSpellId = result.get<int32>(0);

        if (newSpellId >= 0)
        {
            std::get<0>(retVal) = static_cast<xi::Spell>(newSpellId);
        }
    }

    if (newTarget)
    {
        std::get<1>(retVal) = newTarget;
    }

    return retVal;
}

// Called when mob is targeted by a spell.
// Note: does not differentiate between offensive and defensive spells
void OnMagicHit(CBattleEntity* PCaster, CBattleEntity* PTarget, CSpell* PSpell)
{
    TracyZoneScoped;

    if (PSpell == nullptr)
    {
        return;
    }

    sol::function onMagicHit = getEntityCachedFunction(PTarget, "onMagicHit");
    if (!onMagicHit.valid())
    {
        return;
    }

    auto result = onMagicHit(PCaster, PTarget, PSpell);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onMagicHit: %s", err.what());
        return;
    }
}

// Called when mob is struck by a Weaponskill
void OnWeaponskillHit(CBattleEntity* PMob, CBaseEntity* PAttacker, uint16 PWeaponskill)
{
    TracyZoneScoped;

    sol::function onWeaponskillHit = getEntityCachedFunction(PMob, "onWeaponskillHit");
    if (!onWeaponskillHit.valid())
    {
        return;
    }

    auto result = onWeaponskillHit(PMob, PAttacker, PWeaponskill);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onWeaponskillHit: %s", err.what());
        return;
    }
}

auto OnTrustSpellCastCheckBattlefieldTrusts(CBattleEntity* PCaster) -> bool // Check if trust count would go over the limit when cast finishes (for simultaneous multi-party casts
{
    TracyZoneScoped;

    sol::function checkBattlefieldTrustCount = lua["xi"]["trust"]["checkBattlefieldTrustCount"];

    if (!checkBattlefieldTrustCount.valid())
    {
        return false;
    }

    auto result = checkBattlefieldTrustCount(PCaster);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::OnTrustSpellCastCheckBattlefieldTrusts: %s", err.what());
        return 0;
    }

    return result.get_type(0) == sol::type::boolean ? result.get<bool>(0) : true;
}

// Party building is performed after this, so it's safe to set link/superlink behavior in onMobInitialize
void OnMobInitialize(CBaseEntity* PMob)
{
    TracyZoneScoped;

    sol::function onMobInitialize = getEntityCachedFunction(PMob, "onMobInitialize");
    if (!onMobInitialize.valid())
    {
        return;
    }

    auto result = onMobInitialize(PMob);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onMobInitialize: %s", err.what());
    }
}

// Called during server startup, file reads are OK!
void ApplyMixins(CBaseEntity* PMob)
{
    TracyZoneScoped;

    if (PMob == nullptr || PMob->objtype != TYPE_MOB)
    {
        return;
    }

    // Clear out globals
    lua.set("mixins", sol::lua_nil);
    lua.set("mixinOptions", sol::lua_nil);

    auto zone_name = PMob->loc.zone->getName();
    auto name      = PMob->getName();

    auto filename = fmt::format("./scripts/zones/{}/mobs/{}.lua", zone_name, name);

    auto script_result = lua.safe_script_file(filename);
    if (!script_result.valid())
    {
        return;
    }

    // get the global function "applyMixins"
    sol::function applyMixins = lua["applyMixins"];
    if (!applyMixins.valid())
    {
        return;
    }

    // get the parameter "mixins"
    auto mixins = lua["mixins"];
    if (!mixins.valid())
    {
        return;
    }

    // get the parameter "mixinOptions" (optional)
    auto mixinOptions = lua["mixinOptions"];

    auto result = applyMixins(PMob, mixins, mixinOptions);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::applyMixins: %s", err.what());
    }
}

// Called during server startup, file reads are OK!
void ApplyZoneMixins(CBaseEntity* PMob)
{
    TracyZoneScoped;

    if (PMob == nullptr || PMob->objtype != TYPE_MOB)
    {
        return;
    }

    // Clear out any previous global definitions
    lua.set("mixins", sol::lua_nil);
    lua.set("mixinOptions", sol::lua_nil);

    auto filename = fmt::format("./scripts/mixins/zones/{}.lua", PMob->loc.zone->getName());

    auto script_result = lua.safe_script_file(filename);
    if (!script_result.valid())
    {
        return;
    }

    // get the global function "applyMixins"
    sol::function applyMixins = lua["applyMixins"];
    if (!applyMixins.valid())
    {
        return;
    }

    // get the parameter "mixins"
    auto mixins = lua["mixins"];
    if (!mixins.valid())
    {
        return;
    }

    // get the parameter "mixinOptions" (optional)
    auto mixinOptions = lua["mixinOptions"];

    auto result = applyMixins(PMob, mixins, mixinOptions);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::applyMixins %s", err.what());
    }
}

void OnPath(CBaseEntity* PEntity)
{
    TracyZoneScoped;

    if (PEntity == nullptr || dynamic_cast<const CCharEntity*>(PEntity) != nullptr)
    {
        return;
    }

    sol::function onPath = getEntityCachedFunction(PEntity, "onPath");
    if (!onPath.valid())
    {
        return;
    }

    auto result = onPath(PEntity);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onPath: %s", err.what());
    }
}

void OnPathPoint(CBaseEntity* PEntity)
{
    TracyZoneScoped;

    if (PEntity == nullptr || dynamic_cast<const CCharEntity*>(PEntity) != nullptr)
    {
        return;
    }

    sol::function onPathPoint = getEntityCachedFunction(PEntity, "onPathPoint");
    if (!onPathPoint.valid())
    {
        return;
    }

    auto result = onPathPoint(PEntity);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::OnPathPoint: %s", err.what());
    }
}

void OnPathComplete(CBaseEntity* PEntity)
{
    TracyZoneScoped;

    if (PEntity == nullptr || dynamic_cast<const CCharEntity*>(PEntity) != nullptr)
    {
        return;
    }

    sol::function onPathComplete = getEntityCachedFunction(PEntity, "onPathComplete");
    if (!onPathComplete.valid())
    {
        return;
    }

    auto result = onPathComplete(PEntity);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::OnPathComplete: %s", err.what());
    }
}

void OnShopBuy(CCharEntity* PChar, CBaseEntity* PNpc, uint16 itemId, uint32 quantity, uint32 gil)
{
    TracyZoneScoped;

    sol::function onShopBuy = getEntityCachedFunction(PNpc, "onShopBuy");
    if (!onShopBuy.valid())
    {
        return;
    }

    auto result = onShopBuy(PChar, PNpc, itemId, quantity, gil);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::OnShopBuy: %s", err.what());
    }
}

auto OnBattlefieldHandlerInitialize(CZone* PZone) -> int32
{
    TracyZoneScoped;

    if (PZone == nullptr)
    {
        return -1;
    }

    int32 MaxAreas = 3;

    // TODO: This is loaded globally, fix this
    auto onBattlefieldHandlerInitialize = lua["onBattlefieldHandlerInitialize"];
    if (!onBattlefieldHandlerInitialize.valid())
    {
        return MaxAreas;
    }

    auto result = onBattlefieldHandlerInitialize(PZone);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onBattlefieldHandlerInitialize: %s", err.what());
        return MaxAreas;
    }

    return result.get_type(0) == sol::type::number ? result.get<int32>(0) : MaxAreas;
}

void OnBattlefieldInitialize(CBattlefield* PBattlefield)
{
    TracyZoneScoped;

    if (PBattlefield == nullptr)
    {
        return;
    }

    invokeBattlefieldEvent(PBattlefield->GetID(), "onBattlefieldInitialize", PBattlefield);
}

void OnBattlefieldTick(CBattlefield* PBattlefield)
{
    TracyZoneScoped;

    if (PBattlefield == nullptr)
    {
        return;
    }

    auto name    = PBattlefield->GetName();
    auto seconds = timer::count_seconds(PBattlefield->GetTimeInside());

    if (invokeBattlefieldEvent(PBattlefield->GetID(), "onBattlefieldTick", PBattlefield, seconds) == 0)
    {
        return;
    }

    ShowError("luautils::onBattlefieldTick: Unable to find onBattlefieldTick function for %s", name);
}

void OnBattlefieldStatusChange(CBattlefield* PBattlefield)
{
    TracyZoneScoped;

    if (PBattlefield == nullptr)
    {
        return;
    }

    invokeBattlefieldEvent(PBattlefield->GetID(), "onBattlefieldStatusChange", PBattlefield, PBattlefield->GetStatus());
}

void OnMobEngage(CBaseEntity* PMob, CBaseEntity* PTarget)
{
    TracyZoneScoped;

    if (PTarget == nullptr || PMob == nullptr)
    {
        return;
    }

    sol::function onMobEngage = getEntityCachedFunction(PMob, "onMobEngage");
    if (!onMobEngage.valid())
    {
        return;
    }

    auto result = onMobEngage(PMob, PTarget);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onMobEngage: %s", err.what());
    }
}

void OnMobDisengage(CBaseEntity* PMob)
{
    TracyZoneScoped;

    if (PMob == nullptr)
    {
        return;
    }

    sol::function onMobDisengage = getEntityCachedFunction(PMob, "onMobDisengage");
    if (!onMobDisengage.valid())
    {
        return;
    }

    auto weather = PMob->loc.zone->weather().current();

    auto result = onMobDisengage(PMob, weather);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onMobDisengage: %s", err.what());
    }
}

void OnMobFollow(CBaseEntity* PMob, CBaseEntity* PTarget)
{
    TracyZoneScoped;

    if (PTarget == nullptr || PMob == nullptr)
    {
        return;
    }

    sol::function onMobFollow = getEntityCachedFunction(PMob, "onMobFollow");
    if (!onMobFollow.valid())
    {
        return;
    }

    auto result = onMobFollow(PMob, PTarget);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onMobFollow: %s", err.what());
    }
}

void OnMobUnfollow(CBaseEntity* PMob, CBaseEntity* PTarget)
{
    TracyZoneScoped;

    if (PTarget == nullptr || PMob == nullptr)
    {
        return;
    }

    sol::function onMobUnfollow = getEntityCachedFunction(PMob, "onMobUnfollow");
    if (!onMobUnfollow.valid())
    {
        return;
    }

    auto result = onMobUnfollow(PMob, PTarget);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onMobUnfollow: %s", err.what());
    }
}

void OnMobFight(CBaseEntity* PMob, CBaseEntity* PTarget)
{
    TracyZoneScoped;

    if (PTarget == nullptr || PMob == nullptr)
    {
        return;
    }

    sol::function onMobFight = getEntityCachedFunction(PMob, "onMobFight");
    if (!onMobFight.valid())
    {
        return;
    }

    auto result = onMobFight(PMob, PTarget);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onMobFight: %s", err.what());
    }
}

void OnCriticalHit(CBattleEntity* PMob, CBattleEntity* PAttacker)
{
    TracyZoneScoped;

    if (PMob == nullptr)
    {
        return;
    }

    sol::function onCriticalHit = getEntityCachedFunction(PMob, "onCriticalHit");
    if (!onCriticalHit.valid())
    {
        return;
    }

    auto result = onCriticalHit(PMob, PAttacker);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onCriticalHit %s", err.what());
    }
}

void OnMobDeath(CBaseEntity* PMob, CBaseEntity* PKiller)
{
    TracyZoneScoped;

    if (PMob == nullptr)
    {
        return;
    }

    CCharEntity* PChar = dynamic_cast<CCharEntity*>(PKiller);

    auto optParams = lua.create_table();

    optParams["isKiller"]          = false;
    optParams["noKiller"]          = true;
    optParams["isWeaponSkillKill"] = false;

    if (PChar && PMob->objtype == TYPE_MOB)
    {
        auto onMobDeathEx = lua["xi"]["mob"]["onMobDeathEx"];
        if (!onMobDeathEx.valid())
        {
            return;
        }

        PChar->ForAlliance(
            [PMob, PChar, &onMobDeathEx](CBattleEntity* PMember)
            {
                if (PMember->getZone() == PChar->getZone())
                {
                    bool isKiller          = PMember == PChar;
                    bool isWeaponSkillKill = (PMob->GetLocalVar("weaponskillHit") & 0xFFFFFF) > 0;

                    auto result = onMobDeathEx(PMob, PMember, isKiller, isWeaponSkillKill);
                    if (!result.valid())
                    {
                        sol::error err = result;
                        ShowError("luautils::onMobDeathEx: %s", err.what());
                    }
                }
            });

        auto filename = fmt::format("./scripts/zones/{}/mobs/{}.lua", PMob->loc.zone->getName(), PMob->getName());

        auto          onMobDeathFramework = lua["InteractionGlobal"]["onMobDeath"];
        sol::function onMobDeath          = getEntityCachedFunction(PMob, "onMobDeath");

        PChar->ForAlliance(
            [PMob, PChar, &onMobDeathFramework, &onMobDeath, &filename, &optParams](CBattleEntity* PPartyMember)
            {
                CCharEntity* PMember = static_cast<CCharEntity*>(PPartyMember);
                if (PMember && PMember->getZone() == PChar->getZone())
                {
                    uint32 weaponskillVar    = PMob->GetLocalVar("weaponskillHit");
                    uint16 weaponskillUsed   = weaponskillVar >> 24;
                    uint32 weaponskillDamage = weaponskillVar & 0xFFFFFF;

                    optParams["isKiller"]          = PMember == PChar;
                    optParams["noKiller"]          = false;
                    optParams["isWeaponSkillKill"] = weaponskillUsed > 0;
                    optParams["weaponskillUsed"]   = weaponskillUsed;
                    optParams["weaponskillDamage"] = weaponskillDamage;

                    // An event the kill starts copies these. One it doesn't must not inherit them.
                    const auto previousPrep = *PChar->eventPreparation;
                    const auto restorePrep  = xi::finally(
                        [PChar, previousPrep]()
                        {
                            *PChar->eventPreparation = previousPrep;
                        });

                    PChar->eventPreparation->targetEntity = PMob;
                    PChar->eventPreparation->scriptFile   = filename;

                    if (const auto title = static_cast<CMobEntity*>(PMob)->m_Title; title != xi::Title::None)
                    {
                        charutils::setTitle(PMember, title);
                    }

                    // onMobDeath(mob, player, optParams)
                    auto result = onMobDeathFramework(PMob, PMember, optParams, onMobDeath);

                    // NOTE: result is only NOT valid if the function call fails. If it returns nil its still valid (this is expected)
                    if (!result.valid())
                    {
                        sol::error err = result;
                        ShowError("luautils::onMobDeath: %s", err.what());
                    }

                    PChar->PAI->EventHandler.triggerListener("DEFEATED_MOB", PMob, PMember, optParams);
                }
            });
    }
    else
    {
        auto          onMobDeathFramework = lua["InteractionGlobal"]["onMobDeath"];
        sol::function onMobDeath          = getEntityCachedFunction(PMob, "onMobDeath");

        // onMobDeath(mob, player, optParams)
        auto result = onMobDeathFramework(PMob, sol::lua_nil, optParams, onMobDeath);

        // NOTE: result is only NOT valid if the function call fails. If it returns nil its still valid (this is expected)
        if (!result.valid())
        {
            sol::error err = result;
            ShowError("luautils::onMobDeath: %s", err.what());
        }
    }
}

auto OnMobSpawnCheck(CBaseEntity* PMob) -> int32
{
    TracyZoneScoped;

    auto onMobSpawnCheck = getEntityCachedFunction(PMob, "onMobSpawnCheck");
    if (!onMobSpawnCheck.valid())
    {
        return 0;
    }

    auto result = onMobSpawnCheck(PMob);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onMobSpawnCheck: %s", err.what());
        return 0;
    }

    return result.get_type(0) == sol::type::number ? result.get<int32>(0) : 0;
}

void OnMobSpawn(CBaseEntity* PMob)
{
    TracyZoneScoped;

    if (PMob == nullptr)
    {
        return;
    }

    PMob->PAI->EventHandler.triggerListener("PRESPAWN", PMob);

    const sol::function onMobSpawn = getEntityCachedFunction(PMob, "onMobSpawn");
    if (onMobSpawn.valid())
    {
        const auto result = onMobSpawn(PMob);
        if (!result.valid())
        {
            sol::error err = result;
            ShowError("luautils::onMobSpawn: %s", err.what());
        }
    }

    PMob->PAI->EventHandler.triggerListener("SPAWN", PMob);
}

void OnMobRoamAction(CBaseEntity* PMob)
{
    TracyZoneScoped;

    if (PMob == nullptr || PMob->objtype != TYPE_MOB)
    {
        return;
    }

    sol::function onMobRoamAction = getEntityCachedFunction(PMob, "onMobRoamAction");
    if (!onMobRoamAction.valid())
    {
        return;
    }

    auto result = onMobRoamAction(PMob);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onMobRoonMobRoamActionam: %s", err.what());
    }
}

void OnMobRoam(CBaseEntity* PMob)
{
    TracyZoneScoped;

    sol::function onMobRoam = getEntityCachedFunction(PMob, "onMobRoam");
    if (!onMobRoam.valid())
    {
        return;
    }

    auto result = onMobRoam(PMob);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onMobRoam: %s", err.what());
    }
}

void OnMobDespawn(CBaseEntity* PMob)
{
    TracyZoneScoped;

    if (PMob == nullptr)
    {
        return;
    }

    auto onMobDespawn = getEntityCachedFunction(PMob, "onMobDespawn");
    if (!onMobDespawn.valid())
    {
        return;
    }

    auto result = onMobDespawn(PMob);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onMobDespawn: %s", err.what());
    }
}

void OnPlayerAbilityUse(CBaseEntity* PMob, CBaseEntity* PPlayer, CAbility* PAbility)
{
    TracyZoneScoped;

    if (PMob == nullptr || PPlayer == nullptr || PAbility == nullptr)
    {
        return;
    }

    auto onPlayerAbilityUse = getEntityCachedFunction(PMob, "onPlayerAbilityUse");
    if (!onPlayerAbilityUse.valid())
    {
        return;
    }

    auto result = onPlayerAbilityUse(PMob, PPlayer, PAbility);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onPlayerAbilityUse: %s", err.what());
    }
}

void OnPetLevelRestriction(CBaseEntity* PMob)
{
    TracyZoneScoped;

    if (PMob == nullptr || PMob->objtype != TYPE_PET)
    {
        return;
    }

    sol::function onPetLevelRestriction = getEntityCachedFunction(PMob, "onPetLevelRestriction");
    if (!onPetLevelRestriction.valid())
    {
        return;
    }

    auto result = onPetLevelRestriction(PMob);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onPetLevelRestriction: %s", err.what());
    }
}

void OnGameDay(CZone* PZone)
{
    TracyZoneScoped;

    auto name = PZone->getName();

    auto onGameDay = lua["xi"]["zones"][name]["Zone"]["onGameDay"];
    if (!onGameDay.valid())
    {
        return;
    }

    auto result = onGameDay();
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onGameDay: %s", err.what());
    }
}

void OnGameHour(CZone* PZone)
{
    TracyZoneScoped;

    auto name = PZone->getName();

    auto onGameHour = lua["xi"]["zones"][name]["Zone"]["onGameHour"];
    if (!onGameHour.valid())
    {
        return;
    }

    auto result = onGameHour(PZone);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onGameHour: %s", err.what());
    }
}

void OnZoneWeatherChange(const xi::ZoneId zoneId, xi::Weather weather)
{
    TracyZoneScoped;

    CZone* PZone = zoneutils::GetZone(zoneId);
    if (PZone == nullptr)
    {
        ShowWarning("Invalid ZoneID passed to function (%d).", zoneId);
        return;
    }

    auto name = PZone->getName();

    auto onZoneWeatherChange = lua["xi"]["zones"][name]["Zone"]["onZoneWeatherChange"];
    if (!onZoneWeatherChange.valid())
    {
        return;
    }

    auto result = onZoneWeatherChange(weather);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onZoneWeatherChange: %s", err.what());
    }
}

void OnTOTDChange(const xi::ZoneId ZoneID, const uint8 TOTD)
{
    TracyZoneScoped;

    CZone* PZone = zoneutils::GetZone(ZoneID);
    if (PZone == nullptr)
    {
        ShowWarning("Invalid ZoneID passed to function (%d).", ZoneID);
        return;
    }

    auto name = PZone->getName();

    auto onTOTDChange = lua["xi"]["zones"][name]["Zone"]["onTOTDChange"];
    if (!onTOTDChange.valid())
    {
        return;
    }

    auto result = onTOTDChange(TOTD);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onTOTDChange: %s", err.what());
    }
}

auto OnUseWeaponSkill(CBattleEntity* PChar, CBaseEntity* PMob, CWeaponSkill* wskill, uint16 tp, bool primary, action_t& action, CBattleEntity* taChar) -> std::tuple<int32, uint8, uint8>
{
    TracyZoneScoped;

    auto name = wskill->getName();

    auto onUseWeaponSkill = lua["xi"]["actions"]["weaponskills"][name]["onUseWeaponSkill"];
    if (!onUseWeaponSkill.valid())
    {
        return std::tuple<int32, uint8, uint8>();
    }

    auto result = onUseWeaponSkill(PChar, PMob, wskill->getID(), tp, primary, &action, taChar);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onUseWeaponSkill: %s", err.what());
        return std::tuple<int32, uint8, uint8>();
    }

    uint8 tpHitsLanded    = result.get_type(0) == sol::type::number ? result.get<uint8>(0) : 0;
    uint8 extraHitsLanded = result.get_type(1) == sol::type::number ? result.get<uint8>(1) : 0;
    bool  criticalHit     = result.get_type(2) == sol::type::boolean ? result.get<bool>(2) : false;
    int32 dmg             = result.get_type(3) == sol::type::number ? result.get<int32>(3) : 0;

    if (criticalHit)
    {
        luautils::OnCriticalHit(static_cast<CBattleEntity*>(PMob), PChar);
    }

    return std::make_tuple(dmg, tpHitsLanded, extraHitsLanded);
}

auto OnMobMobskillChoose(CBattleEntity* PMob, CBattleEntity* PTarget, uint16 chosenSkillId) -> uint16
{
    TracyZoneScoped;

    if (PMob == nullptr || PTarget == nullptr)
    {
        return 0;
    }

    sol::function onMobMobskillChoose = getEntityCachedFunction(PMob, "onMobMobskillChoose");
    if (!onMobMobskillChoose.valid())
    {
        return 0;
    }

    auto result = onMobMobskillChoose(PMob, PTarget, chosenSkillId);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onMobMobskillChoose: %s", err.what());
        return 0;
    }

    uint16 retVal = result.get_type(0) == sol::type::number ? result.template get<uint16>(0) : 0;
    if (retVal > 0)
    {
        return retVal;
    }

    return 0;
}

auto OnMobWeaponSkill(CBaseEntity* PMob, CBaseEntity* PTarget, CMobSkill* PMobSkill, action_t* action) -> int32
{
    TracyZoneScoped;

    // Mob Script
    {
        auto zone = PMob->loc.zone->getName();
        auto name = PMob->getName();

        auto onMobWeaponSkill = lua["xi"]["zones"][zone]["mobs"][name]["onMobWeaponSkill"];
        if (onMobWeaponSkill.valid())
        {
            auto result = onMobWeaponSkill(PMob, PTarget, PMobSkill, action);
            if (!result.valid())
            {
                sol::error err = result;
                ShowError("luautils::onMobWeaponSkill (mob) %s", err.what());
                return 0;
            }
        }
    }

    // Mob Skill Script
    auto mobskill_name = PMobSkill->getName();

    auto onMobWeaponSkill = lua["xi"]["actions"]["mobskills"][mobskill_name]["onMobWeaponSkill"];
    if (!onMobWeaponSkill.valid())
    {
        return 0;
    }

    auto result = onMobWeaponSkill(PMob, PTarget, PMobSkill, action);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onMobWeaponSkill (mobskill) %s", err.what());
        return 0;
    }

    return result.get_type(0) == sol::type::number ? result.get<int32>(0) : 0;
}

auto OnMobSkillCheck(CBaseEntity* PTarget, CBaseEntity* PMob, CMobSkill* PMobSkill) -> int32
{
    TracyZoneScoped;

    auto name = PMobSkill->getName();

    auto onMobSkillCheck = lua["xi"]["actions"]["mobskills"][name]["onMobSkillCheck"];
    if (!onMobSkillCheck.valid())
    {
        return 1;
    }

    auto result = onMobSkillCheck(PTarget, PMob, PMobSkill);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onMobSkillCheck: %s", err.what());
        return 1;
    }

    return result.get_type(0) == sol::type::number ? result.get<int32>(0) : -5;
}

auto OnMobSkillTarget(CBattleEntity* PTarget, CBaseEntity* PMob, CMobSkill* PMobSkill) -> CBattleEntity*
{
    TracyZoneScoped;

    auto zone = PMob->loc.zone->getName();
    auto name = PMob->getName();

    auto onMobSkillTarget = lua["xi"]["zones"][zone]["mobs"][name]["onMobSkillTarget"];
    if (!onMobSkillTarget.valid())
    {
        return PTarget;
    }

    auto result = onMobSkillTarget(PTarget, PMob, PMobSkill);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onMobSkillTarget: %s", err.what());
        return PTarget;
    }

    if (result.get_type(0) == sol::type::userdata || result.get_type(0) == sol::type::lua_nil)
    {
        CLuaBaseEntity* PEntity = result.get<CLuaBaseEntity*>(0);

        return (PEntity && PEntity->GetBaseEntity()) ? static_cast<CBattleEntity*>(PEntity->GetBaseEntity()) : PTarget;
    }

    return PTarget;
}

auto OnMobSkillReadyTime(CBattleEntity* PTarget, CBaseEntity* PMob, CMobSkill* PMobSkill) -> Maybe<timer::duration>
{
    TracyZoneScoped;

    auto zone = PMob->loc.zone->getName();
    auto name = PMob->getName();

    auto onMobSkillReadyTime = lua["xi"]["zones"][zone]["mobs"][name]["onMobSkillReadyTime"];
    if (!onMobSkillReadyTime.valid())
    {
        return std::nullopt;
    }

    auto result = onMobSkillReadyTime(PTarget, PMob, PMobSkill);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onMobSkillReadyTime: %s", err.what());
        return std::nullopt;
    }

    if (result.get_type(0) == sol::type::number)
    {
        return std::chrono::milliseconds(result.template get<uint16>(0));
    }

    return std::nullopt;
}

// onMobSkillFinalize always executes once per uninterrupted mobskill use, independently of any target being found.
void OnMobSkillFinalize(CBaseEntity* PMob, CMobSkill* PMobSkill)
{
    TracyZoneScoped;

    auto name = PMobSkill->getName();

    auto onMobSkillFinalize = lua["xi"]["actions"]["mobskills"][name]["onMobSkillFinalize"];
    if (!onMobSkillFinalize.valid())
    {
        return;
    }

    if (const auto result = onMobSkillFinalize(PMob, PMobSkill); !result.valid())
    {
        const sol::error err = result;
        ShowError("luautils::onMobSkillFinalize: %s", err.what());
    }
}

auto OnAutomatonAbilityCheck(CBaseEntity* PTarget, CAutomatonEntity* PAutomaton, CMobSkill* PMobSkill) -> int32
{
    TracyZoneScoped;

    auto filename = fmt::format("./scripts/actions/abilities/pets/automaton/{}.lua", PMobSkill->getName());

    sol::function onAutomatonAbilityCheck = getCachedFileFunction(filename, "onAutomatonAbilityCheck");
    if (!onAutomatonAbilityCheck.valid())
    {
        return 1;
    }

    auto result = onAutomatonAbilityCheck(PTarget, PAutomaton, PMobSkill);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onAutomatonAbilityCheck: %s", err.what());
        return 1;
    }

    return result.get_type(0) == sol::type::number ? result.get<int32>(0) : -5;
}

auto OnAutomatonAbility(CBaseEntity* PTarget, CBaseEntity* PMob, CMobSkill* PMobSkill, CBaseEntity* PMobMaster, action_t* action) -> int32
{
    auto filename = fmt::format("./scripts/actions/abilities/pets/automaton/{}.lua", PMobSkill->getName());

    sol::function onAutomatonAbility = getCachedFileFunction(filename, "onAutomatonAbility");
    if (!onAutomatonAbility.valid())
    {
        return 0;
    }

    auto result = onAutomatonAbility(PTarget, PMob, PMobSkill, PMobMaster, action);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onAutomatonAbility: %s", err.what());
        return 0;
    }

    return result.get_type(0) == sol::type::number ? result.get<int32>(0) : 0;
}

auto GetMonstrosityLuaTable(const monstrosity::MonstrosityData_t& data) -> sol::table
{
    TracyZoneScoped;

    // TODO: lua_monstrosity.cpp?
    auto table = lua.create_table();

    table["monstrosityId"] = data.MonstrosityId;
    table["species"]       = data.Species;
    table["flags"]         = data.Flags;
    table["entry_x"]       = data.EntryPos.x;
    table["entry_y"]       = data.EntryPos.y;
    table["entry_z"]       = data.EntryPos.z;
    table["entry_rot"]     = data.EntryPos.rotation;
    table["entry_zone_id"] = data.EntryZoneId;
    table["entry_mjob"]    = data.EntryMainJob;
    table["entry_sjob"]    = data.EntrySubJob;

    // Keys stay 0-based to match the C++ arrays.
    const auto toTable = [](const auto& values) -> sol::table
    {
        auto out = lua.create_table();
        for (std::size_t idx = 0; idx < values.size(); ++idx)
        {
            out[idx] = values[idx];
        }

        return out;
    };

    table["levels"]    = toTable(data.levels);
    table["instincts"] = toTable(data.instincts);
    table["variants"]  = toTable(data.variants);

    return table;
}

void SetMonstrosityLuaTable(monstrosity::MonstrosityData_t& data, sol::table table)
{
    TracyZoneScoped;

    data.MonstrosityId     = table.get_or<uint8>("monstrosityId", data.MonstrosityId);
    data.Species           = table.get_or<uint16>("species", data.Species);
    data.Flags             = table.get_or<uint16>("flags", data.Flags);
    data.EntryPos.x        = table.get_or<float>("entry_x", data.EntryPos.x);
    data.EntryPos.y        = table.get_or<float>("entry_y", data.EntryPos.y);
    data.EntryPos.z        = table.get_or<float>("entry_z", data.EntryPos.z);
    data.EntryPos.rotation = table.get_or<uint8>("entry_rot", data.EntryPos.rotation);
    data.EntryZoneId       = table.get_or<uint16>("entry_zone_id", data.EntryZoneId);
    data.EntryMainJob      = table.get_or<uint8>("entry_mjob", data.EntryMainJob);
    data.EntrySubJob       = table.get_or<uint8>("entry_sjob", data.EntrySubJob);

    if (table["levels"].valid())
    {
        for (const auto& [keyObj, valObj] : table.get<sol::table>("levels"))
        {
            data.levels.at(keyObj.as<uint8>()) = valObj.as<uint8>();
        }
    }

    if (table["instincts"].valid())
    {
        for (const auto& [keyObj, valObj] : table.get<sol::table>("instincts"))
        {
            data.instincts.at(keyObj.as<uint8>()) |= valObj.as<uint8>();
        }
    }

    if (table["variants"].valid())
    {
        for (const auto& [keyObj, valObj] : table.get<sol::table>("variants"))
        {
            data.variants.at(keyObj.as<uint8>()) |= valObj.as<uint8>();
        }
    }
}

void OnMonstrosityReturnToEntrance(CCharEntity* PChar)
{
    TracyZoneScoped;

    sol::function onMonstrosityReturnToEntrance = lua["xi"]["monstrosity"]["onMonstrosityReturnToEntrance"];
    if (!onMonstrosityReturnToEntrance.valid())
    {
        ShowError("luautils::onMonstrosityReturnToEntrance: function not found");
        return;
    }

    auto result = onMonstrosityReturnToEntrance(PChar);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onMonstrosityReturnToEntrance: %s", err.what());
        return;
    }
}

auto OnWorldPassRequest(CCharEntity* PChar, const uint16 para) -> WorldPassReply
{
    TracyZoneScoped;

    // the client shows "unable to connect" for these and never hangs waiting
    WorldPassReply reply;
    if (para & 1)
    {
        reply.type = 5; // unavailable
    }

    sol::function onRequest = lua["xi"]["worldPass"]["onRequest"];
    if (!onRequest.valid())
    {
        ShowError("luautils::OnWorldPassRequest: function not found");
        return reply;
    }

    auto result = onRequest(PChar, para, PChar->currentEvent->eventId);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::OnWorldPassRequest: %s", err.what());
        return reply;
    }

    if (result.get_type() != sol::type::table)
    {
        return reply;
    }

    const sol::table table = result;

    reply.type      = table.get_or<uint8>("type", reply.type);
    reply.leftNum   = table.get_or<int32>("leftNum", reply.leftNum);
    reply.leftHours = table.get_or<int32>("leftHours", reply.leftHours);
    reply.price     = table.get_or<int32>("price", reply.price);
    reply.code      = table.get_or<std::string>("code", reply.code);

    return reply;
}

auto OnMagicCastingCheck(CBaseEntity* PChar, CBaseEntity* PTarget, CSpell* PSpell) -> int32
{
    TracyZoneScoped;

    auto onMagicCastingCheck = getSpellCachedFunction(PSpell, "onMagicCastingCheck");
    if (!onMagicCastingCheck.valid())
    {
        ShowWarning("luautils::onMagicCastingCheck, spell (%s) has no lua file, it cannot be cast.", PSpell->getName());
        return 47;
    }

    auto result = onMagicCastingCheck(PChar, PTarget, PSpell);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onMagicCastingCheck (%s): %s", PSpell->getName(), err.what());
        return 47;
    }

    return result.get_type(0) == sol::type::number ? result.get<int32>(0) : -5;
}

auto OnAbilityCheck(CBaseEntity* PChar, CBaseEntity* PTarget, CAbility* PAbility, CBaseEntity** PMsgTarget) -> int32
{
    TracyZoneScoped;

    if (PAbility == nullptr)
    {
        ShowError("luautils::OnAbilityCheck: Invalid PAbility");
        return 87;
    }

    std::string filename;
    if (PAbility->isPetAbility())
    {
        filename = fmt::format("./scripts/actions/abilities/pets/{}.lua", PAbility->getName());
    }
    else
    {
        filename = fmt::format("./scripts/actions/abilities/{}.lua", PAbility->getName());
    }

    sol::function onAbilityCheck = getCachedFileFunction(filename, "onAbilityCheck");
    if (!onAbilityCheck.valid())
    {
        // TODO: We rely on this to fail silently in certain cases, but this is bad :(
        // ShowWarning("luautils::onAbilityCheck - Ability %s not found.", PAbility->getName());
        return 0;
    }

    auto result = onAbilityCheck(PChar, PTarget, PAbility);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onAbilityCheck (%s): %s", PAbility->getName(), err.what());
        return 87;
    }

    auto result0 = result.get_type(0) == sol::type::number ? result.get<int32>(0) : 0; // Message (0 = None)
    auto result1 = result.get_type(1) == sol::type::number ? result.get<int32>(1) : 0;
    if (result1 != 0)
    {
        *PMsgTarget = PTarget;
    }

    return result0 ? result0 : 0; // Default to no Message
}

auto OnPetAbility(CBaseEntity* PTarget, CBaseEntity* PMob, CMobSkill* PMobSkill, CBaseEntity* PMobMaster, action_t* action) -> int32
{
    TracyZoneScoped;

    std::string filename = fmt::format("./scripts/actions/abilities/pets/{}.lua", PMobSkill->getName());

    sol::function onPetAbility = getCachedFileFunction(filename, "onPetAbility");
    if (!onPetAbility.valid())
    {
        return 0;
    }

    auto result = onPetAbility(PTarget, PMob, PMobSkill, PMobMaster, action);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onPetAbility: %s", err.what());
        return 0;
    }

    // Bloodpact Skillups
    // TODO: This probably shouldn't be in here
    if (PMob->objtype == TYPE_PET && settings::get<bool>("map.SKILLUP_BLOODPACT"))
    {
        CPetEntity* PPet = static_cast<CPetEntity*>(PMob);
        if (auto* PMaster = dynamic_cast<CCharEntity*>(PPet->PMaster); PPet->getPetType() == PET_TYPE::AVATAR && PMaster)
        {
            if (PMaster->GetMJob() == xi::Job::SMN)
            {
                charutils::TrySkillUP(PMaster, xi::SkillType::SummoningMagic, PMaster->GetMLevel());
            }
        }
    }

    return result.get_type(0) == sol::type::number ? result.get<int32>(0) : 0;
}

auto OnPetAbility(CBaseEntity* PTarget, CPetEntity* PPet, CPetSkill* PPetSkill, CBaseEntity* PMobMaster, action_t* action) -> int32
{
    TracyZoneScoped;

    std::string filename = fmt::format("./scripts/actions/abilities/pets/{}.lua", PPetSkill->getName());

    sol::function onPetAbility = getCachedFileFunction(filename, "onPetAbility");
    if (!onPetAbility.valid())
    {
        return 0;
    }

    auto result = onPetAbility(PTarget, PPet, PPetSkill, PMobMaster, action);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onPetAbility: %s", err.what());
        return 0;
    }

    if (auto* PMaster = dynamic_cast<CCharEntity*>(PPet->PMaster); PPet->getPetType() == PET_TYPE::AVATAR && PMaster)
    {
        if (PMaster->GetMJob() == xi::Job::SMN)
        {
            charutils::TrySkillUP(PMaster, xi::SkillType::SummoningMagic, PMaster->GetMLevel());
        }
    }

    return result.get_type(0) == sol::type::number ? result.get<int32>(0) : 0;
}

auto OnUseAbility(CBattleEntity* PUser, CBattleEntity* PTarget, CAbility* PAbility, action_t* action) -> int32
{
    TracyZoneScoped;

    std::string filename;
    if (PAbility->isPetAbility())
    {
        filename = fmt::format("./scripts/actions/abilities/pets/{}.lua", PAbility->getName());
    }
    else
    {
        filename = fmt::format("./scripts/actions/abilities/{}.lua", PAbility->getName());
    }

    sol::function onUseAbility = getCachedFileFunction(filename, "onUseAbility");
    if (!onUseAbility.valid())
    {
        ShowWarning("luautils::onUseAbility - Ability %s not found.", PAbility->getName());
        return 0;
    }

    auto result = onUseAbility(PUser, PTarget, PAbility, action);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onUseAbility: %s", err.what());
        return 0;
    }

    return result.get_type(0) == sol::type::number ? result.get<int32>(0) : 0;
}

auto OnSteal(CBattleEntity* PChar, CBattleEntity* PMob, CAbility* PAbility, action_t* action) -> int32
{
    TracyZoneScoped;

    if (PChar == nullptr || PMob == nullptr)
    {
        return 0;
    }

    auto zone     = PChar->loc.zone->getName();
    auto name     = PMob->getName();
    auto filename = fmt::format("./scripts/zones/{}/mobs/{}.lua", zone, name);

    ShowTraceFmt("luautils::OnSteal: {} ({}) -> {}", PChar->getName(), zone, name);

    auto onStealFramework = lua["InteractionGlobal"]["onSteal"];
    auto onSteal          = getCachedFileFunction(filename, "onSteal");

    auto result = onStealFramework(PChar, PMob, PAbility, action, onSteal);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onSteal %s", err.what());
        return 0;
    }

    uint16 retVal = result.get_type(0) == sol::type::number ? result.get<uint16>(0) : 0;
    if (retVal > 0)
    {
        return retVal;
    }

    return 0;
}

auto OnFishingCheck(CCharEntity* PChar, const uint8 areaId) -> std::vector<uint32>
{
    TracyZoneScoped;

    std::vector<uint32> catchIds;

    if (PChar == nullptr)
    {
        return catchIds;
    }

    auto onFishingCheckFramework = lua["InteractionGlobal"]["onFishingCheck"];

    auto result = onFishingCheckFramework(PChar, areaId);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onFishingCheck: %s", err.what());
        return catchIds;
    }

    if (result.get_type(0) != sol::type::table)
    {
        return catchIds;
    }

    // Each handler returns a list of catch ids, which may be empty
    for (const auto& [key, answer] : result.get<sol::table>(0))
    {
        if (answer.get_type() != sol::type::table)
        {
            continue;
        }

        for (const auto& [index, catchId] : answer.as<sol::table>())
        {
            if (catchId.get_type() == sol::type::number)
            {
                catchIds.emplace_back(catchId.as<uint32>());
            }
        }
    }

    return catchIds;
}

auto OnCanUseSpell(CBattleEntity* PChar, CSpell* PSpell) -> bool // triggers when CanUseSpell is invoked on spell.cpp for PCs only
{
    TracyZoneScoped;

    sol::function canUseSpellOverride = lua["xi"]["spells"]["canUseSpellOverride"];

    if (!canUseSpellOverride.valid())
    {
        return false;
    }

    auto result = canUseSpellOverride(PChar, PSpell);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::OnCanUseSpell: %s", err.what());
        return false;
    }

    return result.get_type(0) == sol::type::boolean ? result.get<bool>(0) : true;
}

void Terminate()
{
    TracyZoneScoped;

    zoneutils::ForEachZone(
        [](CZone* PZone)
        {
            PZone->ForEachChar(
                [](CCharEntity* PChar)
                {
                    persist::flush(PChar, IsLogout::Yes);
                    charutils::SaveCharStats(PChar);
                    charutils::SaveCharExp(PChar, PChar->GetMJob());
                });
        });

    std::exit(1);
}

auto GetCachedInstanceScript(uint16 instanceId) -> sol::table
{
    TracyZoneScoped;

    auto instanceData = instanceutils::GetInstanceData(instanceId);

    auto instanceScript = GetLuaObjectFromFilename(instanceData.filename);
    if (!instanceScript.valid())
    {
        ShowError("luautils::GetCachedInstanceScript: Could not retrieve Lua object for instance %d", instanceId);
        return sol::lua_nil;
    }

    return instanceScript;
}

void OnInstanceZoneIn(CCharEntity* PChar, CInstance* PInstance)
{
    TracyZoneScoped;

    CZone* PZone = PInstance->GetZone();

    auto name = PZone->getName();

    auto onInstanceZoneIn = lua["xi"]["zones"][name]["Zone"]["onInstanceZoneIn"];
    if (!onInstanceZoneIn.valid())
    {
        return;
    }

    auto result = onInstanceZoneIn(PChar, PInstance);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onInstanceZoneIn %s", err.what());
    }
}

void AfterInstanceRegister(CBaseEntity* PChar)
{
    if (!PChar->PInstance)
    {
        ShowWarning("PInstance is null.");
        return;
    }

    TracyZoneScoped;

    auto instanceData          = instanceutils::GetInstanceData(PChar->PInstance->GetID());
    auto afterInstanceRegister = getCachedFileFunction(instanceData.filename, "afterInstanceRegister");
    if (!afterInstanceRegister.valid())
    {
        return;
    }

    auto result = afterInstanceRegister(PChar);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::afterInstanceRegister %s", err.what());
    }
}

auto OnInstanceLoadFailed(CZone* PZone) -> xi::ZoneId
{
    TracyZoneScoped;

    auto name = PZone->getName();

    auto onInstanceLoadFailed = lua["xi"]["zones"][name]["Zone"]["onInstanceLoadFailed"];
    if (!onInstanceLoadFailed.valid())
    {
        return ZONE_NO_DESTINATION;
    }

    auto result = onInstanceLoadFailed();
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onInstanceLoadFailed %s", err.what());
        return xi::ZoneId::Unknown;
    }

    return result.get_type(0) == sol::type::number ? result.get<xi::ZoneId>(0) : xi::ZoneId::Unknown;
}

void OnInstanceTimeUpdate(CZone* PZone, CInstance* PInstance, uint32 seconds)
{
    TracyZoneScoped;

    auto instanceData = instanceutils::GetInstanceData(PInstance->GetID());

    auto onInstanceTimeUpdate = getCachedFileFunction(instanceData.filename, "onInstanceTimeUpdate");
    if (!onInstanceTimeUpdate.valid())
    {
        return;
    }

    auto result = onInstanceTimeUpdate(PInstance, seconds);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onInstanceTimeUpdate %s", err.what());
    }
}

void OnInstanceFailure(CInstance* PInstance)
{
    TracyZoneScoped;

    auto instanceData = instanceutils::GetInstanceData(PInstance->GetID());

    auto onInstanceFailure = getCachedFileFunction(instanceData.filename, "onInstanceFailure");
    if (!onInstanceFailure.valid())
    {
        return;
    }

    auto result = onInstanceFailure(PInstance);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onInstanceFailure %s", err.what());
    }
}

/************************************************************************
 *                                                                       *
 *  When instance is created, let player know it's finished              *
 *                                                                       *
 ************************************************************************/

void OnInstanceCreatedCallback(CCharEntity* PChar, CInstance* PInstance)
{
    TracyZoneScoped;

    auto instanceData = instanceutils::GetInstanceData(PInstance->GetID());

    auto onInstanceCreatedCallback = getCachedFileFunction(instanceData.filename, "onInstanceCreatedCallback");
    if (!onInstanceCreatedCallback.valid())
    {
        ShowError("luautils::OnInstanceCreatedCallback: undefined procedure onInstanceCreatedCallback");
        return;
    }

    auto result = onInstanceCreatedCallback(PChar, PInstance);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::OnInstanceCreatedCallback %s", err.what());
    }
}

void OnInstanceCreated(CInstance* PInstance)
{
    TracyZoneScoped;

    auto instanceData      = instanceutils::GetInstanceData(PInstance->GetID());
    auto onInstanceCreated = getCachedFileFunction(instanceData.filename, "onInstanceCreated");
    if (!onInstanceCreated.valid())
    {
        return;
    }

    auto result = onInstanceCreated(PInstance);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onInstanceCreated %s", err.what());
    }
}

void OnInstanceProgressUpdate(CInstance* PInstance)
{
    TracyZoneScoped;

    auto instanceData             = instanceutils::GetInstanceData(PInstance->GetID());
    auto onInstanceProgressUpdate = getCachedFileFunction(instanceData.filename, "onInstanceProgressUpdate");
    if (!onInstanceProgressUpdate.valid())
    {
        return;
    }

    auto result = onInstanceProgressUpdate(PInstance, PInstance->GetProgress());
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onInstanceProgressUpdate %s", err.what());
    }
}

// TODO: This is currently unused
void OnInstanceStageChange(CInstance* PInstance)
{
    TracyZoneScoped;

    auto instanceData          = instanceutils::GetInstanceData(PInstance->GetID());
    auto onInstanceStageChange = getCachedFileFunction(instanceData.filename, "onInstanceStageChange");
    if (!onInstanceStageChange.valid())
    {
        return;
    }

    auto result = onInstanceStageChange(PInstance, PInstance->GetStage());
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onInstanceStageChange %s", err.what());
    }
}

void OnInstanceComplete(CInstance* PInstance)
{
    TracyZoneScoped;

    auto instanceData       = instanceutils::GetInstanceData(PInstance->GetID());
    auto onInstanceComplete = getCachedFileFunction(instanceData.filename, "onInstanceComplete");
    if (!onInstanceComplete.valid())
    {
        return;
    }

    auto result = onInstanceComplete(PInstance);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onInstanceComplete %s", err.what());
    }
}

void StartElevator(const xi::Elevator elevatorID)
{
    TracyZoneScoped;

    ElevatorHandler::getInstance()->startElevator(elevatorID);
}

// Reaches Lua as xi.elevatorState, or -1 when there is no such elevator.
auto GetElevatorState(const xi::Elevator elevatorID) -> int16
{
    TracyZoneScoped;

    if (const auto state = ElevatorHandler::getInstance()->elevatorState(elevatorID))
    {
        return static_cast<int16>(*state);
    }

    return -1;
}

auto GetServerVariable(const std::string& name) -> int32
{
    return serverutils::GetServerVar(name);
}

void SetServerVariable(const std::string& name, int32 value, const sol::object& expiry)
{
    uint32 varTimestamp = expiry.is<uint32>() ? expiry.as<uint32>() : 0;

    if (varTimestamp > 0 && varTimestamp <= earth_time::timestamp())
    {
        ShowWarning(fmt::format("Attempting to set variable '{}' with an expired time: {}", name, varTimestamp));
        return;
    }

    serverutils::SetServerVar(name, value, varTimestamp);
}

auto GetVolatileServerVariable(const std::string& varName) -> int32
{
    return serverutils::GetVolatileServerVar(varName);
}

void SetVolatileServerVariable(const std::string& varName, int32 value, const sol::object& expiry)
{
    uint32 varTimestamp = expiry.is<uint32>() ? expiry.as<uint32>() : 0;

    if (varTimestamp > 0 && varTimestamp <= earth_time::timestamp())
    {
        ShowWarning(fmt::format("Attempting to set variable '{}' with an expired time: {}", varName, varTimestamp));
        return;
    }

    serverutils::SetVolatileServerVar(varName, value, varTimestamp);
}

auto GetActiveWorldPass(const uint32 inviterId) -> sol::object
{
    const auto rset = db::preparedStmt("SELECT code, expiry FROM char_world_passes WHERE inviter = ? AND expiry > UNIX_TIMESTAMP() ORDER BY expiry DESC LIMIT 1", inviterId);
    FOR_DB_SINGLE_RESULT(rset)
    {
        auto table      = lua.create_table();
        table["code"]   = rset->get<uint32>("code");
        table["expiry"] = rset->get<uint32>("expiry");

        return table;
    }

    return sol::lua_nil;
}

auto IssueWorldPass(const uint32 inviterId, const uint32 expiry) -> uint32
{
    const auto code = xirand::GetRandomNumber<uint32>(1, std::numeric_limits<uint32>::max());
    const auto rset = db::preparedStmt("INSERT IGNORE INTO char_world_passes (code, inviter, expiry) VALUES (?, ?, ?)", code, inviterId, expiry);
    if (!rset || !rset->rowsAffected())
    {
        return 0;
    }

    return code;
}

auto GetWorldPassInvite(const uint32 inviterId, const uint32 inviteeId) -> sol::object
{
    const auto rset = db::preparedStmt("SELECT joined, invitee_claims, inviter_claims FROM char_world_passes WHERE inviter = ? AND invitee = ?", inviterId, inviteeId);
    FOR_DB_SINGLE_RESULT(rset)
    {
        auto table             = lua.create_table();
        table["joined"]        = rset->get<uint32>("joined");
        table["inviteeClaims"] = rset->get<uint8>("invitee_claims");
        table["inviterClaims"] = rset->get<uint8>("inviter_claims");

        return table;
    }

    return sol::lua_nil;
}

void SetWorldPassClaims(const uint32 inviteeId, const uint8 inviteeClaims, const uint8 inviterClaims)
{
    db::preparedStmt("UPDATE char_world_passes SET invitee_claims = ?, inviter_claims = ? WHERE invitee = ?", inviteeClaims, inviterClaims, inviteeId);
}

auto CountWorldPassInvites(const uint32 inviterId) -> uint32
{
    const auto rset = db::preparedStmt("SELECT COUNT(*) AS invites FROM char_world_passes WHERE inviter = ? AND inviter_claims <> 0", inviterId);
    FOR_DB_SINGLE_RESULT(rset)
    {
        return rset->get<uint32>("invites");
    }

    return 0;
}

auto GetCharVar(uint32 charId, const std::string& varName) -> int32
{
    return charutils::FetchCharVar(charId, varName).first;
}

// Using the charID set a char variable on the SQL DB
void SetCharVar(uint32 charId, const std::string& varName, int32 value, const sol::object& expiry)
{
    uint32 varTimestamp = expiry.is<uint32>() ? expiry.as<uint32>() : 0;

    if (varTimestamp > 0 && varTimestamp <= earth_time::timestamp())
    {
        ShowWarning(fmt::format("Attempting to set variable '{}' with an expired time: {}", varName, varTimestamp));
        return;
    }

    charutils::SetCharVar(charId, varName, value, varTimestamp);
}

void ClearCharVarFromAll(const std::string& varName)
{
    charutils::ClearCharVarFromAll(varName);
}

void OnTransportEvent(CCharEntity* PChar, xi::ZoneId prevZoneId, std::string_view transport)
{
    TracyZoneScoped;

    auto name = PChar->loc.zone->getName();

    auto onTransportEvent = lua["xi"]["zones"][name]["Zone"]["onTransportEvent"];
    if (!onTransportEvent.valid())
    {
        return;
    }

    auto result = onTransportEvent(PChar, prevZoneId, transport);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onTransportEvent: %s", err.what());
    }
}

void OnTransportVoyageEnd(CZone* PZone)
{
    TracyZoneScoped;

    auto name = PZone->getName();

    auto onTransportVoyageEnd = lua["xi"]["zones"][name]["Zone"]["onTransportVoyageEnd"];
    if (!onTransportVoyageEnd.valid())
    {
        return;
    }

    auto result = onTransportVoyageEnd(PZone);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onTransportVoyageEnd: %s", err.what());
    }
}

void OnTimeTrigger(CNpcEntity* PNpc, uint8 triggerID)
{
    TracyZoneScoped;

    auto onTimeTrigger = getEntityCachedFunction(PNpc, "onTimeTrigger");
    if (!onTimeTrigger.valid())
    {
        return;
    }

    auto result = onTimeTrigger(PNpc, triggerID);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onTimeTrigger: %s", err.what());
        return;
    }
}

void OnConquestUpdate(CZone* PZone, ConquestUpdate type, uint8 influence, uint8 owner, uint8 ranking, bool isConquestAlliance)
{
    TracyZoneScoped;

    auto name = PZone->getName();

    auto onConquestUpdate = lua["xi"]["zones"][name]["Zone"]["onConquestUpdate"];
    if (!onConquestUpdate.valid())
    {
        return;
    }

    auto result = onConquestUpdate(PZone, type, influence, owner, ranking, isConquestAlliance);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::onConquestUpdate: %s", err.what());
    }
}

void OnServerStart()
{
    TracyZoneScoped;

    callGlobal<void>("xi.server.onServerStart");
}

void OnJSTMidnight()
{
    TracyZoneScoped;

    callGlobal<void>("xi.server.onJSTMidnight");
}

/************************************************************************
 *                                                                       *
 *  Called on TimeServer Tick (every 2400ms)                             *
 *                                                                       *
 ************************************************************************/

void OnTimeServerTick()
{
    TracyZoneScoped;

    callGlobal<void>("xi.server.onTimeServerTick");
}

/************************************************************************
 *                                                                       *
 *  Callback when you enter a BCNM via a lua call to bcnmEnter(bcnmid)   *
 *                                                                       *
 ************************************************************************/
void OnBattlefieldEnter(CCharEntity* PChar, CBattlefield* PBattlefield)
{
    TracyZoneScoped;

    invokeBattlefieldEvent(PBattlefield->GetID(), "onBattlefieldEnter", PChar, PBattlefield);
}

/************************************************************************
 *                                                                       *
 *  Callback when you leave a BCNM via multiple means                    *
 *  The method of leaving is given by the LeaveCode as follows:          *
 *  1 - Leaving via burning circle e.g. "run away"                       *
 *  2 - Leaving via win                                                  *
 *  3 - Leaving via warp or d/c                                          *
 *  4 - Leaving via lose                                                 *
 *  This callback is executed for everyone in the BCNM when they leave   *
 *  so if they leave via win, this will be called for each char.         *
 *                                                                       *
 ************************************************************************/
void OnBattlefieldLeave(CCharEntity* PChar, CBattlefield* PBattlefield, uint8 LeaveCode)
{
    TracyZoneScoped;

    invokeBattlefieldEvent(PBattlefield->GetID(), "onBattlefieldLeave", PChar, PBattlefield, LeaveCode);
}

void OnBattlefieldKick(CCharEntity* PChar)
{
    TracyZoneScoped;

    CStatusEffect* status = PChar->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Battlefield);

    if (status != nullptr)
    {
        uint16 power = status->GetPower();

        invokeBattlefieldEvent(power, "onBattlefieldKick", PChar);
    }
}

/************************************************************************
 *                                                                       *
 *  Callback when you successfully register a BCNM                       *
 *  Called AFTER assigning BCNM status to all valid characters           *
 *  This callback is called only for the character initiating the        *
 *  registration, and after CBattlefield:init() procedure                *
 *                                                                       *
 ************************************************************************/
void OnBattlefieldRegister(CCharEntity* PChar, CBattlefield* PBattlefield)
{
    TracyZoneScoped;

    invokeBattlefieldEvent(PBattlefield->GetID(), "onBattlefieldRegister", PChar, PBattlefield);
}

/************************************************************************
 *                                                                       *
 *  Called when BCNM is destroyed (cleanup)                              *
 *                                                                       *
 ************************************************************************/
void OnBattlefieldDestroy(CBattlefield* PBattlefield)
{
    TracyZoneScoped;

    invokeBattlefieldEvent(PBattlefield->GetID(), "onBattlefieldDestroy", PBattlefield);
}

void DisallowRespawn(uint32 mobid, bool allowRespawn)
{
    TracyZoneScoped;

    CMobEntity* PMob = static_cast<CMobEntity*>(zoneutils::GetEntity(mobid, TYPE_MOB));
    if (PMob != nullptr)
    {
        PMob->m_AllowRespawn = !allowRespawn;
    }
    else
    {
        ShowDebug("DisallowRespawn: mob <%u> not found", mobid);
    }
}

/************************************************************************
 *                                                                       *
 *  Get Mob Respawn Time in seconds by Mob ID.                           *
 *                                                                       *
 ************************************************************************/

auto GetMobRespawnTime(uint32 mobid) -> uint32
{
    TracyZoneScoped;

    CMobEntity* PMob = static_cast<CMobEntity*>(zoneutils::GetEntity(mobid, TYPE_MOB));

    if (PMob != nullptr)
    {
        return static_cast<uint32>(timer::count_seconds(PMob->m_RespawnTime));
    }

    ShowError("luautils::GetMobAction: mob <%u> was not found", mobid);
    return 0;
}

/************************************************************************
 *   Gets a list of players that have fished in the last specified mins *
 *   where the specified param is between 1 and 60 mins                 *
 ************************************************************************/

auto GetRecentFishers(uint16 minutes) -> sol::table
{
    // limit the lookback time to prevent huge queries
    uint16 lookbackTime = std::clamp<uint32>(minutes, 1, 60);

    sol::table     fishers = lua.create_table();
    constexpr auto query   = db::Query(
        "SELECT cv.charid, c.charname, stats.mlvl, z.name, COALESCE(cs.value, 0) / 10 as skill "
        "FROM char_vars cv "
        "LEFT JOIN chars c ON c.charid  = cv.charid "
        "LEFT JOIN char_skills cs ON cs.charid = cv.charid AND cs.skillid = 48 "
        "INNER JOIN char_stats stats ON stats.charid = c.charid "
        "INNER JOIN zone_settings z ON z.zoneid = c.pos_zone "
        "WHERE "
        "varname = '[Fish]LastCastTime' AND "
        "FROM_UNIXTIME(cv.value) > NOW() - INTERVAL ? MINUTE "
        "ORDER BY z.name, z.name, stats.mlvl, skill");

    const auto rset = db::preparedStmt(query, lookbackTime);
    if (rset && rset->rowsCount())
    {
        while (rset->next())
        {
            auto fisher          = lua.create_table();
            auto charId          = rset->get<uint32>(0);
            fisher["playerName"] = rset->get<std::string>(1);
            fisher["jobLevel"]   = rset->get<uint32>(2);
            fisher["zoneName"]   = rset->get<std::string>(3);
            fisher["skill"]      = rset->get<uint32>(4);
            fishers[charId]      = fisher;
        }
    }

    return fishers;
}

auto GetServerMessage(uint8 language) -> std::string
{
    TracyZoneScoped;

    return callGlobal<std::string>("xi.server.getServerMessage", language);
}

/************************************************************************
 *                                                                       *
 *  Creates an item object of the type specified by the itemID.          *
 *  This item is ephemeral, and doesn't exist in-game but can and should *
 *  be used to lookup item information or access item functions when     *
 *  only the ItemID is known.                                            *
 *                                                                       *
 *  ## These items should be used to READ ONLY!                          *
 *  ## Should lua functions be written which modify items, care must be  *
 *     taken to ensure these are NEVER modified.                         *
 *                                                                       *
 *  example: local item = GetReadOnlyItem(16448)                         *
 *           item:getName()                 --Bronze Dagger              *
 *           item:isTwoHanded()             --False                      *
 *                                                                       *
 ************************************************************************/

auto GetReadOnlyItem(uint32 id) -> const CItem*
{
    TracyZoneScoped;

    return xi::items::lookup(id);
}

auto GetAbility(uint16 id) -> CAbility*
{
    TracyZoneScoped;

    return ability::GetAbility(id);
}

auto GetSpell(xi::Spell id) -> CSpell*
{
    TracyZoneScoped;

    return spell::GetSpell(id);
}

auto NearLocation(const sol::table& table, float radius, float theta) -> sol::table
{
    TracyZoneScoped;

    position_t center;
    center.x        = table.get<float>("x");
    center.y        = table.get<float>("y");
    center.z        = table.get<float>("z");
    center.rotation = table.get<uint8>("rot");

    position_t pos = nearPosition(center, radius, theta);

    sol::table nearPos = lua.create_table();
    nearPos["x"]       = pos.x;
    nearPos["y"]       = pos.y;
    nearPos["z"]       = pos.z;

    return nearPos;
}

auto GetFurthestValidPosition(CLuaBaseEntity* fromTarget, float distance, float theta) -> sol::table
{
    if (!fromTarget || !fromTarget->GetBaseEntity())
    {
        ShowError("luautils::GetFurthestValidPosition: fromTarget is null or invalid");
        return sol::lua_nil;
    }

    CBaseEntity* entity = fromTarget->GetBaseEntity();
    position_t   pos    = nearPosition(entity->loc.p, distance, theta);

    const auto validPos = entity->loc.zone->navMesh()->findFurthestValidPoint(entity->loc.p, pos);
    if (!validPos)
    {
        return sol::lua_nil;
    }

    sol::table outPos = lua.create_table();
    outPos["x"]       = validPos->x;
    outPos["y"]       = validPos->y;
    outPos["z"]       = validPos->z;

    return outPos;
}

void OnPlayerDeath(CCharEntity* PChar)
{
    TracyZoneScoped;

    callGlobal<void>("xi.player.onPlayerDeath", PChar);
}

void OnPlayerLevelUp(CCharEntity* PChar)
{
    TracyZoneScoped;

    callGlobal<void>("xi.player.onPlayerLevelUp", PChar);
}

void OnPlayerLevelDown(CCharEntity* PChar)
{
    TracyZoneScoped;

    callGlobal<void>("xi.player.onPlayerLevelDown", PChar);
}

void OnPlayerMount(CCharEntity* PChar)
{
    TracyZoneScoped;

    callGlobal<void>("xi.player.onPlayerMount", PChar);
}

void OnPlayerEmote(CCharEntity* PChar, const xi::Emote emote)
{
    TracyZoneScoped;

    callGlobal<void>("xi.player.onPlayerEmote", PChar, emote);
}

void OnPlayerVolunteer(CCharEntity* PChar, const std::string& text)
{
    TracyZoneScoped;

    callGlobal<void>("xi.player.onPlayerVolunteer", PChar, text);
}

auto OnChocoboDig(CCharEntity* PChar) -> ChocoboDigResult
{
    TracyZoneScoped;

    auto func = detail::findGlobalLuaFunction("xi.chocoboDig.start");
    if (!func.valid())
    {
        ShowErrorFmt("luautils::OnChocoboDig: xi.chocoboDig.start: Function not found");
        return {};
    }

    const auto result = func(PChar);
    if (!result.valid())
    {
        const auto err = result.get<sol::error>();
        ShowErrorFmt("luautils::OnChocoboDig: {}", err.what());
        return {};
    }

    const auto returned = [&](const int index)
    {
        return result.get_type(index) == sol::type::boolean && result.get<bool>(index);
    };

    return ChocoboDigResult{
        .dug        = returned(0),
        .keepGreens = returned(1),
    };
}

// Loads a Lua function with a fallback hierarchy
//
// 1) 1st try: PChar->currentEvent->scriptFile
// 2) 2nd try: The instance script if the player is in one
// 3) 3rd try: The battlefield script if the player is in one
// 4) 4th try: The zone script for the zone the player is in
auto LoadEventScript(CCharEntity* PChar, const char* functionName) -> sol::function
{
    TracyZoneScoped;

    if (auto funcFromChar = getCachedFileFunction(PChar->currentEvent->scriptFile, functionName); funcFromChar.valid())
    {
        return funcFromChar;
    }

    if (PChar->PInstance)
    {
        const auto instanceFilename = fmt::format(
            "./scripts/zones/{}/instances/{}",
            PChar->PInstance->GetZone()->getName(),
            PChar->PInstance->GetName());

        if (auto funcFromInstance = getCachedFileFunction(instanceFilename, functionName); funcFromInstance.valid())
        {
            return funcFromInstance;
        }
    }

    const auto zoneFilename = GetZoneScriptPath(PChar->loc.zone->getName());
    if (auto funcFromZone = getCachedFileFunction(zoneFilename, functionName); funcFromZone.valid())
    {
        return funcFromZone;
    }

    return sol::lua_nil;
}

auto GetDespoilDebuff(uint16 itemId) -> uint16
{
    TracyZoneScoped;

    const auto rset = db::preparedStmt("SELECT effectId FROM despoil_effects WHERE itemId = ? LIMIT 1", itemId);
    if (rset && rset->rowsCount() && rset->next())
    {
        return rset->get<uint16>("effectId");
    }

    return 0;
}

void OnFurniturePlaced(CCharEntity* PChar, CItemFurnishing* PItem)
{
    TracyZoneScoped;

    auto filename = fmt::format("./scripts/items/{}.lua", PItem->getName());

    auto onFurniturePlacedFramework = lua["InteractionGlobal"]["onFurniturePlaced"];
    auto onFurniturePlaced          = getCachedFileFunction(filename, "onFurniturePlaced");

    auto result = onFurniturePlacedFramework(PChar, PItem, onFurniturePlaced);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::OnFurniturePlaced: %s", err.what());
        ReportErrorToPlayer(PChar, err.what());
    }
}

void OnFurnitureRemoved(CCharEntity* PChar, CItemFurnishing* PItem)
{
    TracyZoneScoped;

    auto filename = fmt::format("./scripts/items/{}.lua", PItem->getName());

    auto onFurnitureRemovedFramework = lua["InteractionGlobal"]["onFurnitureRemoved"];
    auto onFurnitureRemoved          = getCachedFileFunction(filename, "onFurnitureRemoved");

    auto result = onFurnitureRemovedFramework(PChar, PItem, onFurnitureRemoved);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::OnFurnitureRemoved: %s", err.what());
        ReportErrorToPlayer(PChar, err.what());
    }
}

auto SelectDailyItem(CLuaBaseEntity* PLuaBaseEntity, uint8 dial) -> uint16
{
    TracyZoneScoped;

    CCharEntity* player = dynamic_cast<CCharEntity*>(PLuaBaseEntity->GetBaseEntity());
    return daily::SelectItem(player, dial);
}

auto SetCustomMenuContext(CCharEntity* PChar, sol::table table) -> std::string
{
    customMenuContext[PChar->id] = table;

    auto onStart = table["onStart"];
    if (onStart.valid())
    {
        onStart(PChar);
    }

    auto escape = [](const std::string& s)
    {
        return fmt::format("\"{}\"", s);
    };

    std::string outStr;

    // Title
    outStr += escape(table["title"].get<std::string>());

    // Options
    for (auto& entry : table["options"].get<sol::table>())
    {
        outStr += escape(entry.second.as<sol::table>()[1]);
    }

    return outStr;
}

auto HasCustomMenuContext(CCharEntity* PChar) -> bool
{
    auto context = customMenuContext.find(PChar->id);
    return context != customMenuContext.end();
}

void HandleCustomMenu(CCharEntity* PChar, const std::string& selection)
{
    /*
    Japanese Responses:
        現在イベント中です。このgmtellは無効です。
        現在4つのgmtellを受け付けています。このgmtellは無効です。
        GMTELL(%s):質問(%s):結果(イベントが起動したためキャンセル)
        GMTELL(%s):質問(%s):結果(キャンセル)
        GMTELL(%s):質問(%s):結果(%s)

    English Responses:
        Currently in an event. This GMTELL was invalidated.
        Currently four GMTELL's have been received. This GMTELL was invalidated.
        GMTELL(%s): Question(%s): Result (Canceled due to event activation.)
        GMTELL(%s): Question(%s): Result (Canceled.)
        GMTELL(%s): Question(%s): Result (%s)

    French Responses:
        Evénement en cours. Ce GMTELL a été invalidé.
        Quatre GMTELL ont été reçus. Ce GMTELL a été invalidé.
        GMTELL(%s) : Question(%s) : Résultat (annulé pour cause d'activation d'événement)
        GMTELL(%s) : Question(%s) : Résultat (annulé)
        GMTELL(%s) : Question(%s) : Résultat (%s)

    German Responses:
        Es wird derzeit ein Ereignis ausgeführt. Dieser SLRUF ist nicht gültig.
        Er wurden vier SLRUFe empfangen. Dieser SLRUF ist nicht gültig.
        SLRUF(%s): Frage(%s): Ergebnis (Wegen Auslösen eines Ereignisses abgebrochen.)
        SLRUF(%s): Frage(%s): Ergebnis (Abgebrochen.)
        SLRUF(%s): Frage(%s): Ergebnis (%s)
    */

    if (selection.empty())
    {
        ShowWarning(fmt::format("Custom menu for {} was provided an empty string.", PChar->name));
        return;
    }

    // Messages used to denote the player cancelled the GM tell manually..
    const std::vector<std::string> cancelMsgs = {
        // JP: GMTELL(%s):質問(%s):結果(キャンセル)
        "\x3A\x8C\x8B\x89\xCA\x28\x83\x4C\x83\x83\x83\x93\x83\x5A\x83\x8B\x29",

        // NA: GMTELL(%s): Question(%s): Result (Canceled.)
        "\x3A\x20\x52\x65\x73\x75\x6C\x74\x20\x28\x43\x61\x6E\x63\x65\x6C\x65\x64\x2E\x29",
    };

    // Messages used to denote the player cancelled the GM tell automatically due to an event or other conditions..
    const std::vector<std::string> eventCancelMsgs = {
        // JP: 現在イベント中です。このgmtellは無効です。
        "\x8C\xBB\x8D\xDD\x83\x43\x83\x78\x83\x93\x83\x67\x92\x86\x82\xC5\x82\xB7\x81\x42\x82\xB1\x82\xCC\x67\x6D\x74\x65\x6C\x6C\x82\xCD\x96\xB3\x8C\xF8\x82\xC5\x82\xB7\x81\x42",
        // JP: 現在4つのgmtellを受け付けています。このgmtellは無効です。
        "\x8C\xBB\x8D\xDD\x34\x82\xC2\x82\xCC\x67\x6D\x74\x65\x6C\x6C\x82\xF0\x8E\xF3\x82\xAF\x95\x74\x82\xAF\x82\xC4\x82\xA2\x82\xDC\x82\xB7\x81\x42\x82\xB1\x82\xCC\x67\x6D\x74\x65\x6C\x6C\x82\xCD\x96\xB3\x8C\xF8\x82\xC5\x82\xB7\x81\x42",
        // JP: GMTELL(%s):質問(%s):結果(イベントが起動したためキャンセル)
        "\x3A\x8C\x8B\x89\xCA\x28\x83\x43\x83\x78\x83\x93\x83\x67\x82\xAA\x8B\x4E\x93\xAE\x82\xB5\x82\xBD\x82\xBD\x82\xDF\x83\x4C\x83\x83\x83\x93\x83\x5A\x83\x8B\x29",

        // NA: Currently in an event. This GMTELL was invalidated.
        "\x43\x75\x72\x72\x65\x6E\x74\x6C\x79\x20\x69\x6E\x20\x61\x6E\x20\x65\x76\x65\x6E\x74\x2E\x20\x54\x68\x69\x73\x20\x47\x4D\x54\x45\x4C\x4C\x20\x77\x61\x73\x20\x69\x6E\x76\x61\x6C\x69\x64\x61\x74\x65\x64\x2E",
        // NA: Currently four GMTELL's have been received. This GMTELL was invalidated.
        "\x43\x75\x72\x72\x65\x6E\x74\x6C\x79\x20\x66\x6F\x75\x72\x20\x47\x4D\x54\x45\x4C\x4C\x27\x73\x20\x68\x61\x76\x65\x20\x62\x65\x65\x6E\x20\x72\x65\x63\x65\x69\x76\x65\x64\x2E\x20\x54\x68\x69\x73\x20\x47\x4D\x54\x45\x4C\x4C\x20\x77\x61\x73\x20\x69\x6E\x76\x61\x6C\x69\x64\x61\x74\x65\x64\x2E",
        // NA: GMTELL(%s): Question(%s): Result (Canceled due to event activation.)
        "\x3A\x20\x52\x65\x73\x75\x6C\x74\x20\x28\x43\x61\x6E\x63\x65\x6C\x65\x64\x20\x64\x75\x65\x20\x74\x6F\x20\x65\x76\x65\x6E\x74\x20\x61\x63\x74\x69\x76\x61\x74\x69\x6F\x6E\x2E\x29",
    };

    const auto wasCancelled = std::ranges::any_of(
        cancelMsgs,
        [&selection](const auto& s)
        {
            return selection.contains(s);
        });

    const auto wasCancelledEvent = std::ranges::any_of(
        eventCancelMsgs,
        [&selection](const auto& s)
        {
            return selection.contains(s);
        });

    const auto context = customMenuContext[PChar->id];

    if (wasCancelled || wasCancelledEvent)
    {
        auto onCancelled = context["onCancelled"];
        if (onCancelled.valid())
        {
            onCancelled(PChar, wasCancelledEvent);
        }
    }
    else
    {
        const std::string resultJp = "\x3A\x8C\x8B\x89\xCA\x28";
        const std::string resultNa = "\x3A\x20\x52\x65\x73\x75\x6C\x74\x20\x28";

        std::string result = selection.find(resultJp) != selection.npos ? selection.substr(selection.find(resultJp) + resultJp.size()) : "";
        if (result.empty())
        {
            result = selection.find(resultNa) != selection.npos ? selection.substr(selection.find(resultNa) + resultNa.size()) : "";
        }

        if (!result.empty())
        {
            result.pop_back();
        }

        for (const auto& entry : context["options"].get<sol::table>())
        {
            if (entry.second.get_type() == sol::type::table)
            {
                auto table = entry.second.as<sol::table>();
                auto name  = table[1].get<std::string>();
                auto func  = table[2].get<sol::function>();

                if (result.compare(name) == 0)
                {
                    auto result = func(PChar);
                    if (!result.valid())
                    {
                        sol::error err = result;
                        ShowError("Menu error: %s", err.what());
                        ReportErrorToPlayer(PChar, err.what());
                    }
                    break;
                }
            }
        }
    }

    auto onEnd = context["onEnd"];
    if (onEnd.valid())
    {
        onEnd(PChar);
    }

    customMenuContext.erase(PChar->id);
}

auto SendItemToDeliveryBox(const std::string& playerName, uint16 itemId, uint32 quantity, const std::string& senderText) -> SendToDBoxReturnCode
{
    uint32 playerID = charutils::getCharIdFromName(playerName);
    if (playerID == 0)
    {
        return SendToDBoxReturnCode::PLAYER_NOT_FOUND;
    }

    auto isGil = itemId == 65535;

    // Check to confirm that the item legitimately exists
    // exclude gil as gil does not have an item pointer
    auto* PItem = xi::items::lookup(itemId);
    if (PItem == nullptr && !isGil)
    {
        return SendToDBoxReturnCode::ITEM_NOT_FOUND;
    }

    // default stack size of gil
    uint32 stackSize = 999999999;
    // if not gil then get the actual stack size
    if (!isGil)
    {
        stackSize = PItem->getStackSize();
    }

    bool quantityMoreThanStackSize = quantity > stackSize;

    // limit the quantity to the stack size of the item
    quantity = std::clamp<uint32>(quantity, 1, stackSize);

    const bool success = db::transaction(
        [&]()
        {
            const auto rset = db::preparedStmt(
                "INSERT INTO delivery_box (charid, box, itemid, quantity, senderid, sender) VALUES (?, ?, ?, ?, ?, ?)",
                playerID,
                1,
                itemId,
                quantity,
                playerID,
                senderText.substr(0, 15));

            if (!rset)
            {
                throw std::runtime_error(fmt::format("Failed to insert item into delivery box for player: {} ({}), itemId: {}", playerName, playerID, itemId));
            }
        });
    if (!success)
    {
        return SendToDBoxReturnCode::QUERY_ERROR;
    }

    if (quantityMoreThanStackSize)
    {
        return SendToDBoxReturnCode::SUCCESS_LIMITED_TO_STACK_SIZE;
    }
    else
    {
        return SendToDBoxReturnCode::SUCCESS;
    }
}

auto GetItemIDByName(const std::string& name) -> uint16
{
    uint16 id   = 0;
    auto   rset = db::preparedStmt("SELECT itemid FROM item_basic WHERE name LIKE ? OR sortname LIKE ?", name, name);

    const uint16 rowCount = (rset && rset->rowsCount()) ? static_cast<uint16>(rset->rowsCount()) : 0U;

    if (rset && rowCount == 1) // Found a single result
    {
        while (rset->next())
        {
            id = rset->get<uint16>("itemid");
        }
    }
    else if (rset && rowCount > 1)
    {
        // 0xFFFF is gil, so we will always return a value less than that as a warning
        id = 0xFFFF - rowCount + 1;
    }

    return id;
}

auto GenerateDynamicEntity(CZone* PZone, CInstance* PInstance, sol::table table) -> CBaseEntity*
{
    CBaseEntity* PEntity = nullptr;
    if (table.get_or<uint8>("objtype", TYPE_NPC) == TYPE_NPC)
    {
        PEntity       = new CNpcEntity();
        PEntity->name = "DefaultName";
    }
    else
    {
        auto groupId     = table.get_or<uint32>("groupId", 0);
        auto groupZoneId = static_cast<xi::ZoneId>(table.get_or<uint32>("groupZoneId", 0));

        PEntity = mobutils::InstantiateDynamicMob(groupId, groupZoneId, PZone->GetID());
    }

    // This can happen if the Target's Zone ID is invalid.
    if (PEntity == nullptr)
    {
        ShowWarning("Failed to insert Dynamic Entity.");
        return nullptr;
    }

    // NOTE: Mob allegiance is the default for NPCs
    PEntity->allegiance = static_cast<xi::Allegiance>(table.get_or<uint8>("allegiance", xi::Allegiance::Mob));

    if (PInstance)
    {
        PInstance->AssignDynamicTargIDandLongID(PEntity);
        PEntity->PInstance = PInstance;
    }
    else
    {
        PZone->GetZoneEntities()->AssignDynamicTargIDandLongID(PEntity);
    }

    PEntity->loc.p.rotation = table.get_or<uint8>("rotation", 0);
    PEntity->loc.p.x        = table.get_or<float>("x", 0.01);
    PEntity->loc.p.y        = table.get_or<float>("y", 0.01);
    PEntity->loc.p.z        = table.get_or<float>("z", 0.01);
    PEntity->loc.p.moving   = 0;

    auto name = table.get_or<std::string>("name", "");
    if (name.empty())
    {
        ShowWarning("Trying to spawn dynamic entity without a name! (%s - %s)",
                    PEntity->getName(),
                    PZone->getName());

        // If the name hasn't been provided, use "DefaultName" for NPCs, and whatever comes from the mob_pool for Mobs
        name = PEntity->name;
    }

    auto lookupName = "DE_" + name;

    PEntity->name       = lookupName;
    PEntity->packetName = table.get_or<std::string>("packetName", name);

    PEntity->isRenamed = true;

    PEntity->m_bReleaseTargIDOnDisappear = table["releaseIdOnDisappear"].get_or(false);

    auto typeKey    = (PEntity->objtype == TYPE_NPC) ? "npcs" : "mobs";
    auto cacheEntry = lua[sol::create_if_nil]["xi"]["zones"][PZone->getName()][typeKey][lookupName];

    // Bind any functions that are passed in
    for (auto& [entryKey, entryValue] : table)
    {
        if (entryValue.get_type() == sol::type::function)
        {
            cacheEntry[entryKey] = entryValue.as<sol::function>();
        }
    }

    // Look must be set _before_ inserting the entity into the zone,
    // else equipped NPCs/Mobs will be invisible.
    if (table["look"].get_type() == sol::type::number)
    {
        PEntity->SetModelId(table.get<uint16>("look"));
    }
    else if (table["look"].get_type() == sol::type::string)
    {
        auto lookStr  = table.get<std::string>("look");
        PEntity->look = stringToLook(lookStr);
    }

    if (auto* PNpc = dynamic_cast<CNpcEntity*>(PEntity))
    {
        PNpc->namevis     = static_cast<xi::NameVis>(table.get_or<uint8>("namevis", 0));
        PNpc->status      = xi::Status::Normal;
        PNpc->name_prefix = 32;

        // TODO: Does this even work?
        PNpc->setWidescan(table.get_or<uint8>("widescan", 1));

        auto flags    = static_cast<xi::EntityFlags>(table.get_or<uint32>("entityFlags", 0));
        PNpc->m_flags = flags == xi::EntityFlags::None ? PNpc->m_flags : flags;

        // Ensure that the npc is triggerable if onTrigger is passed in
        auto onTrigger = table["onTrigger"].get_or<sol::function>(sol::lua_nil);
        if (onTrigger.valid())
        {
            PNpc->setTriggerable(true);
        }

        PZone->InsertNPC(PNpc);
    }
    else if (auto* PMob = dynamic_cast<CMobEntity*>(PEntity))
    {
        auto mixins = table["mixins"].get_or<sol::table>(sol::lua_nil);
        if (mixins.valid())
        {
            // Use the global function "applyMixins"
            auto result = lua["applyMixins"](PMob, mixins);
            if (!result.valid())
            {
                sol::error err = result;
                ShowError("applyMixins: %s: %s", PMob->name.c_str(), err.what());
            }
        }

        // Allow for overrides of defaults on TYPE_MOB
        // If no value is specified, mob_groups.sql values are used
        const auto minLevel = table["minLevel"].get_or<uint8>(0);
        if (minLevel > 0)
        {
            PMob->m_minLevel = minLevel;
        }
        else
        {
            // If there is no level set default to 255
            ShowError("luautils::GenerateDynamicEntity: No minLevel set for mob %s in zone %s. Defaulting to 255.", PMob->name.c_str(), PZone->getName().c_str());
            PMob->m_minLevel = 255;
        }

        const auto maxLevel = table["maxLevel"].get_or<uint8>(0);
        if (maxLevel > 0)
        {
            PMob->m_maxLevel = maxLevel;
        }
        else
        {
            // If there is no level set default to 255
            ShowError("luautils::GenerateDynamicEntity: No maxLevel set for mob %s in zone %s. Defaulting to 255.", PMob->name.c_str(), PZone->getName().c_str());
            PMob->m_maxLevel = 255;
        }

        const auto dropId = table["dropId"].get_or<uint16>(0);
        if (dropId > 0)
        {
            PMob->m_DropID = dropId;
        }

        const auto skillList = table["skillList"].get_or<uint16>(0);
        if (skillList > 0)
        {
            PMob->m_MobSkillList = skillList;
            PMob->setMobMod(xi::MobMod::SkillList, skillList);
        }

        const auto spellList = table["spellList"].get_or<uint16>(0);
        if (spellList > 0)
        {
            mobutils::SetSpellList(PMob, spellList);
        }

        const auto respawn = table["respawn"].get_or<uint32>(0);
        if (respawn > 0)
        {
            if (PMob->m_bReleaseTargIDOnDisappear)
            {
                ShowWarning("luautils::GenerateDynamicEntity: %s in zone %s asks for respawn but also releaseIdOnDisappear. It will not respawn.",
                            PMob->name.c_str(),
                            PZone->getName().c_str());
            }

            PMob->m_RespawnTime  = std::chrono::seconds(respawn);
            PMob->m_AllowRespawn = true;
        }
        else
        {
            PMob->m_AllowRespawn = false;
        }

        const auto spawnType = table["spawnType"].get_or<uint16>(0);
        if (spawnType > 0)
        {
            PMob->m_SpawnType = static_cast<xi::SpawnType>(spawnType);
        }

        const auto modelSize = table["modelSize"].get_or<uint8>(0);
        if (modelSize > 0)
        {
            PMob->modelSize = std::clamp<uint8>(modelSize, 0, 3);
        }

        const auto modelHitboxSize = table["modelHitboxSize"].get_or<float>(0);
        if (modelHitboxSize > 0)
        {
            PMob->modelHitboxSize = std::max(modelHitboxSize, 0.0f);
        }

        luautils::OnEntityLoad(PMob);

        luautils::OnMobInitialize(PMob);
        if (PInstance)
        {
            PInstance->FindPartyForMob(PMob);
        }
        else
        {
            PZone->FindPartyForMob(PMob);
        }
        luautils::ApplyMixins(PMob);
        luautils::ApplyZoneMixins(PMob);

        PMob->saveModifiers();
        PMob->saveMobModifiers();

        PMob->m_isAggroable = table["isAggroable"].get_or(false);

        PMob->spawnAnimation = table["specialSpawnAnimation"].get_or(false) ? xi::SpawnAnimation::Special : xi::SpawnAnimation::Normal;

        auto flags    = static_cast<xi::EntityFlags>(table.get_or<uint32>("entityFlags", 0));
        PMob->m_flags = flags == xi::EntityFlags::None ? PMob->m_flags : flags;

        // Ensure mobs get a function for onMobDeath
        auto onMobDeath = table["onMobDeath"].get<sol::function>();
        if (!onMobDeath.valid())
        {
            // TODO: Using an empty C++ lambda here wasn't working.
            // Figure out why and fix.
            cacheEntry["onMobDeath"] = lua.safe_script("return function() end");
        }

        PZone->InsertMOB(PMob);
    }

    PEntity->updatemask |= UPDATE_ALL_CHAR;

    return PEntity;
}

// The Ballista match the calendar puts on next, which is today's if today is a match day.
auto GetNextBallistaInfo() -> sol::table
{
    const auto& settings = conflictutils::GetNextBallistaSettings();

    auto info = lua.create_table();

    info["zoneId"]    = std::to_underlying(settings.zoneId);
    info["nation1"]   = toNation(settings.team1);
    info["nation2"]   = toNation(settings.team2);
    info["type"]      = std::to_underlying(settings.type);
    info["levelCap"]  = settings.levelCap;
    info["signupFee"] = settings.signupFee;
    info["startTime"] = settings.matchStart;

    return info;
}

// Fishing Contest utilities
auto GetFishingContest() -> sol::table
{
    sol::table table = lua.create_table();

    table["status"]     = fishingcontest::GetContestStatus();
    table["criteria"]   = fishingcontest::GetContestCriteria();
    table["measure"]    = fishingcontest::GetContestMeasure();
    table["fishid"]     = fishingcontest::GetContestFish();
    table["starttime"]  = fishingcontest::GetContestStartTime();
    table["changetime"] = fishingcontest::GetContestChangeTime();

    return table;
}

void InitNewFishingContest()
{
    // This function will destroy the current contest and start a new one
    fishingcontest::InitNewContest();
}

void SetContestParameters(uint16 fishId, uint8 measure, uint8 criteria)
{
    // Note: Validation of fish item id should be done in lua, since the fish table is also in lua
    fishingcontest::SetContestFish(fishId);
    fishingcontest::SetContestMeasure(static_cast<FISHING_CONTEST_MEASURE>(measure));
    fishingcontest::SetContestCriteria(static_cast<FISHING_CONTEST_CRITERIA>(criteria));
}

void ProgressFishingContest()
{
    // This function will get called every tick when automatic progression is enabled
    fishingcontest::ProgressContest();
}

void InitializeFishingContestSystem()
{
    // IMPORTANT: This should only be called on the Zone Init in Selbina
    // Do not run this from multiple server instances
    if (g_PZoneList[xi::ZoneId::Selbina] != nullptr)
    {
        fishingcontest::InitializeFishingContestSystem();
    }
    else
    {
        ShowWarning("Attempted to initialize fishing contest from outside of Selbina.");
    }
}

auto GetSynergyRecipeByID(uint32 id) -> sol::table
{
    auto maybeResult = synergyutils::GetSynergyRecipeByID(id);
    if (!maybeResult.has_value())
    {
        return sol::lua_nil;
    }
    const auto& result = *maybeResult;

    sol::table table = lua.create_table();

    table["id"]                    = result.id;
    table["primary_skill"]         = result.primary_skill;
    table["primary_rank"]          = result.primary_rank;
    table["secondary_skill"]       = result.secondary_skill;
    table["secondary_rank"]        = result.secondary_rank;
    table["tertiary_skill"]        = result.tertiary_skill;
    table["tertiary_rank"]         = result.tertiary_rank;
    table["cost_fire_fewell"]      = result.cost_fire_fewell;
    table["cost_ice_fewell"]       = result.cost_ice_fewell;
    table["cost_wind_fewell"]      = result.cost_wind_fewell;
    table["cost_earth_fewell"]     = result.cost_earth_fewell;
    table["cost_lightning_fewell"] = result.cost_lightning_fewell;
    table["cost_water_fewell"]     = result.cost_water_fewell;
    table["cost_light_fewell"]     = result.cost_light_fewell;
    table["cost_dark_fewell"]      = result.cost_dark_fewell;
    table["ingredient1"]           = result.ingredient1;
    table["ingredient2"]           = result.ingredient2;
    table["ingredient3"]           = result.ingredient3;
    table["ingredient4"]           = result.ingredient4;
    table["ingredient5"]           = result.ingredient5;
    table["ingredient6"]           = result.ingredient6;
    table["ingredient7"]           = result.ingredient7;
    table["ingredient8"]           = result.ingredient8;
    table["result"]                = result.result;
    table["resultHQ1"]             = result.resultHQ1;
    table["resultHQ2"]             = result.resultHQ2;
    table["resultHQ3"]             = result.resultHQ3;
    table["resultQty"]             = result.resultQty;
    table["resultHQ1Qty"]          = result.resultHQ1Qty;
    table["resultHQ2Qty"]          = result.resultHQ2Qty;
    table["resultHQ3Qty"]          = result.resultHQ3Qty;
    table["resultName"]            = result.resultName;

    return table;
}

auto GetSynergyRecipeByTrade(CLuaTradeContainer luaTradeContainer) -> sol::table
{
    auto tradeContainer = luaTradeContainer.GetTradeContainer();

    std::vector<uint16> itemIds;
    for (uint8 i = 0; i < 8; i++)
    {
        auto itemId = tradeContainer->getItemID(i);
        if (itemId == 0)
        {
            continue;
        }
        itemIds.push_back(itemId);
    }

    // We will sort now, because we want to insert zeroes at the end of the vector for lookup
    std::ranges::sort(itemIds);

    // We will still need to fill out the call to GetSynergyRecipeByIngredients
    // with zeroes for empty slots.
    while (itemIds.size() < 8)
    {
        itemIds.push_back(0);
    }

    auto maybeResult = synergyutils::GetSynergyRecipeByIngredients(
        itemIds[0], itemIds[1], itemIds[2], itemIds[3], itemIds[4], itemIds[5], itemIds[6], itemIds[7]);
    if (!maybeResult.has_value())
    {
        return sol::lua_nil;
    }
    const auto& result = *maybeResult;

    sol::table table = lua.create_table();

    table["id"]                    = result.id;
    table["primary_skill"]         = result.primary_skill;
    table["primary_rank"]          = result.primary_rank;
    table["secondary_skill"]       = result.secondary_skill;
    table["secondary_rank"]        = result.secondary_rank;
    table["tertiary_skill"]        = result.tertiary_skill;
    table["tertiary_rank"]         = result.tertiary_rank;
    table["cost_fire_fewell"]      = result.cost_fire_fewell;
    table["cost_ice_fewell"]       = result.cost_ice_fewell;
    table["cost_wind_fewell"]      = result.cost_wind_fewell;
    table["cost_earth_fewell"]     = result.cost_earth_fewell;
    table["cost_lightning_fewell"] = result.cost_lightning_fewell;
    table["cost_water_fewell"]     = result.cost_water_fewell;
    table["cost_light_fewell"]     = result.cost_light_fewell;
    table["cost_dark_fewell"]      = result.cost_dark_fewell;
    table["ingredient1"]           = result.ingredient1;
    table["ingredient2"]           = result.ingredient2;
    table["ingredient3"]           = result.ingredient3;
    table["ingredient4"]           = result.ingredient4;
    table["ingredient5"]           = result.ingredient5;
    table["ingredient6"]           = result.ingredient6;
    table["ingredient7"]           = result.ingredient7;
    table["ingredient8"]           = result.ingredient8;
    table["result"]                = result.result;
    table["resultHQ1"]             = result.resultHQ1;
    table["resultHQ2"]             = result.resultHQ2;
    table["resultHQ3"]             = result.resultHQ3;
    table["resultQty"]             = result.resultQty;
    table["resultHQ1Qty"]          = result.resultHQ1Qty;
    table["resultHQ2Qty"]          = result.resultHQ2Qty;
    table["resultHQ3Qty"]          = result.resultHQ3Qty;
    table["resultName"]            = result.resultName;

    return table;
}

}; // namespace luautils
