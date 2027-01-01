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

#include <algorithm>
#include <cstring>

#include "battlefield.h"
#include "battlefield_handler.h"

#include "entities/battle_entity.h"
#include "entities/char_entity.h"

#include "lua/luautils.h"

#include "status_effect_container.h"

#include "zone/zone.h"

CBattlefieldHandler::CBattlefieldHandler(CZone* PZone)
: m_PZone(PZone)
, m_MaxBattlefields(luautils::OnBattlefieldHandlerInitialize(PZone))
{
}

CBattlefieldHandler::~CBattlefieldHandler() = default;

void CBattlefieldHandler::HandleBattlefields(timer::time_point tick)
{
    TracyZoneScoped;

    for (auto& [area, PBattlefield] : m_Battlefields)
    {
        if (!PBattlefield->CanCleanup())
        {
            PBattlefield->onTick(tick);
        }
    }

    for (auto it = m_Battlefields.begin(); it != m_Battlefields.end();)
    {
        auto* PBattlefield = it->second.get();
        if (PBattlefield->CanCleanup())
        {
            if (PBattlefield->Cleanup(tick, false))
            {
                ShowDebug("[CBattlefieldHandler]HandleBattlefields cleaned up Battlefield %s", PBattlefield->GetName().c_str());
                it = m_Battlefields.erase(it);
                continue;
            }
        }

        ++it;
    }

    for (auto iter = m_orphanedPlayers.begin(); iter != m_orphanedPlayers.end();)
    {
        if (tick < (*iter).second)
        {
            ++iter;
            continue;
        }

        auto* PChar = m_PZone->GetCharByID((*iter).first);
        if (PChar)
        {
            luautils::OnBattlefieldKick(PChar);
            PChar->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Confrontation, EffectNotice::Silent);
            m_PZone->updateCharLevelRestriction(PChar);
        }
        iter = m_orphanedPlayers.erase(iter);
    }
}

auto CBattlefieldHandler::LoadBattlefield(CCharEntity* PChar, const BattlefieldRegistration& registration) -> uint8
{
    TracyZoneScoped;

    if (PChar->PBattlefield != nullptr || m_Battlefields.size() >= m_MaxBattlefields)
    {
        return BATTLEFIELD_RETURN_CODE_WAIT;
    }

    for (auto&& battlefield : m_Battlefields)
    {
        if (battlefield.first == registration.area)
        {
            return BATTLEFIELD_RETURN_CODE_INCREMENT_REQUEST;
        }
    }

    if (registration.id == 0xFFFF)
    {
        // made it this far so looks like there's a free battlefield
        return BATTLEFIELD_RETURN_CODE_CUTSCENE;
    }

    auto battlefield = std::make_unique<CBattlefield>(registration.id, m_PZone, registration.area, PChar);

    const auto rset = db::preparedStmt("SELECT name, fastestName, fastestTime, fastestPartySize "
                                       "FROM bcnm_records "
                                       "WHERE bcnmId = ?",
                                       registration.id);

    if (!rset || rset->rowsCount() == 0 || !rset->next())
    {
        ShowError("Cannot load battlefield : %u ", registration.id);
        return BATTLEFIELD_RETURN_CODE_REQS_NOT_MET;
    }

    const auto name            = rset->get<std::string>("name");
    const auto recordholder    = rset->get<std::string>("fastestName");
    const auto recordtime      = std::chrono::seconds(rset->get<uint32>("fastestTime"));
    const auto recordPartySize = rset->get<uint8>("fastestPartySize");

    battlefield->SetName(name);
    battlefield->SetRecord(recordholder, recordtime, recordPartySize);
    battlefield->SetTimeLimit(registration.timeLimit);
    battlefield->SetLevelCap(registration.levelCap);
    battlefield->SetMaxParticipants(registration.maxPlayers);
    battlefield->SetRuleMask(registration.rules);
    battlefield->m_isMission = registration.isMission;
    battlefield->m_showTimer = registration.showTimer;

    const auto area = battlefield->GetArea();
    m_Battlefields.insert(std::make_pair(area, std::move(battlefield)));
    auto* PBattlefield = m_Battlefields[area].get();

    if (!PChar->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Battlefield))
    {
        PChar->StatusEffectContainer->AddStatusEffectSilent(
            xi::StatusEffect::Battlefield, static_cast<uint16>(xi::StatusEffect::Battlefield), PBattlefield->GetID(), 0s, 0s, PChar->id, PBattlefield->GetArea());
    }

    luautils::OnBattlefieldRegister(PChar, PBattlefield);
    luautils::OnBattlefieldInitialize(PBattlefield);
    PBattlefield->InsertEntity(PChar, true);

    return BATTLEFIELD_RETURN_CODE_CUTSCENE;
}

