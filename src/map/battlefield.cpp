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

#include "battlefield.h"

#include <algorithm>

#include "common/settings.h"
#include "common/timer.h"

#include "ai/ai_container.h"
#include "ai/states/death_state.h"

#include "enmity_container.h"

#include "entities/base_entity.h"
#include "entities/battle_entity.h"
#include "entities/char_entity.h"
#include "entities/mob_entity.h"
#include "entities/npc_entity.h"
#include "entities/trust_entity.h"

#include "lua/luautils.h"

#include "packets/s2c/0x038_schedulor.h"

#include "status_effect_container.h"

#include "entities/pet_entity.h"
#include "enums/four_cc.h"
#include "utils/charutils.h"
#include "utils/petutils.h"
#include "utils/zoneutils.h"
#include "zone.h"

#include <chrono>

CBattlefield::CBattlefield(uint16 id, CZone* PZone, uint8 area, CCharEntity* PInitiator)
: m_isMission(false)
, m_ID(id)
, m_Zone(PZone)
, m_Area(area)
, m_Record(BattlefieldRecord_t())
, m_Rules(0)
, m_StartTime(timer::now())
, m_Tick(m_StartTime)
, m_LastPromptTime(0s)
, m_MaxParticipants(8)
, m_LevelCap(0)
{
    m_Initiator.id     = PInitiator->id;
    m_Initiator.name   = PInitiator->name;
    m_Record.name      = "Someone";
    m_Record.time      = 24h;
    m_Record.partySize = 6;
    m_RegisteredPlayers.emplace(PInitiator->id);
}

CBattlefield::~CBattlefield()
{
    m_groups.clear();
    luautils::OnBattlefieldDestroy(this);
}

auto CBattlefield::GetID() const -> uint16
{
    return m_ID;
}

auto CBattlefield::GetZone() const -> CZone*
{
    return m_Zone;
}

auto CBattlefield::GetZoneID() const -> xi::ZoneId
{
    return m_Zone->GetID();
}

auto CBattlefield::GetName() const -> const std::string&
{
    return m_Name;
}

auto CBattlefield::GetInitiator() const -> const BattlefieldInitiator_t&
{
    return m_Initiator;
}

auto CBattlefield::GetArea() const -> uint8
{
    return m_Area;
}

auto CBattlefield::GetRecord() const -> const BattlefieldRecord_t&
{
    return m_Record;
}

auto CBattlefield::GetStatus() const -> uint8
{
    return m_Status;
}

auto CBattlefield::GetRuleMask() const -> uint16
{
    return m_Rules;
}

auto CBattlefield::GetStartTime() const -> timer::time_point
{
    return m_StartTime;
}

auto CBattlefield::GetTimeInside() const -> timer::duration
{
    return m_Tick - m_StartTime;
}

auto CBattlefield::GetTimeLimit() const -> timer::duration
{
    return m_TimeLimit;
}

auto CBattlefield::GetWipeTime() const -> timer::duration
{
    return m_WipeTime;
}

auto CBattlefield::GetFinishTime() const -> timer::duration
{
    return m_FinishTime;
}

auto CBattlefield::GetRemainingTime() const -> timer::duration
{
    return GetTimeLimit() > GetTimeInside() ? GetTimeLimit() - GetTimeInside() : timer::duration(0);
}

auto CBattlefield::GetLastTimeUpdate() const -> timer::duration
{
    return m_LastPromptTime;
}

auto CBattlefield::GetLocalVar(const std::string& name) const -> uint64_t
{
    auto var = localVars_.find(name);
    return var != localVars_.end() ? var->second : 0;
}

auto CBattlefield::GetMaxParticipants() const -> size_t
{
    return m_MaxParticipants;
}

auto CBattlefield::GetPlayerCount() const -> size_t
{
    return m_EnteredPlayers.size();
}

auto CBattlefield::GetLevelCap() const -> uint8
{
    return m_LevelCap;
}

auto CBattlefield::GetArmouryCrate() const -> uint32
{
    return m_armouryCrate;
}

void CBattlefield::SetName(const std::string& name)
{
    m_Name = name;
}

void CBattlefield::SetInitiator(const std::string& name)
{
    m_Initiator.name = name;
}

void CBattlefield::SetTimeLimit(timer::duration time)
{
    m_TimeLimit      = time;
    m_LastPromptTime = time;

    if (m_showTimer)
    {
        for (auto player : m_EnteredPlayers)
        {
            charutils::SendTimerPacket(GetZone()->GetCharByID(player), GetRemainingTime());
        }
    }
}

