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

#include "packets/s2c/0x057_weather.h"

namespace
{

// Weather set by a GM has no roll, so it uses the shortest fade of most retail zones.
constexpr uint16 kManualWeatherFade = 6;

} // namespace

// TODO:
// It is necessary to divide the CZone class into basic and heirs. Already painted: Standard, Resident, Instance and Dynamis
// Each of these zones has special behavior

#include "zone/zone.h"

#include "common/logging.h"
#include "common/settings.h"
#include "common/timer.h"
#include "common/utils.h"
#include "common/vana_time.h"

#include <algorithm>

#include "battlefield.h"
#include "enums/loot_recast.h"
#include "ipc_client.h"
#include "latent_effect_container.h"
#include "map_engine.h"
#include "monstrosity.h"
#include "nominate_manager.h"
#include "party.h"
#include "recast_container.h"
#include "spawn_handler.h"
#include "status_effect_container.h"
#include "treasure_pool.h"
#include "zone/entities.h"

#include "entities/npc_entity.h"
#include "entities/pet_entity.h"

#include "lua/luautils.h"

#include "utils/battleutils.h"
#include "utils/charutils.h"
#include "utils/moduleutils.h"

CZone::CZone(Scheduler& scheduler, MapConfig config, const xi::ZoneId ZoneID, const std::optional<xi::data::ZoneSettings>& settings)
: scheduler_(scheduler)
, config_(config)
, root_(scheduler, config, ZoneID, settings)
, m_zoneEntities(new CZoneEntities(scheduler_, config_, this))
, m_zoneMusic(root_.music())
, m_CampaignHandler(new CCampaignHandler(this))
{
    TracyZoneScoped;

    m_spawnHandler   = std::make_unique<SpawnHandler>(this);
    nominateManager_ = std::make_unique<NominateManager>(*this);

    if (m_CampaignHandler->m_PZone == nullptr)
    {
        destroy(m_CampaignHandler);
    }

    if (root_.hasBattlefields())
    {
        m_BattlefieldHandler = new CBattlefieldHandler(this);
    }

    if (CanUseMisc(xi::ZoneMisc::Treasure))
    {
        m_TreasurePool = new CTreasurePool(TreasurePoolType::Zone);
    }
}

CZone::~CZone()
{
    TracyZoneScoped;

    destroy(m_TreasurePool);
    destroy(m_zoneEntities);
    destroy(m_BattlefieldHandler);

    if (m_CampaignHandler)
    {
        destroy(m_CampaignHandler);
    }

    m_triggerAreaList.clear();
}

auto CZone::root() -> ZoneRoot&
{
    return root_;
}

auto CZone::GetID() const -> xi::ZoneId
{
    return root_.GetID();
}

auto CZone::GetTypeMask() const -> xi::ZoneType
{
    return root_.GetTypeMask();
}

auto CZone::GetRegionID() const -> xi::Region
{
    return root_.GetRegionID();
}

auto CZone::GetContinentID() const -> xi::Continent
{
    return root_.GetContinentID();
}

auto CZone::getLevelRestriction() const -> uint8
{
    return root_.getLevelRestriction();
}

auto CZone::GetIP() const -> uint32
{
    return root_.GetIP();
}

auto CZone::GetPort() const -> uint16
{
    return root_.GetPort();
}

auto CZone::GetTax() const -> uint16
{
    return root_.GetTax();
}

auto CZone::weather() -> WeatherContainer&
{
    return weather_;
}

auto CZone::weather() const -> const WeatherContainer&
{
    return weather_;
}

auto CZone::weatherPool() const -> xi::WeatherPool
{
    return root_.weatherPool();
}

auto CZone::spawnHandler() const -> SpawnHandler&
{
    return *m_spawnHandler;
}

auto CZone::nominateManager() const -> NominateManager&
{
    return *nominateManager_;
}

auto CZone::campaignHandler() const -> CCampaignHandler*
{
    return m_CampaignHandler;
}

auto CZone::battlefieldHandler() const -> CBattlefieldHandler*
{
    return m_BattlefieldHandler;
}

auto CZone::getName() const -> const std::string&
{
    return root_.getName();
}

auto CZone::GetSoloBattleMusic() const -> uint16
{
    return m_zoneMusic.m_bSongS;
}

auto CZone::GetPartyBattleMusic() const -> uint16
{
    return m_zoneMusic.m_bSongM;
}

