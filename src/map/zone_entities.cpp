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

#include "zone_entities.h"

#include "common/logging_context.h"
#include "data/enums/detects.h"
#include "data/enums/mob_mod.h"
#include "enmity_container.h"
#include "instance.h"
#include "latent_effect_container.h"
#include "map_session.h"
#include "party.h"
#include "recast_container.h"
#include "spawn_handler.h"
#include "status_effect_container.h"
#include "trade_container.h"
#include "treasure_pool.h"

#include "common/utils.h"

#include <common/types/hash_map.h>
#include <common/types/heap.h>

#include <algorithm>
#include <array>
#include <tuple>

#include "ai/ai_container.h"
#include "ai/controllers/mob_controller.h"

#include "entities/mob_entity.h"
#include "entities/npc_entity.h"
#include "entities/trust_entity.h"

#include "packets/char_sync.h"
#include "packets/entity_update.h"
#include "packets/s2c/0x0f4_tracking_list.h"
#include "packets/s2c/0x0f6_tracking_state.h"

#include "lua/luautils.h"

#include "battlefield.h"
#include "data/enums/weather.h"
#include "items/transactions/synth.h"
#include "lua/lua_base_entity.h"
#include "packets/s2c/0x05f_music.h"
#include "utils/battleutils.h"
#include "utils/charutils.h"
#include "utils/fishingutils.h"
#include "utils/moduleutils.h"
#include "utils/petutils.h"
#include "utils/synthutils.h"
#include "utils/zoneutils.h"

#include <map/ximesh/ximesh.h>

namespace
{

constexpr auto DYNAMIC_ENTITY_TARGID_RANGE_START      = 0x700;
constexpr auto DYNAMIC_ENTITY_TARGID_RANGE_MAX        = 0x8FF;
constexpr auto ENTITY_RENDER_DISTANCE                 = 50.0f;
constexpr auto ENTITY_VERTICAL_RENDER_DISTANCE        = 20.0f;
constexpr auto VERTICAL_RENDER_DISTANCE_OFFSET        = 0.5f;
constexpr auto CHARACTER_SYNC_DISTANCE                = 45.0f;
constexpr auto CHARACTER_DESPAWN_DISTANCE             = 50.0f;
constexpr auto CHARACTER_SWAP_MAX                     = 5U;
constexpr auto CHARACTER_SYNC_LIMIT_MAX               = 32U;
constexpr auto CHARACTER_SYNC_DISTANCE_SWAP_THRESHOLD = 30U;
constexpr auto CHARACTER_SYNC_PARTY_SIGNIFICANCE      = 100000U;
constexpr auto CHARACTER_SYNC_ALLI_SIGNIFICANCE       = 10000U;
constexpr auto INTERMEDIATE_CONTAINER_RESERVE_SIZE    = 16U;

// An aggressive mob more than this many levels under a player leaves them alone.
constexpr auto AGGRO_MAX_LEVELS_UNDER = 10;

// A mob whose spawn can reach this level aggros whatever the level gap.
constexpr auto AGGRO_ANY_GAP_SPAWN_LEVEL = 61;

struct AggroLevelSpan
{
    uint8 maxPlayerLevel;
    uint8 levelsUnder;
};

// How far under a player, by the player's level, a mob's spawn must be able to reach for it to aggro.
constexpr auto AGGRO_LEVEL_SPANS = std::array<AggroLevelSpan, 6>{ { { 20, 6 }, { 30, 7 }, { 40, 8 }, { 50, 9 }, { 60, 10 }, { 70, 11 } } };

inline auto isWithinVerticalDistance(CBaseEntity* source, CBaseEntity* target) -> bool
{
    const float verticalDistance = target->loc.p.y - source->loc.p.y - VERTICAL_RENDER_DISTANCE_OFFSET;
    return std::abs(verticalDistance) <= ENTITY_VERTICAL_RENDER_DISTANCE;
}

} // namespace

using CharScorePair = std::pair<float, CCharEntity*>;

CZoneEntities::CZoneEntities(Scheduler& scheduler, MapConfig config, CZone* zone)
: scheduler_(scheduler)
, config_(config)
, m_zone(zone)
, m_nextDynamicTargID(DYNAMIC_ENTITY_TARGID_RANGE_START)
{
    // Ensure internal collections have enough capacity so they won't resize at runtime.
    m_mobsToDelete.reserve(INTERMEDIATE_CONTAINER_RESERVE_SIZE);
    m_npcsToDelete.reserve(INTERMEDIATE_CONTAINER_RESERVE_SIZE);
    m_petsToDelete.reserve(INTERMEDIATE_CONTAINER_RESERVE_SIZE);
    m_trustsToDelete.reserve(INTERMEDIATE_CONTAINER_RESERVE_SIZE);
    m_aggroableMobs.reserve(INTERMEDIATE_CONTAINER_RESERVE_SIZE);
    m_charsToChangeZone.reserve(INTERMEDIATE_CONTAINER_RESERVE_SIZE);
    idsToRemoveScratch_.reserve(64);
    tickEntityScratch_.reserve(1024);
}

CZoneEntities::~CZoneEntities()
{
    for (auto ally : m_allyList)
    {
        destroy(ally.second);
    }

    for (auto mob : m_mobList)
    {
        destroy(mob.second);
    }

    for (auto pet : m_petList)
    {
        destroy(pet.second);
    }

    for (auto trust : m_trustList)
    {
        destroy(trust.second);
    }

    for (auto npc : m_npcList)
    {
        destroy(npc.second);
    }

    // destroying PChars in m_charList is handled via map_session (auto generated) destructor on cleanup.
    m_charList.clear(); // Remove elements, do not call destructor.

    for (auto transport : m_TransportList)
    {
        destroy(transport.second);
    }
}

void CZoneEntities::HealAllMobs()
{
    TracyZoneScoped;

    FOR_EACH_PAIR_CAST_SECOND(CMobEntity*, PCurrentMob, m_mobList)
    {
        // keep resting until i'm full
        PCurrentMob->Rest(1);
    }
}

void CZoneEntities::TryAddToNearbySpawnLists(CBaseEntity* PEntity)
{
    TracyZoneScoped;

    // File the newly-inserted entity into the event-driven grid so later proximity queries see it.
    spatialGrid_.update(PEntity);

    FOR_EACH_PAIR_CAST_SECOND(CCharEntity*, PCurrentChar, m_charList)
    {
        const auto isInRange = isWithinDistance(PEntity->loc.p, PCurrentChar->loc.p, ENTITY_RENDER_DISTANCE);

        if (isInRange)
        {
            // Exclude NPCs from vertical rendering limits (elevators may go past the normal vertical range)
            if (PEntity->objtype == TYPE_NPC)
            {
                PCurrentChar->SpawnNPCList[PEntity->id] = PEntity;
                PCurrentChar->updateEntityPacket(PEntity, ENTITY_SPAWN, UPDATE_ALL_MOB);
            }
            else if (isWithinVerticalDistance(PEntity, PCurrentChar))
            {
                switch (PEntity->objtype)
                {
                    case TYPE_PC:
                    {
                        auto* PChar = static_cast<CCharEntity*>(PEntity);
                        if (PChar->m_moghouseID != PCurrentChar->m_moghouseID)
                        {
                            continue;
                        }

                        if (PChar->m_isGMHidden)
                        {
                            continue;
                        }

                        PCurrentChar->SpawnPCList[PEntity->id] = PEntity;
                        PCurrentChar->updateEntityPacket(PChar, ENTITY_SPAWN, UPDATE_ALL_CHAR);
                        break;
                    }
                    case TYPE_MOB:
                    {
                        PCurrentChar->SpawnMOBList[PEntity->id] = PEntity;
                        PCurrentChar->updateEntityPacket(PEntity, ENTITY_SPAWN, UPDATE_ALL_MOB);
                        break;
                    }
                    case TYPE_PET:
                    {
                        PCurrentChar->SpawnPETList[PEntity->id] = PEntity;
                        PCurrentChar->updateEntityPacket(PEntity, ENTITY_SPAWN, UPDATE_ALL_MOB);
                        break;
                    }
                    case TYPE_TRUST:
                    {
                        PCurrentChar->SpawnTRUSTList[PEntity->id] = PEntity;
                        PCurrentChar->updateEntityPacket(PEntity, ENTITY_SPAWN, UPDATE_ALL_MOB);
                        break;
                    }
                    // case TYPE_FELLOW:
                    // {
                    //     PCurrentChar->SpawnFellowList[PEntity->id] = PEntity;
                    //     PCurrentChar->updateEntityPacket(PEntity, ENTITY_SPAWN, UPDATE_ALL_MOB);
                    //     break;
                    // }
                    default:
                        return;
                }
            }
        }
    }
}

void CZoneEntities::InsertPC(CCharEntity* PChar)
{
    TracyZoneScoped;

    PChar->loc.zone = m_zone;
    m_charTargIds.insert(PChar->targid);
    m_charList[PChar->targid] = PChar;

    // Mobs keep a returning char's enmity, but it still points at the char object that zoned out.
    FOR_EACH_PAIR_CAST_SECOND(CMobEntity*, PMob, m_mobList)
    {
        PMob->PEnmityContainer->ZoneInRebind(PChar);
    }

    TryAddToNearbySpawnLists(PChar);

    ShowDebug("CZone:: %s IncreaseZoneCounter <%u> %s", m_zone->getName(), m_charList.size(), PChar->getName());
}

void CZoneEntities::InsertAlly(CBaseEntity* PMob)
{
    TracyZoneScoped;

    if (PMob != nullptr && PMob->objtype == TYPE_MOB)
    {
        PMob->loc.zone           = m_zone;
        m_allyList[PMob->targid] = PMob;

        TryAddToNearbySpawnLists(PMob);
    }
}

