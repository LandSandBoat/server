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

#include "common/logging.h"
#include "common/timer.h"

#include "ai/ai_container.h"
#include "battlefield.h"
#include "common/lua.h"
#include "data/enums/mob_mod.h"
#include "entities/char_entity.h"
#include "entities/mob_entity.h"
#include "entities/npc_entity.h"
#include "entities/trust_entity.h"
#include "lua/luautils.h"
#include "lua_base_entity.h"
#include "lua_battlefield.h"
#include "utils/mobutils.h"
#include "utils/zoneutils.h"

CLuaBattlefield::CLuaBattlefield(CBattlefield* PBattlefield)
: m_PLuaBattlefield(PBattlefield)
{
    if (PBattlefield == nullptr)
    {
        ShowError("CLuaBattlefield created with nullptr instead of valid CBattlefield*!");
    }
}

auto CLuaBattlefield::getID() -> uint16
{
    return m_PLuaBattlefield->GetID();
}

auto CLuaBattlefield::getZoneID() -> xi::ZoneId
{
    return m_PLuaBattlefield->GetZoneID();
}

auto CLuaBattlefield::getArea() -> uint8
{
    return m_PLuaBattlefield->GetArea();
}

auto CLuaBattlefield::getTimeLimit() -> uint32
{
    return static_cast<uint32>(timer::count_seconds(m_PLuaBattlefield->GetTimeLimit()));
}

auto CLuaBattlefield::getTimeInside() -> uint32
{
    return static_cast<uint32>(timer::count_seconds(m_PLuaBattlefield->GetTimeInside()));
}

auto CLuaBattlefield::getRemainingTime() -> uint32
{
    return static_cast<uint32>(timer::count_seconds(m_PLuaBattlefield->GetRemainingTime()));
}

auto CLuaBattlefield::getWipeTime() -> uint32
{
    return static_cast<uint32>(timer::count_seconds(m_PLuaBattlefield->GetWipeTime()));
}

auto CLuaBattlefield::getMaxParticipants() -> uint32
{
    return static_cast<uint32>(m_PLuaBattlefield->GetMaxParticipants());
}

auto CLuaBattlefield::getPlayerCount() -> uint32
{
    return static_cast<uint32>(m_PLuaBattlefield->GetPlayerCount());
}

auto CLuaBattlefield::getPlayers() -> sol::table
{
    auto table = lua.create_table();
    // clang-format off
    m_PLuaBattlefield->ForEachPlayer([&](CCharEntity* PChar)
    {
        if (PChar)
        {
            table.add(PChar);
        }
    });
    // clang-format on
    return table;
}

auto CLuaBattlefield::getPlayersAndTrusts() -> sol::table
{
    auto table = lua.create_table();
    // clang-format off
    m_PLuaBattlefield->ForEachPlayer([&](CCharEntity* PChar)
    {
        if (PChar)
        {
            table.add(PChar);
            for (auto const& PTrust : PChar->PTrusts)
            {
                table.add(CLuaBaseEntity(PTrust));
            }
        }
    });
    // clang-format on
    return table;
}

auto CLuaBattlefield::getMobs(bool required, bool adds) -> sol::table
{
    auto table = lua.create_table();

    if (required && !m_PLuaBattlefield->m_RequiredEnemyList.empty())
    {
        // clang-format off
        m_PLuaBattlefield->ForEachRequiredEnemy(
        [&](CMobEntity* PMob)
        {
            table.add(CLuaBaseEntity(PMob));
        });
        // clang-format on
    }

    if (adds && !m_PLuaBattlefield->m_AdditionalEnemyList.empty())
    {
        // clang-format off
        m_PLuaBattlefield->ForEachAdditionalEnemy(
        [&](CMobEntity* PMob)
        {
            table.add(CLuaBaseEntity(PMob));
        });
        // clang-format on
    }

    return table;
}

auto CLuaBattlefield::getNPCs() -> sol::table
{
    auto table = lua.create_table();
    // clang-format off
    m_PLuaBattlefield->ForEachNpc(
    [&](CNpcEntity* PNpc)
    {
        table.add(CLuaBaseEntity(PNpc));
    });
    // clang-format on
    return table;
}