void CBattlefield::SetWipeTime(timer::duration time)
{
    m_WipeTime = time;
}

void CBattlefield::SetArea(uint8 area)
{
    m_Area = area;
}

void CBattlefield::SetRecord(const std::string& name, timer::duration time, size_t partySize)
{
    m_Record.name      = !name.empty() ? name : m_Initiator.name;
    m_Record.time      = time;
    m_Record.partySize = partySize;
}

auto CBattlefield::SetStatus(uint8 status) -> bool
{
    if (m_Cleanup || m_Status >= BATTLEFIELD_STATUS_WON)
    {
        return false;
    }

    m_Status = status;
    luautils::OnBattlefieldStatusChange(this);
    return true;
}

void CBattlefield::SetRuleMask(uint16 rulemask)
{
    m_Rules = rulemask;
}

void CBattlefield::SetMaxParticipants(uint8 max)
{
    m_MaxParticipants = max;
}

void CBattlefield::SetLevelCap(uint8 cap)
{
    m_LevelCap = cap;
}

void CBattlefield::SetLocalVar(const std::string& name, uint64_t value)
{
    localVars_[name] = value;
}

void CBattlefield::SetLastTimeUpdate(timer::duration time)
{
    m_LastPromptTime = time;
}

void CBattlefield::setArmouryCrate(uint32 entityId)
{
    m_armouryCrate = entityId;
}

void CBattlefield::ApplyLevelRestrictions(CCharEntity* PChar) const
{
    // Adjust player's level to the appropriate cap and remove buffs
    auto cap = GetLevelCap();

    if (cap > 0)
    {
        cap += settings::get<int8>("map.BATTLE_CAP_TWEAK"); // We wait till here to do this because we don't want to modify uncapped battles.

        // Check if it's a mission and if config setting applies.
        if (!settings::get<bool>("map.LV_CAP_MISSION_BCNM") && m_isMission == 1)
        {
            cap = settings::get<uint8>("main.MAX_LEVEL"); // Cap to server max level to strip buffs - this is the retail diff between uncapped and capped to max lv.
        }

        PChar->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Dispelable, EffectNotice::Silent);
        PChar->StatusEffectContainer->DelStatusEffectSilent(xi::StatusEffect::Reraise);
        PChar->health.tp = 0;
        PChar->updatemask |= UPDATE_HP;
        PChar->StatusEffectContainer->AddStatusEffect(xi::StatusEffect::LevelRestriction, static_cast<uint16>(xi::StatusEffect::LevelRestriction), cap, 0s, 0s);
    }
    else
    {
        PChar->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::LevelRestriction);
    }

    // Check if we should remove SJ, whether or not there is a lv cap.
    if (!(m_Rules & BCRULES::RULES_ALLOW_SUBJOBS))
    {
        PChar->StatusEffectContainer->AddStatusEffect(xi::StatusEffect::SjRestriction, static_cast<uint16>(xi::StatusEffect::SjRestriction), 0, 0s, 0s);
    }
}

auto CBattlefield::IsOccupied() const -> bool
{
    return !m_EnteredPlayers.empty();
}

auto CBattlefield::isEntered(CCharEntity* PChar) const -> bool
{
    return m_EnteredPlayers.contains(PChar->id);
}