void CZoneEntities::InsertMOB(CBaseEntity* PMob)
{
    TracyZoneScoped;

    if (PMob != nullptr && PMob->objtype == TYPE_MOB)
    {
        PMob->loc.zone = m_zone;

        m_mobList[PMob->targid] = PMob;

        TryAddToNearbySpawnLists(PMob);
    }
}

void CZoneEntities::InsertNPC(CBaseEntity* PNpc)
{
    TracyZoneScoped;

    if (PNpc != nullptr && PNpc->objtype == TYPE_NPC)
    {
        PNpc->loc.zone = m_zone;

        if (PNpc->look.size == MODEL_SHIP)
        {
            if (m_TransportList.contains(PNpc->targid))
            {
                ShowError("Error: Inserting Transport NPC with duplicate ID!");
            }

            m_TransportList[PNpc->targid] = PNpc;
        }
        else
        {
            if (m_npcList.contains(PNpc->targid))
            {
                ShowError("Error: Inserting NPC with duplicate ID!");
            }

            m_npcList[PNpc->targid] = PNpc;
        }

        TryAddToNearbySpawnLists(PNpc);
    }
}

void CZoneEntities::InsertPET(CBaseEntity* PPet)
{
    TracyZoneScoped;

    if (PPet == nullptr)
    {
        ShowError("CZone::InsertPET: entity is null");
        return;
    }

    if (PPet->PInstance)
    {
        PPet->PInstance->AssignDynamicTargIDandLongID(PPet);
    }
    else
    {
        m_zone->GetZoneEntities()->AssignDynamicTargIDandLongID(PPet);
    }

    m_petList[PPet->targid] = PPet;

    TryAddToNearbySpawnLists(PPet);

    PPet->spawnAnimation = xi::SpawnAnimation::Normal; // Turn off special spawn animation
}

void CZoneEntities::InsertTRUST(CBaseEntity* PTrust)
{
    TracyZoneScoped;

    if (PTrust == nullptr)
    {
        ShowError("CZone::InsertTRUST: entity is null");
        return;
    }

    if (PTrust->PInstance)
    {
        PTrust->PInstance->AssignDynamicTargIDandLongID(PTrust);
    }
    else
    {
        m_zone->GetZoneEntities()->AssignDynamicTargIDandLongID(PTrust);
    }

    m_trustList[PTrust->targid] = PTrust;

    TryAddToNearbySpawnLists(PTrust);

    PTrust->spawnAnimation = xi::SpawnAnimation::Normal; // Turn off special spawn animation
}

void CZoneEntities::FindPartyForMob(CBaseEntity* PEntity)
{
    TracyZoneScoped;

    if (PEntity == nullptr)
    {
        ShowWarning("PEntity was null.");
        return;
    }

    if (PEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Non-MOB was passed into function (%s).", PEntity->getName());
        return;
    }

    CMobEntity* PMob = static_cast<CMobEntity*>(PEntity);

    bool forceLink = PMob->ShouldForceLink();
    // check for sublinks even if a family doesn't link with itself
    int16 sublink = PMob->getMobMod(xi::MobMod::Sublink);
    if ((forceLink || PMob->m_Link || sublink) && PMob->PParty == nullptr)
    {
        FOR_EACH_PAIR_CAST_SECOND(CMobEntity*, PCurrentMob, m_mobList)
        {
            if (!forceLink && !sublink && !PCurrentMob->m_Link)
            {
                continue;
            }

            if (PCurrentMob->PParty == nullptr || PCurrentMob->allegiance != PMob->allegiance)
            {
                continue;
            }

            // Determine if these mobs should be in the same party.
            // Check SUPERLINK first in cases that forceLink is enables with SUPERLINK. (Like BCNMs/Dynamis)
            // If no SUPERLINK then check if forceLink is enabled and the mob should force link.
            // Otherwise, mobs link by family or sublink as normal.
            bool  match     = false;
            int16 superlink = PMob->getMobMod(xi::MobMod::Superlink);
            if (superlink)
            {
                match = PCurrentMob->getMobMod(xi::MobMod::Superlink) == superlink;
            }
            else if (forceLink)
            {
                match = PCurrentMob->ShouldForceLink();
            }
            else
            {
                match = (PCurrentMob->m_Link && PCurrentMob->m_Family == PMob->m_Family) ||
                        (sublink && sublink == PCurrentMob->getMobMod(xi::MobMod::Sublink));
            }

            if (match && (PCurrentMob->PMaster == nullptr || PCurrentMob->PMaster->objtype == TYPE_MOB))
            {
                PCurrentMob->PParty->AddMember(PMob);
                return;
            }
        }
        PMob->PParty = new CParty(PMob);
    }
}

namespace
{

void sendTransportEvent(CCharEntity* PChar, const xi::ZoneId prevZoneId, const std::string_view transport)
{
    if (PChar->eventPreparation->targetEntity != nullptr)
    {
        // The player talked to one of the guys on the boat, and the event target is wrong.
        // This leads to the wrong script being loaded and you get stuck on a black screen
        // instead of loading into the port.

        // Attempt to load the proper script
        PChar->eventPreparation->targetEntity = nullptr;
        size_t deleteStart                    = PChar->eventPreparation->scriptFile.find("npcs/");
        size_t deleteEnd                      = PChar->eventPreparation->scriptFile.find(".lua");

        if (deleteStart != std::string::npos && deleteEnd != std::string::npos)
        {
            PChar->eventPreparation->scriptFile.replace(deleteStart, deleteEnd - deleteStart, "Zone");
        }
    }

    luautils::OnTransportEvent(PChar, prevZoneId, transport);
}

} // namespace

void CZoneEntities::TransportDepart(const uint16 boundary, const xi::ZoneId prevZoneId, const std::string_view transport)
{
    TracyZoneScoped;

    FOR_EACH_PAIR_CAST_SECOND(CCharEntity*, PCurrentChar, m_charList)
    {
        if (PCurrentChar->isInTriggerArea(boundary))
        {
            // Forget the last leg they rode. The new one is saved when they zone aboard.
            if (PCurrentChar->getCharVar("[transport]departure") != 0)
            {
                PCurrentChar->setCharVar("[transport]departure", 0);
            }

            sendTransportEvent(PCurrentChar, prevZoneId, transport);
        }
    }
}

void CZoneEntities::DisembarkAll(const std::string_view transport)
{
    TracyZoneScoped;

    FOR_EACH_PAIR_CAST_SECOND(CCharEntity*, PCurrentChar, m_charList)
    {
        // This runs every tick until the zone is empty.
        // Anyone watching the event or waiting to zone is on their way out, and restarting it would mean they never land.
        if (PCurrentChar->isNpcLocked() || PCurrentChar->requestedZoneChange)
        {
            continue;
        }

        // Wait until a player who logged in aboard has loaded. Retail waits three seconds.
        if (!PCurrentChar->PSession->canZoneOut())
        {
            continue;
        }

        sendTransportEvent(PCurrentChar, m_zone->GetID(), transport);
    }
}

void CZoneEntities::WeatherChange(xi::Weather weather)
{
    TracyZoneScoped;

    const auto element = zoneutils::GetWeatherElement(weather);

    FOR_EACH_PAIR_CAST_SECOND(CMobEntity*, PCurrentMob, m_mobList)
    {
        PCurrentMob->PAI->EventHandler.triggerListener("WEATHER_CHANGE", CLuaBaseEntity(PCurrentMob), static_cast<int>(weather), element);

        if ((static_cast<xi::Detects>(PCurrentMob->getMobMod(xi::MobMod::Detection)) & xi::Detects::Scent) != xi::Detects::None)
        {
            PCurrentMob->m_disableScent = (weather == xi::Weather::Rain || weather == xi::Weather::Squall || weather == xi::Weather::Blizzards);
        }
    }

    m_zone->spawnHandler().onWeatherChange(weather);

    FOR_EACH_PAIR_CAST_SECOND(CCharEntity*, PCurrentChar, m_charList)
    {
        PCurrentChar->PLatentEffectContainer->CheckLatentsWeather(weather);
        PCurrentChar->PAI->EventHandler.triggerListener("WEATHER_CHANGE", CLuaBaseEntity(PCurrentChar), static_cast<int>(weather), element);
    }
}

void CZoneEntities::MusicChange(xi::MusicSlot slotId, uint16 trackId)
{
    TracyZoneScoped;

    FOR_EACH_PAIR_CAST_SECOND(CCharEntity*, PChar, m_charList)
    {
        PChar->pushPacket<GP_SERV_COMMAND_MUSIC>(slotId, trackId);
    }
}

