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

#include "alliance.h"
#include "entities/battle_entity.h"
#include "ipc_client.h"
#include "job_points.h"
#include "latent_effect_container.h"
#include "party.h"
#include "status_effect_container.h"
#include "treasure_pool.h"
#include "utils/blueutils.h"
#include "utils/charutils.h"
#include "utils/jailutils.h"
#include "utils/petutils.h"
#include "utils/zoneutils.h"

#include "packets/c2s/0x077_group_change2.h"
#include "packets/char_status.h"
#include "packets/char_sync.h"
#include "packets/s2c/0x009_message.h"
#include "packets/s2c/0x029_battle_message.h"
#include "packets/s2c/0x076_group_effects.h"
#include "packets/s2c/0x0ac_command_data.h"
#include "packets/s2c/0x0b4_config.h"
#include "packets/s2c/0x0c8_group_tbl.h"
#include "packets/s2c/0x0dd_group_list.h"

namespace
{

void ApplyLevelSync(CCharEntity* PChar, uint8 syncLevel)
{
    // Level Sync clears buffs even if the player's level stays the same.
    // https://www.playonline.com/pcd/verup/ff11/detail/3654/detail.html
    // https://www.playonline.com/pcd/verup/ff11us/detail/3661/detail.html
    PChar->StatusEffectContainer->DelStatusEffectsForLevelSync();
    petutils::DespawnPetAboveLevelSync(PChar, syncLevel);

    // Pets that stay lose their buffs too, so buffs from higher levels can't carry into the sync.
    if (PChar->PPet)
    {
        PChar->PPet->StatusEffectContainer->DelStatusEffectsForLevelSync();
    }

    // Level Sync turns /anon off.
    // https://www.playonline.com/pcd/verup/ff11/detail/3654/detail.html
    // https://www.playonline.com/pcd/verup/ff11us/detail/3661/detail.html
    if (PChar->isAnon())
    {
        PChar->playerConfig.AnonymityFlg = false;
        PChar->pushPacket<GP_SERV_COMMAND_CONFIG>(PChar);
        PChar->pushPacket<CCharStatusPacket>(PChar);
        charutils::SavePlayerSettings(PChar);
    }

    PChar->health.tp = 0;
    PChar->updatemask |= UPDATE_HP;
    PChar->StatusEffectContainer->AddStatusEffectSilent(xi::StatusEffect::LevelSync, static_cast<uint16>(xi::StatusEffect::LevelSync), syncLevel, 0s, 0s);
}

} // namespace

// should have brace-or-equal initializers when MSVC supports it
struct CParty::partyInfo_t
{
    uint32      id         = {};
    uint32      partyid    = {};
    uint32      allianceid = {};
    std::string name       = {};
    uint16      flags      = {};
    xi::ZoneId  zone       = {};
    xi::ZoneId  prev_zone  = {};
};

// Constructor
CParty::CParty(CBattleEntity* PEntity)
: m_PartyID(0)
, m_PartyType(PARTY_MOBS)
, m_PartyNumber(0)
{
    if (PEntity != nullptr && PEntity->PParty == nullptr)
    {
        m_PartyID   = PEntity->id;
        m_PartyType = dynamic_cast<const CCharEntity*>(PEntity) != nullptr ? PARTY_PCS : PARTY_MOBS;

        AddMember(PEntity);
        SetLeader(PEntity->name);
    }
    else
    {
        ShowWarning("CParty::CParty() - PEntity was null, or party was not null.");
    }
}

CParty::CParty(uint32 id)
: m_PartyID(id)
, m_PartyType(PARTY_PCS)
, m_PartyNumber(0)
{
}

// Dirty, ugly hack to prevent bad refs keeping garbage pointers in memory pointing to things that _could_ still be valid, causing mayhem
CParty::~CParty()
{
    m_PLeader        = nullptr;
    m_PartyID        = 0;
    m_PAlliance      = nullptr;
    m_PSyncTarget    = nullptr;
    m_PQuarterMaster = nullptr;
}

void CParty::DisbandParty(bool playerInitiated)
{
    if (m_PAlliance)
    {
        m_PAlliance->removeParty(this);
    }

    DetachFromAlliance();

    m_PSyncTarget = nullptr;
    m_PLeader     = nullptr;

    if (m_PartyType == PARTY_PCS)
    {
        SetQuarterMaster("");

        this->PushPacket(0, xi::ZoneId::Unknown, std::make_unique<GP_SERV_COMMAND_GROUP_TBL>(nullptr));

        for (auto& member : members)
        {
            CCharEntity* PChar = static_cast<CCharEntity*>(member);
            PChar->ClearTrusts();

            PChar->PParty = nullptr;
            PChar->PLatentEffectContainer->CheckLatentsPartyJobs();
            PChar->PLatentEffectContainer->CheckLatentsPartyMembers(members.size(), 0);
            PChar->PLatentEffectContainer->CheckLatentsPartyAvatar();
            PChar->pushPacket<GP_SERV_COMMAND_GROUP_LIST>(PChar, 0, 0, PChar->getZone());

            // TODO: TreasurePool should stay with the last character, but now it is not critical

            if (PChar->PTreasurePool != nullptr && PChar->PTreasurePool->getPoolType() != TreasurePoolType::Zone)
            {
                PChar->PTreasurePool->delMember(PChar);
                PChar->PTreasurePool = new CTreasurePool(TreasurePoolType::Solo);
                PChar->PTreasurePool->addMember(PChar);
                PChar->PTreasurePool->updatePool(PChar);
            }
            CStatusEffect* sync = PChar->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::LevelSync);
            if (sync && sync->GetDuration() == 0s)
            {
                PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 30, MsgStd::LevelSyncRemoveLeftParty);
                sync->SetStartTime(timer::now());
                sync->SetDuration(30s);
            }

            db::preparedStmt("DELETE FROM accounts_parties WHERE charid = ?", PChar->id);
        }

        // make sure message server isn't notified of a disband if this came from the message server already
        if (playerInitiated)
        {
            message::send(ipc::PartyDisband{
                .partyId = m_PartyID,
            });
        }
    }
    else if (m_PartyType == PARTY_MOBS)
    {
        for (auto& member : members) // this should really only trigger when a dynamic entity dies and nothing else qualifies for it's party anymore (such as !fafnir in zones without dragons)
        {
            member->PParty = nullptr;
        }
    }

    // TODO: This entire system needs rewriting to both:
    //     : - Make it stable
    //     : - Get rid of `delete this` and manage memory nicely
    delete this; // cpp.sh allow
}