auto CZone::GetBackgroundMusicDay() const -> uint16
{
    return m_zoneMusic.m_songDay;
}

auto CZone::GetBackgroundMusicNight() const -> uint16
{
    return m_zoneMusic.m_songNight;
}

void CZone::SetSoloBattleMusic(uint16 music)
{
    m_zoneMusic.m_bSongS = music;
}

void CZone::SetPartyBattleMusic(uint16 music)
{
    m_zoneMusic.m_bSongM = music;
}

void CZone::SetBackgroundMusicDay(uint16 music)
{
    m_zoneMusic.m_songDay = music;
}

void CZone::SetBackgroundMusicNight(uint16 music)
{
    m_zoneMusic.m_songNight = music;
}

/**
 * Queries for entities (mobs or npcs) which name match the given pattern.
 *
 * @param pattern The pattern used to match the entity name. We use % as wildcard for consistency
 * with other methods that perform pattern matching.
 * E.g: %anto% matches Shantotto and Canto-anto
 */
auto CZone::queryEntitiesByName(const std::string& pattern) -> const QueryByNameResult_t&
{
    TracyZoneScoped;

    // Always ignore cache for queries explicitly looking for dynamic entities
    // TODO: make this memoization work for dynamic entities somehow?
    if (!pattern.starts_with("DE_"))
    {
        // Use memoization since lookups are typically for the same mob names
        auto result = m_queryByNameResults.find(pattern);
        if (result != m_queryByNameResults.end())
        {
            return result->second;
        }
    }

    std::vector<CBaseEntity*> entities;

    // TODO: Make work for instances
    ForEachNpc(
        [&](CNpcEntity* PNpc)
        {
            if (matches(PNpc->getName(), pattern))
            {
                entities.emplace_back(PNpc);
            }
        });

    ForEachMob(
        [&](CMobEntity* PMob)
        {
            if (matches(PMob->getName(), pattern))
            {
                entities.emplace_back(PMob);
            }
        });

    m_queryByNameResults[pattern] = std::move(entities);
    return m_queryByNameResults[pattern];
}

auto CZone::GetLocalVar(const char* var) -> uint32
{
    return localVars_[var];
}

auto CZone::GetLocalVars() -> HashMap<std::string, uint32>&
{
    return localVars_;
}

void CZone::SetLocalVar(const char* var, uint32 val)
{
    localVars_[var] = val;
}

void CZone::ResetLocalVars()
{
    localVars_.clear();
}

auto CZone::CanUseMisc(xi::ZoneMisc misc) const -> bool
{
    return root_.CanUseMisc(misc);
}

auto CZone::GetZoneLine(uint32 zoneLineID) -> zoneLine_t*
{
    return root_.GetZoneLine(zoneLineID);
}

auto CZone::navMesh() const -> NavMesh*
{
    return root_.navMesh();
}

auto CZone::xiMesh() const -> XiMesh*
{
    return root_.xiMesh();
}

auto CZone::roamRegion(const std::string& name) const -> const RoamRegion*
{
    return root_.roamRegion(name);
}

void CZone::InsertMOB(CBaseEntity* PMob)
{
    m_zoneEntities->InsertMOB(PMob);
}

void CZone::InsertNPC(CBaseEntity* PNpc)
{
    m_zoneEntities->InsertNPC(PNpc);
}

void CZone::InsertPET(CBaseEntity* PPet)
{
    m_zoneEntities->InsertPET(PPet);
}

void CZone::InsertTRUST(CBaseEntity* PTrust)
{
    m_zoneEntities->InsertTRUST(PTrust);
}

void CZone::InsertTriggerArea(std::unique_ptr<ITriggerArea>&& triggerArea)
{
    if (triggerArea != nullptr)
    {
        m_triggerAreaList.emplace_back(std::move(triggerArea));
    }
}

auto CZone::isPointInTriggerArea(const uint32 triggerAreaId, const float x, const float y, const float z) const -> bool
{
    return std::ranges::any_of(m_triggerAreaList,
                               [&](const auto& triggerArea)
                               {
                                   return triggerArea->getTriggerAreaID() == triggerAreaId && triggerArea->isPointInside(x, y, z);
                               });
}