auto CBattlefield::InsertEntity(CBaseEntity* PEntity, bool enter, BATTLEFIELDMOBCONDITION conditions, bool ally) -> bool
{
    if (PEntity == nullptr)
    {
        ShowWarning("CBattlefield::InsertEntity() - PEntity is null.");
        return false;
    }

    if (PEntity->PBattlefield)
    {
        return false;
    }

    if (auto* PChar = dynamic_cast<CCharEntity*>(PEntity))
    {
        if (GetPlayerCount() < GetMaxParticipants())
        {
            if (enter)
            {
                ApplyLevelRestrictions(PChar);
                m_EnteredPlayers.emplace(PEntity->id);
                PChar->ClearTrusts();
                luautils::OnBattlefieldEnter(PChar, this);

                if (m_showTimer)
                {
                    charutils::SendTimerPacket(PChar, GetRemainingTime());
                }

                // Try to add the player's pet in case they have one that can
                if (PChar->PPet != nullptr)
                {
                    InsertEntity(PChar->PPet, true);
                }
            }
            else if (!IsRegistered(PChar))
            {
                m_RegisteredPlayers.emplace(PEntity->id);
                return true;
            }
        }
        else
        {
            return false;
        }
    }
    else if (PEntity->objtype == TYPE_NPC)
    {
        PEntity->status = (conditions & CONDITION_DISAPPEAR_AT_START) == CONDITION_DISAPPEAR_AT_START ? xi::Status::Disappear : xi::Status::Normal;
        PEntity->loc.zone->UpdateEntityPacket(PEntity, ENTITY_SPAWN, UPDATE_ALL_MOB);
        m_NpcList.emplace_back(static_cast<CNpcEntity*>(PEntity));
    }
    else if (PEntity->objtype == TYPE_MOB || PEntity->objtype == TYPE_PET)
    {
        // mobs
        if (!ally)
        {
            auto* pet = dynamic_cast<CPetEntity*>(PEntity);

            if (pet && pet->PMaster && dynamic_cast<const CCharEntity*>(pet->PMaster) != nullptr)
            {
                // Properly set the existing pet to exist within this battlefield
                pet->m_bcnmID        = GetID();
                pet->m_battlefieldID = GetArea();
            }
            else
            {
                // only apply conditions to mobs spawning by default
                BattlefieldMob_t mob;
                mob.PMob                  = static_cast<CMobEntity*>(PEntity);
                mob.condition             = conditions;
                mob.PMob->m_bcnmID        = this->GetID();
                mob.PMob->m_battlefieldID = this->GetArea();

                if (mob.condition & CONDITION_WIN_REQUIREMENT)
                {
                    m_RequiredEnemyList.emplace_back(mob);
                }
                else
                {
                    m_AdditionalEnemyList.emplace_back(mob);
                }

                // todo: this can be greatly improved
                if (mob.PMob->isAlive())
                {
                    mob.PMob->Die();
                }
                if (mob.condition & CONDITION_SPAWNED_AT_START)
                {
                    mob.PMob->Spawn();
                }
            }
        }
        // ally
        else
        {
            m_AllyList.emplace_back(static_cast<CMobEntity*>(PEntity));
        }
    }

    auto* entity = dynamic_cast<CBattleEntity*>(PEntity);

    // set their battlefield to this as they're now physically inside that battlefield
    if (enter)
    {
        PEntity->PBattlefield = this;
    }

    // mob, initiator or ally
    if (entity)
    {
        CStatusEffect* PBattlefieldEffect = entity->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Battlefield);
        // Update battlefield ID if battlefield effect exists
        // Tango with a Tracker/Requiem of Sin corner case where NPC IDs are shared between BCs as per retail caps
        if (PBattlefieldEffect)
        {
            PBattlefieldEffect->SetPower(this->GetID());
        }
        else
        {
            entity->StatusEffectContainer->AddStatusEffectSilent(
                xi::StatusEffect::Battlefield, static_cast<uint16>(xi::StatusEffect::Battlefield), this->GetID(), 0s, 0s, m_Initiator.id, this->GetArea());
        }
    }

    return true;
}

auto CBattlefield::GetEntity(CBaseEntity* PEntity) -> CBaseEntity*
{
    if (!PEntity)
    {
        return nullptr;
    }

    if (dynamic_cast<const CCharEntity*>(PEntity) != nullptr)
    {
        for (const auto id : m_EnteredPlayers)
        {
            if (id == PEntity->id)
            {
                return PEntity;
            }
        }
    }
    else if (PEntity->objtype == TYPE_MOB)
    {
        if (PEntity->allegiance == xi::Allegiance::Mob)
        {
            for (const auto& mob : m_AdditionalEnemyList)
            {
                if (mob.PMob->id == PEntity->id)
                {
                    return mob.PMob;
                }
            }
            for (const auto& mob : m_RequiredEnemyList)
            {
                if (mob.PMob->id == PEntity->id)
                {
                    return mob.PMob;
                }
            }
        }
        else if (PEntity->allegiance == xi::Allegiance::Player)
        {
            for (auto* PAlly : m_AllyList)
            {
                if (PAlly->id == PEntity->id)
                {
                    return PAlly;
                }
            }
        }
    }
    else if (PEntity->objtype == TYPE_PET || PEntity->objtype == TYPE_TRUST)
    {
        if (auto* POwner = dynamic_cast<CCharEntity*>(static_cast<CBattleEntity*>(PEntity)->PMaster))
        {
            for (const auto id : m_EnteredPlayers)
            {
                if (id == POwner->id)
                {
                    return POwner;
                }
            }
        }
    }
    else if (PEntity->objtype == TYPE_NPC)
    {
        for (auto* PNpc : m_NpcList)
        {
            if (PNpc->id == PEntity->id)
            {
                return PNpc;
            }
        }
    }
    return nullptr;
}