auto CLuaBattlefield::getAllies() -> sol::table
{
    auto table = lua.create_table();
    // clang-format off
    m_PLuaBattlefield->ForEachAlly(
    [&](CMobEntity* PAlly)
    {
        table.add(CLuaBaseEntity(PAlly));
    });
    // clang-format on
    return table;
}

auto CLuaBattlefield::getRecord() -> std::tuple<std::string, uint32, uint32>
{
    const auto& record = m_PLuaBattlefield->GetRecord();

    auto   name = record.name;
    uint32 time = timer::count_seconds(record.time);
    uint32 size = static_cast<uint32>(record.partySize);

    return std::make_tuple(name, time, size);
}

auto CLuaBattlefield::getStatus() -> uint8
{
    return m_PLuaBattlefield->GetStatus();
}

auto CLuaBattlefield::getLocalVar(const std::string& name) -> uint64_t
{
    return m_PLuaBattlefield->GetLocalVar(name);
}

auto CLuaBattlefield::getLastTimeUpdate() -> uint32
{
    auto count = timer::count_seconds(m_PLuaBattlefield->GetLastTimeUpdate());
    return count;
}

auto CLuaBattlefield::getInitiator() -> std::pair<uint32, std::string>
{
    const auto& initiator = m_PLuaBattlefield->GetInitiator();
    return std::make_pair(initiator.id, initiator.name);
}

auto CLuaBattlefield::getArmouryCrate() -> uint32
{
    return m_PLuaBattlefield->GetArmouryCrate();
}

void CLuaBattlefield::setLocalVar(const std::string& name, uint64_t value)
{
    m_PLuaBattlefield->SetLocalVar(name, value);
}

void CLuaBattlefield::setLastTimeUpdate(uint32 seconds)
{
    m_PLuaBattlefield->SetLastTimeUpdate(std::chrono::seconds(seconds));
}

void CLuaBattlefield::setTimeLimit(uint32 seconds)
{
    m_PLuaBattlefield->SetTimeLimit(std::chrono::seconds(seconds));
}

void CLuaBattlefield::setWipeTime(uint32 seconds)
{
    m_PLuaBattlefield->SetWipeTime(std::chrono::seconds(seconds));
}

void CLuaBattlefield::setRecord(const std::string& name, uint32 seconds)
{
    m_PLuaBattlefield->SetRecord(name, std::chrono::seconds(seconds), m_PLuaBattlefield->GetPlayerCount());
}

auto CLuaBattlefield::setStatus(uint8 status) -> bool
{
    return m_PLuaBattlefield->SetStatus(status);
}

auto CLuaBattlefield::insertEntity(uint16 targid, bool inBattlefield) -> CBaseEntity*
{
    BATTLEFIELDMOBCONDITION conditions = static_cast<BATTLEFIELDMOBCONDITION>(0);
    ENTITYTYPE              filter     = static_cast<ENTITYTYPE>(0x1F);

    auto* PEntity = m_PLuaBattlefield->GetZone()->GetEntity(targid, filter);

    if (PEntity)
    {
        m_PLuaBattlefield->InsertEntity(PEntity, inBattlefield, conditions);
        return PEntity;
    }

    ShowError("CLuaBattlefield::insertEntity - targid ID %u not found!", targid);
    return nullptr;
}

auto CLuaBattlefield::insertAlly(const std::string& name) -> CBaseEntity*
{
    auto* PAlly = mobutils::InstantiateAlly(m_PLuaBattlefield->GetZoneID(), name);
    if (PAlly)
    {
        m_PLuaBattlefield->InsertEntity(PAlly, true, CONDITION_NONE, true);
    }

    return PAlly;
}

auto CLuaBattlefield::cleanup(bool cleanup) -> bool
{
    return m_PLuaBattlefield->CanCleanup(cleanup);
}

void CLuaBattlefield::win()
{
    if (m_PLuaBattlefield->SetStatus(static_cast<uint8>(BATTLEFIELD_STATUS_WON)))
    {
        m_PLuaBattlefield->CanCleanup(true);
    }
}

void CLuaBattlefield::lose()
{
    if (m_PLuaBattlefield->SetStatus(static_cast<uint8>(BATTLEFIELD_STATUS_LOST)))
    {
        m_PLuaBattlefield->CanCleanup(true);
    }
}