// Assign roles to group members (players only)
void CParty::AssignPartyRole(const std::string& MemberName, const GP_CLI_COMMAND_GROUP_CHANGE2_CHANGEKIND role)
{
    if (m_PartyType != PARTY_PCS)
    {
        ShowWarningFmt("Attempting to assign role ({}) to {} in Mob Party.", static_cast<uint8_t>(role), MemberName);
        return;
    }

    // Make sure that the character is actually a part of this party
    const auto rset = db::preparedStmt("SELECT chars.charid FROM chars JOIN accounts_parties ON accounts_parties.charid = chars.charid WHERE charname = ? AND partyid = ?", MemberName, m_PartyID);
    if (!rset || rset->rowsCount() == 0)
    {
        return;
    }

    switch (role)
    {
        case GP_CLI_COMMAND_GROUP_CHANGE2_CHANGEKIND::SetPartyLeader:
            SetLeader(MemberName);
            break;
        case GP_CLI_COMMAND_GROUP_CHANGE2_CHANGEKIND::SetQuartermaster:
            SetQuarterMaster(MemberName);
            break;
        case GP_CLI_COMMAND_GROUP_CHANGE2_CHANGEKIND::SetLottery:
            SetQuarterMaster("");
            break;
        case GP_CLI_COMMAND_GROUP_CHANGE2_CHANGEKIND::SetLevelSync:
            SetSyncTarget(MemberName, MsgStd::LevelSyncSet);
            break;
        case GP_CLI_COMMAND_GROUP_CHANGE2_CHANGEKIND::DisableLevelSync:
            SetSyncTarget("", MsgStd::LevelSyncRemoveLeftParty);
            break;
        default:
            return;
    }

    if (m_PAlliance)
    {
        message::send(ipc::AllianceReload{
            .allianceId = m_PAlliance->m_AllianceID,
        });
    }
    else
    {
        message::send(ipc::PartyReload{
            .partyId = m_PartyID,
        });
    }
}

// get number of members in specified zone
auto CParty::MemberCount(const xi::ZoneId ZoneID) -> uint8
{
    uint8 count = 0;

    for (auto member : members)
    {
        if (member->getZone() == ZoneID)
        {
            count++;
        }
        if (auto* charMember = dynamic_cast<CCharEntity*>(member))
        {
            std::ranges::for_each(
                charMember->PTrusts,
                [&](CTrustEntity* trust)
                {
                    count++;
                });
        }
    }
    return count;
}

// Returns entity pointer to party member by name (used for /pcmd kick or otherwise)
auto CParty::GetMemberByName(const std::string& memberName) -> CBattleEntity*
{
    if (m_PartyType != PARTY_PCS)
    {
        ShowWarning("Attempting to get Member data for %s in Mob Party.", memberName);
        return nullptr;
    }

    if (memberName.empty())
    {
        return nullptr;
    }

    const auto it = std::ranges::find_if(members,
                                         [&](const auto* member)
                                         {
                                             return strcmpi(memberName.c_str(), member->getName().c_str()) == 0;
                                         });

    return it != members.end() ? *it : nullptr;
}

void CParty::RemoveMember(CBattleEntity* PEntity)
{
    if (PEntity == nullptr || PEntity->PParty != this)
    {
        ShowWarning("CParty::RemoveMember() - PEntity was null, or PParty mismatch.");
        return;
    }

    if (m_PLeader == PEntity)
    {
        RemovePartyLeader(PEntity);

        // Remove their trusts
        CCharEntity* PChar = dynamic_cast<CCharEntity*>(PEntity);
        if (PChar)
        {
            PChar->ClearTrusts();
        }
    }
    else
    {
        auto memberToDelete = std::ranges::find(members, PEntity);

        if (memberToDelete != members.end())
        {
            if (auto* PChar = dynamic_cast<CCharEntity*>(PEntity); m_PartyType == PARTY_PCS && PChar)
            {
                if (m_PQuarterMaster == PChar)
                {
                    SetQuarterMaster("");
                }
                if (m_PSyncTarget == PChar)
                {
                    SetSyncTarget("", MsgStd::LevelSyncRemoveLeftParty);
                    CStatusEffect* sync = PChar->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::LevelSync);
                    if (sync && sync->GetDuration() == 0s)
                    {
                        PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 30, MsgStd::LevelSyncRemoveLeftParty);
                        sync->SetStartTime(timer::now());
                        sync->SetDuration(30s);
                    }
                    DisableSync();
                }
                if (m_PSyncTarget != nullptr && m_PSyncTarget != PChar)
                {
                    if (PChar->status != xi::Status::Disappear)
                    {
                        CStatusEffect* sync = PChar->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::LevelSync);
                        if (sync && sync->GetDuration() == 0s)
                        {
                            PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 30, MsgStd::LevelSyncRemoveLeftParty);
                            sync->SetStartTime(timer::now());
                            sync->SetDuration(30s);
                        }
                    }
                }

                size_t trustCount = 0;
                if (m_PLeader != nullptr)
                {
                    trustCount = static_cast<CCharEntity*>(m_PLeader)->PTrusts.size();
                }

                PChar->PLatentEffectContainer->CheckLatentsPartyMembers(members.size(), trustCount);

                PChar->pushPacket<GP_SERV_COMMAND_GROUP_TBL>(nullptr);
                PChar->pushPacket<GP_SERV_COMMAND_GROUP_LIST>(PChar, 0, 0, PChar->getZone());
                PChar->pushPacket<CCharStatusPacket>(PChar);

                db::preparedStmt("DELETE FROM accounts_parties WHERE charid = ?", PChar->id);

                if (m_PAlliance)
                {
                    message::send(ipc::AllianceReload{
                        .allianceId = m_PAlliance->m_AllianceID,
                    });
                }
                else
                {
                    message::send(ipc::PartyReload{
                        .partyId = m_PartyID,
                    });
                }

                if (PChar->PTreasurePool != nullptr && PChar->PTreasurePool->getPoolType() != TreasurePoolType::Zone)
                {
                    PChar->PTreasurePool->delMember(PChar);
                    PChar->PTreasurePool = new CTreasurePool(TreasurePoolType::Solo);
                    PChar->PTreasurePool->addMember(PChar);
                    PChar->PTreasurePool->updatePool(PChar);
                }
            }

            members.erase(memberToDelete);
            PEntity->PParty = nullptr;
        }
    }
}