void CZoneEntities::DecreaseZoneCounter(CCharEntity* PChar)
{
    TracyZoneScoped;

    if (PChar == nullptr)
    {
        ShowWarning("PChar is null.");
        return;
    }

    if (PChar->loc.zone != m_zone)
    {
        ShowWarning("Zone mismatch for %s.", PChar->getName());
        return;
    }

    battleutils::RelinquishClaim(PChar);

    // Any zone out closes the Mog House, floor changes and logouts included
    PChar->moghouse().close();

    // Remove pets
    if (PChar->PPet != nullptr)
    {
        charutils::BuildingCharPetAbilityTable(PChar, nullptr);

        if (PChar->PPet->isCharmed)
        {
            petutils::DespawnPet(PChar);
        }
        else
        {
            PChar->PPet->status = xi::Status::Disappear;
            if (static_cast<CPetEntity*>(PChar->PPet)->getPetType() == xi::PetType::Avatar)
            {
                PChar->setModifier(xi::Mod::AVATAR_PERPETUATION, 0);
            }
        }

        // It may have been nullptred by DespawnPet
        if (PChar->PPet != nullptr)
        {
            PChar->PPet->PAI->Disengage();

            // The master is freed before the pet's next tick, which is where the pet would let go of it.
            PChar->PPet->PMaster = nullptr;
            FOR_EACH_PAIR_CAST_SECOND(CMobEntity*, PCurrentMob, m_mobList)
            {
                PCurrentMob->PEnmityContainer->Clear(PChar->PPet->id);
            }

            FOR_EACH_PAIR_CAST_SECOND(CCharEntity*, PCurrentChar, m_charList)
            {
                // inform other players of the pets removal
                SpawnIDList_t::iterator itr = PCurrentChar->SpawnPETList.find(PChar->PPet->id);

                if (itr != PCurrentChar->SpawnPETList.end())
                {
                    PCurrentChar->SpawnPETList.erase(itr);
                    PCurrentChar->updateEntityPacket(PChar->PPet, ENTITY_DESPAWN, UPDATE_NONE);
                }
            }

            // The player may be destroyed before the pet's next tick.
            PChar->PPet->PMaster = nullptr;
            PChar->PPet          = nullptr;
        }
    }

    // Remove trusts
    for (const auto& PTrust : PChar->PTrusts)
    {
        FOR_EACH_PAIR_CAST_SECOND(CCharEntity*, PCurrentChar, m_charList)
        {
            // inform other players of the trusts removal
            PCurrentChar->updateEntityPacket(PTrust, ENTITY_DESPAWN, UPDATE_NONE);
        }
    }
    PChar->ClearTrusts();
    PChar->SpawnTRUSTList.clear();

    if (m_zone->battlefieldHandler())
    {
        m_zone->battlefieldHandler()->RemoveFromBattlefield(PChar, PChar->PBattlefield, BATTLEFIELD_LEAVE_CODE_WARPDC);
    }

    FOR_EACH_PAIR_CAST_SECOND(CMobEntity*, PCurrentMob, m_mobList)
    {
        PCurrentMob->PEnmityContainer->LogoutReset(PChar->id);
        if (PCurrentMob->m_OwnerID.UniqueNo == PChar->id)
        {
            PCurrentMob->m_OwnerID.clean();
            PCurrentMob->updatemask |= UPDATE_STATUS;
        }
        if (PCurrentMob->battleTarget() == PChar)
        {
            PCurrentMob->setBattleTarget(std::nullopt);
        }
    }

    // Duplicated from charUtils, it is theoretically possible through d/c magic to hit this block and not sendToZone
    if (PChar->activeTransaction<SynthTransaction>())
    {
        charutils::forceSynthCritFail("DecreaseZoneCounter", PChar);
    }

    if (PChar->animation == xi::Animation::Synth)
    {
        synthutils::sendSynthDone(PChar);
    }

    // Need to interupt fishing on zone out otherwise fished up mobs get stuck in hooked state
    if (PChar->hookedFish && PChar->hookedFish->hooked)
    {
        fishingutils::InterruptFishing(PChar);
    }

    onEntityDespawned(PChar);
    m_charList.erase(PChar->targid);
    m_charTargIds.erase(PChar->targid);

    ShowDebug("CZone:: %s DecreaseZoneCounter <%u> %s", m_zone->getName(), m_charList.size(), PChar->getName());
}

auto CZoneEntities::GetNewCharTargID() -> uint16
{
    // NOTE: 0x0D (char_update) entity updates are valid for 1024 to 1791
    uint16 targid = 0x400;
    for (auto it : m_charTargIds)
    {
        if (targid != it)
        {
            break;
        }
        ++targid;
    }
    if (targid >= 0x700)
    {
        ShowError("targid is high (03hX), update packets will be ignored!", targid);
    }
    return targid;
}

// Handles the generation and/or assignment of:
// - Index (targid)
// - Current Zone
// - Global ID (id)
// - Insertion into the zone's dynamicTargIds list
void CZoneEntities::AssignDynamicTargIDandLongID(CBaseEntity* PEntity)
{
    // NOTE: 0x0E (entity_update) entity updates are valid for 0 to 1023 and 1792 to 2303
    // Step targid up linearly from 0x700 one by one to 0x8FF unless that ID is already occupied.
    uint16 targid = m_nextDynamicTargID;

    // Wrap around DYNAMIC_ENTITY_TARGID_RANGE_MAX (0x8FF) to DYNAMIC_ENTITY_TARGID_RANGE_START (0x700)
    if (targid > DYNAMIC_ENTITY_TARGID_RANGE_MAX)
    {
        targid = DYNAMIC_ENTITY_TARGID_RANGE_START;
    }

    uint16 counter = 0;

    // Find next available targid, starting with the computed one above.
    while (std::ranges::contains(m_dynamicTargIds, targid))
    {
        ++targid;

        // Wrap around DYNAMIC_ENTITY_TARGID_RANGE_MAX (0x8FF) to DYNAMIC_ENTITY_TARGID_RANGE_START (0x700)
        if (targid > DYNAMIC_ENTITY_TARGID_RANGE_MAX)
        {
            targid = DYNAMIC_ENTITY_TARGID_RANGE_START;
        }

        if (counter > 0x1FF)
        {
            ShowCriticalFmt("dynamicTargIds list full in zone {}!", m_zone->getName());
            targid = 0x900;
            break;
        }
        ++counter;
    }

    // We found our targid, the next dynamic entity will want to start searching at +1 of this.
    m_nextDynamicTargID = targid + 1;

    auto id = 0x01000000 | (static_cast<uint32>(m_zone->GetID()) << 0x0C) | (targid + 0x0100);

    m_dynamicTargIds.insert(targid);

    PEntity->targid   = targid;
    PEntity->id       = id;
    PEntity->loc.zone = m_zone;

    // NOTE: If the targid is too high, things start to break
    if (targid >= 0x900)
    {
        ShowError("targid is high (03hX), update packets will be ignored!", targid);
    }
}

void CZoneEntities::EraseStaleDynamicTargIDs()
{
    for (auto it = m_dynamicTargIdsToDelete.begin(); it != m_dynamicTargIdsToDelete.end();)
    {
        // Erase dynamic targid if it's stale enough
        if ((timer::now() - it->second) > 60s)
        {
            m_dynamicTargIds.erase(it->first);
            it = m_dynamicTargIdsToDelete.erase(it);
        }
        else
        {
            ++it;
        }
    }
}

// The range for dynamic targids is [0x700, 0x900), so a possible 0x1FF (511) entities can be in the zone at once.
auto CZoneEntities::GetUsedDynamicTargIDsCount() const -> std::size_t
{
    return m_dynamicTargIds.size();
}

auto CZoneEntities::CharListEmpty() const -> bool
{
    return m_charList.empty();
}

void CZoneEntities::ForEachChar(FnRef<void(CCharEntity*)> func)
{
    FOR_EACH_PAIR_CAST_SECOND(CCharEntity*, PChar, m_charList)
    {
        func(PChar);
    }
}

void CZoneEntities::ForEachMob(FnRef<void(CMobEntity*)> func)
{
    FOR_EACH_PAIR_CAST_SECOND(CMobEntity*, PMob, m_mobList)
    {
        func(PMob);
    }
}

void CZoneEntities::ForEachNpc(FnRef<void(CNpcEntity*)> func)
{
    FOR_EACH_PAIR_CAST_SECOND(CNpcEntity*, PNpc, m_npcList)
    {
        func(PNpc);
    }
}

void CZoneEntities::ForEachTrust(FnRef<void(CTrustEntity*)> func)
{
    FOR_EACH_PAIR_CAST_SECOND(CTrustEntity*, PTrust, m_trustList)
    {
        func(PTrust);
    }
}

void CZoneEntities::ForEachPet(FnRef<void(CPetEntity*)> func)
{
    FOR_EACH_PAIR_CAST_SECOND(CPetEntity*, PPet, m_petList)
    {
        func(PPet);
    }
}

void CZoneEntities::ForEachAlly(FnRef<void(CMobEntity*)> func)
{
    FOR_EACH_PAIR_CAST_SECOND(CMobEntity*, PAlly, m_allyList)
    {
        func(PAlly);
    }
}

void CZoneEntities::DespawnPC(CCharEntity* PChar)
{
    TracyZoneScoped;

    FOR_EACH_PAIR_CAST_SECOND(CCharEntity*, PCurrentChar, m_charList)
    {
        const auto itr           = PCurrentChar->SpawnPCList.find(PChar->id);
        const auto isInSpawnList = itr != PCurrentChar->SpawnPCList.end();

        if (isInSpawnList)
        {
            PCurrentChar->SpawnPCList.erase(itr);
            PCurrentChar->updateEntityPacket(PChar, ENTITY_DESPAWN, UPDATE_NONE);
        }
    }
}

void CZoneEntities::onEntityMoved(CBaseEntity* PEntity)
{
    if (PEntity != nullptr)
    {
        spatialGrid_.update(PEntity);
    }
}

void CZoneEntities::onEntityDespawned(CBaseEntity* PEntity)
{
    if (PEntity != nullptr)
    {
        spatialGrid_.remove(PEntity);
    }
}

void CZoneEntities::rebuildSpatialGrid()
{
    TracyZoneScoped;

    // Full resync: a cheap O(N) safety net against any missed incremental hook. The grid is kept
    // current between ticks by add()/update()/remove() on insert/move/despawn (see TryAddToNearby-
    // SpawnLists, CZoneEntities::onEntityMoved, and the despawn paths); this catches repositions
    // that write loc.p without the hook (draw-in/event-end/teleports).
    //
    // TODO: If we're extremely careful, we can make this whole system entirely event-based and
    //     : never have to do full rebuilds. For now, full rebuilds at the start of each tick
    //     : are incredibly cheap for the benefits they provide.

    spatialGrid_.clear();
    alwaysRelevantNpcs_.clear();

    for (const EntityList_t* list : { &m_mobList, &m_petList, &m_trustList, &m_charList, &m_allyList, &m_TransportList })
    {
        for (const auto& [_, entity] : *list)
        {
            spatialGrid_.add(entity);
        }
    }

    // NPCs file into the grid like everything else, and we collect the alwaysRelevant ones here (in
    // the loop we already pay) so SpawnNPCs can spawn them regardless of range - a 3x3 cell query
    // can't find an NPC that's relevant from across the zone.
    for (const auto& [_, entity] : m_npcList)
    {
        spatialGrid_.add(entity);
        if (static_cast<CNpcEntity*>(entity)->alwaysRelevant())
        {
            alwaysRelevantNpcs_.push_back(entity);
        }
    }
}