void CLuaBattlefield::addGroups(const sol::table& groups, bool hasMultipleArenas)
{
    // get the global function "applyMixins"
    sol::function applyMixins = lua["applyMixins"];

    // Ensure that each area has its own super linking
    int16 superlinkId = 1000 * m_PLuaBattlefield->GetArea();
    // The lowest entity ID allowed within the battlefield. Used for battlefields with multiple areas.
    uint32 lowestId = UINT32_MAX;
    // The highest entity ID allowed within the battlefield
    uint32 highestId = 0;

    // Check if this Battlefield that can take place in multiple arenas (such as xNM fights)
    if (hasMultipleArenas)
    {
        std::set<uint32> entityIds;
        for (const auto& entry : groups)
        {
            QueryByNameResult_t groupEntities;
            sol::table          groupData = entry.second.as<sol::table>();

            auto groupMobs = groupData["mobs"];
            if (groupMobs.valid())
            {
                auto mobNames = groupMobs.get<std::vector<std::string>>();
                for (const std::string& name : mobNames)
                {
                    const QueryByNameResult_t& result = m_PLuaBattlefield->GetZone()->queryEntitiesByName(name);
                    for (CBaseEntity* entity : result)
                    {
                        entityIds.insert(entity->id);
                        lowestId  = std::min(lowestId, entity->id);
                        highestId = std::max(highestId, entity->id);
                    }
                }
            }
        }

        if (!entityIds.empty())
        {
            uint32 stride = uint32(entityIds.size()) / m_PLuaBattlefield->GetZone()->battlefieldHandler()->MaxBattlefieldAreas();

            // Look to see if there's an Armoury Crate within the group of monsters
            static const std::string ARMOURY_CRATE = "Armoury_Crate";

            uint32 armouryCrateOffset = 0;
            uint32 potentialCrateId   = lowestId + stride;
            while (potentialCrateId >= lowestId)
            {
                CBaseEntity* entity = zoneutils::GetEntity(potentialCrateId, TYPE_NPC);
                if (entity != nullptr && entity->name == ARMOURY_CRATE)
                {
                    armouryCrateOffset = potentialCrateId - lowestId;
                    // If an Armoury Crate is in the battlefield we need to account for it in the stride
                    ++stride;
                    break;
                }
                --potentialCrateId;
            }

            uint32 offset = stride * (m_PLuaBattlefield->GetArea() - 1);
            lowestId += offset;
            highestId = lowestId + stride - 1;
            if (armouryCrateOffset != 0)
            {
                m_PLuaBattlefield->setArmouryCrate(lowestId + armouryCrateOffset);
            }
        }
    }
    else
    {
        lowestId  = 0;
        highestId = UINT32_MAX;
    }

    // The entities to be added to the battlefield
    std::set<uint32> entities;
    std::set<uint32> spawnedEntities;
    std::set<uint32> explicitPartyEntities;

    std::vector<BattlefieldGroup> battlefieldGroups;
    for (const auto& entry : groups)
    {
        sol::table groupData = entry.second.as<sol::table>();

        QueryByNameResult_t groupEntities;

        // Lookup mob ids given the provided names
        auto groupMobs = groupData["mobs"];
        if (groupMobs.valid())
        {
            auto mobNames = groupMobs.get<std::vector<std::string>>();
            for (const std::string& name : mobNames)
            {
                const QueryByNameResult_t& result = m_PLuaBattlefield->GetZone()->queryEntitiesByName(name);
                for (CBaseEntity* entity : result)
                {
                    if (entity->id >= lowestId && entity->id <= highestId)
                    {
                        groupEntities.emplace_back(entity);
                        if (!entities.contains(entity->id))
                        {
                            m_PLuaBattlefield->InsertEntity(entity, true);
                            entities.insert(entity->id);
                        }
                    }
                }
            }
        }

        // Look to see if there have been any mob ids specifically set for this battlefield.
        auto groupMobIds = groupData["mobIds"];
        if (groupMobIds.valid())
        {
            auto addMobIdsForArea = [&](const std::vector<uint32>& mobIds)
            {
                for (uint32 mobid : mobIds)
                {
                    CBaseEntity* entity = zoneutils::GetEntity(mobid, TYPE_MOB);
                    if (entity != nullptr)
                    {
                        groupEntities.emplace_back(entity);
                        if (!entities.contains(entity->id))
                        {
                            m_PLuaBattlefield->InsertEntity(entity, true);
                            entities.insert(entity->id);
                        }
                    }
                }
            };

            if (hasMultipleArenas)
            {
                // Mob IDs need to be in the format of { { id, ... }, { ... } } with each subtable being an area
                auto  mobIds = groupMobIds.get<std::vector<std::vector<uint32>>>();
                uint8 area   = m_PLuaBattlefield->GetArea() - 1;

                if (area >= mobIds.size())
                {
                    ShowWarning("Battlefield Area is greated than groupMobIds size.");
                    return;
                }

                addMobIdsForArea(mobIds[area]);
            }
            else
            {
                auto mobIds = groupMobIds.get<std::vector<uint32>>();
                addMobIdsForArea(mobIds);
            }
        }

        BattlefieldGroup group;
        for (CBaseEntity* entity : groupEntities)
        {
            auto PMob = dynamic_cast<CMobEntity*>(entity);
            if (PMob == nullptr)
            {
                ShowError("PMob is null.");
                return;
            }

            // Restore modifiers here since we save the modifiers below but don't want any previous modifiers persisting
            PMob->restoreModifiers();
            PMob->restoreMobModifiers();

            group.mobIds.emplace_back(entity->id);
        }

        group.deathCallback       = groupData.get<sol::function>("death");
        group.allDeathCallback    = groupData.get<sol::function>("allDeath");
        group.randomDeathCallback = groupData.get<sol::function>("randomDeath");
        group.setupCallback       = groupData.get<sol::function>("setup");

        bool isParty = groupData.get_or("isParty", false);
        if (isParty)
        {
            CParty* party = nullptr;
            for (CBaseEntity* entity : groupEntities)
            {
                auto PMob = dynamic_cast<CMobEntity*>(entity);
                if (PMob == nullptr)
                {
                    ShowError("PMob is null.");
                    return;
                }

                // Leave existing party first before joining this new one
                if (PMob->PParty != nullptr)
                {
                    PMob->PParty->RemoveMember(PMob);
                }

                if (party == nullptr)
                {
                    party = new CParty(PMob);
                }
                else
                {
                    party->AddMember(PMob);
                }

                explicitPartyEntities.insert(entity->id);
            }
        }

        bool  superlink      = groupData.get_or("superlink", false);
        uint8 superlinkGroup = groupData.get_or("superlinkGroup", 0);

        if (superlink && superlinkGroup)
        {
            ShowWarning(fmt::format("Superlink bool and Group defined in the same mob group for Battlefield {}", m_PLuaBattlefield->GetID()));
        }

        if (superlink || superlinkGroup)
        {
            // Allow for all mobs existing in the battlefield to superlink and be
            // associated with other groups.

            // NOTE: Since this is battlefield specific, splitting the range for the
            // two options mid-way at 500.  If there becomes a need for more than 500,
            // these values will need to be adjusted.

            if (superlinkGroup)
            {
                superlinkId = 1000 * m_PLuaBattlefield->GetArea() + 500 + superlinkGroup;
            }
            else
            {
                ++superlinkId;
            }

            for (CBaseEntity* entity : groupEntities)
            {
                auto PMob = dynamic_cast<CMobEntity*>(entity);
                if (PMob == nullptr)
                {
                    ShowError("PMob is null.");
                    return;
                }

                PMob->setMobMod(xi::MobMod::Superlink, superlinkId);
                PMob->saveMobModifiers();
            }
        }

        bool stationary = groupData.get_or("stationary", true);
        if (stationary)
        {
            for (CBaseEntity* entity : groupEntities)
            {
                auto PMob = dynamic_cast<CMobEntity*>(entity);
                if (PMob == nullptr)
                {
                    ShowError("PMob is null.");
                    return;
                }

                PMob->setMobMod(xi::MobMod::RoamResetFacing, 1);
                PMob->m_maxRoamDistance = 0.5f;
                PMob->m_roamFlags |= xi::RoamFlag::Scripted;
                PMob->saveMobModifiers();
            }
        }

        auto mods = groupData["mods"];
        if (mods.valid())
        {
            for (CBaseEntity* entity : groupEntities)
            {
                auto PMob = dynamic_cast<CMobEntity*>(entity);
                if (PMob == nullptr)
                {
                    ShowError("PMob is null.");
                    return;
                }

                for (const auto& modifier : mods.get<sol::table>())
                {
                    PMob->setModifier(modifier.first.as<xi::Mod>(), modifier.second.as<uint16>());
                }
                PMob->saveModifiers();
            }
        }

        auto mobMods = groupData["mobMods"];
        if (mobMods.valid())
        {
            for (CBaseEntity* entity : groupEntities)
            {
                auto PMob = dynamic_cast<CMobEntity*>(entity);
                if (PMob == nullptr)
                {
                    ShowError("PMob is null.");
                    return;
                }

                for (const auto& modifier : mobMods.get<sol::table>())
                {
                    const auto mobMod = modifier.first.as<uint16>();
                    PMob->setMobMod(static_cast<xi::MobMod>(mobMod), modifier.second.as<uint16>());
                }
                PMob->saveMobModifiers();
            }
        }

        auto mixins = groupData["mixins"];
        if (mixins.valid() && applyMixins.valid())
        {
            // get the parameter "mixinOptions" (optional)
            auto mixinOptions = groupData["mixinOptions"];

            for (CBaseEntity* entity : groupEntities)
            {
                auto result = applyMixins(CLuaBaseEntity(entity), mixins, mixinOptions);
                if (!result.valid())
                {
                    sol::error err = result;
                    ShowError("luautils::applyMixins: %s", err.what());
                }
            }
        }

        auto initialize = groupData.get<sol::function>("initialize");
        if (initialize.valid())
        {
            auto mobs = lua.create_table();
            for (CBaseEntity* entity : groupEntities)
            {
                mobs.add(CLuaBaseEntity(entity));
            }

            initialize(this, mobs);

            // Save modifiers after initialize all mobs
            for (CBaseEntity* entity : groupEntities)
            {
                auto PMob = dynamic_cast<CMobEntity*>(entity);
                if (PMob == nullptr)
                {
                    ShowError("PMob is null.");
                    return;
                }

                PMob->saveModifiers();
                PMob->saveMobModifiers();
            }
        }

        bool spawned = groupData.get_or("spawned", true);
        if (spawned)
        {
            for (CBaseEntity* entity : groupEntities)
            {
                spawnedEntities.insert(entity->id);
            }
        }

        battlefieldGroups.emplace_back(std::move(group));
    }

    // Spawn entities after all groups have been setup.
    // This prevents wiping modifiers set in spawn in subsequent groups that repeat the same mobs.
    for (uint32 entityID : spawnedEntities)
    {
        CBaseEntity* entity = zoneutils::GetEntity(entityID, TYPE_MOB);
        if (entity != nullptr)
        {
            entity->Spawn();
        }
    }

    // Finalize setting up groups now that they've been spawned
    for (auto& group : battlefieldGroups)
    {
        if (group.setupCallback.valid())
        {
            auto mobs = lua.create_table();
            for (uint32 entityID : group.mobIds)
            {
                CBaseEntity* entity = zoneutils::GetEntity(entityID, TYPE_MOB);
                mobs.add(CLuaBaseEntity(entity));
            }
            auto result = group.setupCallback(this, mobs);
            if (!result.valid())
            {
                sol::error err = result;
                ShowError("Error in battlefield %s group.setup: %s", m_PLuaBattlefield->GetName(), err.what());
            }
        }

        m_PLuaBattlefield->addGroup(group);
    }

    // Rebuild party links after all the battlefield groups have their modifiers applied
    // This avoids ordering bugs when SUPERLINK/SUBLINK or other link-affecting state
    // are assigned after the zone-load party pass.
    for (uint32 entityID : entities)
    {
        if (explicitPartyEntities.contains(entityID))
        {
            continue;
        }

        auto* PMob = dynamic_cast<CMobEntity*>(zoneutils::GetEntity(entityID, TYPE_MOB));
        if (PMob != nullptr && PMob->PParty != nullptr)
        {
            PMob->PParty->RemoveMember(PMob);
        }
    }

    for (uint32 entityID : entities)
    {
        if (explicitPartyEntities.contains(entityID))
        {
            continue;
        }

        CBaseEntity* entity = zoneutils::GetEntity(entityID, TYPE_MOB);
        if (entity != nullptr)
        {
            m_PLuaBattlefield->GetZone()->FindPartyForMob(entity);
        }
    }

    if (m_PLuaBattlefield->GetArmouryCrate() != 0)
    {
        if (auto* entity = dynamic_cast<CNpcEntity*>(zoneutils::GetEntity(m_PLuaBattlefield->GetArmouryCrate(), TYPE_NPC)))
        {
            m_PLuaBattlefield->InsertEntity(entity, true, CONDITION_DISAPPEAR_AT_START);
            entity->setUntargetable(true);
            entity->ResetLocalVars();
            entity->PAI->EventHandler.removeListener("TRIGGER_CRATE");
        }
    }
}