void CParty::DelMember(CBattleEntity* PEntity)
{
    if (PEntity == nullptr || PEntity->PParty != this)
    {
        ShowWarning("CParty::DelMember() - PEntity was null, or PParty mismatch.");
        return;
    }

    if (m_PLeader == PEntity)
    {
        if (RemovePartyLeader(PEntity)) // Only reload party if party has not disbanded
        {
            this->ReloadParty();
        }
    }
    else
    {
        auto memberToDelete = std::ranges::find(members, PEntity);

        if (memberToDelete != members.end())
        {
            if (auto* PChar = dynamic_cast<CCharEntity*>(PEntity); m_PartyType == PARTY_PCS && PChar)
            {
                if (m_PQuarterMaster == PChar)
                {
                    SetQuarterMaster("");
                }
                if (m_PSyncTarget == PChar)
                {
                    SetSyncTarget("", MsgStd::LevelSyncRemoveLeftParty);
                    CStatusEffect* sync = PChar->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::LevelSync);
                    if (sync && sync->GetDuration() == 0s)
                    {
                        PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 30, MsgStd::LevelSyncRemoveLeftParty);
                        sync->SetStartTime(timer::now());
                        sync->SetDuration(30s);
                    }
                    DisableSync();
                }
                if (m_PSyncTarget != nullptr && m_PSyncTarget != PChar)
                {
                    if (PChar->status != xi::Status::Disappear)
                    {
                        CStatusEffect* sync = PChar->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::LevelSync);
                        if (sync && sync->GetDuration() == 0s)
                        {
                            PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 30, MsgStd::LevelSyncRemoveLeftParty);
                            sync->SetStartTime(timer::now());
                            sync->SetDuration(30s);
                        }
                    }
                }
                PChar->PLatentEffectContainer->CheckLatentsPartyMembers(members.size(), 0);

                PChar->pushPacket<GP_SERV_COMMAND_GROUP_TBL>(nullptr);
                PChar->pushPacket<GP_SERV_COMMAND_GROUP_LIST>(PChar, 0, 0, PChar->getZone());
                PChar->pushPacket<CCharStatusPacket>(PChar);
                PChar->PParty = nullptr;

                if (PChar->PTreasurePool != nullptr && PChar->PTreasurePool->getPoolType() != TreasurePoolType::Zone)
                {
                    PChar->PTreasurePool->delMember(PChar);
                    PChar->PTreasurePool = new CTreasurePool(TreasurePoolType::Solo);
                    PChar->PTreasurePool->addMember(PChar);
                    PChar->PTreasurePool->updatePool(PChar);
                }
            }
            else
            {
                PEntity->PParty = nullptr;
            }
            members.erase(memberToDelete);
        }
        this->ReloadParty();
    }
}

void CParty::PopMember(CBattleEntity* PEntity)
{
    if (PEntity == nullptr || PEntity->PParty != this)
    {
        ShowWarning("CParty::PopMember() - PEntity was null, or PParty mismatch.");
        return;
    }

    auto memberToDelete = std::ranges::find(members, PEntity);

    if (memberToDelete != members.end())
    {
        members.erase(memberToDelete);
    }

    if (m_PLeader == PEntity)
    {
        m_PLeader = nullptr;
    }

    if (m_PQuarterMaster == PEntity)
    {
        m_PQuarterMaster = nullptr;
    }

    if (m_PSyncTarget == PEntity)
    {
        m_PSyncTarget = nullptr;
    }

    // free memory, party will re reinsatiated when they zone back in
    if (members.empty())
    {
        DetachFromAlliance();
        delete this; // cpp.sh allow
    }
    PEntity->PParty = nullptr;
}

void CParty::DetachFromAlliance()
{
    if (!m_PAlliance)
    {
        return;
    }

    if (m_PAlliance->getMainParty() == this)
    {
        m_PAlliance->setMainParty(nullptr);
    }

    std::erase(m_PAlliance->partyList, this);

    if (m_PAlliance->partyList.empty())
    {
        delete m_PAlliance; // cpp.sh allow
    }

    m_PAlliance = nullptr;
}

auto CParty::RemovePartyLeader(CBattleEntity* PEntity) -> bool
{
    if (members.empty())
    {
        ShowWarning("CParty::RemovePartyLeader - called when \"member\" list was empty");
        return false;
    }

    if (m_PartyType != PARTYTYPE::PARTY_MOBS)
    {
        const auto rset = db::preparedStmt("SELECT charname FROM accounts_sessions JOIN chars ON accounts_sessions.charid = chars.charid "
                                           "JOIN accounts_parties ON accounts_parties.charid = chars.charid WHERE partyid = ? AND NOT partyflag & ? "
                                           "ORDER BY timestamp ASC LIMIT 1",
                                           m_PartyID,
                                           PARTY_LEADER);
        if (rset && rset->rowsCount() && rset->next())
        {
            std::string newLeader = rset->get<std::string>("charname");
            SetLeader(newLeader);
        }
    }

    if (m_PartyType == PARTYTYPE::PARTY_MOBS) // mob party, mob destructor being called and is leader of a party
    {
        for (auto member : members)
        {
            if (member != PEntity) // assign leader to next party member
            {
                m_PLeader = member;
                DelMember(PEntity);

                return true;
            }
        }
    }

    if (m_PLeader == PEntity)
    {
        DisbandParty();
        return false;
    }
    else
    {
        RemoveMember(PEntity);
    }

    return true;
}