void CZoneEntities::tapMobAggro(CCharEntity* PChar, CMobEntity* PCurrentMob)
{
    // Check to skip aggro routine
    if (PCurrentMob->isDead() || PChar->isDead() || PChar->visibleGmLevel >= 3 || PCurrentMob->PMaster)
    {
        return;
    }

    // checking monsters night/daytime sleep is already taken into account in the CurrentAction check, because monsters don't move in their sleep
    CMobController* PController = static_cast<CMobController*>(PCurrentMob->PAI->GetController());

    // Check if this mob follows targets and if so then it should not aggro
    if ((PCurrentMob->m_roamFlags & xi::RoamFlag::Follow) != xi::RoamFlag::None)
    {
        if (PController->CanFollowTarget(PChar))
        {
            PController->SetFollowTarget(PChar, FollowType::Roam);
        }
        return;
    }

    const auto playerLevel = static_cast<int32>(PChar->GetMLevel());
    const auto mobLevel    = static_cast<int32>(PCurrentMob->GetMLevel());
    const auto mobTopLevel = std::max(mobLevel, static_cast<int32>(PCurrentMob->m_maxLevel));

    const bool isInAggroLevelRange = [&]() -> bool
    {
        if (mobTopLevel >= AGGRO_ANY_GAP_SPAWN_LEVEL)
        {
            return true;
        }

        const auto span = std::ranges::find_if(AGGRO_LEVEL_SPANS, [&](const AggroLevelSpan& entry)
                                               {
                                                   return playerLevel <= entry.maxPlayerLevel;
                                               });
        if (span == AGGRO_LEVEL_SPANS.end())
        {
            return false;
        }

        return mobLevel + AGGRO_MAX_LEVELS_UNDER >= playerLevel && mobTopLevel + span->levelsUnder >= playerLevel;
    }();

    const bool validAggro = isInAggroLevelRange || PChar->isSitting() || PCurrentMob->getMobMod(xi::MobMod::AlwaysAggro);
    if (validAggro && PController->CanAggroTarget(PChar))
    {
        PCurrentMob->PAI->Engage(PChar->entityId());
    }
}

void CZoneEntities::syncSpawnListWithGrid(CCharEntity*                     PChar,
                                          SpawnIDList_t&                   spawnList,
                                          uint8                            objtype,
                                          uint8                            spawnFlag,
                                          EntityFn                         visible,
                                          EntityCallback                   onAdd,
                                          EntityCallback                   onUpdate,
                                          const std::vector<CBaseEntity*>* alwaysInclude)
{
    // Remove pass: anything currently shown that is no longer visible.
    idsToRemoveScratch_.clear();
    for (const auto& [id, entity] : spawnList)
    {
        if (!visible(entity))
        {
            idsToRemoveScratch_.push_back(id);
        }
    }

    for (const auto id : idsToRemoveScratch_)
    {
        auto* entity = spawnList[id];
        spawnList.erase(id);
        PChar->updateEntityPacket(entity, ENTITY_DESPAWN, UPDATE_NONE);
    }

    // Add a single candidate if it's the right type, not already shown, and passes the precise filter.
    const auto tryAdd = [&](CBaseEntity* entity)
    {
        if (entity->objtype != objtype || !visible(entity))
        {
            return;
        }

        if (spawnList.contains(entity->id))
        {
            if (onUpdate)
            {
                onUpdate(entity);
            }

            return;
        }

        spawnList[entity->id] = entity;

        PChar->updateEntityPacket(entity, ENTITY_SPAWN, spawnFlag);

        if (onAdd)
        {
            onAdd(entity);
        }
    };

    // Add pass: in-range candidates from a 3x3 cell query, then any always-relevant entities the
    // range query can't reach (run through the same filter, so they're added only when appropriate).
    spatialGrid_.forEachInRange(PChar->loc.p, ENTITY_RENDER_DISTANCE, tryAdd);

    if (alwaysInclude != nullptr)
    {
        for (CBaseEntity* entity : *alwaysInclude)
        {
            tryAdd(entity);
        }
    }
}

void CZoneEntities::SpawnMOBs(CCharEntity* PChar)
{
    TracyZoneScoped;

    syncSpawnListWithGrid(
        PChar,
        PChar->SpawnMOBList,
        TYPE_MOB,
        UPDATE_ALL_MOB,
        /*Fn: visible*/ [&](CBaseEntity* entity)
        {
            return entity->status != xi::Status::Disappear &&
                   isWithinVerticalDistance(PChar, entity) &&
                   isWithinDistance(PChar->loc.p, entity->loc.p, ENTITY_RENDER_DISTANCE);
        },
        /*Fn: onAdd*/ [&](CBaseEntity* entity)
        {
            // TODO: Can/should this aggro routine be moved out of here and into the entity's first tick/spawn?
            tapMobAggro(PChar, static_cast<CMobEntity*>(entity));
        },
        /*Fn: onUpdate*/ [&](CBaseEntity* entity)
        {
            // TODO: Can/should this aggro routine be moved out of here and into the entity's first tick/spawn?
            tapMobAggro(PChar, static_cast<CMobEntity*>(entity));
        });
}

void CZoneEntities::SpawnPETs(CCharEntity* PChar)
{
    TracyZoneScoped;

    syncSpawnListWithGrid(
        PChar,
        PChar->SpawnPETList,
        TYPE_PET,
        UPDATE_ALL_MOB,
        /*Fn: visible*/ [&](CBaseEntity* entity)
        {
            return (entity->status == xi::Status::Normal || entity->status == xi::Status::Update) &&
                   isWithinVerticalDistance(PChar, entity) &&
                   isWithinDistance(PChar->loc.p, entity->loc.p, ENTITY_RENDER_DISTANCE);
        });
}

void CZoneEntities::SpawnNPCs(CCharEntity* PChar)
{
    TracyZoneScoped;

    if (PChar->inMogHouse())
    {
        return;
    }

    // NPCs and transports are both objtype TYPE_NPC and share SpawnNPCList. One combined predicate
    // covers their differing rules: a transport (ship model) spawns by proximity unless it's
    // alwaysRelevant (those are driven by SpawnTransport/ShipTimer, not this proximity sync);
    // a regular NPC spawns when in range OR alwaysRelevant. The alwaysRelevant NPCs - which a 3x3
    // range query can't reach - are passed in via alwaysRelevantNpcs_ (collected each rebuild).
    syncSpawnListWithGrid(
        PChar,
        PChar->SpawnNPCList,
        TYPE_NPC,
        UPDATE_ALL_MOB,
        /*Fn: visible*/ [&](CBaseEntity* PEntity)
        {
            if (PEntity->look.size == MODEL_SHIP)
            {
                return !static_cast<CNpcEntity*>(PEntity)->alwaysRelevant() &&
                       isWithinDistance(PChar->loc.p, PEntity->loc.p, ENTITY_RENDER_DISTANCE);
            }

            const bool visibleStatus = PEntity->status == xi::Status::Normal || PEntity->status == xi::Status::Update;
            const bool inRange       = isWithinDistance(PChar->loc.p, PEntity->loc.p, ENTITY_RENDER_DISTANCE);
            const bool alwaysRel     = static_cast<CNpcEntity*>(PEntity)->alwaysRelevant();
            return visibleStatus && (inRange || alwaysRel);
        },
        /*Fn: onAdd (empty)*/ {},
        /*Fn: onUpdate (empty)*/ {},
        &alwaysRelevantNpcs_);
}

void CZoneEntities::SpawnTRUSTs(CCharEntity* PChar)
{
    TracyZoneScoped;

    syncSpawnListWithGrid(
        PChar,
        PChar->SpawnTRUSTList,
        TYPE_TRUST,
        UPDATE_ALL_MOB,
        /*Fn: visible*/ [&](CBaseEntity* entity)
        {
            return (entity->status == xi::Status::Normal || entity->status == xi::Status::Update) &&
                   isWithinVerticalDistance(PChar, entity) &&
                   isWithinDistance(PChar->loc.p, entity->loc.p, ENTITY_RENDER_DISTANCE);
        });
}

namespace
{

auto getSignificanceScore(CCharEntity* originChar, CCharEntity* targetChar) -> float
{
    if (targetChar->m_GMlevel > 0 && !targetChar->m_isGMHidden)
    {
        return CHARACTER_SYNC_ALLI_SIGNIFICANCE;
    }

    if (originChar->PParty && targetChar->PParty)
    {
        if (originChar->PParty->GetPartyID() == targetChar->PParty->GetPartyID())
        {
            // Same party
            return CHARACTER_SYNC_PARTY_SIGNIFICANCE;
        }
        else if (originChar->PParty->m_PAlliance && targetChar->PParty->m_PAlliance && originChar->PParty->m_PAlliance->m_AllianceID == targetChar->PParty->m_PAlliance->m_AllianceID)
        {
            // Same alliance
            return CHARACTER_SYNC_ALLI_SIGNIFICANCE;
        }
    }

    return 0;
}

} // namespace

