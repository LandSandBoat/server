/*
===========================================================================

  Copyright (c) 2025 LandSandBoat Dev Teams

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

#include "0x01a_action.h"

#include "common/logging_context.h"

#include "ability.h"
#include "ai/ai_container.h"
#include "conflict_entry.h"
#include "conflict_instance.h"
#include "data/enums/key_item.h"
#include "data/enums/msg_basic.h"
#include "enmity_container.h"
#include "entities/char_entity.h"
#include "entities/npc_entity.h"
#include "entities/trust_entity.h"
#include "enums/msg_std.h"
#include "items.h"
#include "items/transactions/item_claim.h"
#include "latent_effect_container.h"
#include "lua/luautils.h"
#include "packets/c2s/validation.h"
#include "packets/s2c/0x01d_item_same.h"
#include "packets/s2c/0x029_battle_message.h"
#include "packets/s2c/0x02f_dig.h"
#include "packets/s2c/0x052_eventucoff.h"
#include "packets/s2c/0x053_systemmes.h"
#include "packets/s2c/0x119_abil_recast.h"
#include "recast_container.h"
#include "status_effect.h"
#include "status_effect_container.h"
#include "trade_container.h"
#include "utils/battleutils.h"
#include "utils/charutils.h"
#include "utils/fishingutils.h"
#include "utils/mountutils.h"
#include "zone.h"

namespace
{

const auto actionToStr = [](const GP_CLI_COMMAND_ACTION_ACTIONID actionIn)
{
    return magic_enum::enum_name(actionIn);
};

} // namespace

auto GP_CLI_COMMAND_ACTION::validate(MapSession* PSession, const CCharEntity* PChar) const -> PacketValidationResult
{
    return PacketValidator(PChar)
        .oneOf<GP_CLI_COMMAND_ACTION_ACTIONID>(this->ActionID)
        .custom(
            [&](PacketValidator& pv)
            {
                switch (this->ActionID)
                {
                    // Assist, /blockaid and /help are almost never blocked.
                    case GP_CLI_COMMAND_ACTION_ACTIONID::Assist:
                    case GP_CLI_COMMAND_ACTION_ACTIONID::Blockaid:
                    case GP_CLI_COMMAND_ACTION_ACTIONID::Help:
                    // Talking to NPC has several blocked states checked a little later as they send a release packet.
                    case GP_CLI_COMMAND_ACTION_ACTIONID::Talk:
                    {
                        break;
                    }
                    case GP_CLI_COMMAND_ACTION_ACTIONID::AttackOff:
                    {
                        // You can disengage while slept.
                        pv.blockedBy({ BlockedState::Charmed })
                            .isEngaged();
                        break;
                    }
                    case GP_CLI_COMMAND_ACTION_ACTIONID::ChangeTarget:
                    {
                        pv.blockedBy({ BlockedState::PreventAction })
                            .isEngaged();
                        break;
                    }
                    case GP_CLI_COMMAND_ACTION_ACTIONID::HomepointMenu:
                    case GP_CLI_COMMAND_ACTION_ACTIONID::RaiseMenu:
                    case GP_CLI_COMMAND_ACTION_ACTIONID::TractorMenu:
                    {
                        pv.mustEqual(PChar->isDead(), true, "Character is not dead.");
                        break;
                    }
                    case GP_CLI_COMMAND_ACTION_ACTIONID::Attack:
                    {
                        // Note: It is possible to attack while fishing on retail and is disabled here on purpose.
                        pv.blockedBy({ BlockedState::InEvent, BlockedState::Healing, BlockedState::Sitting, BlockedState::Crafting, BlockedState::Fishing, BlockedState::PreventAction, BlockedState::Gestation });
                        break;
                    }
                    case GP_CLI_COMMAND_ACTION_ACTIONID::CastMagic:
                    case GP_CLI_COMMAND_ACTION_ACTIONID::JobAbility:
                    case GP_CLI_COMMAND_ACTION_ACTIONID::Shoot:
                    case GP_CLI_COMMAND_ACTION_ACTIONID::Weaponskill:
                    case GP_CLI_COMMAND_ACTION_ACTIONID::MonsterSkill: // MonsterSkill is entirely assumed
                    {
                        // A Monipulator under Gestation cannot be seen, so nothing it starts may land.
                        pv.blockedBy({ BlockedState::InEvent, BlockedState::Healing, BlockedState::Crafting, BlockedState::Fishing, BlockedState::PreventAction, BlockedState::Mounted, BlockedState::Gestation })
                            .mustEqual(PChar->animation == xi::Animation::None || PChar->animation == xi::Animation::Attack, true, "Character in invalid animation state.");
                        break;
                    }
                    case GP_CLI_COMMAND_ACTION_ACTIONID::Fish:
                    {
                        pv.blockedBy({ BlockedState::InEvent, BlockedState::Healing, BlockedState::Sitting, BlockedState::Crafting, BlockedState::Fishing, BlockedState::PreventAction, BlockedState::Mounted });
                        break;
                    }
                    case GP_CLI_COMMAND_ACTION_ACTIONID::Mount:
                    {
                        pv.blockedBy({ BlockedState::InEvent, BlockedState::Healing, BlockedState::Sitting, BlockedState::Crafting, BlockedState::Fishing, BlockedState::Monstrosity });
                        break;
                    }
                    case GP_CLI_COMMAND_ACTION_ACTIONID::Dismount:
                    case GP_CLI_COMMAND_ACTION_ACTIONID::ChocoboDig:
                    {
                        pv.blockedBy({ BlockedState::PreventAction })
                            .mustEqual(PChar->isMounted(), true, "Character is not mounted.");
                        break;
                    }
                    case GP_CLI_COMMAND_ACTION_ACTIONID::SendResRdy:
                    {
                        break;
                    }
                    // Retail lets a player under Penalty quarry, unlike Sprint and Scout.
                    // TODO: Capture needed. Whether retail refuses these while mounted is unknown.
                    case GP_CLI_COMMAND_ACTION_ACTIONID::Quarry:
                    {
                        // Dead is not a prevent-action effect, and a corpse must not quarry.
                        pv.blockedBy({ BlockedState::Dead, BlockedState::InEvent, BlockedState::Mounted })
                            .mustEqual(PChar->StatusEffectContainer->HasPreventActionEffectExceptPenalty(), false, "Character cannot act.")
                            .mustEqual(PChar->conflictEntry != nullptr && PChar->conflictEntry->HasActiveEntry(), true, "Character is not in a Conflict match.");
                        break;
                    }
                    // Conflict (Ballista) match actions need a live entry.
                    case GP_CLI_COMMAND_ACTION_ACTIONID::Sprint:
                    case GP_CLI_COMMAND_ACTION_ACTIONID::Scout:
                    {
                        // Dead is not part of PreventAction.
                        pv.blockedBy({ BlockedState::PreventAction, BlockedState::Dead, BlockedState::InEvent, BlockedState::Mounted })
                            .mustEqual(PChar->conflictEntry != nullptr && PChar->conflictEntry->HasActiveEntry(), true, "Character is not in a Conflict match.");
                        break;
                    }
                }
            });
}

void GP_CLI_COMMAND_ACTION::process(MapSession* PSession, CCharEntity* PChar) const
{
    LogWith({ "action", { { "type", static_cast<GP_CLI_COMMAND_ACTION_ACTIONID>(this->ActionID) }, { "target_id", this->ActIndex } } });

    const auto actionStr = fmt::format("Player Action: {}: {} -> ActIndex: {}", PChar->getName(), actionToStr(static_cast<GP_CLI_COMMAND_ACTION_ACTIONID>(this->ActionID)), this->ActIndex);
    ShowTrace(actionStr);
    DebugActions(actionStr);

    // Retrigger latents if the previous packet parse in this chunk included equip/equipset
    if (PChar->retriggerLatents)
    {
        for (uint8 equipSlotID = 0; equipSlotID < 16; ++equipSlotID)
        {
            if (PChar->getEquip(static_cast<SLOTTYPE>(equipSlotID)))
            {
                PChar->PLatentEffectContainer->CheckLatentsEquip(equipSlotID);
            }
        }
        PChar->retriggerLatents = false; // reset as we have retriggered the latents somewhere
    }

    switch (this->ActionID)
    {
        case GP_CLI_COMMAND_ACTION_ACTIONID::Talk:
        {
            // Monstrosity: Can't really do anything while under Gestation until you click it off.
            //            : MONs can trigger doors, so we'll handle that later.
            if (PChar->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Gestation))
            {
                return;
            }

            // Talking to an NPC cancels /heal
            PChar->StatusEffectContainer->DelStatusEffectSilent(xi::StatusEffect::Healing);

            // Talking to an NPC force disengages
            if (PChar->PAI->IsEngaged())
            {
                PChar->PAI->Disengage();
            }

            // Blocked states send release packet
            if (PChar->m_Costume != 0 ||
                PChar->isCrafting() ||
                PChar->isMounted() ||
                PChar->isDead() ||
                PChar->isFishing())
            {
                PChar->pushPacket<GP_SERV_COMMAND_EVENTUCOFF>(PChar, GP_SERV_COMMAND_EVENTUCOFF_MODE::Standard);
                return;
            }

            CBaseEntity* PNpc = PChar->GetEntity(this->ActIndex, TYPE_NPC | TYPE_MOB | TYPE_TRUST);
            if (!PNpc)
            {
                return;
            }

            // Releasing a trust
            if (auto* PTrust = dynamic_cast<CTrustEntity*>(PNpc))
            {
                if (PTrust->PMaster != PChar || PTrust->released())
                {
                    return;
                }

                uint32_t trustTargId = PTrust->targid;

                PTrust->setReleased(true);

                // Emit despawn message
                // TODO: probably change off OnMobDespawn to a listener or a trust specific OnPartyLeave callback
                // note: this will get called a second time later, but PTrust->PMaster is nullptr by the time that happens so the despawn message is never emitted.
                luautils::OnMobDespawn(PTrust);

                PChar->PAI->QueueAction(
                    queueAction_t(
                        2s,
                        false,
                        [trustTargId](CBaseEntity* CharEntity)
                        {
                            // We can't trust using a pointer here in case somehow the trust has been usurped
                            // So use the POD of the trusts's targID, look it back up, and check the PChar is still it's master
                            auto PDelayedTrust = dynamic_cast<CTrustEntity*>(CharEntity->GetEntity(trustTargId, TYPE_TRUST));
                            auto PDelayedChar  = dynamic_cast<CCharEntity*>(CharEntity);

                            if (PDelayedTrust && PDelayedChar && PDelayedTrust->PMaster == PDelayedChar)
                            {
                                // For some reason they use xi::Animation::Death to play the special despawn.
                                PDelayedTrust->animation = xi::Animation::Death;
                                PDelayedTrust->updatemask |= UPDATE_HP;

                                PDelayedChar->RemoveTrust(PDelayedTrust);
                            }
                        }));
                return;
            }

            // A Monipulator triggers nothing outside the Feretory, doors and levers included (FFXIclopedia, retail).
            // TODO: FFXIclopedia's exceptions, such as the Castle Zvahl Keep doors and the Garlaige gates with the key item.
            if (PChar->m_PMonstrosity != nullptr && PChar->getZone() != xi::ZoneId::Feretory)
            {
                PChar->pushPacket<GP_SERV_COMMAND_EVENTUCOFF>(PChar, GP_SERV_COMMAND_EVENTUCOFF_MODE::Standard);
                return;
            }

            if (const auto* PNpcEntity = dynamic_cast<CNpcEntity*>(PNpc); PNpcEntity && PNpcEntity->contentDisabled())
            {
                PChar->pushPacket<GP_SERV_COMMAND_EVENTUCOFF>(PChar, GP_SERV_COMMAND_EVENTUCOFF_MODE::Standard);
                return;
            }

            // NOTE: Moogles inside of mog houses are the exception for not requiring Spawned or Status checks.
            //     : Visitors get no response.
            if (distance(PNpc->loc.p, PChar->loc.p) <= 6.0f && ((PNpc->PAI->IsSpawned() && PNpc->status == xi::Status::Normal) || PChar->inMogHouse(xi::MogHouse::Own)))
            {
                PNpc->PAI->Trigger(PChar);
                PChar->m_charHistory.npcInteractions++;
            }

            if (!PChar->isNpcLocked())
            {
                PChar->eventPreparation->reset();
                PChar->pushPacket<GP_SERV_COMMAND_EVENTUCOFF>(PChar, GP_SERV_COMMAND_EVENTUCOFF_MODE::Standard);
            }
        }
        break;
        case GP_CLI_COMMAND_ACTION_ACTIONID::Attack:
        {
            if (PChar->isMounted())
            {
                PChar->StatusEffectContainer->DelStatusEffectSilent(xi::StatusEffect::Mounted);
            }

            PChar->PAI->Engage(EntityId(PChar->GetEntity(this->ActIndex)));
        }
        break;
        case GP_CLI_COMMAND_ACTION_ACTIONID::CastMagic:
        {
            // Luopan can only be placed within 19 yalms of target
            // Magic AI needs to be updated to account for offset. For now, we'll clamp it.
            // clang-format off
            const position_t actionOffset =
            {
                std::clamp(this->CastMagic.PosX, -19.0f, 19.0f),
                std::clamp(this->CastMagic.PosZ, -19.0f, 19.0f),
                std::clamp(this->CastMagic.PosY, -19.0f, 19.0f),
                0, // moving (packet only contains x/y/z)
                0, // rotation (packet only contains x/y/z)
            };
            // clang-format on

            const auto spellId = static_cast<xi::Spell>(this->CastMagic.SpellId);
            PChar->PAI->Cast(EntityId(PChar->GetEntity(this->ActIndex)), spellId);

            // target offset used only for luopan placement as of now
            if (spellId >= xi::Spell::GeoRegen && spellId <= xi::Spell::GeoGravity)
            {
                // reset the action offset position to prevent other spells from using previous position data
                PChar->m_ActionOffsetPos = {};

                // Need to set the target position plus offset for positioning correctly

                if (const auto* PTarget = dynamic_cast<CBattleEntity*>(PChar->GetEntity(this->ActIndex)); PTarget != nullptr)
                {
                    PChar->m_ActionOffsetPos = {
                        PTarget->loc.p.x + actionOffset.x,
                        PTarget->loc.p.y + actionOffset.y,
                        PTarget->loc.p.z + actionOffset.z,
                        0, // packet only contains x/y/z
                        0, //
                    };
                }
            }
        }
        break;
        case GP_CLI_COMMAND_ACTION_ACTIONID::AttackOff:
        {
            PChar->PAI->Disengage();
        }
        break;
        case GP_CLI_COMMAND_ACTION_ACTIONID::Help:
        {
            // TODO: C4H applies to ALL claimed enemies on which you (personally) have enmity. This does NOT require you to be engaged.
            // FFXIclopedia: a Monipulator cannot call for help.
            if (PChar->m_PMonstrosity != nullptr)
            {
                break;
            }

            if (auto* PMob = dynamic_cast<CMobEntity*>(PChar->GetBattleTarget()))
            {
                if (!PMob->GetCallForHelpFlag() && PMob->PEnmityContainer->HasID(PChar->id) && !PMob->m_CallForHelpBlocked)
                {
                    PMob->SetCallForHelpFlag(true);
                    PChar->loc.zone->PushPacket(PChar, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 0, xi::MsgBasic::CallForHelp));
                    return;
                }
            }

            PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 0, xi::MsgBasic::CannotCallForHelp);
        }
        break;
        case GP_CLI_COMMAND_ACTION_ACTIONID::Weaponskill:
        {
            if (!PChar->PAI->IsEngaged() && settings::get<bool>("map.PREVENT_UNENGAGED_WS")) // Prevent Weaponskill usage if player isn't engaged.
            {
                PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 0, xi::MsgBasic::UnableToUseWeaponskill);
                return;
            }

            PChar->PAI->WeaponSkill(EntityId(PChar->GetEntity(this->ActIndex)), this->Weaponskill.SkillId);
        }
        break;
        case GP_CLI_COMMAND_ACTION_ACTIONID::JobAbility:
        {
            // Don't allow BST to use ready before level 25
            if (PChar->PPet != nullptr && (!charutils::hasAbility(PChar, std::to_underlying(xi::JobAbility::Ready)) || !PChar->PPet->PAI->IsEngaged()))
            {
                if (this->JobAbility.SkillId >= std::to_underlying(xi::JobAbility::FootKick) && this->JobAbility.SkillId <= std::to_underlying(xi::JobAbility::Pentapeck)) // Is this a BST ability?
                {
                    PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 0, xi::MsgBasic::UnableToUseJa2);
                    return;
                }
            }

            PChar->PAI->Ability(EntityId(PChar->GetEntity(this->ActIndex)), this->JobAbility.SkillId);
        }
        break;
        case GP_CLI_COMMAND_ACTION_ACTIONID::HomepointMenu:
        {
            if (PChar->m_PMonstrosity)
            {
                monstrosity::HandleDeathMenu(PChar, this->HomepointMenu.StatusId);
                return;
            }

            // In a running match the home point is the team's camp, and the player stays in the match.
            if (PChar->conflictEntry != nullptr && PChar->conflictEntry->HasActiveEntry() && PChar->conflictEntry->GetInstance()->IsActive() && PChar->conflictEntry->GetInstance()->IsCombatEnabled())
            {
                PChar->conflictEntry->ReturnToCamp();
                return;
            }

            PChar->setCharVar("expLost", 0);
            PChar->requestedWarp = WarpRequest::HomePoint;
        }
        break;
        case GP_CLI_COMMAND_ACTION_ACTIONID::Assist:
        {
            battleutils::assistTarget(PChar, this->ActIndex);
        }
        break;
        case GP_CLI_COMMAND_ACTION_ACTIONID::RaiseMenu:
        {
            if (!PChar->m_hasRaise)
            {
                return;
            }

            if (this->HomepointMenu.StatusId == GP_CLI_COMMAND_ACTION_HOMEPOINTMENU::Accept)
            {
                PChar->Raise();
            }
            else
            {
                PChar->m_hasRaise = 0;
            }
        }
        break;
        case GP_CLI_COMMAND_ACTION_ACTIONID::Fish:
        {
            if (PChar->inMogHouse())
            {
                ShowWarningFmt("GP_CLI_COMMAND_ACTION: Player {} trying to fish in Mog House", PChar->getName());
                PChar->pushPacket<GP_SERV_COMMAND_EVENTUCOFF>(PChar, GP_SERV_COMMAND_EVENTUCOFF_MODE::Fishing);
                return;
            }

            fishingutils::StartFishing(PChar);
        }
        break;
        case GP_CLI_COMMAND_ACTION_ACTIONID::ChangeTarget:
        {
            PChar->PAI->ChangeTarget(EntityId(PChar->GetEntity(this->ActIndex)));
        }
        break;
        case GP_CLI_COMMAND_ACTION_ACTIONID::Shoot:
        {
            PChar->PAI->RangedAttack(EntityId(PChar->GetEntity(this->ActIndex)));
        }
        break;
        case GP_CLI_COMMAND_ACTION_ACTIONID::ChocoboDig:
        {
            // Only rented and personal chocobos can dig.
            if (PChar->m_mountId != xi::Mount::Chocobo)
            {
                return;
            }

            const uint8 slotID = PChar->getStorage(xi::Container::Inventory)->SearchItem(GYSAHL_GREENS);
            if (slotID == ERROR_SLOTID)
            {
                PChar->pushPacket<GP_SERV_COMMAND_SYSTEMMES>(GYSAHL_GREENS, 0, MsgStd::YouDontHaveAny);
                return;
            }

            const auto* PGysahl = PChar->getStorage(xi::Container::Inventory)->GetItem(slotID);
            if (!PGysahl)
            {
                PChar->pushPacket<GP_SERV_COMMAND_SYSTEMMES>(GYSAHL_GREENS, 0, MsgStd::YouDontHaveAny);
                return;
            }

            if (PGysahl->isBusy())
            {
                ShowWarningFmt("GP_CLI_COMMAND_ACTION: {} trying to use invalid gysahl greens (locked/reserved)", PChar->getName());
                PChar->pushPacket<GP_SERV_COMMAND_SYSTEMMES>(GYSAHL_GREENS, 0, MsgStd::YouDontHaveAny);
                return;
            }

            // Kept greens can only go back to their own stack or to a free slot.
            const auto greensStayInSlot = PGysahl->getQuantity() > 1;

            auto transaction = ItemClaimTransaction::start(PChar);
            if (!transaction || !transaction->take(xi::Container::Inventory, slotID, 1))
            {
                ShowWarningFmt("GP_CLI_COMMAND_ACTION: {} could not spend gysahl greens in slot {}", PChar->getName(), slotID);
                PChar->pushPacket<GP_SERV_COMMAND_SYSTEMMES>(GYSAHL_GREENS, 0, MsgStd::YouDontHaveAny);
                return;
            }

            // A refused dig, or one whose chocobo keeps the greens, rolls them back.
            const auto dig = luautils::OnChocoboDig(PChar);
            if (!dig.dug)
            {
                return;
            }

            const auto returnsGreens = dig.keepGreens && (greensStayInSlot || PChar->getStorage(xi::Container::Inventory)->GetFreeSlotsCount() > 0);
            if (returnsGreens)
            {
                transaction->rollback();
            }
            else if (!transaction->commit())
            {
                return;
            }

            PChar->pushPacket<GP_SERV_COMMAND_ITEM_SAME>(PChar);
            PChar->loc.zone->PushPacket(PChar, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_DIG>(PChar));
        }
        break;
        case GP_CLI_COMMAND_ACTION_ACTIONID::Dismount:
        {
            PChar->animation = xi::Animation::None;
            PChar->updatemask |= UPDATE_HP;
            PChar->StatusEffectContainer->DelStatusEffectSilent(xi::StatusEffect::Mounted);
        }
        break;
        case GP_CLI_COMMAND_ACTION_ACTIONID::TractorMenu:
        {
            if (this->TractorMenu.StatusId == GP_CLI_COMMAND_ACTION_TRACTORMENU::Accept && PChar->m_hasTractor != 0)
            {
                PChar->loc.p           = PChar->m_StartActionPos;
                PChar->loc.destination = PChar->getZone();
                PChar->status          = xi::Status::Disappear;
                PChar->loc.boundary    = 0;
                PChar->clearPacketList();

                PChar->requestedZoneChange = true;
            }

            PChar->m_hasTractor = 0;
        }
        break;
        case GP_CLI_COMMAND_ACTION_ACTIONID::SendResRdy:
        {
            if (PChar->inMogHouse()) // TODO: For now this is only in the moghouse
            {
                PChar->loc.zone->SpawnConditionalNPCs(PChar);
            }
            else
            {
                PChar->requestedInfoSync = true;
                PChar->loc.zone->SpawnNPCs(PChar);
                PChar->loc.zone->SpawnMOBs(PChar);
                PChar->loc.zone->SpawnTRUSTs(PChar);
            }
        }
        break;
        case GP_CLI_COMMAND_ACTION_ACTIONID::Quarry:
        {
            PChar->conflictEntry->Quarry();
        }
        break;
        case GP_CLI_COMMAND_ACTION_ACTIONID::Sprint:
        {
            PChar->conflictEntry->Sprint();
        }
        break;
        case GP_CLI_COMMAND_ACTION_ACTIONID::Scout:
        {
            PChar->conflictEntry->Scout();
        }
        break;
        case GP_CLI_COMMAND_ACTION_ACTIONID::Blockaid:
        {
            if (!PChar->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::AlliedTags))
            {
                if (this->BlockAid.StatusId == GP_CLI_COMMAND_ACTION_BLOCKAID::Disable && PChar->getBlockingAid())
                {
                    PChar->pushPacket<GP_SERV_COMMAND_SYSTEMMES>(0, 0, MsgStd::BlockaidCanceled);
                    PChar->setBlockingAid(false);
                }
                else if (this->BlockAid.StatusId == GP_CLI_COMMAND_ACTION_BLOCKAID::Enable && !PChar->getBlockingAid())
                {
                    PChar->pushPacket<GP_SERV_COMMAND_SYSTEMMES>(0, 0, MsgStd::BlockaidActivated);
                    PChar->setBlockingAid(true);
                }
                else if (this->BlockAid.StatusId == GP_CLI_COMMAND_ACTION_BLOCKAID::Toggle)
                {
                    PChar->setBlockingAid(!PChar->getBlockingAid());
                    PChar->pushPacket<GP_SERV_COMMAND_SYSTEMMES>(0, 0, PChar->getBlockingAid() ? MsgStd::BlockaidCurrentlyActive : MsgStd::BlockaidCurrentlyInactive);
                }
            }
            else
            {
                PChar->pushPacket<GP_SERV_COMMAND_SYSTEMMES>(0, 0, MsgStd::CannotUseCommandAtTheMoment);
            }
        }
        break;
        case GP_CLI_COMMAND_ACTION_ACTIONID::MonsterSkill:
        {
            monstrosity::HandleMonsterSkillActionPacket(PChar, *this);
        }
        break;
        case GP_CLI_COMMAND_ACTION_ACTIONID::Mount:
        {
            if (this->Mount.MountId > static_cast<uint16_t>(xi::KeyItem::BubbleCrabCompanion) - static_cast<uint16_t>(xi::KeyItem::ChocoboCompanion))
            {
                return;
            }

            const auto mountKeyItem = static_cast<xi::KeyItem>(static_cast<uint16_t>(xi::KeyItem::ChocoboCompanion) + this->Mount.MountId);

            if (PChar->animation != xi::Animation::None || PChar->StatusEffectContainer->HasPreventActionEffect())
            {
                PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 0, xi::MsgBasic::CannotPerform);
            }
            else if (charutils::hasKeyItem(PChar, xi::KeyItem::GladiatorialWritOfSummons))
            {
                // JP wiki: a gladiator holding the writ cannot ride.
                PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 0, xi::MsgBasic::CannotMount);
            }
            else if (!PChar->loc.zone->CanUseMisc(xi::ZoneMisc::Mount))
            {
                PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 0, xi::MsgBasic::CantBeUsedInArea);
            }
            else if (PChar->GetMLevel() < 20)
            {
                PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 20, 0, xi::MsgBasic::MountRequiredLevel);
            }
            else if (charutils::hasKeyItem(PChar, mountKeyItem))
            {
                if (PChar->PRecastContainer->HasRecast(xi::RecastType::Ability, xi::Recast::Mount, 60s))
                {
                    PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 0, xi::MsgBasic::WaitLonger);

                    // add recast timer
                    // PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 0, 202);
                    return;
                }

                if (PChar->hasEnmityEXPENSIVE())
                {
                    PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 0, xi::MsgBasic::YourMountRefuses);
                    return;
                }

                const auto duration = [&]() -> std::chrono::minutes
                {
                    const auto chocobo = ChocoboCustomProperties{ .properties = PChar->m_chocoboUserData.fieldChocobo };
                    if (!this->Mount.MountId && chocobo.minutes > 0)
                    {
                        return std::chrono::minutes{ chocobo.minutes };
                    }

                    return 30min;
                }();

                const auto mountId = [&]() -> uint32
                {
                    if (this->Mount.MountId)
                    {
                        return this->Mount.MountId + 1;
                    }

                    return 0;
                }();

                PChar->m_mountId = static_cast<xi::Mount>(mountId);
                PChar->StatusEffectContainer->AddStatusEffectSilent(
                    xi::StatusEffect::Mounted,
                    static_cast<uint16>(xi::StatusEffect::Mounted),
                    static_cast<uint16>(mountId),
                    0s,
                    duration,
                    0,
                    mountutils::kPersonalChocoboFlag); // previously known as nameflag "FLAG_CHOCOBO"

                PChar->PRecastContainer->Add(xi::RecastType::Ability, xi::Recast::Mount, 60s);
                PChar->pushPacket<GP_SERV_COMMAND_ABIL_RECAST>(PChar);

                luautils::OnPlayerMount(PChar);
            }
        }
        break;
    }
}