auto CParty::GetPartyInfo() const -> std::vector<CParty::partyInfo_t>
{
    std::vector<CParty::partyInfo_t> memberinfo;

    if (m_PartyType != PARTY_PCS)
    {
        ShowWarning("Attempting to get Party data for Mob Party.");
        return memberinfo;
    }

    const auto rset = db::preparedStmt("SELECT chars.charid, partyid, allianceid, charname, partyflag, pos_zone, pos_prevzone FROM accounts_parties "
                                       "LEFT JOIN chars ON accounts_parties.charid = chars.charid WHERE "
                                       "(allianceid <> 0 AND allianceid = ?) OR partyid = ? ORDER BY partyflag & ?, timestamp",
                                       m_PAlliance ? m_PAlliance->m_AllianceID : 0,
                                       m_PartyID,
                                       PARTY_SECOND | PARTY_THIRD);
    if (rset && rset->rowsCount())
    {
        while (rset->next())
        {
            memberinfo.emplace_back(CParty::partyInfo_t{
                .id         = rset->get<uint32>("charid"),
                .partyid    = rset->get<uint32>("partyid"),
                .allianceid = rset->get<uint32>("allianceid"),
                .name       = rset->get<std::string>("charname"),
                .flags      = rset->get<uint16>("partyflag"),
                .zone       = rset->get<xi::ZoneId>("pos_zone"),
                .prev_zone  = rset->get<xi::ZoneId>("pos_prevzone"),
            });
        }
    }

    return memberinfo;
}

void CParty::AddMember(CBattleEntity* PEntity)
{
    if (PEntity == nullptr || PEntity->PParty != nullptr)
    {
        ShowWarning("CParty::AddMember() - PEntity was null, or PParty not null.");
        return;
    }

    if (std::ranges::contains(members, PEntity))
    {
        ShowWarning("CParty::AddMember() - PEntity was already in the member list!");
        return;
    }

    if (dynamic_cast<const CCharEntity*>(PEntity) != nullptr && m_PartyType == PARTY_PCS && IsFull())
    {
        ShowWarning("CParty::AddMember() - Party was full when trying to add a member.");
        return;
    }

    if (dynamic_cast<const CCharEntity*>(PEntity) != nullptr && m_PartyType == PARTY_PCS && HasTrusts())
    {
        ShowWarning("CParty::AddMember() - Party had summoned trusts when trying to add a member.");
        return;
    }

    PEntity->PParty = this;
    members.emplace_back(PEntity);

    if (dynamic_cast<const CCharEntity*>(PEntity) != nullptr && this->members.size() > 1)
    {
        auto* PLeader = dynamic_cast<CCharEntity*>(CParty::GetLeader());

        if (PLeader)
        {
            PLeader->m_LeaderCreatedPartyTime = timer::now();
        }
    }

    if (m_PartyType == PARTY_PCS)
    {
        CCharEntity* PChar = dynamic_cast<CCharEntity*>(PEntity);

        if (!PChar)
        {
            ShowWarning("Non-Player passed into function (%s).", PEntity->getName());
            return;
        }

        uint32 allianceid = 0;
        if (m_PAlliance)
        {
            allianceid = m_PAlliance->m_AllianceID;
        }

        db::preparedStmt("INSERT INTO accounts_parties (charid, partyid, allianceid, partyflag) VALUES (?, ?, ?, ?)",
                         PChar->id,
                         m_PartyID,
                         allianceid,
                         GetMemberFlags(PChar));

        if (m_PAlliance)
        {
            message::send(ipc::AllianceReload{
                .allianceId = m_PAlliance->m_AllianceID,
            });
        }
        else
        {
            message::send(ipc::PartyReload{
                .partyId = m_PartyID,
            });
        }

        ReloadTreasurePool(PChar);

        if (PChar->isSeekingParty())
        {
            charutils::RemoveSeekFlag(PChar);
        }

        PChar->PTreasurePool->updatePool(PChar);

        // Apply level sync if the party is level synced
        SyncMember(PChar);

        // You lose all your summoned trusts upon joining a party
        PChar->ClearTrusts();

        PChar->m_charHistory.joinedParties++;
    }
}

void CParty::AddMember(uint32 id)
{
    if (m_PartyType == PARTY_PCS)
    {
        if (IsFull())
        {
            ShowWarning("CParty::AddMember() - Party was full when trying to add a member from out of zone.");
            return;
        }

        if (HasTrusts())
        {
            ShowWarning("CParty::AddMember() - Party had summoned trusts when trying to add a member.");
            return;
        }

        uint32 allianceid = 0;
        uint16 Flags      = 0;
        if (m_PAlliance)
        {
            allianceid = m_PAlliance->m_AllianceID;
            if (this->m_PartyNumber == 1)
            {
                Flags = PARTY_SECOND;
            }
            else if (this->m_PartyNumber == 2)
            {
                Flags = PARTY_THIRD;
            }
        }

        db::preparedStmt("INSERT INTO accounts_parties (charid, partyid, allianceid, partyflag) VALUES (?, ?, ?, ?)",
                         id,
                         m_PartyID,
                         allianceid,
                         Flags);

        if (m_PAlliance)
        {
            message::send(ipc::AllianceReload{
                .allianceId = m_PAlliance->m_AllianceID,
            });
        }
        else
        {
            message::send(ipc::PartyReload{
                .partyId = m_PartyID,
            });
        }
    }
}

void CParty::PushMember(CBattleEntity* PEntity)
{
    if (PEntity == nullptr || PEntity->PParty != nullptr)
    {
        ShowWarning("CParty::PushMember() - PEntity was null, or PParty not null.");
        return;
    }

    PEntity->PParty = this;
    members.emplace_back(PEntity);

    auto info = GetPartyInfo();

    for (auto&& memberinfo : info)
    {
        if (memberinfo.id == PEntity->id)
        {
            if (memberinfo.flags & PARTY_LEADER)
            {
                m_PLeader = PEntity;
            }
            if (memberinfo.flags & PARTY_QM)
            {
                m_PQuarterMaster = PEntity;
            }
            if (memberinfo.flags & PARTY_SYNC)
            {
                m_PSyncTarget = PEntity;
            }
        }
    }

    ReloadTreasurePool(static_cast<CCharEntity*>(PEntity));
}

void CParty::SetPartyID(uint32 id)
{
    m_PartyID = id;
}

auto CParty::GetPartyID() const -> uint32
{
    return m_PartyID;
}

auto CParty::GetLeader() -> CBattleEntity*
{
    return m_PLeader;
}

auto CParty::GetSyncTarget() -> CBattleEntity*
{
    return m_PSyncTarget;
}

auto CParty::GetQuaterMaster() -> CBattleEntity*
{
    return m_PQuarterMaster;
}