void CZoneEntities::SpawnPCs(CCharEntity* PChar)
{
    TracyZoneScoped;

    // TODO: This is a temporary fix so that Feretory and Mog Garden _seem_ like a solo zones.
    if (PChar->loc.zone->GetID() == xi::ZoneId::Feretory || PChar->loc.zone->GetID() == xi::ZoneId::MogGarden)
    {
        return;
    }

    // Provide bonus score to characters targeted by spawned mobs or other conflict players, if in conflict
    HashMap<uint32, float> scoreBonus = HashMap<uint32, float>();

    FOR_EACH_PAIR_CAST_SECOND(CMobEntity*, PMob, PChar->SpawnMOBList)
    {
        CState* PState = PMob->PAI->GetCurrentState();
        if (!PState)
        {
            continue;
        }

        CBaseEntity* PTarget = PState->target().resolve();
        if (PTarget && dynamic_cast<const CCharEntity*>(PTarget) != nullptr && PTarget->id != PChar->id)
        {
            scoreBonus[PTarget->id] += CHARACTER_SYNC_DISTANCE_SWAP_THRESHOLD;
        }
    }

    // Loop through all chars in zone and find candidate characters to spawn, and scores of already spawned characters
    MinHeap<CharScorePair>    spawnedCharacters;
    std::vector<CCharEntity*> toRemove;

    FOR_EACH_PAIR_CAST_SECOND(CCharEntity*, PCurrentChar, PChar->SpawnPCList)
    {
        // Despawn character if it's a hidden GM that isn't PChar, is in a different mog house, or if player is in a conflict while other is not, or too far up/down
        if (((PChar != PCurrentChar) && PCurrentChar->m_isGMHidden) ||
            PChar->m_moghouseID != PCurrentChar->m_moghouseID ||
            !isWithinVerticalDistance(PChar, PCurrentChar))
        {
            toRemove.emplace_back(PCurrentChar);
            continue;
        }

        // Despawn character if it's currently spawned and is far away
        float charDistance = distance(PChar->loc.p, PCurrentChar->loc.p);
        if (charDistance >= CHARACTER_DESPAWN_DISTANCE)
        {
            toRemove.emplace_back(PCurrentChar);
            continue;
        }

        // Total score is determined by the significance between the characters, adding any bonuses,
        // and then subtracting the distance to make characters further away less important.
        float significanceScore = getSignificanceScore(PChar, PCurrentChar);
        auto  bonusIter         = scoreBonus.find(PCurrentChar->id);
        auto  bonus             = bonusIter == scoreBonus.end() ? 0 : bonusIter->second;
        float totalScore        = significanceScore + bonus - charDistance + CHARACTER_SYNC_DISTANCE_SWAP_THRESHOLD;

        if (significanceScore < CHARACTER_SYNC_ALLI_SIGNIFICANCE)
        {
            // Is spawned and should be considered for removal if necessary
            if (spawnedCharacters.size() < CHARACTER_SYNC_LIMIT_MAX)
            {
                spawnedCharacters.emplace(std::make_pair(totalScore, PCurrentChar));
            }
            else if (!spawnedCharacters.empty() && spawnedCharacters.top().first < totalScore)
            {
                spawnedCharacters.emplace(std::make_pair(totalScore, PCurrentChar));
                std::ignore = spawnedCharacters.pop();
            }
        }
    }

    for (const auto& removeChar : toRemove)
    {
        PChar->updateEntityPacket(removeChar, ENTITY_DESPAWN, UPDATE_NONE);
        PChar->SpawnPCList.erase(removeChar->id);
    }

    // Find candidates to spawn
    MinHeap<CharScorePair> candidateCharacters;

    const auto considerCandidate = [&](CCharEntity* PCurrentChar)
    {
        if (PCurrentChar != nullptr && PChar != PCurrentChar && !PChar->SpawnPCList.contains(PCurrentChar->id))
        {
            if (PCurrentChar->m_isGMHidden || PChar->m_moghouseID != PCurrentChar->m_moghouseID)
            {
                return;
            }

            float charDistance = distance(PChar->loc.p, PCurrentChar->loc.p);
            if (charDistance > CHARACTER_SYNC_DISTANCE || !isWithinVerticalDistance(PChar, PCurrentChar))
            {
                return;
            }

            float significanceScore = getSignificanceScore(PChar, PCurrentChar);

            // Total score is determined by the significance between the characters, adding any bonuses,
            // and then subtracting the distance to make characters further away less important.
            auto  bonusIter  = scoreBonus.find(PCurrentChar->id);
            auto  bonus      = bonusIter == scoreBonus.end() ? 0 : bonusIter->second;
            float totalScore = significanceScore + bonus - charDistance;

            if (PChar->SpawnPCList.size() < CHARACTER_SYNC_LIMIT_MAX ||
                (!spawnedCharacters.empty() && totalScore > spawnedCharacters.top().first))
            {
                // Is nearby and should be considered as a candidate to be spawned
                candidateCharacters.emplace(totalScore, PCurrentChar);
                if (candidateCharacters.size() > CHARACTER_SYNC_LIMIT_MAX)
                {
                    std::ignore = candidateCharacters.pop();
                }
            }
        }
    };

    // Only score players in the 3x3 cell block instead of every player in the zone.
    spatialGrid_.forEachInRange(
        PChar->loc.p,
        CHARACTER_SYNC_DISTANCE,
        [&](CBaseEntity* entity)
        {
            if (auto* PChar = dynamic_cast<CCharEntity*>(entity))
            {
                considerCandidate(PChar);
            }
        });

    // Check if any of the candidates can/should be spawned
    if (!candidateCharacters.empty())
    {
        std::vector<CharScorePair> candidates;
        while (!candidateCharacters.empty())
        {
            candidates.emplace_back(candidateCharacters.pop());
        }
        std::ranges::reverse(candidates);

        // Track how many characters have been spawned/despawned this check and limit it to avoid flooding the client
        uint8 swapCount = 0;

        // Loop through candidates to be spawned from best to worst
        for (const auto& [candidateScore, candidateChar] : candidates)
        {
            if (swapCount >= CHARACTER_SWAP_MAX)
            {
                break;
            }

            // If max amount of characters are currently spawned, we need to despawn one before we can spawn a new one
            if (PChar->SpawnPCList.size() >= CHARACTER_SYNC_LIMIT_MAX)
            {
                if (spawnedCharacters.empty())
                {
                    // No spawned characters left that we can swap with
                    break;
                }

                // Check that the candidate score is better than the worst spawned score by a certain threshold,
                // to avoid causing a lot of spawn/despawns all the time as people move around.
                if (candidateScore > spawnedCharacters.top().first)
                {
                    CCharEntity* spawnedChar = spawnedCharacters.pop().second;
                    PChar->SpawnPCList.erase(spawnedChar->id);
                    PChar->updateEntityPacket(spawnedChar, ENTITY_DESPAWN, UPDATE_NONE);
                    ++swapCount;
                }
                else
                {
                    // Best candidate score did not beat the worst spawned score, so we can break out of spawn loop,
                    // since the rest won't improve on that difference.
                    break;
                }
            }

            // Spawn best candidate character
            PChar->SpawnPCList[candidateChar->id] = candidateChar;
            PChar->updateEntityPacket(candidateChar, ENTITY_SPAWN, UPDATE_ALL_CHAR);
            PChar->pushPacket<CCharSyncPacket>(candidateChar, CharSyncRecipient::Others);
        }
    }
}

void CZoneEntities::SpawnConditionalNPCs(CCharEntity* PChar)
{
    TracyZoneScoped;

    auto* POwner = PChar->moghouse().host();
    if (POwner == nullptr)
    {
        POwner = PChar;
    }

    const bool inMogHouse        = PChar->inMogHouse();
    const bool inMHinHomeNation  = inMogHouse && charutils::IsHomeNation(POwner->profile.nation, zoneutils::GetCurrentRegion(PChar->getZone()));
    const bool onMH2F            = POwner->profile.mhflag & 0x40;
    const bool orchestrionPlaced = charutils::isOrchestrionPlaced(POwner);

    // NOTE: We're not changing the NPC's status to NORMAL here, because we don't want them to be visible to all players.
    //     : We're sending updates AS IF they were visible, but only to this current player based on their conditions.
    const auto toggleVisibilityForPlayer = [PChar](CBaseEntity* PEntity, bool visible)
    {
        if (visible)
        {
            PEntity->status = xi::Status::Normal;
        }
        else
        {
            PEntity->status = xi::Status::Disappear;
        }

        PChar->updateEntityPacket(PEntity, ENTITY_SPAWN, UPDATE_ALL_MOB);
        PEntity->status = xi::Status::Disappear;
    };

    for (const auto& [_, PCurrentEntity] : m_npcList)
    {
        // TODO: Come up with a sane way to mark "You only" NPCs

        if (PCurrentEntity->name == "Moogle" && PCurrentEntity->loc.p.z == 1.5 && PCurrentEntity->look.face == 0x52)
        {
            toggleVisibilityForPlayer(PCurrentEntity, inMogHouse && !onMH2F);
            continue;
        }

        if (PCurrentEntity->name == "Symphonic_Curator")
        {
            toggleVisibilityForPlayer(PCurrentEntity, inMHinHomeNation && orchestrionPlaced);
            continue;
        }
    }
}

void CZoneEntities::SpawnTransport(CCharEntity* PChar)
{
    TracyZoneScoped;

    FOR_EACH_PAIR_CAST_SECOND(CNpcEntity*, PEntity, m_TransportList)
    {
        if (!PEntity->alwaysRelevant())
        {
            continue;
        }

        PChar->updateEntityPacket(PEntity, ENTITY_SPAWN, UPDATE_ALL_MOB);
    }
}