/************************************************************************
 *                                                                       *
 *  We are looking for a monster for a party. For monsters grouped       *
 *  together, mutual aid (link) system is used                           *
 *                                                                       *
 ************************************************************************/

void CZone::FindPartyForMob(CBaseEntity* PEntity)
{
    TracyZoneScoped;

    m_zoneEntities->FindPartyForMob(PEntity);
}

void CZone::onEntityMoved(CBaseEntity* PEntity)
{
    m_zoneEntities->onEntityMoved(PEntity);
}

void CZone::TransportDepart(const uint16 boundary, const xi::ZoneId prevZoneId, const std::string_view transport)
{
    m_zoneEntities->TransportDepart(boundary, prevZoneId, transport);
}

void CZone::DisembarkAll(const std::string_view transport)
{
    m_zoneEntities->DisembarkAll(transport);
}

void CZone::updateCharLevelRestriction(CCharEntity* PChar)
{
    TracyZoneScoped;

    if (PChar->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::LevelRestriction))
    {
        // If the level restriction is already the same then no need to change it
        CStatusEffect* statusEffect = PChar->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::LevelRestriction);
        if (statusEffect == nullptr || statusEffect->GetPower() == getLevelRestriction())
        {
            return;
        }

        PChar->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::LevelRestriction);
    }

    if (getLevelRestriction() != 0)
    {
        // remove buffs in level cap zones as well (such as riverne sites)
        PChar->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Dispelable, EffectNotice::Silent);
        PChar->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Erasable, EffectNotice::Silent);
        PChar->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Attack, EffectNotice::Silent);
        PChar->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::OnZone, EffectNotice::Silent);
        PChar->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Song, EffectNotice::Silent);
        PChar->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Roll, EffectNotice::Silent);
        PChar->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::SynthSupport, EffectNotice::Silent);
        PChar->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Bloodpact, EffectNotice::Silent);
        PChar->StatusEffectContainer->DelStatusEffectSilent(xi::StatusEffect::Reraise);
        PChar->StatusEffectContainer->AddStatusEffect(xi::StatusEffect::LevelRestriction, static_cast<uint16>(xi::StatusEffect::LevelRestriction), getLevelRestriction(), 0s, 0s);
    }
}

void CZone::SetWeather(const xi::Weather weather)
{
    TracyZoneScoped;

    if (!magic_enum::enum_contains<xi::Weather>(weather))
    {
        ShowWarningFmt("Weather value ({}) invalid.", static_cast<uint16_t>(weather));
        return;
    }

    if (weather_.current() == weather)
    {
        return;
    }

    applyWeather({
        .startMinute = xi::weather::cycleMinute(earth_time::now()),
        .weather     = weather,
        .fade        = kManualWeatherFade,
    });
}

void CZone::applyWeather(const xi::weather::WeatherChange& change)
{
    m_zoneEntities->WeatherChange(change.weather);
    weather_.set(change);
    m_zoneEntities->PushPacket(nullptr, CHAR_INZONE, std::make_unique<GP_SERV_COMMAND_WEATHER>(change.startMinute, change.weather, change.fade));
}

void CZone::StartWeather(const xi::weather::WeatherSchedule& schedule)
{
    TracyZoneScoped;

    const auto minute = xi::weather::cycleMinute(earth_time::now());
    weather_.set(schedule.before(minute));
    applyWeather(schedule.at(minute));
    luautils::OnZoneWeatherChange(GetID(), weather_.current());

    scheduler_.postToMainThread(followWeather(schedule));
}

auto CZone::followWeather(const xi::weather::WeatherSchedule& schedule) -> Task<void>
{
    while (!scheduler_.closeRequested())
    {
        co_await scheduler_.yieldFor(schedule.untilNext(earth_time::now()));

        const auto& change = schedule.at(xi::weather::cycleMinute(earth_time::now()));
        if (change != weather_.latest())
        {
            applyWeather(change);
            luautils::OnZoneWeatherChange(GetID(), change.weather);
        }
    }
}

/************************************************************************
 *                                                                       *
 *  Remove a character from the zone.                                     *
 *                                                                       *
 ************************************************************************/

void CZone::DecreaseZoneCounter(CCharEntity* PChar)
{
    TracyZoneScoped;

    m_zoneEntities->DecreaseZoneCounter(PChar);

    if (!m_zoneEntities->CharListEmpty())
    {
        m_zoneEntities->DespawnPC(PChar);
    }

    CharZoneOut(PChar);
}