auto CBattlefield::IsRegistered(CCharEntity* PChar) const -> bool
{
    return PChar && m_RegisteredPlayers.contains(PChar->id);
}

// The Battlefield effect is the players clearance and names the battlefield it was granted for
auto CBattlefield::HasClearance(CCharEntity* PChar) const -> bool
{
    const auto* PEffect = PChar->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Battlefield);
    return PEffect != nullptr && PEffect->GetPower() == GetID() && PEffect->GetSubPower() == GetArea();
}

// Forgets a registration that no clearance backs any more, so an old party's battlefield cannot claim the player again
void CBattlefield::RemoveRegistration(CCharEntity* PChar)
{
    m_RegisteredPlayers.erase(PChar->id);
}

// Hands a registered player the clearance effect back after zoning dropped it, as if the initiator had just copied it on
void CBattlefield::GrantClearance(CCharEntity* PChar)
{
    PChar->StatusEffectContainer->AddStatusEffectSilent(
        xi::StatusEffect::Battlefield, static_cast<uint16>(xi::StatusEffect::Battlefield), GetID(), 0s, 0s, m_Initiator.id, GetArea());
}

auto CBattlefield::RemoveEntity(CBaseEntity* PEntity, uint8 leavecode) -> bool
{
    // player's already zoned, we don't need to do anything
    if (!PEntity)
    {
        return false;
    }

    // Clear timer queue for entity before removal
    if (PEntity->PAI)
    {
        PEntity->PAI->ClearTimerQueue();
    }

    if (auto* PChar = dynamic_cast<CCharEntity*>(PEntity))
    {
        if (PChar->PPet && PChar->PPet->PAI)
        {
            PChar->PPet->PAI->ClearTimerQueue();
        }
    }

    auto found = false;
    if (PEntity->objtype == TYPE_PC)
    {
        auto* PChar = dynamic_cast<CCharEntity*>(PEntity);
        if (!PChar)
        {
            return false;
        }

        if (!(m_Rules & BCRULES::RULES_ALLOW_SUBJOBS))
        {
            PChar->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::SjRestriction);
        }

        // Release charmed pet when master leaves battlefield
        if (PChar->PPet && PChar->PPet->isCharmed)
        {
            petutils::DetachPet(PChar);
        }

        // Remove Battlefield effect from Trusts
        if (!PChar->PTrusts.empty())
        {
            for (auto* PTrust : PChar->PTrusts)
            {
                if (PTrust && PTrust->StatusEffectContainer)
                {
                    PTrust->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Confrontation, EffectNotice::Silent);
                }
            }
        }

        m_Zone->updateCharLevelRestriction(PChar);

        if (leavecode == BATTLEFIELD_LEAVE_CODE_EXIT && PChar->StatusEffectContainer->HasStatusEffectByFlag(xi::StatusEffectFlag::Confrontation))
        {
            if (GetStatus() == BATTLEFIELD_STATUS_LOCKED)
            {
                PChar->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Confrontation, EffectNotice::Silent);
            }
            else
            {
                setPlayerEntered(PChar, false);
            }
        }

        if (PChar->isDead())
        {
            auto state = dynamic_cast<CDeathState*>(PChar->PAI->GetCurrentState());
            if (state)
            {
                state->allowSendRaise();
            }
        }

        m_EnteredPlayers.erase(PEntity->id);

        charutils::SendClearTimerPacket(PChar);

        // Remove enmity from character and their pet with all mobs
        auto func = [&](auto mob)
        {
            // Only remove enmity from pet if it is not charmed
            if (PChar->PPet)
            {
                mob->PEnmityContainer->Clear(PChar->PPet->id);
            }
            mob->PEnmityContainer->Clear(PChar->id);
        };

        ForEachRequiredEnemy(func);
        ForEachAdditionalEnemy(func);
    }
    else
    {
        auto check = [PEntity, &found](auto entity)
        {
            if (PEntity == entity)
            {
                found = true;
                return found;
            }
            return false;
        };

        if (PEntity->objtype == TYPE_NPC)
        {
            PEntity->status = xi::Status::Disappear;
            PEntity->loc.zone->UpdateEntityPacket(PEntity, ENTITY_DESPAWN, UPDATE_ALL_MOB);

            if (auto* PNpcEntity = dynamic_cast<CNpcEntity*>(PEntity))
            {
                if (std::ranges::contains(m_NpcList, PNpcEntity))
                {
                    std::erase_if(m_NpcList, check);
                }
            }
        }
        else if (PEntity->objtype == TYPE_MOB || PEntity->objtype == TYPE_PET)
        {
            // todo: probably need to check allegiance too cause besieged will prolly use > 0x700 too
            // allies targid >= 0x700
            if (PEntity->targid >= 0x700)
            {
                // Disappear pets that do not belong to players
                auto* PPetEntity = dynamic_cast<CPetEntity*>(PEntity);
                if (PPetEntity && (!PPetEntity->PMaster || dynamic_cast<const CCharEntity*>(PPetEntity->PMaster) == nullptr))
                {
                    PEntity->status = xi::Status::Disappear;
                }

                if (auto* PMobEntity = dynamic_cast<CMobEntity*>(PEntity))
                {
                    if (std::ranges::contains(m_AllyList, PMobEntity))
                    {
                        // We should not put an isAlive check here because some ally can be dead at cleanup
                        // but not despawned (for example Prishe in Dawn fight)
                        if (PMobEntity->PAI->IsSpawned())
                        {
                            PEntity->status = xi::Status::Disappear;
                            PEntity->loc.zone->UpdateEntityPacket(PEntity, ENTITY_DESPAWN, UPDATE_NONE);
                        }

                        std::erase_if(m_AllyList, check);
                    }
                }
            }
            else
            {
                auto checkEnemy = [PEntity, &found](auto entity)
                {
                    if (entity.PMob == PEntity)
                    {
                        found = true;
                        return found;
                    }
                    return false;
                };
                std::erase_if(m_RequiredEnemyList, checkEnemy);
                std::erase_if(m_AdditionalEnemyList, checkEnemy);
            }

            // Clear the mob's enmity and battle target
            auto* PMob = dynamic_cast<CMobEntity*>(PEntity);
            if (PMob)
            {
                PMob->PEnmityContainer->Clear();
                PMob->setBattleTarget(std::nullopt);
            }
        }
        PEntity->loc.zone->PushPacket(PEntity, CHAR_INRANGE, std::make_unique<GP_SERV_COMMAND_SCHEDULOR>(PEntity, PEntity, FourCC::FadeOut));
    }

    PEntity->PBattlefield = nullptr;
    return found;
}