auto CBattlefieldHandler::GetBattlefield(CBaseEntity* PEntity, bool checkRegistered) -> CBattlefield*
{
    auto* entity = dynamic_cast<CBattleEntity*>(PEntity);

    if (auto* PChar = dynamic_cast<CCharEntity*>(entity); checkRegistered && PChar)
    {
        const auto it = std::ranges::find_if(m_Battlefields,
                                             [&](const auto& entry)
                                             {
                                                 return entry.second->IsRegistered(PChar) && entry.second->HasClearance(PChar);
                                             });
        return it != m_Battlefields.end() ? it->second.get() : nullptr;
    }

    const auto it = std::ranges::find_if(m_Battlefields,
                                         [&](const auto& entry)
                                         {
                                             return entry.second->GetEntity(entity);
                                         });
    return it != m_Battlefields.end() ? it->second.get() : nullptr;
}

auto CBattlefieldHandler::GetBattlefieldByArea(uint8 area) const -> CBattlefield*
{
    const auto it = m_Battlefields.find(area);
    return it != m_Battlefields.end() ? it->second.get() : nullptr;
}

auto CBattlefieldHandler::GetBattlefieldByInitiator(uint32 charID) -> CBattlefield*
{
    const auto it = std::ranges::find_if(m_Battlefields,
                                         [&](const auto& entry)
                                         {
                                             return entry.second->GetInitiator().id == charID;
                                         });
    return it != m_Battlefields.end() ? it->second.get() : nullptr;
}

auto CBattlefieldHandler::GetRegisteredBattlefield(CCharEntity* PChar) -> CBattlefield*
{
    const auto it = std::ranges::find_if(m_Battlefields,
                                         [&](const auto& entry)
                                         {
                                             return entry.second->IsRegistered(PChar);
                                         });
    return it != m_Battlefields.end() ? it->second.get() : nullptr;
}

// A registration the clearance effect does not name is left over from an earlier party
void CBattlefieldHandler::RemoveOtherRegistrations(CCharEntity* PChar, const CBattlefield* PKeep)
{
    for (auto& [area, battlefield] : m_Battlefields)
    {
        if (battlefield.get() != PKeep)
        {
            battlefield->RemoveRegistration(PChar);
        }
    }
}