/************************************************************************
 *                                                                       *
 *  Add a character to the zone.                                         *
 *  Be sure to check the number of characters in the zone.               *
 *  The maximum number of characters in one zone is 768                  *
 *                                                                       *
 ************************************************************************/

void CZone::IncreaseZoneCounter(CCharEntity* PChar)
{
    TracyZoneScoped;

    if (PChar == nullptr || PChar->loc.zone != nullptr || PChar->PTreasurePool != nullptr)
    {
        ShowWarning("CZone::IncreaseZoneCounter() - PChar is null, or Player zone or Treasure Pools is not null.");
        return;
    }

    PChar->targid = m_zoneEntities->GetNewCharTargID();

    if (PChar->targid >= 0x700)
    {
        ShowError("CZone::InsertChar : targid is high (03hX), update packets will be ignored", PChar->targid);
        return;
    }

    m_zoneEntities->InsertPC(PChar);

    PChar->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::OnZonePathos, EffectNotice::Silent);

    CharZoneIn(PChar);
}

void CZone::SpawnMOBs(CCharEntity* PChar)
{
    m_zoneEntities->SpawnMOBs(PChar);
}

void CZone::SpawnPETs(CCharEntity* PChar)
{
    m_zoneEntities->SpawnPETs(PChar);
}

void CZone::SpawnTRUSTs(CCharEntity* PChar)
{
    m_zoneEntities->SpawnTRUSTs(PChar);
}

void CZone::SpawnNPCs(CCharEntity* PChar)
{
    m_zoneEntities->SpawnNPCs(PChar);
}

void CZone::SpawnPCs(CCharEntity* PChar)
{
    m_zoneEntities->SpawnPCs(PChar);
}

void CZone::SpawnConditionalNPCs(CCharEntity* PChar)
{
    m_zoneEntities->SpawnConditionalNPCs(PChar);
}

void CZone::SpawnTransport(CCharEntity* PChar)
{
    m_zoneEntities->SpawnTransport(PChar);
}

auto CZone::GetEntity(uint16 targid, uint8 filter) -> CBaseEntity*
{
    return m_zoneEntities->GetEntity(targid, filter);
}

/************************************************************************
 *                                                                       *
 *  Process the world's adjustments to time of day changing              *
 *                                                                       *
 ************************************************************************/

void CZone::TOTDChange(vanadiel_time::TOTD TOTD)
{
    TracyZoneScoped;

    luautils::OnTOTDChange(GetID(), TOTD);
}

void CZone::SavePlayTime()
{
    TracyZoneScoped;

    m_zoneEntities->SavePlayTime();
}

auto CZone::GetCharByName(const std::string& name) -> CCharEntity*
{
    return m_zoneEntities->GetCharByName(name);
}

auto CZone::GetCharByID(uint32 id) -> CCharEntity*
{
    return m_zoneEntities->GetCharByID(id);
}

void CZone::PushPacket(CBaseEntity* PEntity, GLOBAL_MESSAGE_TYPE message_type, const std::unique_ptr<CBasicPacket>& packet)
{
    TracyZoneScopedN("CZone::PushPacket");

    m_zoneEntities->PushPacket(PEntity, message_type, packet);
}

void CZone::UpdateEntityPacket(CBaseEntity* PEntity, ENTITYUPDATE type, uint8 updatemask, bool alwaysInclude)
{
    TracyZoneScopedN("CZone::UpdateEntityPacket");

    m_zoneEntities->UpdateEntityPacket(PEntity, type, updatemask, alwaysInclude);
}

void CZone::WideScan(CCharEntity* PChar, uint16 radius)
{
    TracyZoneScoped;

    m_zoneEntities->WideScan(PChar, radius);
}

/************************************************************************
 *                                                                       *
 *  Characters should be processed last when processing activity and     *
 *  status effects of entities in the zone.                              *
 *                                                                       *
 ************************************************************************/

auto CZone::ZoneServer(timer::time_point tick) -> Task<void>
{
    TracyZoneScopedN("CZone::ZoneServer");

    co_await m_zoneEntities->ZoneServer(tick);

    if (m_BattlefieldHandler != nullptr)
    {
        m_BattlefieldHandler->HandleBattlefields(tick);
    }

    co_return;
}