void CBattlefield::onTick(timer::time_point time)
{
    TracyZoneScoped;

    if (!m_Attacked)
    {
        CheckInProgress();
    }

    if (time > m_Tick + 1s)
    {
        // todo : bcnm - update tick, fight tick, end if time is up
        m_Tick       = time;
        m_FightTick  = m_Status == BATTLEFIELD_STATUS_LOCKED ? m_FightTick : time;
        m_FinishTime = m_Status >= BATTLEFIELD_STATUS_WON ? m_FightTick - m_StartTime : m_FinishTime;

        luautils::OnBattlefieldTick(this);
    }
}

auto CBattlefield::CanCleanup(bool cleanup) -> bool
{
    if (cleanup)
    {
        m_Cleanup = cleanup;
    }

    return m_Cleanup || m_EnteredPlayers.empty();
}

auto CBattlefield::Cleanup(timer::time_point time, bool force) -> bool
{
    // Wait until
    if (!force && !m_EnteredPlayers.empty() && m_cleanupTime > time)
    {
        return false;
    }

    // First cleanup the players if they haven't been cleaned up yet
    if (!m_cleanedPlayers)
    {
        uint8 leavecode = m_Status == BATTLEFIELD_STATUS_WON ? BATTLEFIELD_LEAVE_CODE_WIN : BATTLEFIELD_LEAVE_CODE_LOSE;
        for (auto id : m_EnteredPlayers)
        {
            auto* PChar = GetZone()->GetCharByID(id);
            luautils::OnBattlefieldLeave(PChar, this, leavecode);
        }

        m_cleanedPlayers = true;
        if (!force)
        {
            m_cleanupTime = time + 10s;
            return false;
        }
    }

    for (const auto& mob : m_RequiredEnemyList)
    {
        // Negate the no despawn bit to allow mobs that may use no despawn mechanics to despawn properly
        if ((mob.PMob->m_Behavior & xi::Behavior::NoDespawn) != xi::Behavior::None)
        {
            mob.PMob->m_Behavior &= ~xi::Behavior::NoDespawn;
        }

        if (mob.PMob->isAlive() && mob.PMob->PAI->IsSpawned())
        {
            mob.PMob->PAI->Despawn();
        }
    }

    for (const auto& mob : m_AdditionalEnemyList)
    {
        // Negate the no despawn bit to allow mobs that may use no despawn mechanics to despawn properly
        if ((mob.PMob->m_Behavior & xi::Behavior::NoDespawn) != xi::Behavior::None)
        {
            mob.PMob->m_Behavior &= ~xi::Behavior::NoDespawn;
        }

        if (mob.PMob->isAlive() && mob.PMob->PAI->IsSpawned())
        {
            mob.PMob->PAI->Despawn();
        }
    }

    if (GetStatus() == BATTLEFIELD_STATUS_WON && GetRecord().time > m_FinishTime)
    {
        SetRecord(m_Initiator.name, m_FinishTime, m_EnteredPlayers.size());
    }
    auto tempEnemies  = m_RequiredEnemyList;
    auto tempEnemies2 = m_AdditionalEnemyList;
    auto tempNpcs     = m_NpcList;
    auto tempAllies   = m_AllyList;
    auto tempPlayers  = m_EnteredPlayers;

    for (auto mob : tempEnemies)
    {
        RemoveEntity(mob.PMob);
    }
    for (auto mob : tempEnemies2)
    {
        RemoveEntity(mob.PMob);
    }
    for (auto* npc : tempNpcs)
    {
        RemoveEntity(npc);
    }
    for (auto* ally : tempAllies)
    {
        RemoveEntity(ally);
    }

    uint8 leavecode = m_Status == BATTLEFIELD_STATUS_WON ? BATTLEFIELD_LEAVE_CODE_WIN : BATTLEFIELD_LEAVE_CODE_LOSE;

    for (auto id : tempPlayers)
    {
        auto* PChar = GetZone()->GetCharByID(id);
        if (PChar)
        {
            RemoveEntity(PChar, leavecode);
        }
    }

    // Remove all registered players as long as they're in the zone and still hold clearance for this battlefield
    for (auto id : m_RegisteredPlayers)
    {
        auto* PChar = GetZone()->GetCharByID(id);
        if (PChar && HasClearance(PChar))
        {
            PChar->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Confrontation, EffectNotice::Silent);
            m_Zone->updateCharLevelRestriction(PChar);

            // Remove allies from player's spawn list
            for (auto* ally : tempAllies)
            {
                SpawnIDList_t::iterator MOB = PChar->SpawnMOBList.find(ally->id);
                if (MOB != PChar->SpawnMOBList.end())
                {
                    PChar->SpawnMOBList.erase(MOB);
                }
            }

            if (PChar->PPet)
            {
                PChar->PPet->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Confrontation, EffectNotice::Silent);
            }
        }
    }

    if (m_Attacked && m_Status == BATTLEFIELD_STATUS_WON)
    {
        bool updateRecord = true;

        const auto rset = db::preparedStmt("SELECT fastestTime FROM bcnm_records WHERE bcnmId = ? AND zoneId = ?", this->GetID(), this->GetZoneID());
        if (rset && rset->rowsCount() && rset->next())
        {
            const auto fastestTime = rset->get<uint32>("fastestTime");
            updateRecord           = fastestTime > timer::count_seconds(m_Record.time);
        }

        if (updateRecord)
        {
            const uint32 timeThing = timer::count_seconds(m_Record.time);

            db::preparedStmt("UPDATE bcnm_records SET fastestName = ?, fastestTime = ?, fastestPartySize = ? WHERE bcnmId = ? AND zoneid = ?",
                             m_Record.name,
                             timeThing,
                             static_cast<uint32>(m_Record.partySize),
                             this->GetID(),
                             GetZoneID());
        }
    }

    return true;
}