auto CParty::GetMemberFlags(CBattleEntity* PEntity) -> uint16
{
    if (PEntity == nullptr || PEntity->PParty != this)
    {
        ShowWarning("CParty::GetMemberFlags() - PEntity was null, or PParty mismatch.");
        return 0;
    }

    uint16 Flags = 0;

    if (PEntity->PParty->m_PAlliance != nullptr)
    {
        if (PEntity == m_PLeader && PEntity->PParty->m_PAlliance->getMainParty() == PEntity->PParty)
        {
            Flags |= ALLIANCE_LEADER;
        }
    }

    if (PEntity->PParty->m_PartyNumber == 1)
    {
        Flags += PARTY_SECOND;
    }
    else if (PEntity->PParty->m_PartyNumber == 2)
    {
        Flags += PARTY_THIRD;
    }

    if (PEntity == m_PLeader)
    {
        Flags |= PARTY_LEADER;
    }
    if (PEntity == m_PQuarterMaster)
    {
        Flags |= PARTY_QM;
    }
    if (PEntity == m_PSyncTarget)
    {
        Flags |= PARTY_SYNC;
    }

    return Flags;
}

// update the party for all members
void CParty::ReloadParty()
{
    if (m_PartyType == PARTYTYPE::PARTY_MOBS) // Mob parties don't need to send packets
    {
        return;
    }

    auto info = GetPartyInfo();

    // alliance
    if (this->m_PAlliance != nullptr)
    {
        for (auto&& party : m_PAlliance->partyList)
        {
            party->RefreshFlags(info);
            for (auto&& member : party->members)
            {
                CCharEntity* PChar = static_cast<CCharEntity*>(member);
                PChar->ReloadPartyDec();
                uint16 alliance = 0;
                PChar->pushPacket<GP_SERV_COMMAND_GROUP_TBL>(party);
                // auto effects = std::make_unique<GP_SERV_COMMAND_GROUP_EFFECTS>();
                uint8 j = 0;
                for (auto&& memberinfo : info)
                {
                    if ((memberinfo.flags & (PARTY_SECOND | PARTY_THIRD)) != alliance)
                    {
                        alliance = memberinfo.flags & (PARTY_SECOND | PARTY_THIRD);
                        j        = 0;
                    }
                    auto* PPartyMember = zoneutils::GetChar(memberinfo.id);
                    if (PPartyMember)
                    {
                        PChar->pushPacket<GP_SERV_COMMAND_GROUP_LIST>(PPartyMember, j, memberinfo.flags, PChar->getZone());
                        // if (memberinfo.partyid == party->GetPartyID() && PPartyMember != PChar)
                        //    effects->AddMemberEffects(PChar);
                    }
                    else
                    {
                        const auto zoneid = memberinfo.zone == xi::ZoneId::Unknown ? memberinfo.prev_zone : memberinfo.zone;
                        PChar->pushPacket<GP_SERV_COMMAND_GROUP_LIST>(memberinfo.id, memberinfo.name, memberinfo.flags, j, zoneid);
                    }
                    j++;
                }
                // PChar->pushPacket(effects.release());
            }
        }
    }
    else
    {
        RefreshFlags(info);
        CBattleEntity* PLeader    = GetLeader();
        size_t         trustCount = 0;

        if (PLeader != nullptr)
        {
            trustCount = static_cast<CCharEntity*>(PLeader)->PTrusts.size();
        }

        // regular party
        for (auto& member : members)
        {
            CCharEntity* PChar = static_cast<CCharEntity*>(member);

            PChar->PLatentEffectContainer->CheckLatentsPartyJobs();
            PChar->PLatentEffectContainer->CheckLatentsPartyMembers(members.size(), trustCount);
            PChar->PLatentEffectContainer->CheckLatentsPartyAvatar();
            PChar->ReloadPartyDec();
            PChar->pushPacket<GP_SERV_COMMAND_GROUP_TBL>(this, PLeader && PChar->getZone() == PLeader->getZone());
            // auto effects = std::make_unique<GP_SERV_COMMAND_GROUP_EFFECTS>();
            uint8 j = 0;
            for (auto&& memberinfo : info)
            {
                auto* PPartyMember = zoneutils::GetChar(memberinfo.id);
                if (PPartyMember)
                {
                    PChar->pushPacket<GP_SERV_COMMAND_GROUP_LIST>(PPartyMember, j, memberinfo.flags, PChar->getZone());

                    // Inject the party leader's trusts into the party list
                    CBattleEntity* PLeader = GetLeader();
                    if (PLeader != nullptr)
                    {
                        for (auto* PTrust : static_cast<CCharEntity*>(PLeader)->PTrusts)
                        {
                            j++;
                            // trusts don't persist over zonelines, so we know their zone has be the same as the leader.
                            PChar->pushPacket<GP_SERV_COMMAND_GROUP_LIST>(PTrust, j);
                        }
                    }
                }
                else
                {
                    const auto zoneid = memberinfo.zone == xi::ZoneId::Unknown ? memberinfo.prev_zone : memberinfo.zone;
                    PChar->pushPacket<GP_SERV_COMMAND_GROUP_LIST>(memberinfo.id, memberinfo.name, memberinfo.flags, j, zoneid);
                }
                j++;
            }
        }
    }
}

// update party info for PChar
void CParty::ReloadPartyMembers(CCharEntity* PChar)
{
    if (PChar == nullptr)
    {
        ShowWarning("CParty::ReloadPartyMembers() - PChar was null.");
        return;
    }

    PChar->ReloadPartyDec();
    PChar->pushPacket<GP_SERV_COMMAND_GROUP_TBL>(this);

    int alliance = 0;

    auto info = GetPartyInfo();
    RefreshFlags(info);
    uint8 j = 0;
    for (auto&& memberinfo : info)
    {
        if ((memberinfo.flags & (PARTY_SECOND | PARTY_THIRD)) != alliance)
        {
            alliance = memberinfo.flags & (PARTY_SECOND | PARTY_THIRD);
            j        = 0;
        }
        CCharEntity* PPartyMember = zoneutils::GetChar(memberinfo.id);
        if (PPartyMember)
        {
            PChar->pushPacket<GP_SERV_COMMAND_GROUP_LIST>(PPartyMember, j, memberinfo.flags, PChar->getZone());
        }
        else
        {
            const auto zoneid = memberinfo.zone == xi::ZoneId::Unknown ? memberinfo.prev_zone : memberinfo.zone;
            PChar->pushPacket<GP_SERV_COMMAND_GROUP_LIST>(memberinfo.id, memberinfo.name, memberinfo.flags, j, zoneid);
        }
        j++;
    }
}