void CZone::ForEachChar(FnRef<void(CCharEntity*)> func)
{
    TracyZoneScoped;

    m_zoneEntities->ForEachChar(func);
}

void CZone::ForEachCharInstance(CBaseEntity* PEntity, FnRef<void(CCharEntity*)> func)
{
    TracyZoneScoped;

    ForEachChar(func);
}

void CZone::ForEachMob(FnRef<void(CMobEntity*)> func)
{
    TracyZoneScoped;

    m_zoneEntities->ForEachMob(func);
}

void CZone::ForEachMobInstance(CBaseEntity* PEntity, FnRef<void(CMobEntity*)> func)
{
    TracyZoneScoped;

    ForEachMob(func);
}

void CZone::ForEachNpc(FnRef<void(CNpcEntity*)> func)
{
    TracyZoneScoped;

    m_zoneEntities->ForEachNpc(func);
}

void CZone::ForEachNpcInstance(CBaseEntity* PEntity, FnRef<void(CNpcEntity*)> func)
{
    TracyZoneScoped;

    ForEachNpc(func);
}

void CZone::ForEachTrust(FnRef<void(CTrustEntity*)> func)
{
    TracyZoneScoped;

    m_zoneEntities->ForEachTrust(func);
}

void CZone::ForEachTrustInstance(CBaseEntity* PEntity, FnRef<void(CTrustEntity*)> func)
{
    TracyZoneScoped;

    ForEachTrust(func);
}

void CZone::ForEachPet(FnRef<void(CPetEntity*)> func)
{
    TracyZoneScoped;

    m_zoneEntities->ForEachPet(func);
}

void CZone::ForEachPetInstance(CBaseEntity* PEntity, FnRef<void(CPetEntity*)> func)
{
    TracyZoneScoped;

    ForEachPet(func);
}

void CZone::createZoneTimers()
{
    TracyZoneScoped;

    // The first interval run is jittered, so spawn condition-based mobs now instead of up to an interval late.
    spawnHandler().Tick(timer::now());

    // We'll manually tick while testing, don't install the timers.
    if (config_.isTestServer)
    {
        return;
    }

    spawnHandlerTimerToken_ = scheduler_.intervalOnMainThread(
        kSpawnHandlerInterval,
        [this]() -> Task<void>
        {
            this->spawnHandler().Tick(timer::now());
            co_return;
        });

    zoneTimerToken_ = scheduler_.intervalOnMainThread(
        kLogicUpdateInterval,
        [this]() -> Task<void>
        {
            co_await this->ZoneServer(timer::now());
        });

    zoneTimerTriggerAreasToken_ = scheduler_.intervalOnMainThread(
        kTriggerAreaInterval,
        [this]() -> Task<void>
        {
            co_await this->CheckTriggerAreas();
        });
}