auto CBattlefield::CheckInProgress() -> bool
{
    ForEachEnemy([&](const CMobEntity* PMob)
                 {
                     // Any entry in enmity list or currently chasing someone
                     if (!PMob->PEnmityContainer->GetEnmityList()->empty() || PMob->battleTarget().isSet())
                     {
                         if (m_Status == BATTLEFIELD_STATUS_OPEN)
                         {
                             SetStatus(BATTLEFIELD_STATUS_LOCKED);
                         }

                         m_Attacked = true;
                     }
                 });

    // mobs might have 0 enmity but we wont allow anymore players to enter
    return m_Status != BATTLEFIELD_STATUS_OPEN;
}

void CBattlefield::ForEachPlayer(FnRef<void(CCharEntity*)> func)
{
    for (auto player : m_EnteredPlayers)
    {
        func(GetZone()->GetCharByID(player));
    }
}

void CBattlefield::ForEachEnemy(FnRef<void(CMobEntity*)> func)
{
    ForEachRequiredEnemy(func);
    ForEachAdditionalEnemy(func);
}

void CBattlefield::ForEachRequiredEnemy(FnRef<void(CMobEntity*)> func)
{
    for (auto mob : m_RequiredEnemyList)
    {
        func(mob.PMob);
    }
}

void CBattlefield::ForEachAdditionalEnemy(FnRef<void(CMobEntity*)> func)
{
    for (auto mob : m_AdditionalEnemyList)
    {
        func(mob.PMob);
    }
}