//==========================================================//

void CLuaBattlefield::Register()
{
    SOL_USERTYPE("CBattlefield", CLuaBattlefield);
    SOL_REGISTER("getID", CLuaBattlefield::getID);
    SOL_REGISTER("getZoneID", CLuaBattlefield::getZoneID);
    SOL_REGISTER("getArea", CLuaBattlefield::getArea);
    SOL_REGISTER("getTimeLimit", CLuaBattlefield::getTimeLimit);
    SOL_REGISTER("getRemainingTime", CLuaBattlefield::getRemainingTime);
    SOL_REGISTER("getTimeInside", CLuaBattlefield::getTimeInside);
    SOL_REGISTER("getWipeTime", CLuaBattlefield::getWipeTime);
    SOL_REGISTER("getMaxParticipants", CLuaBattlefield::getMaxParticipants);
    SOL_REGISTER("getPlayerCount", CLuaBattlefield::getPlayerCount);
    SOL_REGISTER("getPlayers", CLuaBattlefield::getPlayers);
    SOL_REGISTER("getPlayersAndTrusts", CLuaBattlefield::getPlayersAndTrusts);
    SOL_REGISTER("getMobs", CLuaBattlefield::getMobs);
    SOL_REGISTER("getNPCs", CLuaBattlefield::getNPCs);
    SOL_REGISTER("getAllies", CLuaBattlefield::getAllies);
    SOL_REGISTER("getRecord", CLuaBattlefield::getRecord);
    SOL_REGISTER("getStatus", CLuaBattlefield::getStatus);
    SOL_REGISTER("getLastTimeUpdate", CLuaBattlefield::getLastTimeUpdate);
    SOL_REGISTER("getInitiator", CLuaBattlefield::getInitiator);
    SOL_REGISTER("getLocalVar", CLuaBattlefield::getLocalVar);
    SOL_REGISTER("getArmouryCrate", CLuaBattlefield::getArmouryCrate);
    SOL_REGISTER("setLocalVar", CLuaBattlefield::setLocalVar);
    SOL_REGISTER("setLastTimeUpdate", CLuaBattlefield::setLastTimeUpdate);
    SOL_REGISTER("setTimeLimit", CLuaBattlefield::setTimeLimit);
    SOL_REGISTER("setWipeTime", CLuaBattlefield::setWipeTime);
    SOL_REGISTER("setRecord", CLuaBattlefield::setRecord);
    SOL_REGISTER("setStatus", CLuaBattlefield::setStatus);
    SOL_REGISTER("insertEntity", CLuaBattlefield::insertEntity);
    SOL_REGISTER("insertAlly", CLuaBattlefield::insertAlly);
    SOL_REGISTER("cleanup", CLuaBattlefield::cleanup);
    SOL_REGISTER("win", CLuaBattlefield::win);
    SOL_REGISTER("lose", CLuaBattlefield::lose);
    SOL_REGISTER("addGroups", CLuaBattlefield::addGroups);
};

auto operator<<(std::ostream& os, const CLuaBattlefield& battlefield) -> std::ostream&
{
    std::string id = battlefield.m_PLuaBattlefield ? std::to_string(battlefield.m_PLuaBattlefield->GetID()) : "nullptr";
    return os << "CLuaBattlefield(" << id << ")";
}

//==========================================================//