void CZone::CharZoneIn(CCharEntity* PChar)
{
    TracyZoneScoped;

    PChar->loc.zone        = this;
    PChar->loc.destination = xi::ZoneId::Unknown;
    PChar->clearTriggerAreas();

    if (PChar->isMounted() && !CanUseMisc(xi::ZoneMisc::Mount))
    {
        PChar->animation = xi::Animation::None;
        PChar->StatusEffectContainer->DelStatusEffectSilent(xi::StatusEffect::Mounted);
    }

    if (PChar->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Costume))
    {
        PChar->StatusEffectContainer->DelStatusEffectSilent(xi::StatusEffect::Costume);
    }

    if (PChar->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Illusion))
    {
        PChar->StatusEffectContainer->DelStatusEffectSilent(xi::StatusEffect::Illusion);
    }

    PChar->ReloadPartyInc();

    // Zone-wide treasure pool takes precendence over all others
    if (m_TreasurePool && m_TreasurePool->getPoolType() == TreasurePoolType::Zone)
    {
        PChar->PTreasurePool = m_TreasurePool;
        PChar->PTreasurePool->addMember(PChar);
    }
    else
    {
        if (PChar->PParty)
        {
            PChar->PParty->ReloadTreasurePool(PChar);
        }
        else
        {
            PChar->PTreasurePool = new CTreasurePool(TreasurePoolType::Solo);
            PChar->PTreasurePool->addMember(PChar);
        }
    }

    if (!((GetTypeMask() & xi::ZoneType::Instanced) != xi::ZoneType::Unknown))
    {
        charutils::ClearTempItems(PChar);
        PChar->PInstance = nullptr;
    }

    if (m_BattlefieldHandler)
    {
        // Zoning out drops the clearance effect, a player still registered in an open battlefield here gets it back
        m_BattlefieldHandler->RestoreClearance(PChar);

        auto* PBattlefield = m_BattlefieldHandler->GetBattlefield(PChar, true);
        if (PBattlefield != nullptr && PChar->StatusEffectContainer->HasStatusEffectByFlag(xi::StatusEffectFlag::Confrontation))
        {
            const bool entered = CBattlefield::hasPlayerEntered(PChar);

            // Retail closes the fight once its last player has logged out
            if (entered && !PBattlefield->IsOccupied() && PBattlefield->GetStatus() < BATTLEFIELD_STATUS_WON)
            {
                PBattlefield->RemoveRegistration(PChar);
                PBattlefield->CanCleanup(true);
                m_BattlefieldHandler->addOrphanedPlayer(PChar);
            }
            else
            {
                PBattlefield->InsertEntity(PChar, entered);
            }
        }
        else if (PChar->StatusEffectContainer->HasStatusEffectByFlag(xi::StatusEffectFlag::Confrontation))
        {
            // Player is in a zone with a battlefield but they are not part of one.
            if (CBattlefield::hasPlayerEntered(PChar))
            {
                // If inside of the battlefield arena then kick them out
                // Battlefield and level restriction effects will be removed once fully kicked.
                m_BattlefieldHandler->addOrphanedPlayer(PChar);
            }
            else
            {
                // Is not inside of a battlefield arena so remove the battlefield effect
                PChar->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Confrontation, EffectNotice::Silent);
                updateCharLevelRestriction(PChar);
                if (PChar->PPet)
                {
                    PChar->PPet->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Confrontation, EffectNotice::Silent);
                }
            }
        }
    }
    else if (PChar->StatusEffectContainer->HasStatusEffectByFlag(xi::StatusEffectFlag::Confrontation))
    {
        // Player is zoning into a zone that does not have a battlefield but the player has a confrontation effect - remove it
        PChar->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Confrontation, EffectNotice::Silent);
        if (PChar->PPet)
        {
            PChar->PPet->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Confrontation, EffectNotice::Silent);
        }
    }
    else if (PChar->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::LevelSync))
    {
        // Logging in with no party and a level sync status = bad.
        if (!PChar->PParty)
        {
            PChar->StatusEffectContainer->DelStatusEffectSilent(xi::StatusEffect::LevelSync);
            PChar->StatusEffectContainer->DelStatusEffectSilent(xi::StatusEffect::LevelRestriction);
        }
    }

    // Mark current zone as visited
    const auto visitedZone = static_cast<uint16>(PChar->getZone());
    PChar->m_ZonesVisitedList[visitedZone >> 3] |= (1 << (visitedZone % 8));

    monstrosity::HandleZoneIn(PChar);

    PChar->PLatentEffectContainer->CheckLatentsZone();

    charutils::ReadHistory(PChar);

    // Restore seal recast timer if enabled
    if (settings::get<bool>("main.PERSIST_SEAL_TIMERS"))
    {
        auto expirationTimestamp = static_cast<uint32>(PChar->getCharVar("SealTimerExpiry"));
        if (expirationTimestamp > 0)
        {
            auto currentTimestamp = earth_time::timestamp();
            if (expirationTimestamp > currentTimestamp)
            {
                auto remainingSeconds = expirationTimestamp - currentTimestamp;
                // Sanity check: seal timer should never exceed 5 minutes (300 seconds)
                if (remainingSeconds <= 300)
                {
                    PChar->PRecastContainer->AddLootRecast(LootRecastID::Seal, std::chrono::seconds(remainingSeconds));
                }
            }

            // Ensure var is wiped after zone in
            PChar->setCharVar("SealTimerExpiry", 0);
        }
    }

    moduleutils::OnCharZoneIn(PChar);
}