// update treasure pool for specified character
void CParty::ReloadTreasurePool(CCharEntity* PChar)
{
    if (PChar == nullptr)
    {
        ShowWarning("CParty::ReloadTreasurePool() - PChar was null.");
        return;
    }

    if (PChar->PTreasurePool != nullptr && PChar->PTreasurePool->getPoolType() == TreasurePoolType::Zone)
    {
        return;
    }

    // alliance
    if (PChar->PParty != nullptr)
    {
        if (PChar->PParty->m_PAlliance != nullptr)
        {
            for (std::size_t a = 0; a < PChar->PParty->m_PAlliance->partyList.size(); ++a)
            {
                for (std::size_t i = 0; i < PChar->PParty->m_PAlliance->partyList.at(a)->members.size(); ++i)
                {
                    CCharEntity* PPartyMember = static_cast<CCharEntity*>(PChar->PParty->m_PAlliance->partyList.at(a)->members.at(i));

                    if (PPartyMember != PChar && PPartyMember->PTreasurePool != nullptr && PPartyMember->getZone() == PChar->getZone())
                    {
                        if (PChar->PTreasurePool != nullptr)
                        {
                            PChar->PTreasurePool->delMember(PChar);
                        }
                        PChar->PTreasurePool = PPartyMember->PTreasurePool;
                        PChar->PTreasurePool->addMember(PChar);
                        return;
                    }
                }

            } // regular party
        }
        else if (PChar->PParty->m_PAlliance == nullptr)
        {
            for (auto& member : members)
            {
                CCharEntity* PPartyMember = static_cast<CCharEntity*>(member);

                if (PPartyMember != PChar && PPartyMember->PTreasurePool != nullptr && PPartyMember->getZone() == PChar->getZone())
                {
                    if (PChar->PTreasurePool != nullptr)
                    {
                        PChar->PTreasurePool->delMember(PChar);
                    }
                    PChar->PTreasurePool = PPartyMember->PTreasurePool;
                    PChar->PTreasurePool->addMember(PChar);
                    return;
                }
            }
        }
    }

    if (PChar->PTreasurePool == nullptr)
    {
        PChar->PTreasurePool = new CTreasurePool(TreasurePoolType::Solo);
        PChar->PTreasurePool->addMember(PChar);
    }
}

void CParty::SetLeader(const std::string& MemberName)
{
    if (m_PartyType == PARTY_PCS)
    {
        uint32 newId = 0;

        const auto rset = db::preparedStmt("SELECT chars.charid from accounts_sessions JOIN chars ON chars.charid = accounts_sessions.charid WHERE charname = ?", MemberName);
        if (rset && rset->rowsCount() && rset->next())
        {
            newId = rset->get<uint32>(0);
        }
        else
        {
            return;
        }

        db::preparedStmt("UPDATE accounts_parties SET partyflag = partyflag & ~? WHERE partyid = ? AND partyflag & ?", ALLIANCE_LEADER | PARTY_LEADER, m_PartyID, PARTY_LEADER);
        db::preparedStmt("UPDATE accounts_parties SET partyid = ? WHERE partyid = ?", newId, m_PartyID);
        db::preparedStmt("UPDATE accounts_parties SET allianceid = ? WHERE allianceid = ?", newId, m_PartyID);

        m_PLeader = GetMemberByName(MemberName);
        if (this->m_PAlliance && this->m_PAlliance->m_AllianceID == m_PartyID)
        {
            m_PAlliance->m_AllianceID = newId;
        }

        m_PartyID = newId;
        db::preparedStmt("UPDATE accounts_parties SET partyflag = partyflag | IF(allianceid = partyid, ?, ?) WHERE charid = ?", ALLIANCE_LEADER | PARTY_LEADER, PARTY_LEADER, newId);

        // Passing leader dismisses trusts
        for (auto* PMemberEntity : members)
        {
            if (auto* PMember = dynamic_cast<CCharEntity*>(PMemberEntity))
            {
                PMember->ClearTrusts();
            }
        }
    }
    else
    {
        m_PLeader = members.at(0);
    }
}

void CParty::SyncMember(CCharEntity* PChar)
{
    // A party reload should never clear buffs or TP again for players who are already synced.
    if (!m_PSyncTarget || PChar->getZone() != m_PSyncTarget->getZone() || PChar->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::LevelSync))
    {
        return;
    }

    const auto* sync = m_PSyncTarget->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::LevelSync);
    // Level Sync has a duration only during the cancellation countdown.
    if (!sync || sync->GetDuration() != 0s)
    {
        return;
    }

    if (PChar->StatusEffectContainer->HasLevelSyncRestriction())
    {
        SetSyncTarget("", MsgStd::LevelSyncDeactivateForStatus);
        return;
    }

    const auto syncLevel = m_PSyncTarget->GetMLevel();
    PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, syncLevel, MsgStd::LevelSyncActivated);
    ApplyLevelSync(PChar, syncLevel);
    PChar->loc.zone->PushPacket(PChar, CHAR_INRANGE, std::make_unique<CCharSyncPacket>(PChar, CharSyncRecipient::Others));
}