void CBattlefield::ForEachNpc(FnRef<void(CNpcEntity*)> func)
{
    for (auto* npc : m_NpcList)
    {
        func(npc);
    }
}

void CBattlefield::ForEachAlly(FnRef<void(CMobEntity*)> func)
{
    for (auto* ally : m_AllyList)
    {
        func(ally);
    }
}

void CBattlefield::addGroup(BattlefieldGroup group)
{
    if (group.randomDeathCallback.valid())
    {
        group.randomMobId = xirand::GetRandomElement(group.mobIds);
    }
    m_groups.emplace_back(group);
}

void CBattlefield::handleDeath(CBaseEntity* PEntity)
{
    if (PEntity->objtype != TYPE_MOB || m_groups.empty())
    {
        return;
    }

    // Create a copy of groups since m_groups may change during the callbacks
    auto groups(m_groups);

    for (auto& group : groups)
    {
        // Calculate the total mobs that are dead for this group
        uint8 deathCount = 0;

        for (uint32 mobID : group.mobIds)
        {
            CMobEntity* PMob = dynamic_cast<CMobEntity*>(zoneutils::GetEntity(mobID, TYPE_MOB | TYPE_PET));
            if (PMob == nullptr || PMob->isDead())
            {
                ++deathCount;
            }
        }

        for (uint32 mobId : group.mobIds)
        {
            if (mobId != PEntity->id)
            {
                continue;
            }

            if (group.deathCallback.valid())
            {
                auto result = group.deathCallback(this, PEntity, deathCount);
                if (!result.valid())
                {
                    sol::error err = result;
                    ShowError("Error in battlefield %s group.death: %s", this->GetName(), err.what());
                }
            }

            if (group.allDeathCallback.valid() && deathCount >= group.mobIds.size())
            {
                auto result = group.allDeathCallback(this, PEntity);
                if (!result.valid())
                {
                    sol::error err = result;
                    ShowError("Error in battlefield %s group.allDeath: %s", this->GetName(), err.what());
                }
            }

            if (group.randomDeathCallback.valid() && mobId == group.randomMobId)
            {
                auto result = group.randomDeathCallback(this, PEntity);
                if (!result.valid())
                {
                    sol::error err = result;
                    ShowError("Error in battlefield %s group.randomDeath: %s", this->GetName(), err.what());
                }
            }

            break;
        }
    }
}

void CBattlefield::setPlayerEntered(CCharEntity* PChar, bool entered)
{
    CStatusEffect* effect = PChar->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Battlefield);

    if (effect == nullptr)
    {
        ShowError("Effect was null.");
        return;
    }

    effect->SetTier(entered ? 1 : 0);
}

auto CBattlefield::hasPlayerEntered(CCharEntity* PChar) -> bool
{
    if (!PChar->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Battlefield))
    {
        return false;
    }

    return PChar->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Battlefield)->GetTier() == 1;
}

auto CBattlefield::getBattlefieldArea(CCharEntity* PChar) -> uint16
{
    return PChar->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Battlefield)->GetSubPower();
}