void CZone::CharZoneOut(CCharEntity* PChar)
{
    TracyZoneScoped;

    for (const auto& triggerArea : m_triggerAreaList)
    {
        if (PChar->isInTriggerArea(triggerArea->getTriggerAreaID()))
        {
            luautils::OnTriggerAreaLeave(PChar, triggerArea);
            break;
        }
    }

    // Save seal recast timer if enabled
    if (settings::get<bool>("main.PERSIST_SEAL_TIMERS"))
    {
        auto* recast = PChar->PRecastContainer->GetLootRecast(LootRecastID::Seal);
        if (recast && recast->RecastTime > 0s)
        {
            auto remaining = (recast->TimeStamp + recast->RecastTime) - timer::now();
            // Don't save if it will expire during zoning process
            if (remaining > 10s)
            {
                auto remainingSeconds    = std::chrono::duration_cast<std::chrono::seconds>(remaining).count();
                auto expirationTimestamp = earth_time::timestamp() + static_cast<uint32>(remainingSeconds);
                PChar->setCharVar("SealTimerExpiry", static_cast<int32>(expirationTimestamp));
            }
        }
    }

    moduleutils::OnCharZoneOut(PChar);
    luautils::OnZoneOut(PChar);

    if (PChar->m_LevelRestriction != 0)
    {
        if (PChar->PParty)
        {
            if (PChar->PParty->GetSyncTarget() == PChar || PChar->PParty->GetLeader() == PChar)
            {
                PChar->PParty->SetSyncTarget("", MsgStd::LevelSyncDeactivateLeftArea);
            }
            if (PChar->PParty->GetSyncTarget() != nullptr)
            {
                const auto count = static_cast<uint8>(std::ranges::count_if(PChar->PParty->members,
                                                                            [&](const auto* member)
                                                                            {
                                                                                return member != PChar && member->getZone() == PChar->PParty->GetSyncTarget()->getZone();
                                                                            }));
                if (count < 2) // 3, because one is zoning out - thus at least 2 will be left
                {
                    PChar->PParty->SetSyncTarget("", MsgStd::LevelSyncRemoveTooFewMembers);
                }
            }
        }
        PChar->StatusEffectContainer->DelStatusEffectSilent(xi::StatusEffect::LevelSync);
        PChar->StatusEffectContainer->DelStatusEffectSilent(xi::StatusEffect::LevelRestriction);
    }

    if (PChar->PTreasurePool != nullptr) // TODO: Condition for eliminating problems with MobHouse, we need to solve it once and for all!
    {
        PChar->PTreasurePool->delMember(PChar);
    }

    // If zone-wide treasure pool but no players in zone then destroy current pool and create new pool
    // this prevents loot from staying in zone pool after the last player leaves the zone
    if (m_TreasurePool && m_TreasurePool->getPoolType() == TreasurePoolType::Zone && m_zoneEntities->CharListEmpty())
    {
        destroy(m_TreasurePool);
        m_TreasurePool = new CTreasurePool(TreasurePoolType::Zone);
    }

    PChar->loc.zone = nullptr;

    if (PChar->status == xi::Status::Shutdown)
    {
        PChar->loc.destination = GetID();
    }
    else
    {
        PChar->loc.prevzone = GetID();
    }

    charutils::WriteHistory(PChar);
}

auto CZone::GetZoneEntities() -> CZoneEntities*
{
    return m_zoneEntities;
}

auto CZone::CheckTriggerAreas() -> Task<void>
{
    TracyZoneScoped;

    ForEachChar(
        [&](CCharEntity* PChar)
        {
            // TODO: When we start to use octrees or spatial hashing to split up zones,
            //     : use them here to make the search domain smaller.

            // Do not enter trigger areas while loading in. Set in xi.player.onGameIn
            if (PChar->GetLocalVar("ZoningIn") > 0)
            {
                return;
            }

            for (const auto& triggerArea : m_triggerAreaList)
            {
                const auto triggerAreaID = triggerArea->getTriggerAreaID();
                if (triggerArea->isPointInside(PChar->loc.p))
                {
                    if (!PChar->isInTriggerArea(triggerAreaID))
                    {
                        // Add the TriggerArea to the players cache of current TriggerAreas
                        PChar->onTriggerAreaEnter(triggerAreaID);
                        luautils::OnTriggerAreaEnter(PChar, triggerArea);
                    }
                }
                else if (PChar->isInTriggerArea(triggerAreaID))
                {
                    // Remove the TriggerArea from the players cache of current TriggerAreas
                    PChar->onTriggerAreaLeave(triggerAreaID);
                    luautils::OnTriggerAreaLeave(PChar, triggerArea);
                }
            }
        });

    co_return;
}