void CParty::SetSyncTarget(const std::string& MemberName, MsgStd message)
{
    CBattleEntity* PEntity = GetMemberByName(MemberName);

    if (settings::get<bool>("map.LEVEL_SYNC_ENABLE"))
    {
        if (auto* PChar = dynamic_cast<CCharEntity*>(PEntity); PChar && GetLeader() != nullptr)
        {
            // enable level sync
            // The client greys out anonymous players in the Level Sync menu.
            if (PChar->isAnon())
            {
                return;
            }

            if (PChar->GetMLevel() < 10)
            {
                static_cast<CCharEntity*>(GetLeader())->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(static_cast<CCharEntity*>(GetLeader()), static_cast<CCharEntity*>(GetLeader()), 0, 10, MsgStd::LevelSyncDesigneeBelowMin);
                return;
            }
            // A designee who can't gain EXP until their limit break quest is done can't be synced to.
            // At level 75 and up, players with a full EXP bar can still earn limit points.
            // https://www.playonline.com/pcd/verup/ff11/detail/3654/detail.html
            // https://www.playonline.com/pcd/verup/ff11us/detail/3661/detail.html
            else if (PChar->jobs.job[static_cast<uint8>(PChar->GetMJob())] < 75 && PChar->jobs.job[static_cast<uint8>(PChar->GetMJob())] >= PChar->jobs.genkai &&
                     PChar->jobs.exp[static_cast<uint8>(PChar->GetMJob())] >= charutils::GetExpNEXTLevelForChar(PChar, PChar->jobs.job[static_cast<uint8>(PChar->GetMJob())]) - 1)
            {
                static_cast<CCharEntity*>(GetLeader())->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(static_cast<CCharEntity*>(GetLeader()), static_cast<CCharEntity*>(GetLeader()), 0, 0, MsgStd::LevelSyncIneligibleForExp);
                return;
            }
            else if (PChar->getZone() != GetLeader()->getZone())
            {
                static_cast<CCharEntity*>(GetLeader())->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(static_cast<CCharEntity*>(GetLeader()), static_cast<CCharEntity*>(GetLeader()), 0, 0, MsgStd::LevelSyncDesigneeInOtherArea);
                return;
            }
            else
            {
                for (auto& member : members)
                {
                    if (member->StatusEffectContainer->HasLevelSyncRestriction() || member->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::LevelSync))
                    {
                        static_cast<CCharEntity*>(GetLeader())->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(static_cast<CCharEntity*>(GetLeader()), static_cast<CCharEntity*>(GetLeader()), 0, 0, MsgStd::LevelSyncPreventedByStatus);
                        return;
                    }
                }
                m_PSyncTarget = PChar;
                for (auto& i : members)
                {
                    auto* member = dynamic_cast<CCharEntity*>(i);
                    if (!member)
                    {
                        continue;
                    }

                    if (member->status != xi::Status::Disappear && member->getZone() == PChar->getZone())
                    {
                        member->pushPacket<GP_SERV_COMMAND_MESSAGE>(PChar->GetMLevel(), 0, 0, 0, message);
                        ApplyLevelSync(member, PChar->GetMLevel());
                        member->loc.zone->PushPacket(member, CHAR_INRANGE, std::make_unique<CCharSyncPacket>(member, CharSyncRecipient::Others));
                    }
                }
                db::preparedStmt("UPDATE accounts_parties SET partyflag = partyflag & ~? WHERE partyid = ? AND partyflag & ?",
                                 PARTY_SYNC,
                                 m_PartyID,
                                 PARTY_SYNC);
                db::preparedStmt("UPDATE accounts_parties SET partyflag = partyflag | ? WHERE partyid = ? AND charid = ?",
                                 PARTY_SYNC,
                                 m_PartyID,
                                 PChar->id);
            }
        }
        else if (MemberName.empty())
        {
            if (m_PSyncTarget != nullptr)
            {
                // disable level sync
                for (auto& i : members)
                {
                    auto* member = dynamic_cast<CCharEntity*>(i);
                    if (!member)
                    {
                        continue;
                    }

                    if (member->status != xi::Status::Disappear)
                    {
                        CStatusEffect* sync = member->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::LevelSync);
                        if (sync && sync->GetDuration() == 0s)
                        {
                            member->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(member, member, 0, 30, message);
                            sync->SetStartTime(timer::now());
                            sync->SetDuration(30s);
                        }
                    }
                }
            }
            m_PSyncTarget = nullptr;
            db::preparedStmt("UPDATE accounts_parties SET partyflag = partyflag & ~? WHERE partyid = ? AND partyflag & ?",
                             PARTY_SYNC,
                             m_PartyID,
                             PARTY_SYNC);
        }
        // A party member who isn't found here is on another map process, so they're in another area.
        else if (auto* PLeader = GetLeader())
        {
            static_cast<CCharEntity*>(PLeader)->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(static_cast<CCharEntity*>(PLeader), static_cast<CCharEntity*>(PLeader), 0, 0, MsgStd::LevelSyncDesigneeInOtherArea);
        }
    }
}

// FIXME: add case for "" membername
void CParty::SetQuarterMaster(const std::string& MemberName)
{
    CBattleEntity* PEntity = GetMemberByName(MemberName);
    m_PQuarterMaster       = PEntity;

    db::preparedStmt("UPDATE accounts_parties SET partyflag = partyflag & ~? WHERE partyid = ? AND partyflag & ?", PARTY_QM, m_PartyID, PARTY_QM);

    if (PEntity != nullptr)
    {
        db::preparedStmt("UPDATE accounts_parties JOIN chars ON accounts_parties.charid = chars.charid "
                         "SET partyflag = partyflag | ? WHERE partyid = ? AND charname = ?",
                         PARTY_QM,
                         m_PartyID,
                         MemberName);
    }
}

// Send a packet to all members of the group if the zone is specified as 0
// or to the party members in the specified zone.
// Packet for PPartyMember is not sent in both cases
void CParty::PushPacket(uint32 senderID, xi::ZoneId ZoneID, const std::unique_ptr<CBasicPacket>& packet)
{
    for (auto& i : members)
    {
        auto* member = dynamic_cast<CCharEntity*>(i);
        if (!member)
        {
            continue;
        }

        if (member->id != senderID && member->status != xi::Status::Disappear && !jailutils::InPrison(member))
        {
            if (ZoneID == xi::ZoneId::Unknown || member->getZone() == ZoneID)
            {
                member->pushPacket(packet->copy());
            }
        }
    }
}

void CParty::PushEffectsPacket()
{
    if (m_EffectsChanged)
    {
        auto info = GetPartyInfo();

        for (auto& PMember : members)
        {
            auto*                     PMemberChar = static_cast<CCharEntity*>(PMember);
            std::vector<CCharEntity*> sameZoneMembers;

            for (auto& memberinfo : info)
            {
                if (memberinfo.partyid == m_PartyID && memberinfo.id != PMemberChar->id)
                {
                    auto* PPartyMember = zoneutils::GetChar(memberinfo.id);
                    if (PPartyMember && PPartyMember->getZone() == PMemberChar->getZone())
                    {
                        sameZoneMembers.push_back(PPartyMember);
                    }
                }
            }

            // Make and send packet for PMemberChar
            PMemberChar->pushPacket<GP_SERV_COMMAND_GROUP_EFFECTS>(sameZoneMembers);
        }
        m_EffectsChanged = false;
    }
}

void CParty::EffectsChanged()
{
    m_EffectsChanged = true;
}

void CParty::DisableSync()
{
    m_PSyncTarget = nullptr;
    ReloadParty();
}