auto CBattlefieldHandler::RegisterBattlefield(CCharEntity* PChar, const BattlefieldRegistration& registration) -> uint8
{
    if (PChar->PBattlefield)
    {
        ShowDebug("%s tried to enter another battlefield", PChar->getName());
        return BATTLEFIELD_RETURN_CODE_WAIT;
    }
    // attempt to add to an existing battlefield
    auto* PBattlefield = GetBattlefield(PChar, true);

    // Could not find this character registered, try find by id and initiator. This is how party
    // members get registered, after the initiator copied their clearance effect onto them.
    if (!PBattlefield)
    {
        for (const auto& [area, battlefield] : m_Battlefields)
        {
            if (battlefield->GetInitiator().id == registration.initiator && battlefield->GetID() == registration.id && battlefield->HasClearance(PChar))
            {
                PBattlefield = battlefield.get();
                break;
            }
        }
        // If the player has no Registered Battlefield...
        if (!PBattlefield)
        {
            // ...but they do have the BCNM Status Effect somehow (This should not happen, but keeping to be safe)
            if (PChar->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Battlefield))
            {
                // Do not allow them to attain a new registration
                return BATTLEFIELD_RETURN_CODE_REQS_NOT_MET;
            }
            // ...but they opened the menu with clearance that the fight then took away. Retail answers
            // WAIT for the other arenas and LOCKED for the party's own.
            if (PChar->GetLocalVar("[BCNM]EnterExisting") == 1)
            {
                auto* PLocked = GetRegisteredBattlefield(PChar);
                if (PLocked && registration.area != PLocked->GetArea())
                {
                    return BATTLEFIELD_RETURN_CODE_WAIT;
                }

                PChar->SetLocalVar("[BCNM]EnterExisting", 0);
                if (PLocked)
                {
                    return BATTLEFIELD_RETURN_CODE_LOCKED;
                }
                return BATTLEFIELD_RETURN_CODE_REQS_NOT_MET;
            }
        }
    }
    // Registered battlefields are only found through the Battlefield Status Effect that names them
    if (PBattlefield)
    {
        if (PBattlefield->GetID() != registration.id)
        {
            return BATTLEFIELD_RETURN_CODE_REQS_NOT_MET;
        }

        RemoveOtherRegistrations(PChar, PBattlefield);

        // Reset their progress var to 0 and proceed to attempt to enter them into the BCNM
        PChar->SetLocalVar("[BCNM]EnterExisting", 0);
        if (!PBattlefield->CheckInProgress())
        {
            // players haven't started fighting yet, try entering
            if (registration.area != PBattlefield->GetArea())
            {
                return BATTLEFIELD_RETURN_CODE_INCREMENT_REQUEST;
            }

            return PBattlefield->InsertEntity(PChar, false) ? BATTLEFIELD_RETURN_CODE_CUTSCENE : BATTLEFIELD_RETURN_CODE_BATTLEFIELD_FULL;
        }
        else
        {
            // todo: probably clear registered chars
            // can't enter, mobs been slapped
            return BATTLEFIELD_RETURN_CODE_LOCKED;
        }
    }

    RemoveOtherRegistrations(PChar, nullptr);
    return LoadBattlefield(PChar, registration);
}

auto CBattlefieldHandler::RemoveFromBattlefield(CBaseEntity* PEntity, CBattlefield* PBattlefield, uint8 leavecode) -> bool
{
    PBattlefield = PBattlefield ? PBattlefield : GetBattlefield(PEntity);
    return PBattlefield ? PBattlefield->RemoveEntity(PEntity, leavecode) : false;
}

auto CBattlefieldHandler::IsRegistered(CCharEntity* PChar) -> bool
{
    return std::ranges::any_of(m_Battlefields,
                               [&](const auto& entry)
                               {
                                   return entry.second->IsRegistered(PChar);
                               });
}

auto CBattlefieldHandler::ReachedMaxCapacity(int battlefieldId) const -> bool
{
    // area all areas full
    if (m_Battlefields.size() >= (size_t)m_MaxBattlefields)
    {
        return true;
    }

    // NOTE: If allowedAreas is used for a BCNM, this check will return true, but instead
    // the player will be rejected from the instance in the 32000 event update.  This is intentional
    // at this time.

    // we have a free battlefield
    return false;
}

auto CBattlefieldHandler::MaxBattlefieldAreas() const -> uint8
{
    return m_MaxBattlefields;
}

void CBattlefieldHandler::addOrphanedPlayer(CCharEntity* PChar)
{
    auto orphan = std::make_pair(PChar->id, timer::now() + 5s);
    m_orphanedPlayers.emplace_back(orphan);
}

void CBattlefieldHandler::RestoreClearance(CCharEntity* PChar)
{
    if (PChar->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Battlefield))
    {
        return;
    }

    for (auto& [area, battlefield] : m_Battlefields)
    {
        if (battlefield->IsRegistered(PChar) && !battlefield->CheckInProgress())
        {
            battlefield->GrantClearance(PChar);
            return;
        }
    }
}