auto CZoneEntities::GetEntity(uint16 targid, uint8 filter) -> CBaseEntity*
{
    const auto findEntity = [&](const EntityList_t& entityList) -> CBaseEntity*
    {
        const auto it = entityList.find(targid);
        if (it != entityList.end())
        {
            return it->second;
        }
        return nullptr;
    };

    if (targid < 0x400)
    {
        if (filter & TYPE_MOB)
        {
            if (const auto& PEntity = findEntity(m_mobList))
            {
                return PEntity;
            }
        }
        if (filter & TYPE_NPC)
        {
            if (const auto& PEntity = findEntity(m_npcList))
            {
                return PEntity;
            }
        }
        if (filter & TYPE_SHIP)
        {
            if (const auto& PEntity = findEntity(m_TransportList))
            {
                return PEntity;
            }
        }
    }
    else if (targid < 0x700)
    {
        if (filter & TYPE_PC)
        {
            if (const auto& PEntity = findEntity(m_charList))
            {
                return PEntity;
            }
        }
    }
    else if (targid < 0x1000) // 1792 - 4096 are dynamic entities
    {
        if (filter & TYPE_PET)
        {
            if (const auto& PEntity = findEntity(m_petList))
            {
                return PEntity;
            }
        }
        if (filter & TYPE_TRUST)
        {
            if (const auto& PEntity = findEntity(m_trustList))
            {
                return PEntity;
            }
        }
        if (filter & TYPE_NPC)
        {
            if (const auto& PEntity = findEntity(m_npcList))
            {
                return PEntity;
            }
        }
        if (filter & TYPE_MOB)
        {
            if (const auto& PEntity = findEntity(m_mobList))
            {
                return PEntity;
            }
        }
    }
    else
    {
        ShowError("Trying to get entity outside of valid id bounds (%u)", targid);
    }

    return nullptr;
}

void CZoneEntities::SavePlayTime()
{
    TracyZoneScoped;

    FOR_EACH_PAIR_CAST_SECOND(CCharEntity*, PChar, m_charList)
    {
        charutils::SavePlayTime(PChar);
    }
}

auto CZoneEntities::GetCharByName(const std::string& name) -> CCharEntity*
{
    TracyZoneScoped;

    FOR_EACH_PAIR_CAST_SECOND(CCharEntity*, PCurrentChar, m_charList)
    {
        if (strcmpi(PCurrentChar->getName().c_str(), name.c_str()) == 0)
        {
            return PCurrentChar;
        }
    }
    return nullptr;
}

auto CZoneEntities::GetCharByID(uint32 id) -> CCharEntity*
{
    FOR_EACH_PAIR_CAST_SECOND(CCharEntity*, PCurrentChar, m_charList)
    {
        if (PCurrentChar->id == id)
        {
            return PCurrentChar;
        }
    }
    return nullptr;
}

void CZoneEntities::UpdateEntityPacket(CBaseEntity* PEntity, ENTITYUPDATE type, uint8 updatemask, bool alwaysInclude)
{
    TracyZoneScopedN("CZoneEntities::UpdateEntityPacket");

    // Do not send packets that are updates of a hidden GM
    if (auto* PChar = dynamic_cast<CCharEntity*>(PEntity))
    {
        if (PChar->m_isGMHidden && type != ENTITY_DESPAWN)
        {
            return;
        }
    }

    if (PEntity->objtype == TYPE_NPC)
    {
        if (static_cast<CNpcEntity*>(PEntity)->alwaysRelevant())
        {
            alwaysInclude = true;
        }
    }

    // Grid-accelerated recipient selection for the common ENTITY_UPDATE case: instead of scanning
    // every player in the zone (O(P) per broadcast -> O(P^2)/tick), query the spatial hash for the
    // players near the entity.
    if (type == ENTITY_UPDATE && !alwaysInclude && spatialGrid_.size() > 0)
    {
        spatialGrid_.forEachInRange(
            PEntity->loc.p,
            ENTITY_RENDER_DISTANCE,
            [&](CBaseEntity* candidate)
            {
                auto* PCurrentChar = dynamic_cast<CCharEntity*>(candidate);
                if (!PCurrentChar || PCurrentChar == PEntity)
                {
                    return;
                }
                if (charutils::hasEntitySpawned(PCurrentChar, PEntity))
                {
                    PCurrentChar->updateEntityPacket(PEntity, type, updatemask);
                }
            });

        return;
    }

    FOR_EACH_PAIR_CAST_SECOND(CCharEntity*, PCurrentChar, m_charList)
    {
        if (PCurrentChar == PEntity)
        {
            continue;
        }

        if (alwaysInclude || type == ENTITY_SPAWN || type == ENTITY_DESPAWN || charutils::hasEntitySpawned(PCurrentChar, PEntity))
        {
            PCurrentChar->updateEntityPacket(PEntity, type, updatemask);
        }
    }
}

void CZoneEntities::PushPacket(CBaseEntity* PEntity, GLOBAL_MESSAGE_TYPE message_type, const std::unique_ptr<CBasicPacket>& packet)
{
    TracyZoneScopedN("CZoneEntities::PushPacket");
    TracyZoneHex16(packet->getType());

    if (!packet)
    {
        return;
    }

    const auto* PSourceChar = dynamic_cast<const CCharEntity*>(PEntity);

    // Do not send packets that are updates of a hidden GM..
    if (packet->getType() == 0x00D && PSourceChar)
    {
        // Ensure this packet is not despawning us..
        if (PSourceChar->m_isGMHidden && packet->ref<uint8>(0x0A) != 0x20)
        {
            return;
        }
    }

    if (!m_charList.empty())
    {
        // clang-format off
        switch (message_type)
        {
            case CHAR_INRANGE_SELF: // NOTE!!!: This falls through to CHAR_INRANGE so both self and the local area get the packet
            {
                TracyZoneCString("CHAR_INRANGE_SELF");
                if (auto* PChar = dynamic_cast<CCharEntity*>(PEntity))
                {
                    PChar->pushPacket(packet->copy());
                }
            }
            [[fallthrough]];
            case CHAR_INRANGE:
            {
                TracyZoneCString("CHAR_INRANGE");
                // TODO: rewrite packet handlers and use enums instead of rawdog packet ids
                // 30 yalms if action packet, 50 otherwise
                const int checkDistance = packet->getType() == 0x0028 ? 30 : 50;

                FOR_EACH_PAIR_CAST_SECOND(CCharEntity*, PCurrentChar, m_charList)
                {
                    if (PEntity != PCurrentChar)
                    {
                        if (isWithinDistance(PEntity->loc.p, PCurrentChar->loc.p, checkDistance) &&
                            (!PSourceChar || PSourceChar->m_moghouseID == PCurrentChar->m_moghouseID))
                        {
                            uint16 packetType = packet->getType();
                            if
                                ((packetType == 0x00E && // Entity Update
                                (packet->ref<uint8>(0x0A) != 0x20 ||
                                packet->ref<uint8>(0x0A) != 0x0F)) ||
                                packetType == 0x028) // Action packet
                            {
                                uint32 id           = 0;
                                uint16 targid       = 0;
                                CBaseEntity* entity = nullptr;

                                if (packetType == 0x00E) // Entity update
                                {
                                    id     = packet->ref<uint32>(0x04);
                                    targid = packet->ref<uint16>(0x08);
                                    entity = GetEntity(targid);
                                }
                                else if (packetType == 0x028) // Action packet
                                {
                                    id     = packet->ref<uint32>(0x05);
                                    // Try char
                                    entity = GetCharByID(id);

                                    // Try everything else
                                    if (!entity)
                                    {
                                        entity = zoneutils::GetEntity(id);
                                    }
                                }

                                // If everything else failed
                                if (!entity)
                                {
                                    // No target entity in spawnlists found, so we're just going to skip this packet
                                    break;
                                }

                                auto pushPacketIfInSpawnList = [&](CCharEntity* PChar, SpawnIDList_t const& spawnlist)
                                {
                                    if (spawnlist.contains(id))
                                    {
                                        PChar->pushPacket(packet->copy());
                                    }
                                };

                                switch(entity->objtype)
                                {
                                    case TYPE_MOB:
                                        pushPacketIfInSpawnList(PCurrentChar, PCurrentChar->SpawnMOBList);
                                        break;
                                    case TYPE_NPC:
                                        pushPacketIfInSpawnList(PCurrentChar, PCurrentChar->SpawnNPCList);
                                        break;
                                    case TYPE_PET:
                                        pushPacketIfInSpawnList(PCurrentChar, PCurrentChar->SpawnPETList);
                                        break;
                                    case TYPE_TRUST:
                                        pushPacketIfInSpawnList(PCurrentChar, PCurrentChar->SpawnTRUSTList);
                                        break;
                                    case TYPE_PC:
                                        pushPacketIfInSpawnList(PCurrentChar, PCurrentChar->SpawnPCList);
                                        break;
                                    default:
                                        break;
                                }
                            }
                            else
                            {
                                PCurrentChar->pushPacket(packet->copy());
                            }
                        }
                    }
                }
            }
            break;
            case CHAR_INSHOUT:
            {
                TracyZoneCString("CHAR_INSHOUT");
                FOR_EACH_PAIR_CAST_SECOND(CCharEntity*, PCurrentChar, m_charList)
                {
                    if (PEntity != PCurrentChar)
                    {
                        if (distance(PEntity->loc.p, PCurrentChar->loc.p) < 180.0f &&
                            (!PSourceChar || PSourceChar->m_moghouseID == PCurrentChar->m_moghouseID))
                        {
                            PCurrentChar->pushPacket(packet->copy());
                        }
                    }
                }
            }
            break;
            case CHAR_INZONE:
            {
                TracyZoneCString("CHAR_INZONE");
                FOR_EACH_PAIR_CAST_SECOND(CCharEntity*, PCurrentChar, m_charList)
                {
                    if (!PCurrentChar->inMogHouse())
                    {
                        if (PEntity != PCurrentChar)
                        {
                            PCurrentChar->pushPacket(packet->copy());
                        }
                    }
                }
            }
            break;
        }
        // clang-format on
    }
}