void CParty::RefreshSync()
{
    CCharEntity* sync      = static_cast<CCharEntity*>(m_PSyncTarget);
    uint8        syncLevel = sync->jobs.job[static_cast<uint8>(sync->GetMJob())];
    if (syncLevel < 10)
    {
        SetSyncTarget("", MsgStd::LevelSyncRemoveLowLevel);
        return;
    }
    for (auto& i : members)
    {
        auto* member = dynamic_cast<CCharEntity*>(i);
        if (!member || member->getZone() != sync->getZone())
        {
            continue;
        }

        uint8 NewMLevel = 0;

        if (syncLevel < member->jobs.job[static_cast<uint8>(member->GetMJob())])
        {
            NewMLevel = syncLevel;
        }
        else
        {
            NewMLevel = member->jobs.job[static_cast<uint8>(member->GetMJob())];
        }

        CStatusEffect* syncEffect = member->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::LevelSync);
        if (!syncEffect || syncEffect->GetDuration() != 0s)
        {
            continue;
        }

        // Charmed pets stay when the sync level goes up.
        // https://www.playonline.com/pcd/verup/ff11/detail/3891/detail.html
        // https://www.playonline.com/pcd/verup/ff11us/detail/3893/detail.html
        if (syncLevel < syncEffect->GetPower())
        {
            petutils::DespawnPetAboveLevelSync(member, syncLevel);
        }

        syncEffect->SetPower(syncLevel);

        // Members below the sync keep their level but must track the new cap or their own next level up stays capped at the old one
        member->m_LevelRestriction = syncLevel;

        if (member->GetMLevel() != NewMLevel)
        {
            charutils::RemoveAllEquipMods(member);
            member->SetMLevel(NewMLevel);
            member->SetSLevel(member->jobs.job[static_cast<uint8>(member->GetSJob())]);
            charutils::ApplyAllEquipMods(member);

            blueutils::ValidateBlueSpells(member);
            jobpointutils::RefreshGiftMods(member);
            charutils::BuildingCharSkillsTable(member);
            charutils::CalculateStats(member);
            charutils::BuildingCharTraitsTable(member);
            charutils::BuildingCharAbilityTable(member);
            charutils::BuildingCharWeaponSkills(member);
            charutils::CheckValidEquipment(member);
            member->pushPacket<GP_SERV_COMMAND_COMMAND_DATA>(member);
        }
        member->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(member, member, 0, syncLevel, MsgStd::LevelSyncActivated);
    }
    m_PSyncTarget = sync;
}

void CParty::SetPartyNumber(uint8 number)
{
    m_PartyNumber = number;
}

auto CParty::HasOnlyOneMember() const -> bool
{
    if (members.size() != 1)
    {
        return false;
    }

    // Load party size to make sure that there is only one member in the party across all servers
    return LoadPartySize() == 1;
}

auto CParty::IsFull() const -> bool
{
    if (members.size() > 5)
    {
        return true;
    }

    // Load party size to make sure that that all members are accounted for across all servers
    return LoadPartySize() > 5;
}

auto CParty::LoadPartySize() const -> uint32
{
    if (m_PartyType != PARTYTYPE::PARTY_PCS)
    {
        return static_cast<uint32>(members.size());
    }

    const auto rset = db::preparedStmt("SELECT COUNT(*) FROM accounts_parties WHERE partyid = ?", m_PartyID);
    if (rset && rset->rowsCount() && rset->next())
    {
        return rset->get<uint32>(0);
    }

    return 0;
}

auto CParty::GetTimeLastMemberJoined() -> timer::time_point
{
    auto* PLeader                    = dynamic_cast<CCharEntity*>(CParty::GetLeader());
    auto  LeaderMemberLastJoinedTime = timer::now();

    if (PLeader)
    {
        LeaderMemberLastJoinedTime = PLeader->m_LeaderCreatedPartyTime;
    }

    return LeaderMemberLastJoinedTime;
}

auto CParty::HasTrusts() -> bool
{
    for (auto* PMember : members)
    {
        if (auto* PCharMember = dynamic_cast<CCharEntity*>(PMember))
        {
            if (!PCharMember->PTrusts.empty())
            {
                return true;
            }
        }
    }
    return false;
}

void CParty::MarkFormedByTrusts()
{
    m_FormedByTrusts = true;
}

auto CParty::IsFormedByTrusts() const -> bool
{
    return m_FormedByTrusts;
}

void CParty::RefreshFlags(std::vector<partyInfo_t>& info)
{
    // Clear pointers in case they no longer exist on this instance
    m_PLeader        = nullptr;
    m_PQuarterMaster = nullptr;
    m_PSyncTarget    = nullptr;

    for (auto&& memberinfo : info)
    {
        if (memberinfo.partyid == m_PartyID)
        {
            if (memberinfo.flags & PARTY_LEADER)
            {
                bool found = false;
                for (auto* member : members)
                {
                    if (member->id == memberinfo.id)
                    {
                        m_PLeader = member;
                        found     = true;
                    }
                }
                if (!found)
                {
                    m_PLeader = nullptr;
                }
            }
            if (memberinfo.flags & PARTY_QM)
            {
                bool found = false;
                for (auto* member : members)
                {
                    if (member->id == memberinfo.id)
                    {
                        m_PQuarterMaster = member;
                        found            = true;
                    }
                }
                if (!found)
                {
                    m_PQuarterMaster = nullptr;
                }
            }
            if (memberinfo.flags & PARTY_SYNC)
            {
                bool found = false;
                for (auto* member : members)
                {
                    if (member->id == memberinfo.id)
                    {
                        m_PSyncTarget = member;
                        found         = true;
                    }
                }
                if (!found)
                {
                    m_PSyncTarget = nullptr;
                }
            }
            if (memberinfo.flags & ALLIANCE_LEADER && m_PAlliance)
            {
                bool found = false;
                for (auto* member : members)
                {
                    if (member->id == memberinfo.id)
                    {
                        m_PAlliance->setMainParty(this);
                        found = true;
                    }
                }
                if (!found)
                {
                    m_PAlliance->setMainParty(nullptr);
                }
            }
        }
    }
}

auto CParty::GetMemberCountAcrossAllProcesses() -> std::size_t
{
    // TODO: We should detect whether or not we're a multi-process
    // setup. So we can avoid asking the database for more information
    // than we need to.
    return GetPartyInfo().size();
}