void CZoneEntities::WideScan(CCharEntity* PChar, uint16 radius)
{
    TracyZoneScoped;

    const auto& charPos   = PChar->loc.p;
    const auto  charFloor = m_zone->xiMesh()->getFloorId(charPos.x, charPos.y, charPos.z);

    auto isSameFloor = [&](const CBaseEntity* PEntity) -> bool
    {
        const auto& pos = PEntity->loc.p;
        return m_zone->xiMesh()->getFloorId(pos.x, pos.y, pos.z) == charFloor;
    };

    PChar->pushPacket<GP_SERV_COMMAND_TRACKING_STATE>(GP_TRACKING_STATE::ListStart);
    for (const EntityList_t* entityList : { &m_npcList, &m_mobList })
    {
        for (const auto& [_, PEntity] : *entityList)
        {
            if (PEntity->isWideScannable() && isWithinDistance(PChar->loc.p, PEntity->loc.p, radius) && isSameFloor(PEntity))
            {
                PChar->pushPacket<GP_SERV_COMMAND_TRACKING_LIST>(PChar, PEntity);
            }
        }
    }
    PChar->pushPacket<GP_SERV_COMMAND_TRACKING_STATE>(GP_TRACKING_STATE::ListEnd);
}

auto CZoneEntities::mobTick(CMobEntity* PMob, timer::time_point tick) -> Task<void>
{
    TracyZoneScoped;
    TracyZoneString(PMob->getName());

    ShowTraceFmt("CZoneEntities::ZoneServer: Mob: {} ({})", PMob->getName(), PMob->id);

    PMob->PRecastContainer->Check();

    PMob->StatusEffectContainer->CheckEffectsExpiry(tick);
    if (tick > m_EffectCheckTime)
    {
        PMob->StatusEffectContainer->TickRegen(tick);
        PMob->StatusEffectContainer->TickEffects(tick);
    }

    co_await PMob->PAI->Tick(tick);

    // This is only valid for dynamic entities
    if (PMob->status == xi::Status::Disappear && PMob->m_bReleaseTargIDOnDisappear)
    {
        if (PMob->PPet != nullptr)
        {
            PMob->PPet->PMaster = nullptr;
        }

        if (PMob->PMaster != nullptr)
        {
            PMob->PMaster->PPet = nullptr;
        }

        FOR_EACH_PAIR_CAST_SECOND(CMobEntity*, POtherMob, m_mobList)
        {
            POtherMob->PEnmityContainer->Clear(PMob->id);
        }

        if (PMob->PParty)
        {
            PMob->PParty->RemoveMember(PMob);
        }

        FOR_EACH_PAIR_CAST_SECOND(CCharEntity*, PChar, m_charList)
        {
            if (PChar->PClaimedMob == PMob)
            {
                PChar->PClaimedMob = nullptr;
            }

            if (PChar->SpawnMOBList.contains(PMob->id))
            {
                PChar->SpawnMOBList.erase(PMob->id);
            }
        }

        m_mobsToDelete.emplace_back(PMob);
        co_return;
    }

    if (PMob->allegiance == xi::Allegiance::Player && PMob->m_isAggroable)
    {
        m_aggroableMobs.emplace_back(PMob);
    }

    co_return;
}

auto CZoneEntities::mobAggroCheck(CMobEntity* PMob, timer::time_point tick) -> Task<void>
{
    TracyZoneScoped;
    TracyZoneString(PMob->getName());

    ShowTraceFmt("CZoneEntities::ZoneServer: Mob Aggro: {} ({})", PMob->getName(), PMob->id);

    const auto checkCandidate = [&](CMobEntity* PCurrentMob)
    {
        const auto isInHeightRange = isWithinVerticalDistance(PMob, PCurrentMob);
        const auto isInRange       = isWithinDistance(PMob->loc.p, PCurrentMob->loc.p, ENTITY_RENDER_DISTANCE);

        if (PCurrentMob != nullptr && PCurrentMob->isAlive() && PMob->allegiance != PCurrentMob->allegiance && isInHeightRange && isInRange)
        {
            CMobController* PController = static_cast<CMobController*>(PCurrentMob->PAI->GetController());
            if (PController != nullptr && PController->CanAggroTarget(PMob))
            {
                PCurrentMob->PAI->Engage(PMob->entityId());
            }
        }
    };

    // Only visit mobs in the 3x3 cell block around PMob, instead of every mob in the zone.
    spatialGrid_.forEachInRange(
        PMob->loc.p,
        ENTITY_RENDER_DISTANCE,
        [&](CBaseEntity* entity)
        {
            if (entity->objtype == TYPE_MOB)
            {
                checkCandidate(static_cast<CMobEntity*>(entity));
            }
        });

    co_return;
}

auto CZoneEntities::npcTick(CNpcEntity* PNpc, timer::time_point tick) -> Task<void>
{
    TracyZoneScoped;
    TracyZoneString(PNpc->getName());

    ShowTraceFmt("CZoneEntities::ZoneServer: NPC: {} ({})", PNpc->getName(), PNpc->id);

    co_await PNpc->PAI->Tick(tick);

    // This is only valid for dynamic entities
    if (PNpc->status == xi::Status::Disappear && PNpc->m_bReleaseTargIDOnDisappear)
    {
        FOR_EACH_PAIR_CAST_SECOND(CCharEntity*, PChar, m_charList)
        {
            if (PChar->SpawnNPCList.contains(PNpc->id))
            {
                PChar->SpawnNPCList.erase(PNpc->id);
            }
        }

        m_npcsToDelete.emplace_back(PNpc);
        co_return;
    }

    co_return;
}

auto CZoneEntities::petTick(CPetEntity* PPet, timer::time_point tick) -> Task<void>
{
    TracyZoneScoped;
    TracyZoneString(PPet->getName());

    // TODO: The static_cast in this loop includes Battlefield Allies. Allies shouldn't be handled here in
    //     : this way, but we need to do this to keep allies working (for now).
    ShowTraceFmt("CZoneEntities::ZoneServer: Pet: {} ({})", PPet->getName(), PPet->id);

    // TODO: Is this still necessary?

    // Pets specifically need to have their AI tick skipped if they're marked for deletion
    // to prevent a number of issues which can result from a pet having a deleted/nullptr'd PMaster
    if (PPet->status == xi::Status::Disappear)
    {
        FOR_EACH_PAIR_CAST_SECOND(CMobEntity*, PCurrentMob, m_mobList)
        {
            PCurrentMob->PEnmityContainer->Clear(PPet->id);
        }

        FOR_EACH_PAIR_CAST_SECOND(CCharEntity*, PChar, m_charList)
        {
            if (PChar->SpawnPETList.contains(PPet->id))
            {
                PChar->SpawnPETList.erase(PPet->id);
            }
        }

        m_petsToDelete.emplace_back(PPet);
        co_return;
    }

    PPet->PRecastContainer->Check();
    PPet->StatusEffectContainer->CheckEffectsExpiry(tick);
    if (tick > m_EffectCheckTime)
    {
        PPet->StatusEffectContainer->TickRegen(tick);
        PPet->StatusEffectContainer->TickEffects(tick);
    }

    co_await PPet->PAI->Tick(tick);

    co_return;
}

auto CZoneEntities::trustTick(CTrustEntity* PTrust, timer::time_point tick) -> Task<void>
{
    TracyZoneScoped;
    TracyZoneString(PTrust->getName());

    ShowTraceFmt("CZoneEntities::ZoneServer: Trust: {} ({})", PTrust->getName(), PTrust->id);

    PTrust->PRecastContainer->Check();
    PTrust->StatusEffectContainer->CheckEffectsExpiry(tick);
    if (tick > m_EffectCheckTime)
    {
        PTrust->StatusEffectContainer->TickRegen(tick);
        PTrust->StatusEffectContainer->TickEffects(tick);
    }

    co_await PTrust->PAI->Tick(tick);

    if (PTrust->status == xi::Status::Disappear)
    {
        FOR_EACH_PAIR_CAST_SECOND(CMobEntity*, PCurrentMob, m_mobList)
        {
            PCurrentMob->PEnmityContainer->Clear(PTrust->id);
        }

        FOR_EACH_PAIR_CAST_SECOND(CCharEntity*, PChar, m_charList)
        {
            if (PChar->SpawnTRUSTList.contains(PTrust->id))
            {
                PChar->SpawnTRUSTList.erase(PTrust->id);
            }
        }

        m_trustsToDelete.emplace_back(PTrust);
        co_return;
    }

    co_return;
}

auto CZoneEntities::charTick(CCharEntity* PChar, timer::time_point tick) -> Task<void>
{
    TracyZoneScoped;
    TracyZoneString(PChar->getName());

    ShowTraceFmt("CZoneEntities::ZoneServer: Char: {} ({})", PChar->getName(), PChar->id);

    if (PChar->status != xi::Status::Shutdown)
    {
        PChar->PRecastContainer->Check();

        PChar->StatusEffectContainer->CheckEffectsExpiry(tick);
        if (tick > m_EffectCheckTime)
        {
            PChar->StatusEffectContainer->TickRegen(tick);
            PChar->StatusEffectContainer->TickEffects(tick);
        }

        co_await PChar->PAI->Tick(tick);

        if (PChar->PTreasurePool)
        {
            PChar->PTreasurePool->checkItems(tick);
        }
    }

    if (PChar->requestedZoneChange || PChar->requestedWarp != WarpRequest::None || PChar->status == xi::Status::Shutdown)
    {
        m_charsToChangeZone.insert(PChar);
    }

    co_return;
}

auto CZoneEntities::ZoneServer(timer::time_point tick) -> Task<void>
{
    TracyZoneScopedN("CZoneEntities::ZoneServer");
    TracyZoneString(m_zone->getName());
    LogWith({ "zone", { { "name", m_zone->getName() }, { "id", m_zone->GetID() } } });

    luautils::OnZoneTick(this->m_zone);

    rebuildSpatialGrid();

    // Snapshot each list, then tick inline.
    tickEntityScratch_.clear();
    FOR_EACH_PAIR_CAST_SECOND(CMobEntity*, PMob, m_mobList)
    {
        if (!PMob || (PMob->PBattlefield && PMob->PBattlefield->CanCleanup()))
        {
            continue;
        }

        tickEntityScratch_.push_back(PMob);
    }

    for (auto* PEntity : tickEntityScratch_)
    {
        co_await mobTick(static_cast<CMobEntity*>(PEntity), tick);
    }

    // Check to see if any aggroable mobs should be aggroed by other mobs (snapshot then run inline).
    tickEntityScratch_.assign(m_aggroableMobs.begin(), m_aggroableMobs.end());
    for (auto* PEntity : tickEntityScratch_)
    {
        co_await mobAggroCheck(static_cast<CMobEntity*>(PEntity), tick);
    }

    //
    // NPC tick logic
    //

    tickEntityScratch_.clear();
    FOR_EACH_PAIR_CAST_SECOND(CNpcEntity*, PNpc, m_npcList)
    {
        tickEntityScratch_.push_back(PNpc);
    }

    for (auto* PEntity : tickEntityScratch_)
    {
        co_await npcTick(static_cast<CNpcEntity*>(PEntity), tick);
    }

    //
    // Pet tick logic
    //

    tickEntityScratch_.clear();
    FOR_EACH_PAIR_CAST_SECOND(CPetEntity*, PPet, m_petList)
    {
        tickEntityScratch_.push_back(PPet);
    }

    for (auto* PEntity : tickEntityScratch_)
    {
        co_await petTick(static_cast<CPetEntity*>(PEntity), tick);
    }

    //
    // Trust tick logic
    //

    tickEntityScratch_.clear();
    FOR_EACH_PAIR_CAST_SECOND(CTrustEntity*, PTrust, m_trustList)
    {
        tickEntityScratch_.push_back(PTrust);
    }

    for (auto* PEntity : tickEntityScratch_)
    {
        co_await trustTick(static_cast<CTrustEntity*>(PEntity), tick);
    }

    //
    // Char tick logic
    //

    tickEntityScratch_.clear();
    FOR_EACH_PAIR_CAST_SECOND(CCharEntity*, PChar, m_charList)
    {
        tickEntityScratch_.push_back(PChar);
    }

    for (auto* PEntity : tickEntityScratch_)
    {
        co_await charTick(static_cast<CCharEntity*>(PEntity), tick);
    }

    //
    // Cleanup logic
    //

    auto forgetEventTarget = [&](const CBaseEntity* PEntity)
    {
        FOR_EACH_PAIR_CAST_SECOND(CCharEntity*, PChar, m_charList)
        {
            if (PChar->currentEvent->targetEntity == PEntity)
            {
                PChar->currentEvent->targetEntity = nullptr;
            }

            if (PChar->eventPreparation->targetEntity == PEntity)
            {
                PChar->eventPreparation->targetEntity = nullptr;
            }

            for (auto* PEvent : PChar->eventQueue)
            {
                if (PEvent->targetEntity == PEntity)
                {
                    PEvent->targetEntity = nullptr;
                }
            }
        }
    };

    for (const auto* PMob : m_mobsToDelete)
    {
        if (auto itr = m_mobList.find(PMob->targid); itr != m_mobList.end())
        {
            forgetEventTarget(PMob);
            onEntityDespawned(itr->second);
            m_mobList.erase(itr);
            m_dynamicTargIdsToDelete.emplace_back(PMob->targid, timer::now());
            destroy(PMob);
        }
    }

    for (const auto* PNpc : m_npcsToDelete)
    {
        if (auto itr = m_npcList.find(PNpc->targid); itr != m_npcList.end())
        {
            forgetEventTarget(PNpc);
            onEntityDespawned(itr->second);
            m_npcList.erase(itr);
            m_dynamicTargIdsToDelete.emplace_back(PNpc->targid, timer::now());
            destroy(PNpc);
        }
    }

    for (const auto* PPet : m_petsToDelete)
    {
        if (auto itr = m_petList.find(PPet->targid); itr != m_petList.end())
        {
            onEntityDespawned(itr->second);
            m_petList.erase(itr);
            m_dynamicTargIdsToDelete.emplace_back(PPet->targid, timer::now());
            destroy(PPet);
        }
    }

    for (const auto* PTrust : m_trustsToDelete)
    {
        if (auto itr = m_trustList.find(PTrust->targid); itr != m_trustList.end())
        {
            onEntityDespawned(itr->second);
            m_trustList.erase(itr);
            m_dynamicTargIdsToDelete.emplace_back(PTrust->targid, timer::now());
            destroy(PTrust);
        }
    }

    // Forcibly insert a yield here, so we allow other tasks (other zone ticks, etc.) to be
    // progressed while we deal with this non-client facing work when we can.
    co_await scheduler_.yield();

    //
    // Process players waiting to zone.
    // If lazy loading a zone, the players may get processed on the next tick.
    //

    auto processedCount = 0U;

    auto it = m_charsToChangeZone.begin();
    while (it != m_charsToChangeZone.end())
    {
        auto* PChar       = *it;
        bool  shouldErase = false;

        // charTick adds the char back each tick, so it moves once canZoneOut(). A logout goes now.
        if (PChar->status != xi::Status::Shutdown && !PChar->PSession->canZoneOut())
        {
            it = m_charsToChangeZone.erase(it);
            continue;
        }

        auto ipp = zoneutils::GetZoneIPP(PChar->loc.destination);
        if (ipp == 0 && PChar->status != xi::Status::Shutdown)
        {
            ShowWarning(fmt::format("Char {} requested zone ({}) returned IPP of 0", PChar->name, PChar->loc.destination));
            shouldErase = true;
        }
        else if (PChar->status == xi::Status::Shutdown)
        {
            PChar->clearPacketList();
            charutils::ForceLogout(PChar);
            shouldErase = true;
        }
        else if (PChar->requestedWarp != WarpRequest::None)
        {
            const bool ready = co_await zoneutils::IsZoneReady(scheduler_, config_, PChar->profile.home_point.destination);
            if (ready)
            {
                PChar->clearPacketList();

                const bool revive = PChar->requestedWarp == WarpRequest::HomePoint && PChar->isDead();
                if (charutils::HomePoint(PChar, revive))
                {
                    shouldErase = true;
                }
            }
        }
        else if (PChar->loc.destination != ZONE_NO_DESTINATION)
        {
            const bool ready = co_await zoneutils::IsZoneReady(scheduler_, config_, PChar->loc.destination);
            if (ready)
            {
                PChar->clearPacketList();
                if (charutils::SendToZone(PChar, PChar->loc.destination))
                {
                    shouldErase = true;
                }
            }
        }

        if (shouldErase)
        {
            charutils::removeCharFromZone(PChar);
            it = m_charsToChangeZone.erase(it); // Erase and get next iterator
        }
        else
        {
            ++it; // Move to next element if we didn't erase
        }

        // We're going to yield to the scheduler every 16 players we process to ensure
        // we don't starve the main thread during huge spikes of player zoning.
        if (++processedCount % 16 == 0)
        {
            co_await scheduler_.yield();
        }
    }

    // Forcibly insert a yield here, so we allow other tasks (other zone ticks, etc.) to be
    // progressed while we deal with this non-client facing work when we can.
    co_await scheduler_.yield();

    //
    // Processing offsets
    //

    if (tick > m_EffectCheckTime)
    {
        m_EffectCheckTime = m_EffectCheckTime + 3s > tick ? m_EffectCheckTime + 3s : tick + 3s;
    }

    if (tick > m_computeTime && !m_charTargIds.empty())
    {
        m_computeTime = tick + 567ms;

        std::set<uint16>::iterator charTargIdIter = m_charTargIds.lower_bound(m_lastCharComputeTargId);
        if (charTargIdIter == m_charTargIds.end())
        {
            charTargIdIter = m_charTargIds.begin();
        }

        std::size_t maxIterations = std::min<std::size_t>(m_charTargIds.size(), std::min<std::size_t>(10000U / m_charTargIds.size(), 20U));

        for (std::size_t i = 0; i < maxIterations; i++)
        {
            CCharEntity* PChar = static_cast<CCharEntity*>(m_charList[*charTargIdIter]);
            ++charTargIdIter;

            if (charTargIdIter == m_charTargIds.end())
            {
                charTargIdIter = m_charTargIds.begin();
            }

            if (PChar && PChar->requestedInfoSync)
            {
                PChar->requestedInfoSync = false;
                SpawnPCs(PChar);
            }
        }

        m_lastCharComputeTargId = *charTargIdIter;
    }

    //
    // Module hooks
    //

    moduleutils::OnZoneTick(m_zone);

    //
    // Clear intermediate containers
    //

    m_mobsToDelete.clear();
    m_npcsToDelete.clear();
    m_petsToDelete.clear();
    m_trustsToDelete.clear();
    m_aggroableMobs.clear();

    co_return;
}

auto CZoneEntities::GetZone() -> CZone*
{
    return m_zone;
}

auto CZoneEntities::GetEffectCheckTime() const -> timer::time_point
{
    return m_EffectCheckTime;
}

auto CZoneEntities::GetCharList() const -> const EntityList_t&
{
    return m_charList;
}

auto CZoneEntities::GetMobList() const -> const EntityList_t&
{
    return m_mobList;
}
