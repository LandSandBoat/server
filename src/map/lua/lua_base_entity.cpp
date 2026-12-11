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

#include "lua_base_entity.h"

#include "lua_instance.h"

#include "items/exdata/worn_item.h"
#include "lua_spell.h"
#include "lua_statuseffect.h"
#include "luautils.h"

#include "common/logging.h"
#include "common/timer.h"
#include "common/utils.h"

#include "ability.h"
#include "action/action.h"
#include "alliance.h"
#include "aman.h"
#include "battlefield.h"
#include "conquest_system.h"
#include "data/datasets/monstrosity/dataset.h"
#include "data/enums/mob_mod.h"
#include "enmity_container.h"
#include "fishingcontest.h"
#include "guild.h"
#include "instance.h"
#include "ipc_client.h"
#include "item_container.h"
#include "items.h"
#include "job_points.h"
#include "latent_effect_container.h"
#include "linkshell.h"
#include "mob_spell_container.h"
#include "mob_spell_list.h"
#include "mobskill.h"
#include "monstrosity.h"
#include "notoriety_container.h"
#include "recast_container.h"
#include "roe.h"
#include "spawn_handler.h"
#include "spawn_slot.h"
#include "spell.h"
#include "status_effect.h"
#include "status_effect_container.h"
#include "timetriggers.h"
#include "trade_container.h"
#include "weapon_skill.h"
#include "zone.h"

#include "ai/ai_container.h"

#include "ai/states/ability_state.h"
#include "ai/states/attack_state.h"
#include "ai/states/death_state.h"
#include "ai/states/despawn_state.h"
#include "ai/states/inactive_state.h"
#include "ai/states/item_state.h"
#include "ai/states/magic_state.h"
#include "ai/states/mobskill_state.h"
#include "ai/states/petskill_state.h"
#include "ai/states/range_state.h"
#include "ai/states/weaponskill_state.h"

#include "ai/controllers/mob_controller.h"
#include "ai/controllers/trust_controller.h"

#include "ai/helpers/gambits_container.h"
#include "ai/helpers/targetfind.h"

#include "data/enums/automaton_frame.h"
#include "data/enums/automaton_head.h"
#include "entities/automaton_entity.h"
#include "entities/char_entity.h"
#include "entities/mob_entity.h"
#include "entities/npc_entity.h"
#include "entities/pet_entity.h"
#include "entities/trust_entity.h"
#include "enums/chat_message_area.h"
#include "enums/item_lockflg.h"
#include "items/exdata.h"
#include "items/item_furnishing.h"
#include "items/item_linkshell.h"
#include "items/item_puppet.h"
#include "items/transactions/item_claim.h"
#include "items/transactions/npc_trade.h"

#include "packets/char_status.h"
#include "packets/char_sync.h"
#include "packets/entity_update.h"
#include "packets/s2c/0x009_message.h"
#include "packets/s2c/0x017_chat_std.h"
#include "packets/s2c/0x01b_job_info.h"
#include "packets/s2c/0x01c_item_max.h"
#include "packets/s2c/0x01d_item_same.h"
#include "packets/s2c/0x01f_item_list.h"
#include "packets/s2c/0x020_item_attr.h"
#include "packets/s2c/0x027_talknumwork2.h"
#include "packets/s2c/0x028_battle2.h"
#include "packets/s2c/0x029_battle_message.h"
#include "packets/s2c/0x02a_talknumwork.h"
#include "packets/s2c/0x02d_battle_message2.h"
#include "packets/s2c/0x02e_openmogmenu.h"
#include "packets/s2c/0x036_talknum.h"
#include "packets/s2c/0x038_schedulor.h"
#include "packets/s2c/0x039_mapschedulor.h"
#include "packets/s2c/0x03a_magicschedulor.h"
#include "packets/s2c/0x03c_shop_list.h"
#include "packets/s2c/0x03e_shop_open.h"
#include "packets/s2c/0x048_link_concierge_header.h"
#include "packets/s2c/0x048_link_concierge_record.h"
#include "packets/s2c/0x04c_auc.h"
#include "packets/s2c/0x050_equip_list.h"
#include "packets/s2c/0x051_grap_list.h"
#include "packets/s2c/0x052_eventucoff.h"
#include "packets/s2c/0x053_systemmes.h"
#include "packets/s2c/0x055_scenarioitem.h"
#include "packets/s2c/0x05a_motionmes.h"
#include "packets/s2c/0x05b_wpos.h"
#include "packets/s2c/0x05c_pendingnum.h"
#include "packets/s2c/0x05d_pendingstr.h"
#include "packets/s2c/0x05e_conquest.h"
#include "packets/s2c/0x05f_music.h"
#include "packets/s2c/0x061_clistatus.h"
#include "packets/s2c/0x062_clistatus2.h"
#include "packets/s2c/0x063_miscdata_job_points.h"
#include "packets/s2c/0x063_miscdata_merits.h"
#include "packets/s2c/0x063_miscdata_monstrosity.h"
#include "packets/s2c/0x069_chocobo_racing.h"
#include "packets/s2c/0x075_battlefield.h"
#include "packets/s2c/0x077_entity_vis.h"
#include "packets/s2c/0x086_guild_open.h"
#include "packets/s2c/0x0aa_magic_data.h"
#include "packets/s2c/0x0ac_command_data.h"
#include "packets/s2c/0x0ae_mount_data.h"
#include "packets/s2c/0x0bf_registration.h"
#include "packets/s2c/0x0e0_group_comlink.h"
#include "packets/s2c/0x0f9_res.h"
#include "packets/s2c/0x119_abil_recast.h"

#include "data/enums/msg_basic.h"
#include "lua/lua_base_entity.h"
#include "utils/attackutils.h"
#include "utils/battleutils.h"
#include "utils/blueutils.h"
#include "utils/charutils.h"
#include "utils/dboxutils.h"
#include "utils/guildutils.h"
#include "utils/instanceutils.h"
#include "utils/itemutils.h"
#include "utils/jailutils.h"
#include "utils/mobutils.h"
#include "utils/mountutils.h"
#include "utils/petutils.h"
#include "utils/puppetutils.h"
#include "utils/trustutils.h"
#include "utils/zoneutils.h"
#include "ximesh/ximesh.h"

#include <magic_enum/magic_enum.hpp>

//======================================================//

CLuaBaseEntity::CLuaBaseEntity(CBaseEntity* PEntity)
: m_PBaseEntity(PEntity)
{
    if (PEntity == nullptr)
    {
        ShowError("CLuaBaseEntity created with nullptr instead of valid CBaseEntity*!");
    }
}

/************************************************************************
 *  Function: showText()
 *  Purpose : Displays dialogue for NPC
 *  Example : target:showText(mob, ID.text.YOU_DECIDED_TO_SHOW_UP) -- Fighting Maat
 *  Notes   : Mainly used for showing retail text specific to an NPC
 ************************************************************************/

void CLuaBaseEntity::showText(CLuaBaseEntity* entity, uint16 messageID, const sol::object& p0, const sol::object& p1, const sol::object& p2, const sol::object& p3, const sol::object& p4, const sol::object& p5, const sol::object& messageType)
{
    if (!entity)
    {
        ShowError("null entity used on showText() function. Message ID (%i)", messageID);
        return;
    }

    CBaseEntity* PBaseEntity = entity->GetBaseEntity();

    if (PBaseEntity == nullptr)
    {
        ShowError("Invalid entity used on showText() function. Message ID (%i)", messageID);
        return;
    }

    uint32 param0   = (p0 != sol::lua_nil) ? p0.as<uint32>() : 0;
    uint32 param1   = (p1 != sol::lua_nil) ? p1.as<uint32>() : 0;
    uint32 param2   = (p2 != sol::lua_nil) ? p2.as<uint32>() : 0;
    uint32 param3   = (p3 != sol::lua_nil) ? p3.as<uint32>() : 0;
    bool   showName = (p4 != sol::lua_nil) ? p4.as<bool>() : false; // ShowName is false in GP_SERV_COMMAND_TALKNUMWORK Constructor, so mimic the same default.
    bool   turn     = (p5 != sol::lua_nil) ? p5.as<bool>() : true;  // Turn to player, default behavior is true

    if (turn && PBaseEntity->objtype == TYPE_NPC && PBaseEntity->loc.zone)
    {
        PBaseEntity->m_TargID       = m_PBaseEntity->targid;
        PBaseEntity->loc.p.rotation = worldAngle(PBaseEntity->loc.p, m_PBaseEntity->loc.p);

        PBaseEntity->loc.zone->UpdateEntityPacket(PBaseEntity, ENTITY_UPDATE, UPDATE_POS);
    }

    const auto type = [&]() -> std::optional<uint8>
    {
        if (messageType == sol::lua_nil)
        {
            return std::nullopt;
        }

        return messageType.as<uint8>();
    }();

    if (m_PBaseEntity->objtype == TYPE_PC)
    {
        static_cast<CCharEntity*>(m_PBaseEntity)->pushPacket<GP_SERV_COMMAND_TALKNUMWORK>(PBaseEntity, messageID, param0, param1, param2, param3, showName, type);
    }
    else if (m_PBaseEntity->loc.zone)
    {
        m_PBaseEntity->loc.zone->PushPacket(m_PBaseEntity, CHAR_INRANGE, std::make_unique<GP_SERV_COMMAND_TALKNUMWORK>(PBaseEntity, messageID, param0, param1, param2, param3, showName, type));
    }
}

/************************************************************************
 *  Function: messageText()
 *  Purpose : Displays text to a target PC (private)
 *  Example : player:messageText(target, ID.text.NOT_HAVE_ENOUGH_GP, false, 6);
 *  Notes   : Mainly used for sending retail text messages
 ************************************************************************/

void CLuaBaseEntity::messageText(CLuaBaseEntity* PLuaBaseEntity, uint16 messageID, const sol::object& arg2, const sol::object& arg3)
{
    if (PLuaBaseEntity == nullptr)
    {
        ShowError("CLuaBaseEntity::messageText() - argument 1 of CLuaBaseEntity* was nullptr");
        return;
    }

    CBaseEntity* PTarget  = PLuaBaseEntity->m_PBaseEntity;
    bool         showName = true;
    uint8        mode     = 0;

    bool  faceGiven = false;
    uint8 face      = 0;

    // TODO: Clean this up.  We could potentially accept two int vals for optional args, which could cause unexpected showName behavior.
    if (arg2 != sol::lua_nil)
    {
        if (arg2.is<bool>())
        {
            showName = arg2.as<bool>();
        }
        else if (arg2.is<int>())
        {
            mode = arg2.as<uint8>();
        }
        else if (arg2.get_type() == sol::type::table)
        {
            auto table   = arg2.as<sol::table>();
            auto faceArg = table.get<sol::object>("face");
            faceGiven    = true;

            if (faceArg.get_type() == sol::type::number)
            {
                face = faceArg.as<uint8>();
            }
            else if (faceArg.get_type() == sol::type::number)
            {
                face = worldAngle(PTarget->loc.p, m_PBaseEntity->loc.p);
            }
            else
            {
                faceGiven = false;
            }

            showName = table.get_or("showName", true);
            mode     = table.get_or("mode", mode);
        }
    }

    if (arg3 != sol::lua_nil)
    {
        mode = arg3.as<uint8>();
    }

    if (faceGiven)
    {
        PTarget->m_TargID       = m_PBaseEntity->targid;
        PTarget->loc.p.rotation = face;
        PTarget->updatemask |= UPDATE_POS;
    }

    if (auto player = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        player->gotMessage = true;
        player->pushPacket<GP_SERV_COMMAND_TALKNUM>(PTarget, messageID, showName, mode);
    }
    else
    { // broadcast in range
        m_PBaseEntity->loc.zone->PushPacket(m_PBaseEntity, CHAR_INRANGE, std::make_unique<GP_SERV_COMMAND_TALKNUM>(PTarget, messageID, showName, mode));
    }
}

/************************************************************************
 *  Function: printToPlayer()
 *  Purpose : Displays either standad messages to a PC or custom text
 *  Example : player:printToPlayer("Hello!", xi.msg.channel.NS_SAY)
 *          : player:printToPlayer(string.format("Hello, %s!", player:getName()), xi.msg.channel.SYSTEM_1)
 *  Notes   : see scripts/enum/msg.lua for message channels
 *          : Can modify the name shown through explicit declaration
 ************************************************************************/

void CLuaBaseEntity::printToPlayer(const std::string& message, const sol::object& messageTypeObj, const sol::object& nameObj)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowError("Function called on non-PC entity (%s)", m_PBaseEntity->name.c_str());
        return;
    }

    auto messageType = (messageTypeObj == sol::lua_nil) ? MESSAGE_SYSTEM_1 : messageTypeObj.as<CHAT_MESSAGE_TYPE>();
    auto name        = (nameObj == sol::lua_nil) ? "" : nameObj.as<std::string>();

    if (auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity))
    {
        PChar->pushPacket<GP_SERV_COMMAND_CHAT_STD>(PChar, messageType, message, name);
    }
}

/************************************************************************
 *  Function: printToArea()
 *  Purpose : Version of printToPlayer that passes to message server
 *  Example : player:printToArea("Im a real boy!", xi.msg.channel.SHOUT, xi.msg.area.SYSTEM, "Pinocchio", false);
 *          : would print a shout type message from Pinocchio to the entire server
 ************************************************************************/

void CLuaBaseEntity::printToArea(const std::string& message, const sol::object& arg1, const sol::object& arg2, const sol::object& arg3, const sol::object& arg4)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowError("Function called on non-PC entity (%s)", m_PBaseEntity->name.c_str());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    // see scripts\globals\msg.lua or src\map\packets\s2c\0x017_chat_std.h for values
    CHAT_MESSAGE_TYPE messageLook  = (arg1 == sol::lua_nil) ? MESSAGE_SYSTEM_1 : arg1.as<CHAT_MESSAGE_TYPE>();
    ChatMessageArea   messageRange = (arg2 == sol::lua_nil) ? ChatMessageArea::System : arg2.as<ChatMessageArea>();
    std::string       name         = (arg3 == sol::lua_nil) ? "" : arg3.as<std::string>();
    bool              skipSender   = (arg4 == sol::lua_nil) ? false : arg4.as<bool>();

    if (!PChar->loc.zone)
    {
        return;
    }

    if (messageRange == ChatMessageArea::System)
    {
        message::send(ipc::ChatMessageServerMessage{
            .senderId    = PChar->id,
            .senderName  = name,
            .message     = message,
            .messageType = messageLook,
            .skipSender  = skipSender,
        });
    }
    else if (messageRange == ChatMessageArea::Say)
    {
        PChar->loc.zone->PushPacket(PChar, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_CHAT_STD>(PChar, messageLook, message, name));
    }
    else if (messageRange == ChatMessageArea::Shout)
    {
        PChar->loc.zone->PushPacket(PChar, CHAR_INSHOUT, std::make_unique<GP_SERV_COMMAND_CHAT_STD>(PChar, messageLook, message, name));
        PChar->pushPacket(std::make_unique<GP_SERV_COMMAND_CHAT_STD>(PChar, messageLook, message, name));
    }
    else if (messageRange == ChatMessageArea::Party)
    {
        if (PChar->PParty && PChar->PParty->m_PAlliance)
        {
            message::send(ipc::ChatMessageAlliance{
                .allianceId  = PChar->PParty->m_PAlliance->m_AllianceID,
                .senderId    = PChar->id,
                .senderName  = name,
                .message     = message,
                .messageType = messageLook,
            });
        }
        else if (PChar->PParty)
        {
            message::send(ipc::ChatMessageParty{
                .partyId     = PChar->PParty->GetPartyID(),
                .senderId    = PChar->id,
                .senderName  = name,
                .message     = message,
                .messageType = messageLook,
            });
        }
    }
    else if (messageRange == ChatMessageArea::Yell)
    {
        message::send(ipc::ChatMessageYell{
            .senderId    = PChar->id,
            .senderName  = name,
            .message     = message,
            .messageType = messageLook,
        });

        PChar->loc.zone->PushPacket(PChar, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_CHAT_STD>(PChar, messageLook, message, name));
    }
    else if (messageRange == ChatMessageArea::Unity)
    {
        message::send(ipc::ChatMessageUnity{
            .unityLeaderId = PChar->id,
            .senderId      = PChar->id,
            .senderName    = name,
            .message       = message,
            .messageType   = messageLook,
        });

        PChar->loc.zone->PushPacket(PChar, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_CHAT_STD>(PChar, messageLook, message, name));
    }
    else if (messageRange == ChatMessageArea::Assist)
    {
        message::send(ipc::ChatMessageAssist{
            .senderId    = PChar->id,
            .senderName  = name,
            .message     = message,
            .mentorRank  = PChar->aman().isMentor() ? PChar->aman().getMentorRank() : static_cast<uint8>(0),
            .masteryRank = PChar->aman().getMasteryRank(),
            .messageType = messageLook,
        });

        PChar->loc.zone->PushPacket(PChar, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_CHAT_STD>(PChar, messageLook, message, name));
    }
    else
    {
        ShowError("CLuaBaseEntity::printToArea : invalid message area/messageRange value %u given by script.", static_cast<uint8_t>(messageRange));
    }
}

/************************************************************************
 *  Function: messageBasic()
 *  Purpose : Send a basic message packet to the PC
 *  Example : target:messageBasic(xi.msg.basic.RECOVERS_HP_AND_MP);
 *  Notes   : Mainly used when effects are applied
 ************************************************************************/

void CLuaBaseEntity::messageBasic(uint16 messageID, const sol::object& p0, const sol::object& p1, const sol::object& target)
{
    uint32 param0 = (p0 != sol::lua_nil) ? p0.as<uint32>() : 0;
    uint32 param1 = (p1 != sol::lua_nil) ? p1.as<uint32>() : 0;

    auto* PTarget = (target != sol::lua_nil) ? target.as<CLuaBaseEntity*>()->m_PBaseEntity : m_PBaseEntity;

    if (m_PBaseEntity->objtype == TYPE_PC)
    {
        static_cast<CCharEntity*>(m_PBaseEntity)->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(m_PBaseEntity, PTarget, param0, param1, static_cast<xi::MsgBasic>(messageID));
    }
    else if (m_PBaseEntity->loc.zone)
    {
        // Broadcast in range
        m_PBaseEntity->loc.zone->PushPacket(m_PBaseEntity, CHAR_INRANGE, std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE>(m_PBaseEntity, PTarget, param0, param1, static_cast<xi::MsgBasic>(messageID)));
    }
}

/************************************************************************
 *  Function: messageName()
 *  Purpose : Message displayed with an entity's name in it
 *  Example : target:messageName(messageID, entity, param0, param1, param2, param3, chatType, sender, showSender);
 *  Notes   : Used in Doom countdown messages, as an example
 *          : showSender defaults to true when a sender is given
 ************************************************************************/

void CLuaBaseEntity::messageName(uint16 messageID, const sol::object& entity, const sol::object& p0, const sol::object& p1, const sol::object& p2, const sol::object& p3, const sol::object& chat, const sol::object& sender, const sol::object& showSender)
{
    CLuaBaseEntity* PLuaEntity  = (entity != sol::lua_nil) ? entity.as<CLuaBaseEntity*>() : nullptr;
    CBaseEntity*    PNameEntity = PLuaEntity ? PLuaEntity->m_PBaseEntity : nullptr;

    int32 param0 = (p0 != sol::lua_nil) ? p0.as<int32>() : 0;
    int32 param1 = (p1 != sol::lua_nil) ? p1.as<int32>() : 0;
    int32 param2 = (p2 != sol::lua_nil) ? p2.as<int32>() : 0;
    int32 param3 = (p3 != sol::lua_nil) ? p3.as<int32>() : 0;

    int32 chatType = (chat != sol::lua_nil) ? chat.as<int32>() : 4;

    if (CCharEntity* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        CLuaBaseEntity* const PLuaSender = [&]() -> CLuaBaseEntity*
        {
            if (sender == sol::lua_nil)
            {
                return nullptr;
            }

            return sender.as<CLuaBaseEntity*>();
        }();
        CBaseEntity* PSender = PLuaSender ? PLuaSender->m_PBaseEntity : PChar;

        bool showSpeaker = PLuaSender != nullptr;
        if (showSender != sol::lua_nil)
        {
            showSpeaker = showSender.as<bool>();
        }

        PChar->pushPacket<GP_SERV_COMMAND_TALKNUMWORK2>(PSender, messageID, PNameEntity, param0, param1, param2, param3, chatType, showSpeaker);
    }
    else if (m_PBaseEntity->loc.zone)
    {
        m_PBaseEntity->loc.zone->PushPacket(m_PBaseEntity, CHAR_INRANGE, std::make_unique<GP_SERV_COMMAND_TALKNUMWORK2>(m_PBaseEntity, messageID, PNameEntity, param0, param1, param2, param3, chatType));
    }
}

/************************************************************************
 *  Function: messagePublic()
 *  Purpose : Push message to all players
 *  Example : target:messagePublic(112, target, remainingTicks, remainingTicks);
 *  Notes   : Used in Doom countdown messages, as an example
 ************************************************************************/

void CLuaBaseEntity::messagePublic(uint16 messageID, const CLuaBaseEntity* PEntity, const sol::object& arg2, const sol::object& arg3)
{
    uint32 param0 = (arg2 != sol::lua_nil) ? arg2.as<uint32>() : 0;
    uint32 param1 = (arg3 != sol::lua_nil) ? arg3.as<uint32>() : 0;

    if (PEntity != nullptr && m_PBaseEntity->loc.zone)
    {
        m_PBaseEntity->loc.zone->PushPacket(m_PBaseEntity, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE>(m_PBaseEntity, PEntity->GetBaseEntity(), param0, param1, static_cast<xi::MsgBasic>(messageID)));
    }
}

/************************************************************************
 *  Function: messageSpecial()
 *  Purpose : Displays special messages
 *  Example : player:messageSpecial(ID.text.NOTHING_OUT_OF_ORDINARY);
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::messageSpecial(uint16 messageID, sol::variadic_args va)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowError("Function called on non-PC entity (%s)", m_PBaseEntity->name.c_str());
        return;
    }

    uint32 param0   = va.get_type(0) == sol::type::number ? va.get<uint32>(0) : 0;
    uint32 param1   = va.get_type(1) == sol::type::number ? va.get<uint32>(1) : 0;
    uint32 param2   = va.get_type(2) == sol::type::number ? va.get<uint32>(2) : 0;
    uint32 param3   = va.get_type(3) == sol::type::number ? va.get<uint32>(3) : 0;
    bool   showName = va.get_type(4) == sol::type::boolean ? va.get<bool>(4) : false;

    static_cast<CCharEntity*>(m_PBaseEntity)->pushPacket<GP_SERV_COMMAND_TALKNUMWORK>(m_PBaseEntity, messageID, param0, param1, param2, param3, showName);
}

/************************************************************************
 *  Function: messageSystem()
 *  Purpose : Sends a standard system message
 *  Example : player:messageSystem("Text")
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::messageSystem(MsgStd messageID, const sol::object& p0, const sol::object& p1)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowError("Function called on non-PC entity (%s)", m_PBaseEntity->name.c_str());
        return;
    }

    uint32 param0 = (p0 != sol::lua_nil) ? p0.as<uint32>() : 0;
    uint32 param1 = (p1 != sol::lua_nil) ? p1.as<uint32>() : 0;

    static_cast<CCharEntity*>(m_PBaseEntity)->pushPacket<GP_SERV_COMMAND_SYSTEMMES>(param0, param1, messageID);
}

/************************************************************************
 *  Function: messageCombat(...)
 *  Purpose : Various combat related messages are ended with this packet
 *  Example : master:messageCombat(mob, offset + id, 0, 711)
 *  Notes   :
 ************************************************************************/
void CLuaBaseEntity::messageCombat(const sol::object& speaker, int32 p0, int32 p1, xi::MsgBasic message) const
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowError("Function called on non-PC entity (%s)", m_PBaseEntity->name.c_str());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    CBaseEntity* PSpeaker = nullptr;
    if (speaker != sol::lua_nil)
    {
        const auto* PLuaBaseEntity = speaker.as<CLuaBaseEntity*>();
        PSpeaker                   = PLuaBaseEntity->m_PBaseEntity;
    }
    else
    {
        PSpeaker = m_PBaseEntity;
    }

    PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE2>(PSpeaker, PChar, p0, p1, message);
}

/************************************************************************
 *  Function: messageStandard(id)
 *  Purpose : Sends a standard message
 *  Example : player:messageStandard(287)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::messageStandard(uint16 messageID)
{
    if (auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        PChar->pushPacket<GP_SERV_COMMAND_MESSAGE>(messageID);
    }
}

void CLuaBaseEntity::customMenu(const sol::object& obj)
{
    if (auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity);
        PChar && obj.get_type() == sol::type::table)
    {
        auto menuString = luautils::SetCustomMenuContext(PChar, obj.as<sol::table>());
        PChar->pushPacket<GP_SERV_COMMAND_CHAT_STD>(PChar, MESSAGE_GMPROMPT, menuString.c_str(), "_CUSTOM_MENU");
    }
}

/************************************************************************
 *  Function: getCharVar()
 *  Purpose : Returns a var value assigned to a PC (in char_vars.sql)
 *  Example : local status = player:getCharVar("[ZM]Status")
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getCharVar(const std::string& varName) -> int32
{
    if (auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        return PChar->getCharVar(varName);
    }
    return 0;
}

/************************************************************************
 *  Function: getCharVarsWithPrefix()
 *  Purpose :
 *  Example : local vars = player:getCharVarsWithPrefix("[ZM]")
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getCharVarsWithPrefix(const std::string& prefix) -> sol::table
{
    sol::table table = lua.create_table();

    if (auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        for (const auto& [varName, value] : PChar->getCharVarsWithPrefix(prefix))
        {
            table[varName] = value;
        }
    }

    return table;
}

/************************************************************************
 *  Function: getCharVarsWithSuffix()
 *  Purpose :
 *  Example : local vars = player:getCharVarsWithSuffix("]mustZone")
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getCharVarsWithSuffix(const std::string& suffix) -> sol::table
{
    sol::table table = lua.create_table();

    if (auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        for (const auto& [varName, value] : PChar->getCharVarsWithSuffix(suffix))
        {
            table[varName] = value;
        }
    }

    return table;
}

/************************************************************************
 *  Function: setCharVar()
 *  Purpose : Updates PC's variable to an explicit value
 *  Example : player:setCharVar("[ZM]Status", 4)
 *  Notes   : Passing a '0' value will delete the variable.
 ************************************************************************/

void CLuaBaseEntity::setCharVar(const std::string& varName, int32 value, const sol::object& expiry)
{
    if (auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        uint32 varTimestamp = expiry.is<uint32>() ? expiry.as<uint32>() : 0;

        if (varTimestamp > 0 && varTimestamp <= earth_time::timestamp())
        {
            ShowWarning(fmt::format("Attempting to set variable '{}' with an expired time: {}", varName, varTimestamp));
            return;
        }

        PChar->setCharVar(varName, value, varTimestamp);
    }
}

/************************************************************************
 *  Function: setCharVarExpiration()
 *  Purpose : Updates PC's variable expiration to a specific timestamp
 *  Example : player:setCharVarExpiration("Timer", VanadielTime() + 3600)
 *  Notes   : Passing a '0' value will set the variable to not expire.
 ************************************************************************/

void CLuaBaseEntity::setCharVarExpiration(const std::string& varName, uint32 expiry)
{
    if (auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        if (expiry > 0 && expiry <= earth_time::timestamp())
        {
            ShowWarning(fmt::format("Attempting to set variable '{}' with an expired time: {}", varName, expiry));
            return;
        }

        PChar->setCharVar(varName, PChar->getCharVar(varName), expiry);
    }
}

/************************************************************************
 *  Function: incrementCharVar()
 *  Purpose : Increments PC's variable by an explicit amount
 *  Example : player:incrementCharVar("[ZM]Status", 1) -- if 4, becomes 5
 *  Notes   : Can use values greater than 1 to increment more.  This does
 *            not handle expiration times.
 ************************************************************************/

void CLuaBaseEntity::incrementCharVar(const std::string& varName, int32 value)
{
    if (auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        charutils::IncrementCharVar(PChar, varName, value);
    }
}

/************************************************************************
 *  Function: setVolatileCharVar()
 *  Purpose : Updates PC's variable to an explicit value,
 &            but allow it to be stored to the database at a later time.
 *  Example : player:setVolatileCharVar("[DIG]DigCount", count)
 *  Notes   : Passing a '0' value will delete the variable
 ************************************************************************/

void CLuaBaseEntity::setVolatileCharVar(const std::string& varName, int32 value, const sol::object& expiry)
{
    if (auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        uint32 varTimestamp = expiry.is<uint32>() ? expiry.as<uint32>() : 0;

        if (varTimestamp > 0 && varTimestamp <= earth_time::timestamp())
        {
            ShowWarning(fmt::format("Attempting to set variable '{}' with an expired time: {}", varName, varTimestamp));
            return;
        }

        PChar->setVolatileCharVar(varName, value, varTimestamp);
    }
}

/************************************************************************
 *  Function: getLocalVars()
 *  Purpose : Returns all variables assigned locally to an entity
 *  Example : local localVars = KingArthro:getLocalVars()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getLocalVars() -> sol::table
{
    auto  table     = lua.create_table();
    auto& localVars = m_PBaseEntity->GetLocalVars();

    for (const auto& [varName, value] : localVars)
    {
        auto subtable       = lua.create_table();
        subtable["varname"] = varName;
        subtable["value"]   = value;
        table.add(subtable);
    }
    return table;
}

/************************************************************************
 *  Function: getLocalVar()
 *  Purpose : Returns a variable assigned locally to an entity
 *  Example : if KingArthro:getLocalVar("[POP]King_Arthro") > 0 then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getLocalVar(const std::string& var) -> uint32
{
    return m_PBaseEntity->GetLocalVar(var.c_str());
}

/************************************************************************
 *  Function: setLocalVar()
 *  Purpose : Assigns a local variable to an entity
 *  Example : mob:setLocalVar("pop", GetSystemTime() + math.randomInt(1200, 7200));
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::setLocalVar(const std::string& var, uint32 val)
{
    m_PBaseEntity->SetLocalVar(var.c_str(), val);
}

/************************************************************************
 *  Function: clearLocalVarsWithPrefix()
 *  Purpose : Deletes all local variables with the given prefix.
 *  Example : pet:clearLocalVarsWithPrefix("volt");
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::clearLocalVarsWithPrefix(const std::string& prefix)
{
    for (const auto& [localVar, _] : m_PBaseEntity->GetLocalVars())
    {
        if (localVar.starts_with(prefix))
        {
            m_PBaseEntity->SetLocalVar(localVar, 0);
        }
    }
}

/************************************************************************
 *  Function: resetLocalVars()
 *  Purpose : Reset local variables back to default (ex: on Mob disengage)
 *  Example : GetMobByID(Defender):resetLocalVars();
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::resetLocalVars()
{
    m_PBaseEntity->ResetLocalVars();
}

/************************************************************************
 *  Function: getData()
 *  Purpose : Returns this entity's data table, to read and write freely
 *  Example : local data    = mob:getData()
 *            data.duration = 150
 *  Notes   : Reading creates the table. Mobs, pets and trusts lose it on
 *            spawn, so onMobInitialize is too early to write to it.
 ************************************************************************/

auto CLuaBaseEntity::getData() const -> sol::table
{
    if (m_PBaseEntity == nullptr)
    {
        ShowError("CLuaBaseEntity::getData() - Entity called is nullptr.");
        return sol::lua_nil;
    }

    // Not const: that would block the move on return and copy the registry reference.
    auto table = luautils::detail::getEntityDataTable(m_PBaseEntity, luautils::detail::CreateEntityData::Yes);
    if (!table.valid())
    {
        // Returning an empty table here would swallow every write the caller makes.
        ShowError("CLuaBaseEntity::getData: no data store for %s (objtype %d)",
                  m_PBaseEntity->getName(),
                  static_cast<int>(m_PBaseEntity->objtype));

        return sol::lua_nil;
    }

    return table;
}

/************************************************************************
 *  Function: resetData()
 *  Purpose : Drops everything stored for this entity
 *  Example : mob:resetData()
 *  Notes   : Done automatically when a mob, pet or trust spawns, and when
 *            any entity is destroyed.
 ************************************************************************/

void CLuaBaseEntity::resetData() const
{
    luautils::resetEntityData(m_PBaseEntity);
}

/************************************************************************
 *  Function: clearVarsWithPrefix()
 *  Purpose : Deletes all variables from a player with the given prefix.
 *  Example : player:clearVarsWithPrefix(quest)
 *  Notes   : Prefix has to be a certain length, to avoid deleting unrelated variables.
 ************************************************************************/

void CLuaBaseEntity::clearVarsWithPrefix(const std::string& prefix)
{
    if (auto player = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        charutils::ClearCharVarsWithPrefix(player, prefix);
    }
    else
    {
        ShowError("Trying to clearVarsWithPrefix(%s) on invalid type", prefix);
    }
}

/************************************************************************
 *  Function: getLastOnline()
 *  Purpose : Returns the unix timestamp of the last time the char logged off or zoned
 *  Example : player:getLastOnline()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getLastOnline() -> uint32
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    if (auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity))
    {
        return earth_time::timestamp(PChar->lastOnline);
    }

    return 0;
}

/************************************************************************
 *  Function: injectPacket()
 *  Purpose : Injects a packet to the player's client
 *  Example : player:injectPacket(packet)
 *  Notes   : Used only for testing through inject.lua command
 ************************************************************************/

void CLuaBaseEntity::injectPacket(const std::string& filename)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    uint8 size = 0;
    FILE* File = fopen(filename.c_str(), "rb");

    if (File)
    {
        auto PPacket = std::make_unique<CBasicPacket>();

        fseek(File, 1, SEEK_SET);
        if (fread(&size, 1, 1, File) != 1)
        {
            ShowError("CLuaBaseEntity::injectPacket : Did not read size");
            fclose(File);
            return;
        }

        fseek(File, 0, SEEK_SET);
        if (fread(*PPacket, 1, size * 2, File) != (size * 2U))
        {
            ShowError("CLuaBaseEntity::injectPacket : Did not read entire packet");
            fclose(File);
            return;
        }

        static_cast<CCharEntity*>(m_PBaseEntity)->pushPacket(std::move(PPacket));

        fclose(File);
    }
    else
    {
        ShowError("CLuaBaseEntity::injectPacket : Cannot open file");
    }
}

/************************************************************************
 *  Function: injectActionPacket()
 *  Purpose : Used for injecting action packets
 *  Example : "steal" a target's weapon on a target: player:injectActionPacket(target:getID(), 3, 181, 0, 24, 125, 41, 4370);
 *  Notes   : Used for very special cases, like JoL or Plouton generating action packets that only play animations, and don't actually use abilities.
 *            There are no safeties, You can crash a client with malformed parameters. You have been warned.
 ************************************************************************/
void CLuaBaseEntity::injectActionPacket(const uint32 inTargetID, uint16 inCategory, uint16 inAnimationID, uint16 inInfo, uint16 inReaction, uint16 inMessage, const uint16 inActionParam, const uint16 inParam) const
{
    auto info       = static_cast<ActionInfo>(inInfo);
    auto reaction   = static_cast<ActionResolution>(inReaction);
    auto actiontype = static_cast<ActionCategory>(inCategory);

    action_t Action{
        .actorId    = m_PBaseEntity->id,
        .actiontype = actiontype,
        .actionid   = inActionParam,
        .targets    = {
            {
                .actorId = inTargetID,
                .results = {
                    {
                        .resolution = reaction,
                        .animation  = static_cast<ActionAnimation>(inAnimationID),
                        .info       = info,
                        .param      = inParam,
                        .messageID  = static_cast<xi::MsgBasic>(inMessage),
                    },
                },
            },
        },
    };

    if (m_PBaseEntity->loc.zone)
    {
        m_PBaseEntity->loc.zone->PushPacket(m_PBaseEntity, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_BATTLE2>(Action));
    }
}

/************************************************************************
 *  Function: entityVisualPacket()
 *  Purpose : Sends a visual packet to the PC
 *  Example : player:entityVisualPacket("byc7")
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::entityVisualPacket(const std::string& command, const sol::object& entity) const
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    CBaseEntity* PNpc = nullptr;
    if (entity != sol::lua_nil)
    {
        const auto* PLuaBaseEntity = entity.as<CLuaBaseEntity*>();
        PNpc                       = PLuaBaseEntity->m_PBaseEntity;
    }

    static_cast<CCharEntity*>(m_PBaseEntity)->pushPacket<GP_SERV_COMMAND_MAPSCHEDULOR>(PNpc, command.c_str());
}

/************************************************************************
 *  Function: entityAnimationPacket()
 *  Purpose : Sends an animation packet to the entity
 *  Example : mob:entityAnimationPacket("sp00")
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::entityAnimationPacket(const char* command, const sol::object& target)
{
    CBaseEntity* PTarget = nullptr;
    if (target != sol::lua_nil)
    {
        // If we have a target then set PTarget to that
        CLuaBaseEntity* PLuaBaseEntity = target.as<CLuaBaseEntity*>();
        PTarget                        = PLuaBaseEntity->GetBaseEntity();
    }
    else
    {
        // If no target PTarget defaults to m_PBaseEntity
        PTarget = m_PBaseEntity;
    }

    if (m_PBaseEntity->objtype == TYPE_PC)
    {
        static_cast<CCharEntity*>(m_PBaseEntity)->pushPacket<GP_SERV_COMMAND_SCHEDULOR>(m_PBaseEntity, PTarget, command);
    }
    else if (m_PBaseEntity->loc.zone)
    {
        m_PBaseEntity->loc.zone->PushPacket(m_PBaseEntity, CHAR_INRANGE, std::make_unique<GP_SERV_COMMAND_SCHEDULOR>(m_PBaseEntity, PTarget, command));
    }
}

/************************************************************************
 *  Function: sendDebugPacket()
 *  Purpose :
 *  Example : mob:sendDebugPacket({ table })
 *  Notes   : For debugging and development only!
 ************************************************************************/
void CLuaBaseEntity::sendDebugPacket(const sol::table& packetData)
{
    if (auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        auto packet = std::make_unique<CBasicPacket>();
        for (int i = 0; i < packetData.size(); i++)
        {
            packet->ref<uint8>(i) = packetData.get<uint8>(i + 1); // Lua is 1-indexed
        }
        PChar->pushPacket(std::move(packet));
    }
}

/************************************************************************
 *  Function: sendLinkshellConcierge()
 *  Purpose : Emit the 5-packet linkshell-concierge burst to this player.
 *  Example : player:sendLinkshellConcierge({
 *                yourSlot   = 13,    -- nil if player has no active listing
 *                postedDays = 22,    -- days since your listing was posted
 *                slots = {           -- keyed by concierge slot index 0..15
 *                    [0]  = { groupId=47134, groupKey=0xCA2B, color=0xF55F,
 *                             flag=3, name="GobTrain",
 *                             lang=1, membersGoal=8, activeTier=2,
 *                             characteristics=0x33CF },
 *                    [13] = { ... },
 *                },
 *            })
 ************************************************************************/
void CLuaBaseEntity::sendLinkshellConcierge(const sol::table& data) const
{
    auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity);
    if (!PChar)
    {
        return;
    }

    const auto   yourSlotRaw = data.get<sol::optional<uint8>>("yourSlot");
    Maybe<uint8> yourSlot;
    if (yourSlotRaw)
    {
        yourSlot = *yourSlotRaw;
    }

    PChar->pushPacket<GP_SERV_COMMAND_LINK_CONCIERGE::HEADER>(
        yourSlot,
        data.get_or<uint16>("postedDays", 0));

    const auto slots = data.get<sol::optional<sol::table>>("slots");

    for (uint8 pktIdx = 0; pktIdx < 4; ++pktIdx)
    {
        std::array<GP_SERV_COMMAND_LINK_CONCIERGE::SlotInput, 4> entries{};

        for (uint8 entry = 0; entry < 4; ++entry)
        {
            const uint8 slotId = pktIdx * 4 + entry;

            sol::optional<sol::table> slot;
            if (slots)
            {
                slot = slots->get<sol::optional<sol::table>>(slotId);
            }

            if (!slot)
            {
                continue;
            }

            entries[entry].filled          = true;
            entries[entry].slotIndex       = slotId;
            entries[entry].groupId         = slot->get_or<uint32>("groupId", 0);
            entries[entry].groupKey        = slot->get_or<uint16>("groupKey", 0);
            entries[entry].color           = slot->get_or<uint16>("color", 0);
            entries[entry].flag            = slot->get_or<uint8>("flag", 0);
            entries[entry].name            = slot->get_or<std::string>("name", "");
            entries[entry].lang            = slot->get_or<uint8>("lang", 0);
            entries[entry].membersGoal     = slot->get_or<uint8>("membersGoal", 0);
            entries[entry].activeTier      = slot->get_or<uint8>("activeTier", 0);
            entries[entry].characteristics = slot->get_or<uint16>("characteristics", 0);
        }

        PChar->pushPacket<GP_SERV_COMMAND_LINK_CONCIERGE::RECORD>(entries);
    }
}

/************************************************************************
 *  Function: sendChocoboRace()
 *  Purpose : Send the entire chocobo race content to the player.
 *  Note    : Complex API, see chocobo_racing.lua for usage.
 ************************************************************************/
void CLuaBaseEntity::sendChocoboRace(const sol::table& race) const
{
    auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity);
    if (!PChar)
    {
        return;
    }

    const auto chocobos = race.get<sol::optional<sol::table>>("chocobos");

    // Mode 1: Race parameters
    uint32 entrants = GP_SERV_COMMAND_CHOCOBO_RACING::kNumRacers;
    if (chocobos)
    {
        entrants = static_cast<uint32>(std::min<size_t>(chocobos->size(), GP_SERV_COMMAND_CHOCOBO_RACING::kNumRacers));
    }

    PChar->pushPacket<GP_SERV_COMMAND_CHOCOBO_RACING::RACINGPARAMS>(race.get_or<uint32>("weather", 1), entrants, race.get_or<uint32>("counter", 0)); // 1 = xi.weather.SUNSHINE (clear)

    // Mode 2: Racing Chocobos
    if (chocobos)
    {
        const auto                                                count = std::min<size_t>(chocobos->size(), GP_SERV_COMMAND_CHOCOBO_RACING::kNumRacers);
        std::vector<GP_SERV_COMMAND_CHOCOBO_RACING::ChocoboParam> entries(count);

        for (size_t idx = 1; idx <= count; ++idx)
        {
            entries[idx - 1] = GP_SERV_COMMAND_CHOCOBO_RACING::ChocoboParam::fromLua(chocobos->get<sol::table>(idx));
        }

        PChar->pushPacket<GP_SERV_COMMAND_CHOCOBO_RACING::CHOCOBOPARAMS>(entries);
    }

    // Mode 3: Racing sections, 16 sections per packet.
    if (const auto raceSections = race.get<sol::optional<sol::table>>("sections"))
    {
        const size_t                                              sectionCount = std::min<size_t>(raceSections->size(), GP_SERV_COMMAND_CHOCOBO_RACING::kMaxSections);
        std::vector<GP_SERV_COMMAND_CHOCOBO_RACING::SectionParam> sections(sectionCount);

        for (size_t idx = 1; idx <= sectionCount; ++idx)
        {
            sections[idx - 1] = GP_SERV_COMMAND_CHOCOBO_RACING::SectionParam::fromLua(raceSections->get<sol::table>(idx));
        }

        // Each packet carries up to kSectionsPerPacket sections;
        // ParamIndex is the starting section index.
        for (size_t offset = 0; offset < sections.size(); offset += GP_SERV_COMMAND_CHOCOBO_RACING::kSectionsPerPacket)
        {
            const auto end = std::min(offset + GP_SERV_COMMAND_CHOCOBO_RACING::kSectionsPerPacket, sections.size());

            std::vector<GP_SERV_COMMAND_CHOCOBO_RACING::SectionParam> chunk(sections.begin() + offset, sections.begin() + end);
            PChar->pushPacket<GP_SERV_COMMAND_CHOCOBO_RACING::SECTIONPARAMS>(static_cast<uint8>(offset), chunk);
        }
    }

    // Mode 4: Final race results.
    if (const auto places = race.get<sol::optional<sol::table>>("places"))
    {
        PChar->pushPacket<GP_SERV_COMMAND_CHOCOBO_RACING::RESULTPARAMS>(GP_SERV_COMMAND_CHOCOBO_RACING::readNibbles(*places));
    }

    // Mode 5: Notify client exchange is done.
    PChar->pushPacket<GP_SERV_COMMAND_CHOCOBO_RACING::END>();
}

/************************************************************************
 *  Helper function for the lua bindings that start events.
 ************************************************************************/
void CLuaBaseEntity::StartEventHelper(int32 EventID, sol::variadic_args va, EVENT_TYPE eventType)
{
    auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity);

    if (!PChar)
    {
        ShowError("CLuaBaseEntity::StartEventHelper: Could not start event, Base Entity is not a Character Entity.");
        return;
    }

    if (PChar->currentEvent->eventId == EventID)
    {
        ShowError("CLuaBaseEntity::StartEventHelper: Could not start event, Character Entity already triggered.");
        return;
    }
    PChar->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Boost);

    PChar->queueEvent(ParseEvent(EventID, va, PChar->eventPreparation, eventType));
}

/************************************************************************
 *  Helper function for parsing event information from lua.
 ************************************************************************/
auto CLuaBaseEntity::ParseEvent(int32 EventID, sol::variadic_args va, EventPrep* eventPreparation, EVENT_TYPE eventType) -> EventInfo*
{
    EventInfo* eventToStart = new EventInfo();
    eventToStart->eventId   = EventID;
    if (eventPreparation)
    {
        eventToStart->targetEntity = eventPreparation->targetEntity;
        eventToStart->scriptFile   = eventPreparation->scriptFile;
    }
    eventToStart->textTable = -1;
    eventToStart->type      = eventType;

    // The most common option for accepting a warp is 0, so this is default, if it's an optional cutscene
    std::vector<int32> cutsceneOptions = { 0 };

    if (va.get_type(0) == sol::type::table)
    {
        // Table usage of starting events, like player:startEvent(eventId, { [2] = p2, ... })

        // Parse out numbered parameters from the table.
        auto table = va.get<sol::table>(0);
        for (int i = 0; i < 8; i++)
        {
            uint32 param = table.get_or<uint32>(i, 0);
            if (param != 0)
            {
                eventToStart->params[i] = param;
            }
        }

        // Parse out strings if such a table is given
        sol::object strings = table["strings"];
        if (strings.valid() && strings.is<sol::table>())
        {
            for (const auto& kv : strings.as<sol::table>())
            {
                if (kv.first.get_type() == sol::type::number && kv.second.is<std::string>())
                {
                    eventToStart->strings[kv.first.as<int32>()] = kv.second.as<std::string>();
                }
            }
        }

        // Parse out other misc. possible arguments for events.
        eventToStart->textTable     = table.get_or<int16>("text_table", -1);
        eventToStart->interruptText = table.get_or<int16>("interrupt_text", 0);
        eventToStart->eventFlags    = table.get_or<uint32>("flags", 0);
        eventToStart->canSkip       = table.get_or("canSkip", false);
        eventToStart->isHidden      = table.get_or("isHidden", false);

        sol::object csOption = table["cs_option"];
        if (csOption.is<int32>())
        {
            cutsceneOptions = { csOption.as<int32>() };
        }
        else if (csOption.get_type() == sol::type::table)
        {
            for (const auto& kv : csOption.as<sol::table>())
            {
                if (kv.second.is<int32>())
                {
                    cutsceneOptions.emplace_back(kv.second.as<int32>());
                }
            }
        }
    }
    else
    {
        // Non-table usage of starting events, like player:startEvent(eventId, p0, p1, p2, ...)
        int currentIndex = 0;

        // If first variable argument is a string, parse out the first 4 arguments as strings for event_string.
        if (va.get_type(0) == sol::type::string)
        {
            for (int i = 0; i < 4; i++)
            {
                if (va.get_type(currentIndex) == sol::type::string)
                {
                    eventToStart->strings[i] = va.get<std::string>(currentIndex);
                }
                currentIndex++;
            }
        }

        // Parse out 8 integer parameters from the variable args.
        for (int i = 0; i < 8; i++)
        {
            if (va.get_type(currentIndex) == sol::type::number)
            {
                eventToStart->params[i] = va.get<uint32>(currentIndex);
            }
            currentIndex++;
        }

        // Finally parse out an optional last argument as text_table
        eventToStart->textTable = va.get_type(8) == sol::type::number ? va.get<int16>(8) : -1;
    }

    if (eventType == OPTIONAL_CUTSCENE)
    {
        // If it's a teleporter or door, where the player has to select the option to
        // go through first, we store which options will trigger this on the event object.
        eventToStart->cutsceneOptions = std::move(cutsceneOptions);
    }

    return eventToStart;
}

/************************************************************************
 *  Function: startEvent()
 *  Purpose : Starts an event (cutscene)
 *  Example : player:startEvent(4)
 *          : player:startEvent(csid, op1, op2, op3, op4, op5, op6, op7, op8, texttable)
 *          : player:startEvent(csid, { [2] = op3, [7] = op8, text_table = 0 })
 *  Notes   : Cutscene ID must be associated with the zone
 *            https://sol2.readthedocs.io/en/latest/api/variadic_args.html
 *            Arguments listed after sol::variadic_args are INCLUDED in it at position 0!
 ************************************************************************/

void CLuaBaseEntity::startEvent(int32 EventID, sol::variadic_args va)
{
    StartEventHelper(EventID, va, EVENT_TYPE::NORMAL);
}

/************************************************************************
 *  Function: startEventString()
 *  Purpose : Starts an event (cutscene) with string parameters (0x33 packet)
 *  Example : Too long to show
 *  Notes   : See scripts/zones/Aht_Urhgan_Whitegate/npcs/Ghatsad.lua
 ************************************************************************/

void CLuaBaseEntity::startEventString(int32 EventID, sol::variadic_args va)
{
    StartEventHelper(EventID, va, EVENT_TYPE::NORMAL);
}

/************************************************************************
 *  Function: startCutscene()
 *  Purpose : Starts a cutscene, which locks the player and clears enmity
 *  Example : player:startCutscene(4)
 *  Notes   : Cutscene ID must be associated with the zone
 ************************************************************************/

void CLuaBaseEntity::startCutscene(int32 EventID, sol::variadic_args va)
{
    StartEventHelper(EventID, va, EVENT_TYPE::CUTSCENE);
}

/************************************************************************
 *  Function: startOptionalCutscene()
 *  Purpose : Starts an event, which has an option that takes the player into a cutscene.
 *            This is used for teleporters, portals, and doors.
 *  Example : player:startOptionalCutscene(4)
 *  Notes   : Event ID must be associated with the zone.
 ************************************************************************/

void CLuaBaseEntity::startOptionalCutscene(int32 EventID, sol::variadic_args va)
{
    StartEventHelper(EventID, va, EVENT_TYPE::OPTIONAL_CUTSCENE);
}

/************************************************************************
 *  Function: updateEvent()
 *  Purpose : Sends new arguments to an event
 *  Example : player:updateEvent(ring[1],ring[2],ring[3])
 *  Notes   : Ex: CoP ring selection uses this to redisplay correct order of rings
 ************************************************************************/

void CLuaBaseEntity::updateEvent(sol::variadic_args va)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    std::vector<std::pair<uint8, uint32>> params;

    if (va.get_type(0) == sol::type::table)
    {
        auto table = va.get<sol::table>(0);
        for (int i = 0; i < 8; i++)
        {
            uint32 param = table.get_or<uint32>(i, 0);
            if (param != 0)
            {
                params.emplace_back(i, param);
            }
        }
    }
    else
    {
        for (int i = 0; i < 8; i++)
        {
            if (va.get_type(i) == sol::type::number)
            {
                params.emplace_back(i, va.get<uint32>(i));
            }
        }
    }

    static_cast<CCharEntity*>(m_PBaseEntity)->pushPacket<GP_SERV_COMMAND_PENDINGNUM>(params);
}

/************************************************************************
 *  Function: updateEventString()
 *  Purpose : Sends a string to an event in progress
 *  Example : player:updateEventString(name)
 *  Notes   : Used by BCNM to display record holder's name
 ************************************************************************/

void CLuaBaseEntity::updateEventString(sol::variadic_args va)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    std::string string0 = va.get_type(0) == sol::type::string ? va.get<std::string>(0) : "";
    std::string string1 = va.get_type(1) == sol::type::string ? va.get<std::string>(1) : "";
    std::string string2 = va.get_type(2) == sol::type::string ? va.get<std::string>(2) : "";
    std::string string3 = va.get_type(3) == sol::type::string ? va.get<std::string>(3) : "";

    uint32 param0 = va.get_type(4) == sol::type::number ? va.get<uint32>(4) : 0;
    uint32 param1 = va.get_type(5) == sol::type::number ? va.get<uint32>(5) : 0;
    uint32 param2 = va.get_type(6) == sol::type::number ? va.get<uint32>(6) : 0;
    uint32 param3 = va.get_type(7) == sol::type::number ? va.get<uint32>(7) : 0;
    uint32 param4 = va.get_type(8) == sol::type::number ? va.get<uint32>(8) : 0;
    uint32 param5 = va.get_type(9) == sol::type::number ? va.get<uint32>(9) : 0;
    uint32 param6 = va.get_type(10) == sol::type::number ? va.get<uint32>(10) : 0;
    uint32 param7 = va.get_type(11) == sol::type::number ? va.get<uint32>(11) : 0;
    uint32 param8 = va.get_type(12) == sol::type::number ? va.get<uint32>(12) : 0;

    PChar->pushPacket<GP_SERV_COMMAND_PENDINGSTR>(string0, string1, string2, string3, param0, param1, param2, param3, param4, param5, param6, param7, param8);
}

/************************************************************************
 *  Function: getEventTarget()
 *  Purpose : Returns object data of the NPC in the event
 *  Example : local npc = player:getEventTarget()
 *  Notes   : Used to relocate Siren's Tear, as an example
 ************************************************************************/

auto CLuaBaseEntity::getEventTarget() -> CBaseEntity*
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return nullptr;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    if (PChar->currentEvent->targetEntity == nullptr)
    {
        ShowWarning("EventTarget for event %d is empty: %s", PChar->currentEvent->eventId, m_PBaseEntity->getName());
        return nullptr;
    }

    return PChar->currentEvent->targetEntity;
}

/************************************************************************
 *  Function: isInEvent()
 *  Purpose : Returns true if the player is in an event
 *  Example : if player:isInEvent() then
 *  Notes   : Primarily used by the interaction framework.
 ************************************************************************/

auto CLuaBaseEntity::isInEvent() -> bool
{
    if (auto player = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        return player->isInEvent();
    }

    return false;
}

/************************************************************************
 *  Function: release()
 *  Purpose : Ends an event for a PC; releases from cutscene
 *  Example : player:release()
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::release()
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    GP_SERV_COMMAND_EVENTUCOFF_MODE releaseType = GP_SERV_COMMAND_EVENTUCOFF_MODE::Standard;

    if (PChar->isInEvent())
    {
        // Message: Event skipped
        releaseType = GP_SERV_COMMAND_EVENTUCOFF_MODE::CancelEvent;
        PChar->pushPacket<GP_SERV_COMMAND_SYSTEMMES>(0, 0, MsgStd::EventSkipped);
    }

    PChar->inSequence = false;
    PChar->pushPacket<GP_SERV_COMMAND_EVENTUCOFF>(PChar, releaseType);
    PChar->pushPacket<GP_SERV_COMMAND_EVENTUCOFF>(PChar, GP_SERV_COMMAND_EVENTUCOFF_MODE::EventRecvPending);
    PChar->endCurrentEvent();
}

/************************************************************************
 *  Function: startSequence()
 *  Purpose : Sets the player to be flagged as being in a sequence, which
 *            means that it should not be released immediately from the NPC.
 *            The player will have to be manually be released by a future call.
 *  Example : player:startSequence()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::startSequence() -> bool
{
    if (auto player = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        player->inSequence = true;
        return true;
    }

    return false;
}

/************************************************************************
 *  Function: didGetMessage()
 *  Purpose : Returns the gotMessage variable for the player.
 *  Example : player:didGetMessage()
 *  Notes   : Used for backwards-compatibility with global lua handlers in NPC files,
 *            to be able to check if an NPC reacted with a message or not.
 ************************************************************************/

auto CLuaBaseEntity::didGetMessage() -> bool
{
    if (auto player = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        return player->gotMessage;
    }

    return false;
}

/************************************************************************
 *  Function: resetGotMessage()
 *  Purpose : Resets the gotMessage variable for players.
 *  Example : player:resetGotMessage()
 *  Notes   : Used for backwards-compatibility with global lua handlers in NPC files,
 *            to be able to check if an NPC reacted with a message or not.
 ************************************************************************/

void CLuaBaseEntity::resetGotMessage()
{
    if (auto player = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        player->gotMessage = false;
    }
}

/************************************************************************
 *  Function: getMoghouseFlag()
 *  Purpose : Returns exit flag for Mog House
 *  Example :
 *  Notes   :  Used in Mog House exit quests (ex. A Lady's Heart)
 ************************************************************************/

auto CLuaBaseEntity::getMoghouseFlag() -> uint16
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    if (auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity))
    {
        return PChar->profile.mhflag;
    }

    return 0;
}

/************************************************************************
 *  Function: setMoghouseFlag()
 *  Purpose : Creates or returns exit flag for Mog House
 *  Example : player:moghouseFlag(bit.band(mhflag, 0x02))
 *  Notes   : Used in Mog House exit quests (ex. A Lady's Heart)
 ************************************************************************/

void CLuaBaseEntity::setMoghouseFlag(uint16 flag)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    if (auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity))
    {
        PChar->profile.mhflag = flag;
        charutils::SaveCharStats(PChar);
    }
}

/************************************************************************
 *  Function: needToZone()
 *  Purpose : Checks to see if a player has zoned since the flag was raised
 *  Example : player:needToZone(true)
 *  Notes   : Used in events where player needs to zone before continuing
 *  TODO    : Separate this into get/set functions
 ************************************************************************/

auto CLuaBaseEntity::needToZone(const sol::object& arg0) -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Attempting call needToZone from invalid entity type (%s).", m_PBaseEntity->getName());
        return false;
    }

    if (auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity))
    {
        bool writeZoning = false;
        if (arg0 != sol::lua_nil)
        {
            writeZoning = arg0.as<bool>();
        }

        if (writeZoning)
        {
            PChar->setCharVar("[generic]mustZone", static_cast<int32>(PChar->getZone()));
            return true;
        }

        return PChar->getCharVar("[generic]mustZone") != 0;
    }

    return false;
}

/************************************************************************
 *  Function: getID()
 *  Purpose : Get Entity's ID
 *  Example : npc:getID(); target:getID()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getID() -> uint32
{
    return m_PBaseEntity->id;
}

/************************************************************************
 *  Function: getTargID()
 *  Purpose : Gets the ID of a Target
 *  Example : mob:getTargID(); pet:getTargID()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getTargID() -> uint16
{
    return m_PBaseEntity->targid;
}

/************************************************************************
 *  Function: getCursorTarget()
 *  Purpose : GM command - gets the ID of selected Mob's, NPC's, Players
 *  Example : player:getCursorTarget()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getCursorTarget() -> CBaseEntity*
{
    if (auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        if (auto* PTarget = PChar->GetEntity(PChar->m_TargID))
        {
            return PTarget;
        }
    }

    return nullptr;
}

/************************************************************************
 *  Function: getObjType()
 *  Purpose : Returns the int value of an entity's object type (Mob,PC...)
 *  Example : if caster:getObjType() == xi.objType.PC then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getObjType() const -> uint8
{
    return m_PBaseEntity->objtype;
}

/************************************************************************
 *  Function: isPC()
 *  Purpose : Returns true if entity is of the PC object type
 *  Example : if target:isPC() then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::isPC() const -> bool
{
    return m_PBaseEntity->objtype == TYPE_PC;
}

/************************************************************************
 *  Function: isNPC()
 *  Purpose : Returns true if entity is of the NPC object type
 *  Example : if target:isNPC() then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::isNPC() const -> bool
{
    return m_PBaseEntity->objtype == TYPE_NPC;
}

/************************************************************************
 *  Function: isMob()
 *  Purpose : Returns true if entity is of the Mob object type
 *  Example : if target:isMob() then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::isMob() const -> bool
{
    return m_PBaseEntity->objtype == TYPE_MOB;
}

/************************************************************************
 *  Function: isPet()
 *  Purpose : Returns true if entity is of the Pet object type
 *  Example : if caster:isPet() then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::isPet() const -> bool
{
    return m_PBaseEntity->objtype == TYPE_PET;
}

/************************************************************************
 *  Function: isTrust()
 *  Purpose : Returns true if entity is of the Trust object type
 *  Example : if caster:isTrust() then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::isTrust() const -> bool
{
    return m_PBaseEntity->objtype == TYPE_TRUST;
}

/************************************************************************
 *  Function: isFellow()
 *  Purpose : Returns true if entity is of the Fellow object type
 *  Example : if caster:isFellow() then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::isFellow() const -> bool
{
    return m_PBaseEntity->objtype == TYPE_FELLOW;
}

/************************************************************************
 *  Function: isAlly()
 *  Purpose : Returns true if entity is an ally
 *  Example : if mob:isAlly() then table.insert(allies, mob) end
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::isAlly() const -> bool
{
    const auto isMob          = m_PBaseEntity->objtype == TYPE_MOB;
    const auto playerAlliance = m_PBaseEntity->allegiance == xi::Allegiance::Player;
    return isMob && playerAlliance;
}

/************************************************************************
 *  Function: initNpcAi()
 *  Purpose : Initiate pre-defined NPC AI
 *  Example : npc:initNpcAi(); -- Red Ghost in Port Jeuno (walks a path)
 *  Notes   : To Do: Change name, this is ugly
 ************************************************************************/

void CLuaBaseEntity::initNpcAi()
{
    if (m_PBaseEntity->objtype != TYPE_NPC)
    {
        ShowWarning("Attempting to init NPC AI for invalid entity type (%s).", m_PBaseEntity->getName());
        return;
    }

    m_PBaseEntity->PAI = std::make_unique<CAIContainer>(m_PBaseEntity, std::make_unique<CPathFind>(m_PBaseEntity), nullptr, nullptr);
}

/************************************************************************
 *  Function: resetAI()
 *  Purpose : Resets the AI to the default state
 *  Example : mob:resetAI()
 *  Notes   : Most used by mobs (esp Aerns after Reraise)
 ************************************************************************/

void CLuaBaseEntity::resetAI()
{
    m_PBaseEntity->PAI->Reset();
}

/************************************************************************
 *  Function: getStatus()
 *  Purpose : Returns the status (or 'state') of an entity
 *  Example : if qm2:getStatus() ~= xi.status.DISAPPEAR then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getStatus() -> xi::Status
{
    return m_PBaseEntity->status;
}

/************************************************************************
 *  Function: setStatus()
 *  Purpose : Updates the status (or 'state') of an entity
 *  Example : npc:setStatus(STATUS_NORMAL)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::setStatus(xi::Status status)
{
    m_PBaseEntity->status = status;
    m_PBaseEntity->updatemask |= UPDATE_HP;
}

/************************************************************************
 *  Function: getCurrentAction()
 *  Purpose : Returns the current state of a non-NPC entity
 *  Example : if target:getCurrentAction() ~= xi.act.MOBABILITY_USING then
 *  Notes   : Function name ambiguous, but getCurrentState() in use already
 *          : See scripts/enum/action.lua for action definitions
 ************************************************************************/

auto CLuaBaseEntity::getCurrentAction() -> uint8
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    uint8 action = 0;

    if (m_PBaseEntity->PAI->IsStateStackEmpty())
    {
        action = 16; // For mobs, this means roaming
    }
    else if (m_PBaseEntity->PAI->IsCurrentState<CAttackState>())
    {
        action = 1;
    }
    else if (m_PBaseEntity->PAI->IsCurrentState<CRangeState>())
    {
        action = 12;
    }
    else if (m_PBaseEntity->PAI->IsCurrentState<CWeaponSkillState>())
    {
        action = 3;
    }
    else if (m_PBaseEntity->PAI->IsCurrentState<CMagicState>())
    {
        action = 30;
    }
    else if (m_PBaseEntity->PAI->IsCurrentState<CItemState>())
    {
        action = 28;
    }
    else if (m_PBaseEntity->PAI->IsCurrentState<CAbilityState>())
    {
        action = 6;
    }
    else if (m_PBaseEntity->PAI->IsCurrentState<CInactiveState>())
    {
        action = 27;
    }
    else if (m_PBaseEntity->PAI->IsCurrentState<CDeathState>())
    {
        action = 22;
    }
    else if (m_PBaseEntity->PAI->IsCurrentState<CDespawnState>())
    {
        action = 24;
    }
    else if (m_PBaseEntity->PAI->IsCurrentState<CDeathState>() && m_PBaseEntity->objtype == TYPE_PC && static_cast<CCharEntity*>(m_PBaseEntity)->m_hasRaise)
    {
        action = 37;
    }
    else if (m_PBaseEntity->PAI->IsCurrentState<CMobSkillState>())
    {
        action = 34;
    }
    else if (m_PBaseEntity->PAI->IsCurrentState<CPetSkillState>())
    {
        CPetSkillState* PPetSkillState = dynamic_cast<CPetSkillState*>(m_PBaseEntity->PAI->GetCurrentState());

        if (PPetSkillState)
        {
            action = static_cast<uint8>(PPetSkillState->GetPetSkill()->getSkillFinishCategory());
        }
    }
    else
    {
        ShowWarning("getCurrentAction: Unhandled State for %s, defaulting to NONE (0).", m_PBaseEntity->getName());
    }

    return action;
}

/************************************************************************
 *  Function: canUseAbilities()
 *  Purpose : Sees if a mob has perticular effects that stop it from doing thing
 *  Example : mob:canUseAbilities()
 *  Notes   : Can't use on NPCs
 ************************************************************************/

auto CLuaBaseEntity::canUseAbilities() -> bool
{
    if (auto* PEntity = dynamic_cast<CBattleEntity*>(m_PBaseEntity))
    {
        return !(PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::SleepI) ||
                 PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Impairment) ||
                 PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::SleepIi) ||
                 PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Stun) ||
                 PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Amnesia) ||
                 PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Lullaby) ||
                 PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Petrification) ||
                 PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Terror) ||
                 !(m_PBaseEntity->PAI->CanChangeState()));
    }

    ShowError("canUseAbilities() : Wrong Entity Type");
    return false;
}

/************************************************************************
 *  Function: lookAt()
 *  Purpose : Forces an entity to 'look' at something like it's self-aware
 *  Example : npc:lookAt(player:getPos()) -- Make an NPC look at the PC
 *  Notes   : Expects x, y, and z and does not confirm missing!
 ************************************************************************/

void CLuaBaseEntity::lookAt(const sol::object& arg0, const sol::object& arg1, const sol::object& arg2)
{
    position_t point;

    if ((arg0 != sol::lua_nil) && (arg0.is<double>()))
    {
        point.x = arg0.as<float>();
        point.y = arg1.as<float>();
        point.z = arg2.as<float>();
    }
    else
    {
        auto position = arg0.as<std::map<std::string, float>>();

        point.x = position["x"];
        point.y = position["y"];
        point.z = position["z"];
    }

    // Avoid unpredictable results if we're too close.
    if (!isWithinDistance(m_PBaseEntity->loc.p, point, 0.1f, true))
    {
        m_PBaseEntity->loc.p.rotation = worldAngle(m_PBaseEntity->loc.p, point);
        m_PBaseEntity->updatemask |= UPDATE_POS;
    }
}

/************************************************************************
 *  Function: facePlayer()
 *  Purpose : change entities rotation to the direction of a player
 *  Example : npc:facePlayer(player, true/false)
 *  Notes   : Arbitrary points are not supported!
 *            Bool set "false" changes the facing for everyone.
 ************************************************************************/

void CLuaBaseEntity::facePlayer(CLuaBaseEntity* PLuaBaseEntity, const sol::object& nonGlobal)
{
    if (PLuaBaseEntity)
    {
        CCharEntity* PChar = dynamic_cast<CCharEntity*>(PLuaBaseEntity->GetBaseEntity());

        if (PChar)
        {
            bool onePersonOnly = nonGlobal.get_type() == sol::type::boolean ? nonGlobal.as<bool>() : true;

            if (onePersonOnly)
            {
                auto storedRotation           = m_PBaseEntity->loc.p.rotation;
                m_PBaseEntity->loc.p.rotation = worldAngle(m_PBaseEntity->loc.p, PChar->loc.p);
                // Update 1 player's client only
                PChar->updateEntityPacket(m_PBaseEntity, static_cast<ENTITYUPDATE>(ENTITY_UPDATE), UPDATE_POS);
                // Now that the packet is sent to that 1 player, turn this back.
                m_PBaseEntity->loc.p.rotation = storedRotation;
            }
            else
            {
                m_PBaseEntity->loc.p.rotation = worldAngle(m_PBaseEntity->loc.p, PChar->loc.p);
                m_PBaseEntity->updatemask |= UPDATE_POS;
            }
        }
        else
        {
            ShowError("non-player entity used as param in CLuaBaseEntity::facePlayer call");
        }
    }
    else
    {
        ShowError("missing entity to CLuaBaseEntity::facePlayer call");
    }
}

/************************************************************************
 *  Function: clearTargID()
 *  Purpose : Clears an active target from an Entity
 *  Example : GetNPCByID(17719350):clearTargID()
 *  Notes   : This is only used in scripts/zones/Southern_San_dOria/npcs/Raminel.lua
 *          : to get the NPC to stop looking at Raminel after he gets too far
 ************************************************************************/

void CLuaBaseEntity::clearTargID()
{
    m_PBaseEntity->m_TargID = 0;
    if (m_PBaseEntity->loc.zone)
    {
        m_PBaseEntity->loc.zone->UpdateEntityPacket(m_PBaseEntity, ENTITY_UPDATE, UPDATE_POS);
    }
}

/************************************************************************
 *  Function: atPoint()
 *  Purpose : Used to check whether an entity is at a specified point in the specified path
 *  Example : if npc:atPoint(pathfind.get(path, 45)) then
 *  Notes   : Used to trigger delays, messages, etc (Ex: Patroller in West Ronfaure)
 ************************************************************************/

auto CLuaBaseEntity::atPoint(sol::variadic_args va) -> bool
{
    position_t pos;

    if (va.get_type(0) == sol::type::number)
    {
        pos.x = va.get<float>(0);
        pos.y = va.get<float>(1);
        pos.z = va.get<float>(2);
    }
    else if (va.get_type(0) == sol::type::table)
    {
        auto table = va.get<sol::table>(0);
        auto vec   = table.as<std::vector<float>>();

        pos.x = vec[0];
        pos.y = vec[1];
        pos.z = vec[2];
    }

    return isWithinDistance(m_PBaseEntity->loc.p, pos, 0.1f);
}

/************************************************************************
 *  Function: pathTo()
 *  Purpose : Makes a non-PC move toward a target without changing action
 *  Example : mob:pathTo(Pos.x + math.cos(radians) * 16, Pos.y, Pos.z + math.sin(radians) * 16);
 *  Notes   : Currently only used by Selh'Teus during final CoP fight
 ************************************************************************/

void CLuaBaseEntity::pathTo(float x, float y, float z, const sol::object& flags)
{
    if (m_PBaseEntity->objtype == TYPE_PC)
    {
        ShowWarning("Invalid entity (Player: %s) calling function.", m_PBaseEntity->getName());
        return;
    }

    position_t point;
    point.x = x;
    point.y = y;
    point.z = z;

    if (m_PBaseEntity->PAI->PathFind)
    {
        uint8 pathFlags = (flags != sol::lua_nil) ? flags.as<uint8>() : static_cast<uint8>(PATHFLAG_RUN | PATHFLAG_SCRIPT);

        m_PBaseEntity->PAI->PathFind->PathTo(point, pathFlags);
    }
}

/************************************************************************
 *  Function: pathThrough()
 *  Purpose : Makes an Entity follow a given set of points
 *  Example : mob:pathThrough(pathfind.first(path), xi.path.flag.RUN)
 *  Notes   : Ex: Gets Zipacna back on his specified path
 ************************************************************************/

auto CLuaBaseEntity::pathThrough(const sol::table& pointsTable, const sol::object& flagsObj) -> bool
{
    uint8 flags = 0;

    if (flagsObj.is<uint8>())
    {
        flags = flagsObj.as<uint8>();
    }

    std::vector<pathpoint_t> points;

    if (flags & PATHFLAG_PATROL || (flags & PATHFLAG_COORDS))
    {
        // Grab points from array and store in points array
        float x = m_PBaseEntity->loc.p.x;
        float y = m_PBaseEntity->loc.p.y;
        float z = m_PBaseEntity->loc.p.z;
        for (std::size_t i = 1; i <= pointsTable.size(); ++i)
        {
            sol::table  pointData = pointsTable[i];
            pathpoint_t point;
            x              = pointData.get_or("x", x);
            y              = pointData.get_or("y", y);
            z              = pointData.get_or("z", z);
            point.position = { x, y, z, 0, 0 };

            auto rotation     = pointData["rotation"];
            point.setRotation = rotation.valid();
            if (point.setRotation)
            {
                point.position.rotation = rotation.get<uint8>();
            }

            auto wait  = pointData["wait"];
            point.wait = wait.valid() ? std::chrono::milliseconds(wait.get<uint32>()) : 0s;
            points.emplace_back(point);
        }
    }
    else
    {
        // Grab points from array and store in points array
        for (std::size_t i = 1; i < pointsTable.size(); i += 3)
        {
            points.emplace_back(pathpoint_t{ { (float)pointsTable[i], (float)pointsTable[i + 1], (float)pointsTable[i + 2], 0, 0 }, 0s, false });
        }
    }

    return m_PBaseEntity->PAI->PathFind->PathThrough(std::move(points), flags);
}

/************************************************************************
 *  Function: isFollowingPath()
 *  Purpose : Returns true if entity is following its specified path
 *  Example : if npc:isFollowingPath() then
 *  Notes   : Often used in conjunction with pathThrough()
 ************************************************************************/

auto CLuaBaseEntity::isFollowingPath() -> bool
{
    if (m_PBaseEntity->PAI && m_PBaseEntity->PAI->PathFind)
    {
        return m_PBaseEntity->PAI->PathFind->IsFollowingPath();
    }

    return false;
}

/************************************************************************
 *  Function: clearPath()
 *  Purpose : Clears all path points and stops entity movement
 *  Example : npc:clearPath()
 *  Notes   : Optional argument to stop AI onPath ticks for an NPC
 ************************************************************************/

void CLuaBaseEntity::clearPath(const sol::object& pauseObj)
{
    bool pause = pauseObj.is<bool>() ? pauseObj.as<bool>() : false;

    // Stop onPath ticks for NPCs if this is true
    if (m_PBaseEntity->objtype == TYPE_NPC && pause)
    {
        m_PBaseEntity->SetLocalVar("pauseNPCPathing", 1);
    }
    else if (m_PBaseEntity->PAI->PathFind != nullptr)
    {
        m_PBaseEntity->PAI->PathFind->Clear();
    }
}

/************************************************************************
 *  Function: continuePath()
 *  Purpose : Resumes NPC pathing
 *  Example : npc:continuePath()
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::continuePath()
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        m_PBaseEntity->SetLocalVar("pauseNPCPathing", 0);
    }
}

/************************************************************************
 *  Function: checkDistance()
 *  Purpose : Returns the yalm distance between entities
 *  Example1: if player:checkDistance(target) <= 25 then
 *  Example2: if player:checkDistance(pos) <= 25 then
 *  Example3: if player:checkDistance(posX, posY, PosZ) <= 25 then
 *  Notes   : Example1 is an entity, the others are coordinate point inputs
 ************************************************************************/

auto CLuaBaseEntity::checkDistance(sol::variadic_args va) -> float
{
    float calcdistance = 0;

    if (va.get_type(0) == sol::type::userdata)
    {
        auto* PLuaBaseEntity = va.get<CLuaBaseEntity*>(0);
        calcdistance         = distance(m_PBaseEntity->loc.p, PLuaBaseEntity->GetBaseEntity()->loc.p);
    }
    else
    {
        float      posX = 0;
        float      posY = 0;
        float      posZ = 0;
        position_t point;

        if (va.get_type(0) == sol::type::table)
        {
            sol::table table = va.get<sol::table>(0);

            posX = table.get<float>("x");
            posY = table.get<float>("y");
            posZ = table.get<float>("z");
        }
        else if (va.get_type(0) == sol::type::number &&
                 va.get_type(1) == sol::type::number &&
                 va.get_type(2) == sol::type::number)
        {
            posX = va.get<float>(0);
            posY = va.get<float>(1);
            posZ = va.get<float>(2);
        }
        else
        {
            ShowError("Lua::checkDistance : invalid inputs.");
            return 0.0f;
        }

        point.x      = posX;
        point.y      = posY;
        point.z      = posZ;
        calcdistance = distance(m_PBaseEntity->loc.p, point);
    }

    return calcdistance;
}

/************************************************************************
 *  Function: wait()
 *  Purpose : Makes a non-PC inactive for a set amount of time
 *  Example : npc:wait(10000) -- wait 10 seconds
 *  Notes   : Default is 4 seconds unless specified in ms
 ************************************************************************/

void CLuaBaseEntity::wait(const sol::object& milliseconds)
{
    if (m_PBaseEntity->objtype == TYPE_PC)
    {
        ShowWarning("Invalid entity (Player: %s) calling function.", m_PBaseEntity->getName());
        return;
    }

    int32 waitTime = (milliseconds != sol::lua_nil) ? milliseconds.as<uint32>() : 4000;
    m_PBaseEntity->PAI->Inactive(std::chrono::milliseconds(waitTime), true);
}

/************************************************************************
 *  Function: follow(target)
 *  Purpose : Makes a Mob follow the provided target
 *  Example : mob:follow(target, xi.followType.Roam)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::follow(CLuaBaseEntity* target, uint8 followType)
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Invalid entity (%s) calling function.", m_PBaseEntity->getName());
        return;
    }

    auto* controller = static_cast<CMobController*>(m_PBaseEntity->PAI->GetController());
    controller->SetFollowTarget(target->m_PBaseEntity, static_cast<FollowType>(followType));
}

auto CLuaBaseEntity::hasFollowTarget() -> bool
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Invalid entity (%s) calling function.", m_PBaseEntity->getName());
        return false;
    }

    auto* controller = static_cast<CMobController*>(m_PBaseEntity->PAI->GetController());
    return controller->HasFollowTarget();
}

/************************************************************************
 *  Function: unfollow()
 *  Purpose : Makes a Mob stop following
 *  Example : mob:unfollow()
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::unfollow()
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Invalid entity (%s) calling function.", m_PBaseEntity->getName());
        return;
    }

    auto* controller = static_cast<CMobController*>(m_PBaseEntity->PAI->GetController());
    controller->ClearFollowTarget();
}

/************************************************************************
 *  Function: canSee(...)
 *  Purpose : Execute a raycast between ENTITY_HEIGHT and the found at target's feet
 *  Example : player:canSee(mob)
 ************************************************************************/

auto CLuaBaseEntity::canSee(const CLuaBaseEntity* PTarget, const sol::object& ignoreInvisibleBoundaries) -> bool
{
    if (!PTarget)
    {
        ShowWarning("Attempting to see invalid entity (from %s).", m_PBaseEntity->getName());
        return false;
    }

    bool flag = (ignoreInvisibleBoundaries != sol::lua_nil) ? ignoreInvisibleBoundaries.as<bool>() : true;

    constexpr float ENTITY_HEIGHT = 2.0f;

    const auto& loc             = m_PBaseEntity->loc;
    const auto& targetPointBase = PTarget->GetBaseEntity()->loc.p;

    const auto src = Vector3{ loc.p.x, loc.p.y - ENTITY_HEIGHT, loc.p.z };
    const auto dst = Vector3{ targetPointBase.x, targetPointBase.y - ENTITY_HEIGHT, targetPointBase.z };

    return !m_PBaseEntity->loc.zone->xiMesh()->rayIntersect(src, dst, IgnoreTransparentBarriers(flag));
}

/************************************************************************
 *  Function: inWater()
 *  Purpose : Execute an ximesh cell search downwards to check if entity is in water
 *  Example : if player:inWater() then ...
 ************************************************************************/

auto CLuaBaseEntity::inWater() -> bool
{
    // NOTE: Same logic as in PathFind::InWater
    const auto& pos     = m_PBaseEntity->loc.p;
    const auto  terrain = m_PBaseEntity->loc.zone->xiMesh()->getTerrainAt(pos.x, pos.y, pos.z);
    return terrain == xi::TerrainType::ShallowWater || terrain == xi::TerrainType::DeepWater;
}

/************************************************************************
 *  Function: openDoor()
 *  Purpose : Opens a door for 7 seconds; different time can be specified
 *  Example : npc:openDoor(30) -- Open for 30 sec; npc:openDoor() -- 7 sec
 ************************************************************************/

void CLuaBaseEntity::openDoor(const sol::object& seconds)
{
    if (m_PBaseEntity->objtype != TYPE_NPC)
    {
        ShowWarning("Attempting to open door with invalid entity type (%s).", m_PBaseEntity->getName());
        return;
    }

    if (!m_PBaseEntity->loc.zone)
    {
        return;
    }

    if (m_PBaseEntity->animation == xi::Animation::CloseDoor)
    {
        uint32 OpenTime = (seconds != sol::lua_nil) ? seconds.as<uint32>() * 1000 : 7000;

        m_PBaseEntity->animation = xi::Animation::OpenDoor;
        m_PBaseEntity->loc.zone->UpdateEntityPacket(m_PBaseEntity, ENTITY_UPDATE, UPDATE_COMBAT);

        // clang-format off
        m_PBaseEntity->PAI->QueueAction(queueAction_t(std::chrono::milliseconds(OpenTime), false,
        [](CBaseEntity* PNpc)
        {
            PNpc->animation = xi::Animation::CloseDoor;
            if (PNpc->loc.zone)
            {
                PNpc->loc.zone->UpdateEntityPacket(PNpc, ENTITY_UPDATE, UPDATE_COMBAT);
            }
        }));
        // clang-format on
    }
}

/************************************************************************
 *  Function: closeDoor()
 *  Purpose : Closes a door for 7 seconds; different delay can be specified
 *  Example : npc:closeDoor(); GetNPCByID(ID.npc.LANTERN):closeDoor(1)
 ************************************************************************/

void CLuaBaseEntity::closeDoor(const sol::object& seconds)
{
    if (m_PBaseEntity->objtype != TYPE_NPC)
    {
        ShowWarning("CLuaBaseEntity::closeDoor() - Non-NPC passed to function.");
        return;
    }
    if (!m_PBaseEntity->loc.zone)
    {
        return;
    }
    if (m_PBaseEntity->animation == xi::Animation::OpenDoor)
    {
        uint32 CloseTime         = (seconds != sol::lua_nil) ? seconds.as<uint32>() * 1000 : 7000;
        m_PBaseEntity->animation = xi::Animation::CloseDoor;
        m_PBaseEntity->loc.zone->UpdateEntityPacket(m_PBaseEntity, ENTITY_UPDATE, UPDATE_COMBAT);

        // clang-format off
        m_PBaseEntity->PAI->QueueAction(queueAction_t(std::chrono::milliseconds(CloseTime), false, [](CBaseEntity* PNpc)
        {
            PNpc->animation = xi::Animation::OpenDoor;
            if (PNpc->loc.zone)
            {
                PNpc->loc.zone->UpdateEntityPacket(PNpc, ENTITY_UPDATE, UPDATE_COMBAT);
            }
        }));
        // clang-format on
    }
}

/************************************************************************
 *  Function: addPeriodicTrigger()
 *  Purpose : registers a periodic trigger for an NPC
 *  Example : BastokDrawbridge:addPeriodicTrigger(0, 360, 80)
 *  Notes   : See usage below
 ************************************************************************/

void CLuaBaseEntity::addPeriodicTrigger(uint8 id, uint16 period, uint16 minOffset)
{
    // Usage npc:addPeriodicTrigger( triggerID, period, minute offset )
    // triggerID is an ID unique to the NPC
    // period is the time in vanadiel minutes that separates two triggers of the event
    // minute offset is the time in vanadiel minutes after the se epoch that the trigger period should synchronize to

    if (m_PBaseEntity->objtype != TYPE_NPC)
    {
        ShowWarning("Attempting to add periodic trigger to invalid entity type (%s).", m_PBaseEntity->getName());
        return;
    }

    Trigger_t trigger{};

    trigger.id           = id;
    trigger.period       = xi::vanadiel_clock::minutes(period);
    trigger.minuteOffset = xi::vanadiel_clock::minutes(minOffset);
    trigger.npc          = dynamic_cast<CNpcEntity*>(zoneutils::GetEntity(m_PBaseEntity->id, TYPE_NPC));
    trigger.lastTrigger  = 0;

    if (!trigger.npc)
    {
        ShowWarning("Trigger initialization failed - npc ID %d resolved to no entity.", m_PBaseEntity->id);
        return;
    }

    CTriggerHandler::getInstance()->insertTrigger(trigger);
}

/************************************************************************
 *  Function: showNPC()
 *  Purpose : Opposite of hide, shows an NPC for a set amount of time
 *  Example : npc:showNPC(30) -- Appears for 30 sec, then disappears
 *  Notes   : Default is 15 seconds
 ************************************************************************/

void CLuaBaseEntity::showNPC(const sol::object& seconds)
{
    if (m_PBaseEntity->objtype != TYPE_NPC)
    {
        ShowWarning("Attempting to show NPC with invalid entity type (%s).", m_PBaseEntity->getName());
        return;
    }

    if (!m_PBaseEntity->loc.zone)
    {
        return;
    }

    uint32 showTime = (seconds != sol::lua_nil) ? seconds.as<uint32>() * 1000 : 15000;

    m_PBaseEntity->status = xi::Status::Normal;
    m_PBaseEntity->loc.zone->UpdateEntityPacket(m_PBaseEntity, ENTITY_UPDATE, UPDATE_COMBAT);

    // clang-format off
    m_PBaseEntity->PAI->QueueAction(queueAction_t(std::chrono::milliseconds(showTime), false, [](CBaseEntity* PNpc)
    {
        PNpc->status = xi::Status::Disappear;
        if (PNpc->loc.zone)
        {
            PNpc->loc.zone->UpdateEntityPacket(PNpc, ENTITY_DESPAWN, UPDATE_NONE);
        }
    }));
    // clang-format on
}

/************************************************************************
 *  Function: hideNPC()
 *  Purpose : Hides an NPC for a set amount of time
 *  Example : npc:hideNPC(30) -- Will hide for 30 seconds
 *  Notes   : Default is 15 seconds
 ************************************************************************/

void CLuaBaseEntity::hideNPC(const sol::object& seconds)
{
    if (m_PBaseEntity->objtype != TYPE_NPC)
    {
        ShowWarning("Attempting to hide NPC with invalid entity type (%s).", m_PBaseEntity->getName());
        return;
    }

    if (!m_PBaseEntity->loc.zone)
    {
        return;
    }

    if (m_PBaseEntity->status == xi::Status::Normal)
    {
        uint32 hideTime = (seconds != sol::lua_nil) ? seconds.as<uint32>() * 1000 : 15000;

        m_PBaseEntity->status = xi::Status::Disappear;
        m_PBaseEntity->loc.zone->UpdateEntityPacket(m_PBaseEntity, ENTITY_DESPAWN, UPDATE_NONE);

        // clang-format off
        m_PBaseEntity->PAI->QueueAction(queueAction_t(std::chrono::milliseconds(hideTime), false, [](CBaseEntity* PNpc)
        {
            PNpc->status = xi::Status::Normal;
            if (PNpc->loc.zone)
            {
                PNpc->loc.zone->UpdateEntityPacket(PNpc, ENTITY_UPDATE, UPDATE_COMBAT);
            }
        }));
        // clang-format on
    }
}

/************************************************************************
 *  Function: updateNPCHideTime()
 *  Purpose : Adds more time to an NPC being hidden
 *  Example : npc:updateNPCHideTime(50) -- Hide for another 50 seconds
 *  Notes   : Default is 15 seconds
 ************************************************************************/

void CLuaBaseEntity::updateNPCHideTime(const sol::object& seconds)
{
    if (m_PBaseEntity->objtype != TYPE_NPC)
    {
        ShowWarning("Attempting to update NPC hide time with invalid entity type (%s).", m_PBaseEntity->getName());
        return;
    }

    if (m_PBaseEntity->status == xi::Status::Disappear)
    {
        uint32 hideTime = (seconds != sol::lua_nil) ? seconds.as<uint32>() * 1000 : 15000;

        // clang-format off
        m_PBaseEntity->PAI->QueueAction(queueAction_t(std::chrono::milliseconds(hideTime), false, [](CBaseEntity* PNpc)
        {
            PNpc->status = xi::Status::Normal;
            if (PNpc->loc.zone)
            {
                PNpc->loc.zone->UpdateEntityPacket(PNpc, ENTITY_UPDATE, UPDATE_COMBAT);
            }
        }));
        // clang-format on
    }
}

/************************************************************************
 *  Function: getWeather()
 *  Purpose : Returns the current weather status
 *  Example : if player:getWeather() == xi.weather.WIND then
 ************************************************************************/

auto CLuaBaseEntity::getWeather(const sol::object& ignoreScholar) const -> uint8
{
    auto weather = xi::Weather::None;

    if (m_PBaseEntity->objtype & TYPE_PC || m_PBaseEntity->objtype & TYPE_MOB)
    {
        bool ignoreScholarWeather = ignoreScholar.is<bool>() ? ignoreScholar.as<bool>() : false;
        weather                   = battleutils::GetWeather(static_cast<CBattleEntity*>(m_PBaseEntity), ignoreScholarWeather);
    }
    else
    {
        weather = zoneutils::GetZone(m_PBaseEntity->getZone())->weather().current();
    }

    return static_cast<uint8>(weather);
}

/************************************************************************
 *  Function: setWeather()
 *  Purpose : Updates the current weather status
 *  Example : player:setWeather(weatherList.sunshine);
 *  Notes   : Only used for GM command: scripts/commands/setweather.lua
 ************************************************************************/

void CLuaBaseEntity::setWeather(xi::Weather weatherType)
{
    if (magic_enum::enum_contains<xi::Weather>(weatherType))
    {
        zoneutils::GetZone(m_PBaseEntity->getZone())->SetWeather(weatherType);
        luautils::OnZoneWeatherChange(m_PBaseEntity->getZone(), weatherType);
    }
}

/************************************************************************
 *  Function: changeMusic()
 *  Purpose : Select a new .bgw file to play on the client
 *  Example : player:changeMusic(5,84)
 *  Notes   : Used for mounting Chocobo and changing Jeuno music in Winter
 ************************************************************************/

void CLuaBaseEntity::changeMusic(xi::MusicSlot slotId, uint16 trackId) const
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    PChar->pushPacket<GP_SERV_COMMAND_MUSIC>(slotId, trackId);
}

/************************************************************************
 *  Function: sendMenu()
 *  Purpose : Sends a menu to the PC (Ex: Auction, Mog House, Shop)
 *  Example : player:sendMenu(xi.menuType.AUCTION)
 ************************************************************************/

void CLuaBaseEntity::sendMenu(uint32 menu)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    switch (menu)
    {
        case 1:
            PChar->pushPacket<GP_SERV_COMMAND_OPENMOGMENU>();
            break;
        case 2:
            PChar->pushPacket<GP_SERV_COMMAND_SHOP_OPEN>(PChar);
            PChar->pushPacket<GP_SERV_COMMAND_SHOP_LIST>(PChar);
            break;
        case 3:
            PChar->pushPacket<GP_SERV_COMMAND_AUC>(GP_CLI_COMMAND_AUC_COMMAND::Open);
            break;
        default:
            ShowDebug("Menu %i not implemented, yet.", menu);
            break;
    }
}

/************************************************************************
 *  Function: openGuildShop()
 *  Purpose : Opens a lua guild shop and remembers the NPC the PC opened it with
 *  Example : if player:openGuildShop(npc, 8, 23) then
 ************************************************************************/

auto CLuaBaseEntity::openGuildShop(CLuaBaseEntity* PNpc, uint8 open, uint8 close, sol::optional<uint8> holiday) const -> bool
{
    auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity);
    if (!PChar)
    {
        ShowWarningFmt("Invalid entity type calling function ({}).", m_PBaseEntity->getName());
        return false;
    }

    if (PNpc == nullptr || PNpc->GetBaseEntity() == nullptr)
    {
        ShowWarning("Invalid guild shop NPC passed to openGuildShop().");
        return false;
    }

    const bool isHoliday = holiday.has_value() && holiday.value() == vanadiel_time::get_weekday(vanadiel_time::now());

    const uint8 vanadielHour = static_cast<uint8>(vanadiel_time::get_hour(vanadiel_time::now()));
    const bool  isOpen       = !isHoliday && vanadielHour >= open && vanadielHour < close;

    auto status = GP_SERV_COMMAND_GUILD_OPEN_STAT::Close;
    if (isHoliday)
    {
        status = GP_SERV_COMMAND_GUILD_OPEN_STAT::Holiday;
    }
    else if (isOpen)
    {
        status = GP_SERV_COMMAND_GUILD_OPEN_STAT::Open;
    }

    const auto* PNpcEntity = PNpc->GetBaseEntity();

    PChar->guildShopNpc_ = EntityId(PNpcEntity);
    PChar->pushPacket<GP_SERV_COMMAND_GUILD_OPEN>(status, open, close, holiday.value_or(0));

    return isOpen;
}

/************************************************************************
 *  Function: clearGuildShop()
 *  Purpose : Clears the PC's open guild shop handle
 *  Example : player:clearGuildShop()
 ************************************************************************/

void CLuaBaseEntity::clearGuildShop() const
{
    auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity);
    if (!PChar)
    {
        ShowWarningFmt("Invalid entity type calling function ({}).", m_PBaseEntity->getName());
        return;
    }

    PChar->guildShopNpc_.clean();
}

/************************************************************************
 *  Function: sendGuildClose()
 *  Purpose : Sends the guild-open packet with a Close status to the PC
 *  Example : player:sendGuildClose(8, 23)
 ************************************************************************/

void CLuaBaseEntity::sendGuildClose(uint8 open, uint8 close, sol::optional<bool> passive) const
{
    auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity);
    if (!PChar)
    {
        ShowWarningFmt("Invalid entity type calling function ({}).", m_PBaseEntity->getName());
        return;
    }

    PChar->pushPacket<GP_SERV_COMMAND_GUILD_OPEN>(GP_SERV_COMMAND_GUILD_OPEN_STAT::Close, open, close, 0, PassiveGuildClose(passive.value_or(false)));
}

/************************************************************************
 *  Function: openSendBox()
 *  Purpose : Opens the send box for a PC
 *  Example : player:openSendBox()
 ************************************************************************/

void CLuaBaseEntity::openSendBox() const
{
    if (auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        dboxutils::OpenSendBox(PChar);
    }
}

/************************************************************************
 *  Function: leaveGame()
 *  Purpose : Forces a client shutdown
 *  Example : player:leaveGame()
 *  Notes   : Used for logoff commands
 ************************************************************************/

void CLuaBaseEntity::leaveGame()
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    if (PChar)
    {
        // Because we can't detect if this is happening in the middle of an effect wearing off or not,
        // this can be processed after player tick in CZoneEntities::ZoneServer
        PChar->status = xi::Status::Shutdown;
    }
}

/************************************************************************
 *  Function: sendEmote()
 *  Purpose : Makes a player or NPC entity emit an emote.
 *  Example : npc:sendEmote(npc2, xi.emote.HURRAY, xi.emoteMode.MOTION, false)
 *  Notes   : Target is optional.
 ************************************************************************/

void CLuaBaseEntity::sendEmote(const CLuaBaseEntity* target, const xi::Emote emote, const xi::EmoteMode emoteMode, const bool othersOnly) const
{
    const auto* PTarget = target ? target->GetBaseEntity() : nullptr;

    if (auto* PEntity = dynamic_cast<CNpcEntity*>(m_PBaseEntity); PEntity && PEntity->loc.zone)
    {
        auto targetId     = PTarget ? PTarget->id : PEntity->id;
        auto targetTargId = PTarget ? PTarget->targid : PEntity->targid;
        PEntity->loc.zone->PushPacket(PEntity,
                                      CHAR_INRANGE,
                                      std::make_unique<GP_SERV_COMMAND_MOTIONMES>(PEntity, targetId, targetTargId, emote, emoteMode));

        return;
    }

    if (auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity); PChar && PChar->loc.zone)
    {
        auto targetId     = PTarget ? PTarget->id : PChar->id;
        auto targetTargId = PTarget ? PTarget->targid : PChar->targid;
        auto messageArea  = othersOnly ? CHAR_INRANGE : CHAR_INRANGE_SELF; // Everyone around the player or everyone around the player and the player
        PChar->loc.zone->PushPacket(PChar,
                                    messageArea,
                                    std::make_unique<GP_SERV_COMMAND_MOTIONMES>(PChar, targetId, targetTargId, emote, emoteMode, 0));

        return;
    }

    ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
}

/************************************************************************
 *  Function: getWorldAngle()
 *  Purpose : Returns angle between two entities, relative to cardinal direction
 *  Example : player:getWorldAngle(target)
 *  Notes   : Target is... 0: east; 64: south; 128: west, 192: north
 *            Default angle is 255-based mob rotation value - NOT a 360 angle
 *            CAREFUL! If the entities are too close, this can return unexpected results.
 ************************************************************************/

auto CLuaBaseEntity::getWorldAngle(sol::variadic_args va) -> int16
{
    int16 angle = 0;

    if (va.get_type(0) == sol::type::userdata)
    {
        angle = worldAngle(m_PBaseEntity->loc.p, va.get<CLuaBaseEntity*>(0)->GetBaseEntity()->loc.p);

        int16 degrees = (va[1].get_type() == sol::type::number) ? va[1].as<int16>() : 256;
        if (degrees != 256)
        {
            if (degrees % 4 == 0)
            {
                angle = static_cast<int16>(round((angle * M_PI / 128) * (degrees / (2 * M_PI))));
                angle = angle % degrees; // If we rounded up to the "final" angle, we want the starting angle
            }
            else
            {
                ShowError("getWorldAngle: Called with degrees %d which isn't multiple of 4 ", degrees);
            }
        }
    }
    else
    {
        float posX = va.get_type(0) == sol::type::number ? va.get<float>(0) : 0.0f;
        float posY = va.get_type(1) == sol::type::number ? va.get<float>(1) : 0.0f;
        float posZ = va.get_type(2) == sol::type::number ? va.get<float>(2) : 0.0f;

        position_t point{ posX, posY, posZ, false, 0 };

        angle = worldAngle(m_PBaseEntity->loc.p, point);
    }

    return angle;
}

/************************************************************************
 *  Function: getFacingAngle()
 *  Purpose : Returns angle comparison of where entity is facing versus where
 *            a target is. Returned value is how many degrees the
 *            entity would need to turn to directly face the target.
 *  Example : attacker:getFacingAngle(defender)
 *  Notes   : 0: directly facing; 64: to a side; 128 target behind entity
 *            Returned angle is 255-based rotation value - NOT a 360 angle
 *            Return value is signed to indicate this shortest turn direction.
 *            Negative: counter-clockwise (left), Positive: clockwise (right)
 *            CAREFUL! If the entities are too close, this can return unexpected results.
 ************************************************************************/

auto CLuaBaseEntity::getFacingAngle(const CLuaBaseEntity* target) -> int16
{
    return facingAngle(m_PBaseEntity->loc.p, target->GetBaseEntity()->loc.p);
}

/************************************************************************
 *  Function: isFacing()
 *  Purpose : Returns true if an entity is facing another entity
 *  Example : if attacker:isFacing(target) then
 *  Notes   : Can specify angle for wider/narrower ranges
 ************************************************************************/

auto CLuaBaseEntity::isFacing(const CLuaBaseEntity* target, const sol::object& angleArg) -> bool
{
    uint8 angle = (angleArg != sol::lua_nil) ? angleArg.as<uint8>() : 64;

    return facing(m_PBaseEntity->loc.p, target->GetBaseEntity()->loc.p, angle);
}

/************************************************************************
 *  Function: isInfront()
 *  Purpose : Returns true if an entity is in front of another entity
 *  Example : if attacker:isInfront(target) then
 *  Notes   : Can specify angle for wider/narrower ranges
 ************************************************************************/

auto CLuaBaseEntity::isInfront(const CLuaBaseEntity* target, const sol::object& angleArg) -> bool
{
    uint8 angle = (angleArg != sol::lua_nil) ? angleArg.as<uint8>() : 64;

    return infront(m_PBaseEntity->loc.p, target->GetBaseEntity()->loc.p, angle);
}

/************************************************************************
 *  Function: isBehind()
 *  Purpose : Returns true if an entity is behind another entity
 *  Example : if attacker:isBehind(target) then
 *  Notes   : Can specify angle for wider/narrower ranges
 ************************************************************************/

auto CLuaBaseEntity::isBehind(const CLuaBaseEntity* target, const sol::object& angleArg) -> bool
{
    uint8 angle = (angleArg != sol::lua_nil) ? angleArg.as<uint8>() : 64;

    return behind(m_PBaseEntity->loc.p, target->GetBaseEntity()->loc.p, angle);
}

/************************************************************************
 *  Function: isBeside()
 *  Purpose : Returns true if an entity is to the side of another entity
 *  Example : if attacker:isBeside(target) then
 *  Notes   : Can specify angle for wider/narrower ranges
 ************************************************************************/

auto CLuaBaseEntity::isBeside(const CLuaBaseEntity* target, const sol::object& angleArg) -> bool
{
    uint8 angle = (angleArg != sol::lua_nil) ? angleArg.as<uint8>() : 64;

    return beside(m_PBaseEntity->loc.p, target->GetBaseEntity()->loc.p, angle);
}

/************************************************************************
 *  Function: isToEntitysLeft()
 *  Purpose : Returns true if an entityA is to the left side of entityB (From EntityB's perspective)
 *  Example : if attacker:isToEntitysLeft(target) then
 *  Notes   : Can specify angle for wider/narrower ranges
 ************************************************************************/

auto CLuaBaseEntity::isToEntitysLeft(const CLuaBaseEntity* target, const sol::object& angleArg) -> bool
{
    uint8 angle = (angleArg != sol::lua_nil) ? angleArg.as<uint8>() : 64;

    return toEntitysLeft(m_PBaseEntity->loc.p, target->GetBaseEntity()->loc.p, angle);
}

/************************************************************************
 *  Function: isToEntitysRight()
 *  Purpose : Returns true if an entityA is to the right side of entityB (From EntityB's perspective)
 *  Example : if entityA:isToEntitysRight(EntityB) then
 *  Notes   : Can specify angle for wider/narrower ranges
 ************************************************************************/

auto CLuaBaseEntity::isToEntitysRight(const CLuaBaseEntity* target, const sol::object& angleArg) -> bool
{
    uint8 angle = (angleArg != sol::lua_nil) ? angleArg.as<uint8>() : 64;

    return toEntitysRight(m_PBaseEntity->loc.p, target->GetBaseEntity()->loc.p, angle);
}

/************************************************************************
 *  Function: getZone(isZoning)
 *  Purpose : Returns a pointer to a zone object?
 *  Example : if player:getZone() == mob:getZone() then
 *  Notes   : To Do: I don't think some scripts are using this correctly...
 *  Optional isZoning parameter will return player's destination zone if
 *  they are in the process of zoning (for use in onZoneIn)
 ************************************************************************/

auto CLuaBaseEntity::getZone(const sol::object& arg0) -> CZone*
{
    if (m_PBaseEntity->loc.zone)
    {
        return m_PBaseEntity->loc.zone;
    }
    else if (m_PBaseEntity->loc.destination != xi::ZoneId::Unknown && (arg0 != sol::lua_nil) && arg0.is<bool>() && arg0.as<bool>() != false)
    {
        return zoneutils::GetZone(m_PBaseEntity->loc.destination);
    }

    return nullptr;
}

/************************************************************************
 *  Function: getZoneID()
 *  Purpose : Returns the integer value associated with the current zone
 *  Example : if player:getZoneID() == xi.zone.AHT_URHGAN_WHITEGATE then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getZoneID() -> xi::ZoneId
{
    return m_PBaseEntity->getZone();
}

/************************************************************************
 *  Function: getZoneName()
 *  Purpose : Returns the string text assigned to the zone
 *  Example : local zoneName = player:getZoneName()
 *  Notes   : Highly useful for the above example
 ************************************************************************/

auto CLuaBaseEntity::getZoneName() -> std::string
{
    if (m_PBaseEntity->loc.zone == nullptr)
    {
        ShowWarning("Attempting to get Zone Name when player's zone is null.");
        return {};
    }

    return m_PBaseEntity->loc.zone->getName();
}

/************************************************************************
 *  Function: hasVisitedZone()
 *  Purpose : Returns true if a player has ever visited the zone
 *  Example : if not target:hasVisitedZone(xi.zone.BIBIKI_BAY) then
 *  Notes   : Mainly used for teleport items (like to Bibiki Bay)
 ************************************************************************/

auto CLuaBaseEntity::hasVisitedZone(uint16 zone) -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    return hasBit(zone, PChar->m_ZonesVisitedList, sizeof(PChar->m_ZonesVisitedList));
}

/************************************************************************
 *  Function: getPreviousZone()
 *  Purpose : Returns the integer ID of the last zone the PC visited
 *  Example : local prev = player:getPreviousZone()
 *  Notes   : Useful for returning players to their last position
 ************************************************************************/

auto CLuaBaseEntity::getPreviousZone() -> xi::ZoneId
{
    return m_PBaseEntity->loc.prevzone;
}

/************************************************************************
 *  Function: getPreviousZoneLineID()
 *  Purpose : Returns the integer ID of the last zoneline the PC visited
 *  Example : local prevZonelineID = player:getPreviousZoneLineID()
 *  Notes   : Mainly used for moghouse exits
 ************************************************************************/

auto CLuaBaseEntity::getPreviousZoneLineID() -> uint32
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    return PChar->m_PrevZonelineID;
}

/************************************************************************
 *  Function: getCurrentRegion()
 *  Purpose : Returns the integer value of the PC's region
 *  Example : local region = target:getCurrentRegion()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getCurrentRegion() -> uint8
{
    return static_cast<uint8>(zoneutils::GetCurrentRegion(m_PBaseEntity->getZone()));
}

/************************************************************************
 *  Function: getContinentID()
 *  Purpose : Returns the integer value of a continent
 *  Example : local continentId = player:getContinentID()
 *  Notes   : Used in Signet/Sanction applications
 ************************************************************************/

auto CLuaBaseEntity::getContinentID() -> uint8
{
    if (!m_PBaseEntity->loc.zone)
    {
        ShowError("Attempting to get Continent ID when entity's zone is null.");

        return 255;
    }

    return static_cast<uint8>(m_PBaseEntity->loc.zone->GetContinentID());
}

/************************************************************************
 *  Function: inMogHouse()
 *  Purpose : Returns true if a PC is in a Mog House, any by default
 *  Example : if player:inMogHouse(xi.mogHouse.OWN) then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::inMogHouse(sol::optional<xi::MogHouse> kind) -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    return static_cast<CCharEntity*>(m_PBaseEntity)->inMogHouse(kind.value_or(xi::MogHouse::Any));
}

/************************************************************************
 *  Function: visitMogHouse()
 *  Purpose : Sends a PC to a party/alliance member's open Mog House
 *  Example : player:visitMogHouse(option, npc)
 *  Notes   : Validates the host, returns false if refused
 ************************************************************************/

auto CLuaBaseEntity::visitMogHouse(uint32 hostId, CLuaBaseEntity* PLuaNpc) -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    if (PLuaNpc == nullptr)
    {
        ShowWarning("No NPC given (%s).", m_PBaseEntity->getName());
        return false;
    }

    return static_cast<CCharEntity*>(m_PBaseEntity)->moghouse().visit(hostId, PLuaNpc->GetBaseEntity());
}

/************************************************************************
 *  Function: getMogHouseOwner()
 *  Purpose : Returns the owner of the Mog House the PC is in (themselves when at home)
 *  Example : local owner = player:getMogHouseOwner()
 *  Notes   : nil when not in a Mog House
 ************************************************************************/

auto CLuaBaseEntity::getMogHouseOwner() -> CBaseEntity*
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return nullptr;
    }

    return static_cast<CCharEntity*>(m_PBaseEntity)->moghouse().host();
}

/************************************************************************
 *  Function: getMogHouseVisitors()
 *  Purpose : Returns the PCs visiting this PC's Mog House
 *  Example : for _, visitor in ipairs(player:getMogHouseVisitors()) do
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getMogHouseVisitors() -> sol::table
{
    auto table = lua.create_table();

    auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity);
    if (PChar == nullptr)
    {
        return table;
    }

    for (auto* PVisitor : PChar->moghouse().visitors())
    {
        table.add(CLuaBaseEntity(PVisitor));
    }

    return table;
}

/************************************************************************
 *  Function: isPlayerInTriggerArea
 *  Purpose : Returns a boolean indiciating if the player is within the provided TriggerAreaID
 *  Example : local isInTriggerArea = player:isPlayerInTriggerArea(1)
 *  Notes   : This refers to trigger areas added via the registerXTriggerArea functions
 ************************************************************************/
auto CLuaBaseEntity::isPlayerInTriggerArea(uint32 TriggerAreaID) -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    return PChar->isInTriggerArea(TriggerAreaID);
}

/************************************************************************
 *  Function: onPlayerTriggerAreaEnter
 *  Purpose : Returns a boolean indiciating if the player is within the provided TriggerAreaID
 *  Example : player:onPlayerTriggerAreaEnter(1)
 *  Notes   : This refers to trigger areas added via the registerXTriggerArea functions
 ************************************************************************/
void CLuaBaseEntity::onPlayerTriggerAreaEnter(uint32 TriggerAreaID)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    PChar->onTriggerAreaEnter(TriggerAreaID);
}

/************************************************************************
 *  Function: onPlayerTriggerAreaLeave
 *  Purpose : Returns a boolean indiciating if the player is within the provided TriggerAreaID
 *  Example : player:onPlayerTriggerAreaLeave(1)
 *  Notes   : This refers to trigger areas added via the registerXTriggerArea functions
 ************************************************************************/
void CLuaBaseEntity::onPlayerTriggerAreaLeave(uint32 TriggerAreaID)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    PChar->onTriggerAreaLeave(TriggerAreaID);
}

/************************************************************************
 *  Function: clearPlayerTriggerAreas
 *  Purpose : Returns a boolean indiciating if the player is within the provided TriggerAreaID
 *  Example : player:clearPlayerTriggerAreas(1)
 *  Notes   : This refers to trigger areas added via the registerXTriggerArea functions
 ************************************************************************/
void CLuaBaseEntity::clearPlayerTriggerAreas()
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    PChar->clearTriggerAreas();
}

/************************************************************************
*  Function: updateToEntireZone
*  Purpose : Updates NPC status/animation then sends an update packet zone-wide.
*  Example : drawBridge:updateToEntireZone()
*  Notes   : Currently only used for port bastok drawbridge as
             setAnimation() only updates for chars in range.
************************************************************************/
void CLuaBaseEntity::updateToEntireZone(xi::Status statusID, uint8 animation, const sol::object& matchTime)
{
    if (m_PBaseEntity->objtype != TYPE_NPC)
    {
        ShowWarning("Attempting to update NPC to entire zone with invalid entity type (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PNpc          = static_cast<CNpcEntity*>(m_PBaseEntity);
    bool  updateForTime = (matchTime != sol::lua_nil) ? matchTime.as<bool>() : false;

    PNpc->status    = statusID;
    PNpc->animation = static_cast<xi::Animation>(animation);

    // If this flag is high, update the NPC's name to match the current time
    if (updateForTime == true)
    {
        PNpc->SetLocalVar("TransportTimestamp", earth_time::vanadiel_timestamp());
    }

    if (PNpc->loc.zone)
    {
        PNpc->loc.zone->UpdateEntityPacket(PNpc, ENTITY_UPDATE, UPDATE_COMBAT, true);
    }
}

// Sends an arbitrary entity update to a specific player only
void CLuaBaseEntity::sendEntityUpdateToPlayer(CLuaBaseEntity* entityToUpdate, uint8 entityUpdate, uint8 updateMask)
{
    if (m_PBaseEntity->objtype == TYPE_PC && entityToUpdate && entityToUpdate->GetBaseEntity())
    {
        CCharEntity* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

        PChar->updateEntityPacket(entityToUpdate->GetBaseEntity(), static_cast<ENTITYUPDATE>(entityUpdate), updateMask);
    }
}

// Seems to be needed for Chocobo Racing
void CLuaBaseEntity::sendEmptyEntityUpdateToPlayer(CLuaBaseEntity* entityToUpdate)
{
    if (m_PBaseEntity->objtype == TYPE_PC && entityToUpdate && entityToUpdate->GetBaseEntity())
    {
        auto packet = std::make_unique<CBasicPacket>();
        packet->setType(0x0E);
        packet->setSize(0x50);
        packet->ref<uint32>(0x04) = entityToUpdate->GetBaseEntity()->id;
        packet->ref<uint16>(0x08) = entityToUpdate->GetBaseEntity()->targid;
        packet->ref<uint8>(0x0A)  = 0x20; // Matches retail observation
        packet->ref<uint8>(0x30)  = 0x01; // MODEL_TYPE::MODEL_EQUIPPED
        static_cast<CCharEntity*>(m_PBaseEntity)->pushPacket(std::move(packet));
    }
}

void CLuaBaseEntity::forceRezone()
{
    if (auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        charutils::ForceRezone(PChar);
    }
}

/************************************************************************
 *  Function: getPos()
 *  Purpose : Returns a table of signed coordinates (x,y,z,rot)
 *  Example : local pos = battletarget:getPos() -- pos becomes a Lua table
 *  Notes   : Access values with key identifiers (pos.x or pos.y)
 ************************************************************************/

auto CLuaBaseEntity::getPos() -> sol::table
{
    auto pos = lua.create_table();

    pos["x"]   = m_PBaseEntity->loc.p.x;
    pos["y"]   = m_PBaseEntity->loc.p.y;
    pos["z"]   = m_PBaseEntity->loc.p.z;
    pos["rot"] = m_PBaseEntity->loc.p.rotation;

    return pos;
}

/************************************************************************
 *  Function: showPosition()
 *  Purpose : Displays PC's coordinates in standard message
 *  Example : player:showPosition()
 *  Notes   : Format: x,y,z,rot
 ************************************************************************/

void CLuaBaseEntity::showPosition()
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    PChar->pushPacket<GP_SERV_COMMAND_MESSAGE>((int32)PChar->loc.p.x, (int32)PChar->loc.p.y, (int32)PChar->loc.p.z, PChar->loc.p.rotation, MsgStd::Compass);
}

/************************************************************************
 *  Function: getXPos()
 *  Purpose : Returns a signed x coordinate
 *  Example : local x = player:getXPos()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getXPos() -> float
{
    return m_PBaseEntity->GetXPos();
}

/************************************************************************
 *  Function: getYPos()
 *  Purpose : Returns a signed y coordinate
 *  Example : local y = player:getYPos()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getYPos() -> float
{
    return m_PBaseEntity->GetYPos();
}

/************************************************************************
 *  Function: getZPos()
 *  Purpose : Returns a signed z coordinate
 *  Example : local z = player:getZPos()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getZPos() -> float
{
    return m_PBaseEntity->GetZPos();
}

/************************************************************************
 *  Function: getRotPos()
 *  Purpose : Returns an unsigned rotation coordinate
 *  Example : local rot = player:getRotPos()
 *  Notes   : Rot = Rotation of 0-359 degrees
 ************************************************************************/

auto CLuaBaseEntity::getRotPos() -> uint8
{
    return m_PBaseEntity->GetRotPos();
}

/************************************************************************
 *  Function: setRotation()
 *  Purpose : Sets the rotation of the entity.
 *  Example : npc:setRotation(82)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::setRotation(uint8 rotation)
{
    m_PBaseEntity->loc.p.rotation = rotation;
    m_PBaseEntity->updatemask |= UPDATE_POS;
}

/************************************************************************
 *  Function: positionSpecial()
 *  Purpose : Sends a Position packet
 *  Example : player:positionSpecial(player:getPos(), 0)
 *  Notes   : Sets position depending on mode. Not all modes set position.
 *          : See position.h for mode details.
 ************************************************************************/

void CLuaBaseEntity::positionSpecial(std::map<std::string, float> pos, POSMODE mode)
{
    position_t newPos = {
        pos["x"],
        pos["y"],
        pos["z"],
        0,
        static_cast<uint8>(pos["rot"]),
    };

    if (m_PBaseEntity->loc.zone)
    {
        m_PBaseEntity->loc.zone->PushPacket(m_PBaseEntity, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_WPOS>(m_PBaseEntity, newPos, mode));
    }
}

/************************************************************************
 *  Function: setPos()
 *  Purpose : Sends a PC to a new position
 *  Example : player:setPos(x,y,z,rot,zone) -- zone value is optional
 *  Notes   : Using without zone will send player to coordinates on same map
 *          : Can handle:
 *          : setPos(1, 2, 3, 4, 5),
 *          : setPos({ 1, 2, 3, 4, 5 }),
 *          : setPos(({ x = 1, y = 2, z = 3, rotation = 4, zone = 5 }))
 ************************************************************************/

void CLuaBaseEntity::setPos(sol::variadic_args va)
{
    float x        = 0;
    float y        = 0;
    float z        = 0;
    uint8 rotation = 0;

    if (va[0].is<sol::table>())
    {
        auto table = va[0].as<sol::table>();
        if (table["x"].get_type() == sol::type::number) // Named table
        {
            x        = table["x"].get_or<float>(m_PBaseEntity->loc.p.x);
            y        = table["y"].get_or<float>(m_PBaseEntity->loc.p.y);
            z        = table["z"].get_or<float>(m_PBaseEntity->loc.p.z);
            rotation = table["rotation"].get_or<uint8>(m_PBaseEntity->loc.p.rotation);
        }
        else // Raw table
        {
            x        = table[1].get_or<float>(m_PBaseEntity->loc.p.x);
            y        = table[2].get_or<float>(m_PBaseEntity->loc.p.y);
            z        = table[3].get_or<float>(m_PBaseEntity->loc.p.z);
            rotation = table[4].get_or<uint8>(m_PBaseEntity->loc.p.rotation);
        }
    }
    else if (va[0].is<float>()) // Pure args
    {
        x        = va[0].get_type() == sol::type::number ? va[0].as<float>() : m_PBaseEntity->loc.p.x;
        y        = va[1].get_type() == sol::type::number ? va[1].as<float>() : m_PBaseEntity->loc.p.y;
        z        = va[2].get_type() == sol::type::number ? va[2].as<float>() : m_PBaseEntity->loc.p.z;
        rotation = va[3].get_type() == sol::type::number ? va[3].as<uint8>() : m_PBaseEntity->loc.p.rotation;
    }
    else
    {
        ShowError("CLuaBaseEntity::setPos() - Received non-table or float value for first parameter!");
        return;
    }

    // Set
    m_PBaseEntity->loc.p.x        = x;
    m_PBaseEntity->loc.p.y        = y;
    m_PBaseEntity->loc.p.z        = z;
    m_PBaseEntity->loc.p.rotation = rotation;

    if (m_PBaseEntity->loc.zone != nullptr)
    {
        m_PBaseEntity->loc.zone->onEntityMoved(m_PBaseEntity);
    }

    // Zoning
    if (m_PBaseEntity->objtype == TYPE_PC)
    {
        auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
        if (va[4].is<uint8>() && PChar->status == xi::Status::Disappear)
        {
            // do not modify zone/position if the character is already zoning
            return;
        }
    }

    if (m_PBaseEntity->objtype == TYPE_PC)
    {
        auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

        if (va[4].is<double>())
        {
            const auto zoneid = va[4].as<xi::ZoneId>();
            if (static_cast<uint16>(zoneid) >= MAX_ZONEID)
            {
                return;
            }

            auto ipp = zoneutils::GetZoneIPP(zoneid);
            if (ipp == 0)
            {
                ShowWarning(fmt::format("Char {} requested zone ({}) returned IPP of 0", PChar->name, zoneid));
                PChar->pushPacket<GP_SERV_COMMAND_SYSTEMMES>(0, 0, MsgStd::CouldNotEnter); // You could not enter the next area.
                return;
            }

            PChar->loc.destination     = zoneid;
            PChar->status              = xi::Status::Disappear;
            PChar->loc.boundary        = 0;
            PChar->m_moghouseID        = 0;
            PChar->requestedZoneChange = true;

            // Save pet if any
            if (PChar->shouldPetPersistThroughZoning())
            {
                PChar->setPetZoningInfo();
            }
        }
        else if (PChar->status != xi::Status::Disappear)
        {
            PChar->pushPacket<GP_SERV_COMMAND_WPOS>(PChar, PChar->loc.p);
        }
    }
    m_PBaseEntity->updatemask |= UPDATE_POS;
}

/************************************************************************
 *  Function: warp()
 *  Purpose : Warps a PC to their established homepoint
 *  Example : player:warp()
 ************************************************************************/

void CLuaBaseEntity::warp()
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    if (auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity))
    {
        PChar->requestedWarp = WarpRequest::Warp;

        // Save pet if any
        if (PChar->shouldPetPersistThroughZoning())
        {
            PChar->setPetZoningInfo();
        }
    }
}

/************************************************************************
 *  Function:teleport()
 *  Purpose : Teleports an entity to a position
 *  Example : mob:teleport(pos, battletarget)
 *  Notes   : scripts/globals/mobskills/tarutaru_warp_ii.lua
 ************************************************************************/

void CLuaBaseEntity::teleport(std::map<std::string, float> pos, const sol::object& arg1)
{
    position_t newPos = {
        pos["x"],
        pos["y"],
        pos["z"],
        0,
        0,
    };

    if (arg1.is<int>())
    {
        newPos.rotation = arg1.as<uint8>();
    }
    else if (arg1.is<CLuaBaseEntity*>())
    {
        CLuaBaseEntity* PLuaBaseEntity = arg1.as<CLuaBaseEntity*>();
        newPos.rotation                = worldAngle(m_PBaseEntity->loc.p, PLuaBaseEntity->GetBaseEntity()->loc.p);
    }

    if (m_PBaseEntity->loc.zone)
    {
        m_PBaseEntity->loc.zone->PushPacket(m_PBaseEntity, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_WPOS>(m_PBaseEntity, newPos));
        m_PBaseEntity->updatemask |= UPDATE_POS;
    }
}

/************************************************************************
 *  Function: addTeleport(uint8 type, uint32 destination)
 *  Purpose : Grants acces to a new teleport for a PC
 *  Example : player:addTeleport(xi.teleport.type.HOMEPOINT,16)
 *  Notes   : Param 2 is bits to shift, not exponentiated value
 ************************************************************************/

void CLuaBaseEntity::addTeleport(uint8 teleType, uint32 bitval, const sol::object& setval)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        return;
    }

    CCharEntity* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    TELEPORT_TYPE type = static_cast<TELEPORT_TYPE>(teleType);
    uint32        bit  = 1 << bitval;
    uint8         set  = (setval != sol::lua_nil) ? setval.as<uint8>() : 0;

    if ((type == TELEPORT_TYPE::HOMEPOINT || type == TELEPORT_TYPE::SURVIVAL) && ((setval == sol::lua_nil) || set > 3))
    {
        ShowError("Lua::addteleport : Attempt to index array out-of-bounds or parameter is nil.");
    }
    else if (type == TELEPORT_TYPE::ABYSSEA_CONFLUX && (setval == sol::lua_nil || set >= MAX_ABYSSEAZONES))
    {
        ShowError("Lua::addTeleport : Attempt to add Abyssea Conflux with invalid setval or set variable.");
        return;
    }

    switch (type)
    {
        case TELEPORT_TYPE::OUTPOST_SANDY:
            PChar->teleport.outpostSandy |= bit;
            break;
        case TELEPORT_TYPE::OUTPOST_BASTOK:
            PChar->teleport.outpostBastok |= bit;
            break;
        case TELEPORT_TYPE::OUTPOST_WINDY:
            PChar->teleport.outpostWindy |= bit;
            break;
        case TELEPORT_TYPE::RUNIC_PORTAL:
            PChar->teleport.runicPortal |= bit;
            break;
        case TELEPORT_TYPE::PAST_MAW:
            PChar->teleport.pastMaw |= bit;
            break;
        case TELEPORT_TYPE::CAMPAIGN_SANDY:
            PChar->teleport.campaignSandy |= bit;
            break;
        case TELEPORT_TYPE::CAMPAIGN_BASTOK:
            PChar->teleport.campaignBastok |= bit;
            break;
        case TELEPORT_TYPE::CAMPAIGN_WINDY:
            PChar->teleport.campaignWindy |= bit;
            break;
        case TELEPORT_TYPE::HOMEPOINT:
            PChar->teleport.homepoint.access[set] |= bit;
            break;
        case TELEPORT_TYPE::SURVIVAL:
            PChar->teleport.survival.access[set] |= bit;
            break;
        case TELEPORT_TYPE::ABYSSEA_CONFLUX:
            PChar->teleport.abysseaConflux[set] |= bit;
            break;
        case TELEPORT_TYPE::WAYPOINT:
        {
            uint8 index  = bitval / 32;
            uint8 setBit = bitval % 32;

            PChar->teleport.waypoints.access[index] |= (1 << setBit);
        }
        break;
        case TELEPORT_TYPE::ESCHAN_PORTAL:
            PChar->teleport.eschanPortal |= bit;
            break;
        default:
            ShowError("LuaBaseEntity::addTeleport : Parameter 1 out of bounds.");
            return;
    }

    charutils::SaveTeleport(PChar, type);
}

/************************************************************************
 *  Function: getTeleport(uint8 type)
 *  Purpose : Returns bit mask or table for supplied type of teleport
 *  Example : player:getTeleport(xi.teleport.type.HOMEPOINT)
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getTeleport(uint8 type, const sol::object& abysseaRegionObj) -> uint32
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        return 0;
    }

    TELEPORT_TYPE tele_type = static_cast<TELEPORT_TYPE>(type);
    CCharEntity*  PChar     = static_cast<CCharEntity*>(m_PBaseEntity);

    switch (tele_type)
    {
        case TELEPORT_TYPE::OUTPOST_SANDY:
            return PChar->teleport.outpostSandy;
        case TELEPORT_TYPE::OUTPOST_BASTOK:
            return PChar->teleport.outpostBastok;
        case TELEPORT_TYPE::OUTPOST_WINDY:
            return PChar->teleport.outpostWindy;
        case TELEPORT_TYPE::RUNIC_PORTAL:
            return PChar->teleport.runicPortal;
        case TELEPORT_TYPE::PAST_MAW:
            return PChar->teleport.pastMaw;
        case TELEPORT_TYPE::CAMPAIGN_SANDY:
            return PChar->teleport.campaignSandy;
        case TELEPORT_TYPE::CAMPAIGN_BASTOK:
            return PChar->teleport.campaignBastok;
        case TELEPORT_TYPE::CAMPAIGN_WINDY:
            return PChar->teleport.campaignWindy;
        case TELEPORT_TYPE::ABYSSEA_CONFLUX:
        {
            uint8 abysseaRegion = abysseaRegionObj.is<uint8>() ? abysseaRegionObj.as<uint8>() : MAX_ABYSSEAZONES;

            if (abysseaRegion >= MAX_ABYSSEAZONES)
            {
                return 0;
            }

            return PChar->teleport.abysseaConflux[abysseaRegion];
        }
        case TELEPORT_TYPE::ESCHAN_PORTAL:
            return PChar->teleport.eschanPortal;
        default:
            ShowError("LuaBaseEntity::getteleport : Parameter 1 out of bounds.");
    }

    return 0;
}

auto CLuaBaseEntity::getTeleportTable(uint8 type) -> sol::table
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return sol::lua_nil;
    }

    sol::table teleTable = lua.create_table();

    TELEPORT_TYPE tele_type = static_cast<TELEPORT_TYPE>(type);
    CCharEntity*  PChar     = static_cast<CCharEntity*>(m_PBaseEntity);

    switch (tele_type)
    {
        case TELEPORT_TYPE::HOMEPOINT:
            for (uint8 x = 0; x < 4; x++)
            {
                teleTable.add(PChar->teleport.homepoint.access[x]);
            }
            return teleTable;
        case TELEPORT_TYPE::SURVIVAL:
            for (uint8 x = 0; x < 4; x++)
            {
                teleTable.add(PChar->teleport.survival.access[x]);
            }
            return teleTable;
        case TELEPORT_TYPE::WAYPOINT:
            for (uint8 x = 0; x < 2; x++)
            {
                teleTable.add(PChar->teleport.waypoints.access[x]);
            }
            return teleTable;
        default:
            ShowError("LuaBaseEntity::getteleport : Parameter 1 out of bounds.");
    }

    return sol::lua_nil;
}

/************************************************************************
 *  Function: hasTeleport(uint8 type, uint8 bit, uint8 set (optional))
 *  Purpose : Returns true if player has HP, false otherwise
 *  Example : player:hasTeleport(xi.teleport.type.HOMEPOINT, bit, set)
 *  Notes   : Refactor this to reduce the amount of returns
 ************************************************************************/

auto CLuaBaseEntity::hasTeleport(uint8 tType, uint8 bit, const sol::object& arg2) -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    TELEPORT_TYPE type = static_cast<TELEPORT_TYPE>(tType);
    uint8         set  = (arg2 == sol::lua_nil) ? 0 : arg2.as<uint8>();

    if (type == TELEPORT_TYPE::HOMEPOINT || type == TELEPORT_TYPE::SURVIVAL)
    {
        if ((arg2 == sol::lua_nil) || set > 3)
        {
            ShowError("Lua::addTeleport : Attempt to index array out-of-bounds or parameter is nil.");
            return false;
        }

        if (type == TELEPORT_TYPE::HOMEPOINT)
        {
            return PChar->teleport.homepoint.access[set] & (1 << bit);
        }
        else
        {
            return PChar->teleport.survival.access[set] & (1 << bit);
        }
    }

    switch (type)
    {
        case TELEPORT_TYPE::OUTPOST_SANDY:
        {
            return PChar->teleport.outpostSandy & (1 << bit);
        }
        case TELEPORT_TYPE::OUTPOST_BASTOK:
        {
            return PChar->teleport.outpostBastok & (1 << bit);
        }
        case TELEPORT_TYPE::OUTPOST_WINDY:
        {
            return PChar->teleport.outpostWindy & (1 << bit);
        }
        case TELEPORT_TYPE::RUNIC_PORTAL:
        {
            return PChar->teleport.runicPortal & (1 << bit);
        }
        case TELEPORT_TYPE::PAST_MAW:
        {
            return PChar->teleport.pastMaw & (1 << bit);
        }
        case TELEPORT_TYPE::CAMPAIGN_SANDY:
        {
            return PChar->teleport.campaignSandy & (1 << bit);
        }
        case TELEPORT_TYPE::CAMPAIGN_BASTOK:
        {
            return PChar->teleport.campaignBastok & (1 << bit);
        }
        case TELEPORT_TYPE::CAMPAIGN_WINDY:
        {
            return PChar->teleport.campaignWindy & (1 << bit);
        }
        case TELEPORT_TYPE::WAYPOINT:
        {
            uint8 index  = bit / 32;
            uint8 bitVal = bit % 32;

            return PChar->teleport.waypoints.access[index] & (1 << bitVal);
        }
        default:
        {
            ShowError("LuaBaseEntity::hasTeleport : Parameter 1 out of bounds.");
            return false;
        }
    }
}

/************************************************************************
 *  Function: setTeleportMenu(uint8 type)
 *  Purpose : Store favorite homepoints or menu layout
 *  Example : player:setTeleportMenu(xi.teleport.type.HOMEPOINT)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::setTeleportMenu(uint16 type, const sol::object& teleportObj)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    CCharEntity*  PChar    = static_cast<CCharEntity*>(m_PBaseEntity);
    TELEPORT_TYPE teleType = static_cast<TELEPORT_TYPE>(type);

    if (teleType != TELEPORT_TYPE::HOMEPOINT && teleType != TELEPORT_TYPE::SURVIVAL && teleType != TELEPORT_TYPE::WAYPOINT)
    {
        ShowError("LuaBaseEntity::setteleportMenu : Invalid Teleport Type passed to function.");
        return;
    }

    switch (teleType)
    {
        case TELEPORT_TYPE::HOMEPOINT:
        {
            auto  favs = teleportObj.as<sol::table>();
            uint8 x    = 0;

            for (auto& entry : favs)
            {
                PChar->teleport.homepoint.menu[x++] = entry.second.as<int32>();
            }
        }
        break;

        case TELEPORT_TYPE::SURVIVAL:
        {
            auto  favs = teleportObj.as<sol::table>();
            uint8 x    = 0;

            for (auto& entry : favs)
            {
                PChar->teleport.survival.menu[x++] = entry.second.as<int32>();
            }
        }
        break;

        case TELEPORT_TYPE::WAYPOINT:
        {
            PChar->teleport.waypoints.confirmation = teleportObj.as<bool>();
        }
        break;

        default:
        {
            return;
        }
    }

    charutils::SaveTeleport(PChar, teleType);
}

/************************************************************************
 *  Function: getTeleportMenu(uint8)
 *  Purpose : Return lua table containing integer values for favs + layout
 *  Example : player:getTeleportMenu(xi.teleport.teleport.HOMEPOINT)
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getTeleportMenu(uint8 type) -> sol::table
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return sol::lua_nil;
    }

    CCharEntity*  PChar    = static_cast<CCharEntity*>(m_PBaseEntity);
    TELEPORT_TYPE teleType = static_cast<TELEPORT_TYPE>(type);

    if (teleType != TELEPORT_TYPE::HOMEPOINT && teleType != TELEPORT_TYPE::SURVIVAL && teleType != TELEPORT_TYPE::WAYPOINT)
    {
        ShowError("LuaBaseEntity::getTeleportMenu : Invalid Teleport Type passed to function.");
        return sol::lua_nil;
    }

    auto table = lua.create_table();
    switch (teleType)
    {
        case TELEPORT_TYPE::HOMEPOINT:
        {
            for (uint8 x = 0; x < 10; x++)
            {
                table.add(PChar->teleport.homepoint.menu[x]);
            }
        }
        break;

        case TELEPORT_TYPE::SURVIVAL:
        {
            for (uint8 x = 0; x < 10; x++)
            {
                table.add(PChar->teleport.survival.menu[x]);
            }
        }
        break;

        case TELEPORT_TYPE::WAYPOINT:
        {
            table.add(PChar->teleport.waypoints.confirmation);
        }
        break;

        default:
        {
            return sol::lua_nil;
        }
    }

    return table;
}

/************************************************************************
 *  Function: setHomePoint()
 *  Purpose : Sets a PC's homepoint.
 *  Example : player:setHomePoint(xi.teleport.type.HOMEPOINT)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::setHomePoint()
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    PChar->profile.home_point.p           = PChar->loc.p;
    PChar->profile.home_point.destination = PChar->getZone();

    db::preparedStmt("UPDATE chars "
                     "SET home_zone = ?, home_rot = ?, home_x = ?, home_y = ?, home_z = ? "
                     "WHERE charid = ? "
                     "LIMIT 1",
                     PChar->profile.home_point.destination,
                     PChar->profile.home_point.p.rotation,
                     PChar->profile.home_point.p.x,
                     PChar->profile.home_point.p.y,
                     PChar->profile.home_point.p.z,
                     PChar->id);
}

/************************************************************************
 *  Function: learnMazeVoucher(uint8)
 *  Purpose : Marks a Moblin Maze Mongers voucher as learned, persists it,
 *            and refreshes the client's voucher/rune list.
 *  Example : player:learnMazeVoucher(xi.maze.voucher.SANITIZATION_TEAM_ALPHA)
 ************************************************************************/

void CLuaBaseEntity::learnMazeVoucher(uint8 voucherId)
{
    auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity);
    if (!PChar)
    {
        ShowWarningFmt("CLuaBaseEntity::learnMazeVoucher called on non-PC entity ({}).", m_PBaseEntity->getName());
        return;
    }

    PChar->maze().learnVoucher(voucherId);
    charutils::SaveMazeUnlocks(PChar);
}

/************************************************************************
 *  Function: hasMazeVoucher(uint8)
 *  Purpose : Returns true if the player has learned the given voucher.
 *  Example : player:hasMazeVoucher(xi.maze.voucher.SANITIZATION_TEAM_ALPHA)
 ************************************************************************/

auto CLuaBaseEntity::hasMazeVoucher(uint8 voucherId) -> bool
{
    auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity);
    if (!PChar)
    {
        ShowWarningFmt("CLuaBaseEntity::hasMazeVoucher called on non-PC entity ({}).", m_PBaseEntity->getName());
        return false;
    }

    return PChar->maze().hasVoucher(voucherId);
}

/************************************************************************
 *  Function: learnMazeRune(uint8)
 *  Purpose : Marks a Moblin Maze Mongers rune as learned, persists it,
 *            and refreshes the client's voucher/rune list.
 *  Example : player:learnMazeRune(xi.maze.rune.GUIDANCE_CONTRACT)
 ************************************************************************/

void CLuaBaseEntity::learnMazeRune(uint16 runeId)
{
    auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity);
    if (!PChar)
    {
        ShowWarningFmt("CLuaBaseEntity::learnMazeRune called on non-PC entity ({}).", m_PBaseEntity->getName());
        return;
    }

    PChar->maze().learnRune(runeId);
    charutils::SaveMazeUnlocks(PChar);
}

/************************************************************************
 *  Function: hasMazeRune(uint16)
 *  Purpose : Returns true if the player has learned the given rune.
 *  Example : player:hasMazeRune(xi.maze.rune.GUIDANCE_CONTRACT)
 ************************************************************************/

auto CLuaBaseEntity::hasMazeRune(uint16 runeId) -> bool
{
    auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity);
    if (!PChar)
    {
        ShowWarningFmt("CLuaBaseEntity::hasMazeRune called on non-PC entity ({}).", m_PBaseEntity->getName());
        return false;
    }

    return PChar->maze().hasRune(runeId);
}

/************************************************************************
 *  Function: resetPlayer()
 *  Purpose : Delete player's account session and send them to Lower Jeuno
 *  Example : player:resetPlayer()
 *  Notes   : Function name is ambiguous
 ************************************************************************/

void CLuaBaseEntity::resetPlayer(const char* charName)
{
    uint32 id = charutils::getCharIdFromName(charName);
    if (id == 0)
    {
        ShowDebug("Could not get the character %s from database", charName);
        return;
    }

    // Delete the account session
    db::preparedStmt("DELETE FROM accounts_sessions WHERE charid = ?", id);

    // Send the player to Lower Jeuno
    db::preparedStmt("UPDATE chars "
                     "SET "
                     "pos_zone = ?, "
                     "pos_prevzone = ?, "
                     "pos_rot = ?, "
                     "pos_x = ?, "
                     "pos_y = ?, "
                     "pos_z = ?, "
                     "boundary = ?, "
                     "moghouse = ? "
                     "WHERE charid = ?",
                     xi::ZoneId::LowerJeuno, // pos_zone
                     xi::ZoneId::LowerJeuno, // prev zone
                     86,                     // rotation
                     33.464f,                // x
                     -5.000f,                // y
                     69.162f,                // z
                     0,                      // boundary,
                     0,                      // moghouse,
                     id);

    ShowDebug("Player reset was successful.");
}

/************************************************************************
 *  Function: gotoEntity()
 *  Purpose : Transports PC to a Mob or NPC; works across multiple servers
 *  Example : player:gotoEntity(ID, Option)
 *  Notes   : Option 0: Spawned/Unspawned | Option 1: Spawned only
 ************************************************************************/

void CLuaBaseEntity::gotoEntity(uint32 targetID, const sol::object& option)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    const bool spawnedOnly = (option != sol::lua_nil) ? option.as<bool>() : false;

    const uint16 playerID = m_PBaseEntity->id;

    message::send(ipc::EntityInformationRequest{
        .requesterId = playerID,
        .targetId    = targetID,
        .entityType  = TYPE_NPC | TYPE_MOB,
        .warp        = true,
        .spawnedOnly = spawnedOnly,
    });
}

/************************************************************************
 *  Function: gotoPlayer()
 *  Purpose : Transports PC to another PC
 *  Example : player:gotoPlayer(playername)
 ************************************************************************/

auto CLuaBaseEntity::gotoPlayer(const std::string& playerName) -> bool
{
    uint32 charid = charutils::getCharIdFromName(playerName);
    if (charid != 0)
    {
        message::send(ipc::EntityInformationRequest{
            .requesterId = m_PBaseEntity->id,
            .targetId    = charid,
            .entityType  = TYPE_PC,
            .warp        = true,
        });

        return true;
    }

    return false;
}

/************************************************************************
 *  Function: bringPlayer()
 *  Purpose : Brings a PC to another PC; returns true if success
 *  Example : player:bringPlayer(playername)
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::bringPlayer(const std::string& playerName) -> bool
{
    const auto charid = charutils::getCharIdFromName(playerName);
    if (charid != 0)
    {
        message::send(ipc::SendPlayerToLocation{
            .targetId   = charid,
            .zoneId     = m_PBaseEntity->getZone(),
            .x          = m_PBaseEntity->loc.p.x,
            .y          = m_PBaseEntity->loc.p.y,
            .z          = m_PBaseEntity->loc.p.z,
            .rot        = m_PBaseEntity->loc.p.rotation,
            .moghouseId = (m_PBaseEntity->objtype == TYPE_PC) ? static_cast<CCharEntity*>(m_PBaseEntity)->m_moghouseID : 0,
        });

        return true;
    }

    return false;
}

/************************************************************************
 *  Function: getEquipID()
 *  Purpose : Returns the Item ID for an item
 *  Example : player:getEquipID(xi.slot.MAIN)
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getEquipID(SLOTTYPE slot) -> uint16
{
    if (m_PBaseEntity->objtype == TYPE_PC)
    {
        if (slot > 15)
        {
            ShowWarning("Invalid slot passed to function.");
            return 0;
        }

        const auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity);
        if (!PChar)
        {
            return 0;
        }

        const CItem* PItem = PChar->getEquip(slot);
        if (PItem && PItem->isType(ITEM_EQUIPMENT))
        {
            return PItem->getID();
        }
    }

    return 0;
}

/************************************************************************
 *  Function: getEquippedItem()
 *  Purpose : Returns the Item for a given slot
 *  Example : player:getEquippedItem(xi.slot.MAIN)
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getEquippedItem(uint8 slot) -> CItem*
{
    if (m_PBaseEntity->objtype == TYPE_PC)
    {
        if (slot > SLOT_LINK2)
        {
            ShowWarning("Invalid slot passed to function.");
            return nullptr;
        }

        auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
        if (slot >= SLOT_LINK1)
        {
            return PChar->getLinkshell(static_cast<SLOTTYPE>(slot));
        }

        return PChar->getEquip(static_cast<SLOTTYPE>(slot));
    }

    return nullptr;
}

/************************************************************************
 *  Function: hasEquipped(equipmentID)
 *  Purpose : Returns true if the player has the item equipped in any slot
 *  Example : player:hasEquipped(xi.item.BREATH_MANTLE)
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::hasEquipped(uint16 equipmentID) -> bool
{
    if (m_PBaseEntity->objtype == TYPE_PC)
    {
        for (uint8 equipmentSlot = 0; equipmentSlot <= 15; equipmentSlot++)
        {
            if (getEquipID(static_cast<SLOTTYPE>(equipmentSlot)) == equipmentID)
            {
                return true;
            }
        }
    }
    return false;
}

/************************************************************************
 *  Function: hasItem()
 *  Purpose : Returns true if a player possesses an item
 *  Example : if player:hasItem(500) then -- Second var optional
 *  Notes   : Send with an L2 value to specify container
 ************************************************************************/

auto CLuaBaseEntity::hasItem(uint16 itemID, const sol::object& location) -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        return false;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    if (location != sol::lua_nil)
    {
        uint8 locationID = static_cast<uint8>(xi::Container::Inventory);

        locationID = location.as<uint8>();
        locationID = (locationID < MAX_CONTAINER_ID ? locationID : static_cast<uint8>(xi::Container::Inventory));

        return PChar->getStorage(static_cast<xi::Container>(locationID))->SearchItem(itemID) != ERROR_SLOTID;
    }

    return charutils::HasItem(PChar, itemID);
}

/************************************************************************
 *  Function: getItemCount()
 *  Purpose : Returns the total count of a specific item across all inventories
 *  Example : if player:getItemCount(xi.item.BONANZA_PEARL) then
 ************************************************************************/

auto CLuaBaseEntity::getItemCount(uint16 itemID) -> uint32
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        return 0;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    return charutils::getItemCount(PChar, itemID);
}

/************************************************************************
 *  Function: addItem()
 *  Purpose : Adds an item to a player's inventory
 *  Example : player:addItem(4102, 12) -- a stack of Light Crystals
 *  Notes   : See format and variable options below
 ************************************************************************/

auto CLuaBaseEntity::addItem(sol::variadic_args va) const -> CItem*
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return nullptr;
    }

    uint8  SlotID    = ERROR_SLOTID;
    CItem* AddedItem = nullptr;

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    /* FORMAT 1:
    player:addItem({ id = itemID, quantity  = quantity               }) -- add quantity of itemID
    player:addItem({ id = itemID, silent    = true                   }) -- silently add 1 of itemID
    player:addItem({ id = itemID, signature = "Char"                 }) -- add 1 signed of itemID
    player:addItem({ id = itemID, exdata    = { ... }                }) -- add 1 of itemID with typed exdata (falls back to raw byte indices)
    */

    if (va.get_type(0) == sol::type::table)
    {
        auto table = va.get<sol::table>(0);

        if (!table["id"].valid())
        {
            ShowError("AddItem: id is nil");
            return nullptr;
        }
        uint16 id = table.get<uint16>("id");

        int32 quantity = 1;
        if (table["quantity"].valid())
        {
            quantity = table.get<int32>("quantity");
        }

        while (PChar->getStorage(xi::Container::Inventory)->GetFreeSlotsCount() != 0 && quantity > 0)
        {
            auto PItem = xi::items::spawn(id);
            if (PItem == nullptr)
            {
                ShowWarning("AddItem: Item <%i> is not found in a database", id);
                break;
            }

            PItem->setQuantity(quantity);
            quantity -= PItem->getStackSize();

            bool silent = table.get_or("silent", false);

            std::string signature;
            sol::object signatureObj = table["signature"];
            if (signatureObj.valid() && signatureObj.is<std::string>())
            {
                signature = signatureObj.as<std::string>();
            }

            if (!signature.empty())
            {
                PItem->setSignature(signature);
            }

            sol::object appraisalObj = table["appraisal"];
            if (appraisalObj.get_type() == sol::type::number)
            {
                PItem->setAppraisalID(appraisalObj.as<uint8>());
            }

            sol::object exdataObj = table["exdata"];
            if (exdataObj.is<sol::table>())
            {
                auto exdataTable = exdataObj.as<sol::table>();
                if (!Exdata::fromTable(PItem.get(), exdataTable))
                {
                    for (const auto& [keyObj, valObj] : exdataTable)
                    {
                        uint8 index = keyObj.as<uint8>();
                        uint8 value = valObj.as<uint8>();

                        if (index < CItem::extra_size)
                        {
                            PItem->m_extra[index] = value;
                        }
                        else
                        {
                            ShowWarning("AddItem: Trying to write to invalid exdata index: <%i>", index);
                        }
                    }
                }
            }

            auto transaction = ItemClaimTransaction::start(PChar);
            if (!transaction)
            {
                break;
            }

            SlotID = transaction->give(xi::Container::Inventory, std::move(PItem), Silence(silent)).value_or(ERROR_SLOTID);
            if (SlotID == ERROR_SLOTID || !transaction->commit())
            {
                break;
            }
            AddedItem = PChar->getStorage(xi::Container::Inventory)->GetItem(SlotID);
        }
    }
    else
    {
        /* FORMAT 2:
        player:addItem(itemID, quantity) -- add quantity of itemID

        player:addItem(itemID, true) -- silently add 1 of itemID

        player:addItem(itemID, quantity, true) -- silently add quantity of itemID
        */

        uint16 itemID   = va.get<uint16>(0);
        bool   silence  = false;
        int32  quantity = 1;

        if (va.get_type(1) == sol::type::boolean)
        {
            silence = va.get<bool>(1);
        }
        else if (va.get_type(1) == sol::type::number)
        {
            quantity = va.get<int32>(1);
            if (va.get_type(2) == sol::type::boolean)
            {
                silence = va.get<bool>(2);
            }
        }

        while (PChar->getStorage(xi::Container::Inventory)->GetFreeSlotsCount() != 0 && quantity > 0)
        {
            auto PItem = xi::items::spawn(itemID);
            if (PItem == nullptr)
            {
                ShowWarning("AddItem: Item <%i> is not found in a database", itemID);
                break;
            }

            PItem->setQuantity(quantity);
            quantity -= PItem->getStackSize();

            auto transaction = ItemClaimTransaction::start(PChar);
            if (!transaction)
            {
                break;
            }

            SlotID = transaction->give(xi::Container::Inventory, std::move(PItem), Silence(silence)).value_or(ERROR_SLOTID);

            // Paranoid check
            if (SlotID == ERROR_SLOTID || !transaction->commit())
            {
                break;
            }
            AddedItem = PChar->getStorage(xi::Container::Inventory)->GetItem(SlotID);
        }
    }

    return AddedItem;
}

/************************************************************************
 *  Function: purchaseItems()
 *  Purpose : Buy one copy of each item in a list as a single gil purchase
 *  Example : player:purchaseItems({ xi.item.BENEDIGHT_COAT, xi.item.BENEDIGHT_HOSE }, 200000)
 *  Notes   : Item messages are the responsibility of the caller
 ************************************************************************/

auto CLuaBaseEntity::purchaseItems(const sol::table& itemIds, const uint32 price) const -> bool
{
    auto*      PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity);
    const auto count = itemIds.size();
    if (!PChar || count == 0 || price == 0 || count > PChar->getStorage(LOC_INVENTORY)->GetFreeSlotsCount())
    {
        return false;
    }

    // The item claim can only release its undo records after the database commits.
    if (db::getDatabase().isInTransaction())
    {
        return false;
    }

    auto       claim  = ItemClaimTransaction::start(PChar);
    bool       paid   = false;
    const bool stored = db::transaction(
        [&]()
        {
            paid = claim->pay(price);
            if (!paid)
            {
                return;
            }

            for (std::size_t index = 1; index <= count; ++index)
            {
                const auto itemId = itemIds.get<sol::optional<uint16>>(index);
                if (!itemId || !claim->give(LOC_INVENTORY, *itemId, 1, Silence::Yes))
                {
                    throw std::runtime_error(fmt::format("purchaseItems: could not give item {} of {} to {}", index, count, PChar->getName()));
                }
            }
        });
    return stored && paid && claim->commit();
}

// Keep the certificate and the marriage it records together if the server stops during an award.
auto CLuaBaseEntity::issueWeddingCertificate(const uint8 nation, CLuaBaseEntity* partner) const -> bool
{
    static const std::string spouseVar = "WeddingSpouse";
    static const std::string nationVar = "WeddingCertificateNation";
    constexpr std::array     certificates{ SAN_DORIAN_MARRIAGE_CERT, BASTOKAN_MARRIAGE_CERT, WINDURSTIAN_MARRIAGE_CERT };

    auto* PChar    = dynamic_cast<CCharEntity*>(m_PBaseEntity);
    auto* PPartner = partner ? dynamic_cast<CCharEntity*>(partner->GetBaseEntity()) : nullptr;
    if (!PChar || nation == 0 || nation > certificates.size() ||
        (partner && (!PPartner || PPartner == PChar || PPartner->loc.zone != PChar->loc.zone)))
    {
        return false;
    }

    const auto spouseId = static_cast<uint32>(PChar->getCharVar(spouseVar));
    const auto issuer   = PChar->getCharVar(nationVar);
    const bool first    = spouseId == 0 && issuer == 0;
    if ((issuer != 0 && issuer != nation) || (!PPartner && !first))
    {
        return false;
    }

    if (PPartner)
    {
        const auto partnerSpouseId = static_cast<uint32>(PPartner->getCharVar(spouseVar));
        const auto partnerIssuer   = PPartner->getCharVar(nationVar);
        const bool married         = spouseId == PPartner->id && partnerSpouseId == PChar->id;
        const bool bothNew         = first && partnerSpouseId == 0 && partnerIssuer == 0;
        if ((!married && !bothNew) || (partnerIssuer != 0 && partnerIssuer != nation))
        {
            return false;
        }
    }

    auto       claim  = ItemClaimTransaction::start(PChar);
    bool       given  = false;
    const bool stored = db::transaction(
        [&]()
        {
            given = claim->give(LOC_INVENTORY, certificates[nation - 1], 1, Silence::Yes).has_value();
            if (!given)
            {
                return;
            }

            if (first && PPartner &&
                !db::preparedStmt("INSERT INTO char_vars (charid, varname, value) VALUES (?, ?, ?), (?, ?, ?)",
                                  PChar->id,
                                  spouseVar,
                                  PPartner->id,
                                  PPartner->id,
                                  spouseVar,
                                  PChar->id))
            {
                throw std::runtime_error("Could not record the wedding partners");
            }

            if (issuer == 0 && !db::preparedStmt("INSERT INTO char_vars (charid, varname, value) VALUES (?, ?, ?)", PChar->id, nationVar, nation))
            {
                throw std::runtime_error("Could not record the wedding certificate issuer");
            }
        });
    if (!stored || !given || !claim->commit())
    {
        return false;
    }

    if (first && PPartner)
    {
        PChar->updateCharVarCache(spouseVar, PPartner->id);
        PPartner->updateCharVarCache(spouseVar, PChar->id);
    }
    PChar->updateCharVarCache(nationVar, nation);
    return true;
}

/************************************************************************
 *  Function: delItem()
 *  Purpose : Deletes an item from a player's inventory
 *  Example : player:delItem(4102, 12)
 *  Notes   : Can specify container using third variable
 ************************************************************************/

auto CLuaBaseEntity::delItem(uint16 itemID, int32 quantity, const sol::object& containerID) -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    const auto location = static_cast<xi::Container>(containerID.get_type() == sol::type::number ? containerID.as<uint8>() : 0);

    auto* PChar    = static_cast<CCharEntity*>(m_PBaseEntity);
    auto* PStorage = PChar->getStorage(location);
    if (!PStorage)
    {
        ShowWarning("Attempting to delete an item from an invalid container.");
        return false;
    }

    auto SlotID = PStorage->SearchItem(itemID);

    if (SlotID != ERROR_SLOTID)
    {
        auto transaction = ItemClaimTransaction::start(PChar);
        if (!transaction || !transaction->take(location, SlotID, quantity) || !transaction->commit())
        {
            ShowErrorFmt("CLuaBaseEntity::delItem: {} kept item in slot {}", PChar->getName(), SlotID);
            return false;
        }

        PChar->pushPacket<GP_SERV_COMMAND_ITEM_SAME>(PChar);

        return true;
    }

    return false;
}

/************************************************************************
 *  Function: delItemAt()
 *  Purpose : Deletes an item from a player's inventory at specified container/slot
 *  Example : player:delItemAt(4102, 1, xi.inv.INVENTORY, 5)
 *  Notes   :
 ************************************************************************/
auto CLuaBaseEntity::delItemAt(const uint16 itemID, const int32 quantity, uint8 containerId, const uint8 slotId) -> bool
{
    auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity);
    if (!PChar)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    if (containerId >= MAX_CONTAINER_ID)
    {
        ShowWarning("Lua::delItemAt: Attempting to delete an item from an invalid slot. Defaulting to main inventory.");
        containerId = static_cast<uint8>(xi::Container::Inventory);
    }

    if (const auto* PItem = PChar->getStorage(static_cast<xi::Container>(containerId))->GetItem(slotId); PItem && PItem->getID() == itemID)
    {
        auto transaction = ItemClaimTransaction::start(PChar);
        if (!transaction || !transaction->take(static_cast<xi::Container>(containerId), slotId, quantity) || !transaction->commit())
        {
            ShowErrorFmt("CLuaBaseEntity::delItem: {} kept item in slot {}", PChar->getName(), slotId);
            return false;
        }

        PChar->pushPacket<GP_SERV_COMMAND_ITEM_SAME>(PChar);

        return true;
    }

    return false;
}

/************************************************************************
 *  Function: delContainerItems()
 *  Purpose : Deletes all items from a specific player's container
 *  Example : player:delContainerItems(xi.inv.INVENTORY)
 *  Notes   : Used in delinventory command
 ************************************************************************/

auto CLuaBaseEntity::delContainerItems(const sol::object& containerID) -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    uint8 location = containerID.get_type() == sol::type::number ? containerID.as<uint8>() : 0;

    if (location >= MAX_CONTAINER_ID)
    {
        ShowWarning("Attempting to delete items from an invalid container.");
        return false;
    }

    auto* PChar          = static_cast<CCharEntity*>(m_PBaseEntity);
    auto* PItemContainer = PChar->getStorage(static_cast<xi::Container>(location));

    if (!PItemContainer)
    {
        ShowWarning("Attempting to delete items from an invalid container.");
        return false;
    }

    uint8 containerSize = PItemContainer->GetSize();

    // ensure we unequip equipped items before deletion
    for (uint8 equipmentSlot = 0; equipmentSlot <= 15; equipmentSlot++)
    {
        auto eloc = PChar->equipLocation(equipmentSlot);
        if (eloc && static_cast<uint8>(eloc->Container) == location)
        {
            // UnequipItem doesn't consider SLOT_MAIN removing SLOT_SUB, so we say to Equip nothing in this equipment slot
            // this is the same thing that equipset_set packet does to remove a slot
            charutils::EquipItem(PChar, 0, equipmentSlot, xi::Container::Inventory);
        }
    }

    for (uint8 i = 1; i <= containerSize; ++i)
    {
        const auto* PItem = PItemContainer->GetItem(i);

        if (PItem != nullptr)
        {
            // one transaction per slot, so a slot that refuses to empty does not strand the rest
            auto transaction = ItemClaimTransaction::start(PChar);
            if (!transaction || !transaction->take(static_cast<xi::Container>(location), i, PItem->getQuantity()) || !transaction->commit())
            {
                ShowErrorFmt("CLuaBaseEntity::delContainerItems: {} kept item in slot {}", PChar->getName(), i);
            }
        }
    }

    PChar->pushPacket<GP_SERV_COMMAND_ITEM_SAME>(PChar);
    return true;
}

/************************************************************************
 *  Function: addUsedItem()
 *  Purpose : Add charged item with use timer already on full cooldown
 *  Example : player:addUsedItem(xi.item.WARP_CUDGEL)
 ************************************************************************/

auto CLuaBaseEntity::addUsedItem(uint16 itemID) -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    auto* PChar  = static_cast<CCharEntity*>(m_PBaseEntity);
    uint8 SlotID = ERROR_SLOTID;

    if (PChar->getStorage(xi::Container::Inventory)->GetFreeSlotsCount() != 0)
    {
        auto PItem = xi::items::spawn(itemID);
        if (PItem == nullptr)
        {
            ShowWarning("AddItem: Item <%i> is not found in a database", itemID);
        }
        else if (!PItem->isSubType(ITEM_CHARGED))
        {
            ShowWarning("addUsedItem: tried to setLastUseTime but itemID <%i> is not type ITEM_CHARGED", itemID);
        }
        else
        {
            auto* PUsable = static_cast<CItemUsable*>(PItem.get());
            PUsable->setQuantity(1);
            PUsable->setLastUseTime(timer::now());

            auto transaction = ItemClaimTransaction::start(PChar);
            if (transaction)
            {
                SlotID = transaction->give(xi::Container::Inventory, std::move(PItem)).value_or(ERROR_SLOTID);
                if (SlotID != ERROR_SLOTID && !transaction->commit())
                {
                    SlotID = ERROR_SLOTID;
                }
            }
        }
    }

    return SlotID != ERROR_SLOTID;
}

/************************************************************************
 *  Function: getWornUses()
 *  Purpose : Gets the worn state on an item
 *  Example : if player:getWornUses(trade:getItemId()) > 0 then
 *  Notes   : Used mainly for Testimonies and BCNM orbs
 ************************************************************************/

auto CLuaBaseEntity::getWornUses(const uint16 itemID) const -> uint8
{
    const auto* PChar  = static_cast<CCharEntity*>(m_PBaseEntity);
    const uint8 slotID = PChar->getStorage(xi::Container::Inventory)->SearchItem(itemID);
    if (slotID != ERROR_SLOTID)
    {
        CItem* PItem = PChar->getStorage(xi::Container::Inventory)->GetItem(slotID);
        if (PItem != nullptr)
        {
            return PItem->exdata<Exdata::WornItem>().UseCount;
        }
    }

    return 0;
}

/************************************************************************
 *  Function: incrementItemWear()
 *  Purpose : Increments an item's worn state and returns it
 *  Example : player:incrementItemWear(itemID)
 *  Notes   : Prevent Orbs and Testimonies from being used again
 ************************************************************************/

auto CLuaBaseEntity::incrementItemWear(const uint16 itemID) const -> uint8
{
    const auto* PChar  = static_cast<CCharEntity*>(m_PBaseEntity);
    const uint8 slotID = PChar->getStorage(xi::Container::Inventory)->SearchItem(itemID);
    if (slotID != ERROR_SLOTID)
    {
        CItem* PItem = PChar->getStorage(xi::Container::Inventory)->GetItem(slotID);
        if (PItem == nullptr)
        {
            return 0;
        }

        auto& useCount = PItem->exdata<Exdata::WornItem>().UseCount;
        useCount       = std::min<uint8>(useCount + 1, UINT8_MAX);
        PItem->setDirty(true);

        return useCount;
    }

    return 0;
}

/************************************************************************
 *  Function: addTempItem()
 *  Purpose : Add a temporary item to the player
 *  Example : player:addTempItem(5399) -- Azouph Fireflies
 *  Notes   : Used almost exclusively for instances
 ************************************************************************/

auto CLuaBaseEntity::addTempItem(uint16 itemID, const sol::object& arg1) -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    uint32 quantity = (arg1 != sol::lua_nil) ? arg1.as<uint32>() : 1;
    uint8  SlotID   = ERROR_SLOTID;

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    if (PChar->getStorage(xi::Container::TempItems)->GetFreeSlotsCount() != 0 && quantity != 0)
    {
        auto PItem = xi::items::spawn(itemID);
        if (PItem == nullptr)
        {
            ShowWarning("AddItem: Item <%i> is not found in a database", itemID);
        }
        else
        {
            PItem->setQuantity(quantity);

            auto transaction = ItemClaimTransaction::start(PChar);
            if (transaction)
            {
                SlotID = transaction->give(xi::Container::TempItems, std::move(PItem)).value_or(ERROR_SLOTID);
                if (SlotID != ERROR_SLOTID && !transaction->commit())
                {
                    SlotID = ERROR_SLOTID;
                }
            }
        }
    }

    return SlotID != ERROR_SLOTID;
}

/************************************************************************
 *  Function: findItem()
 *  Purpose : Like hasItem, but returns the item object (nil if not found)
 *  Example : local item = player:findItem(426) -- Orchestrion
 *  Notes   :
 ************************************************************************/
auto CLuaBaseEntity::findItem(uint16 itemID, const sol::object& location) -> CItem*
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        return nullptr;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    // Look in a specific container
    if (location != sol::lua_nil)
    {
        uint8 locationID = static_cast<uint8>(xi::Container::Inventory);

        locationID = location.as<uint8>();
        locationID = (locationID < MAX_CONTAINER_ID ? locationID : static_cast<uint8>(xi::Container::Inventory));

        if (auto slot = PChar->getStorage(static_cast<xi::Container>(locationID))->SearchItem(itemID); slot != ERROR_SLOTID)
        {
            return PChar->getStorage(static_cast<xi::Container>(locationID))->GetItem(slot);
        }
    }
    else // Look in all containers
    {
        for (uint8 i = 0; i < MAX_CONTAINER_ID; ++i)
        {
            if (auto slot = PChar->getStorage(static_cast<xi::Container>(i))->SearchItem(itemID); slot != ERROR_SLOTID)
            {
                auto* item = PChar->getStorage(static_cast<xi::Container>(i))->GetItem(slot);
                if (item && item->getID() == itemID)
                {
                    return item;
                }
            }
        }
    }

    // Didn't find any matches
    return nullptr;
}

/************************************************************************
 *  Function: findItems()
 *  Purpose : Like findItem, but returns all matching item objects (empty if none found)
 *  Example : local items = player:findItems(xi.item.GLOWING_LAMP)
 *  Notes   :
 ************************************************************************/
auto CLuaBaseEntity::findItems(uint16 itemID, const sol::object& location) -> sol::table
{
    auto  table = lua.create_table();
    auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity);

    if (!PChar)
    {
        return table;
    }

    // Look in a specific container
    if (location != sol::lua_nil)
    {
        uint8 locationID = static_cast<uint8>(xi::Container::Inventory);

        locationID = location.as<uint8>();
        locationID = (locationID < MAX_CONTAINER_ID ? locationID : static_cast<uint8>(xi::Container::Inventory));

        if (const auto slots = PChar->getStorage(static_cast<xi::Container>(locationID))->SearchItems(itemID); !slots.empty())
        {
            for (const auto slot : slots)
            {
                if (auto* item = PChar->getStorage(static_cast<xi::Container>(locationID))->GetItem(slot))
                {
                    table.add(item);
                }
            }
        }
    }
    else // Look in all containers
    {
        for (uint8 i = 0; i < MAX_CONTAINER_ID; ++i)
        {
            if (auto slots = PChar->getStorage(static_cast<xi::Container>(i))->SearchItems(itemID); !slots.empty())
            {
                for (const auto slot : slots)
                {
                    if (auto* item = PChar->getStorage(static_cast<xi::Container>(i))->GetItem(slot))
                    {
                        table.add(item);
                    }
                }
            }
        }
    }

    return table;
}

/************************************************************************
 *  Function: getItems()
 *  Purpose : Returns all items in a given container
 *  Example : local items = player:getItems(xi.inv.INVENTORY)
 *  Notes   : Note: Defaults to inventory if no location is specified
 ************************************************************************/
auto CLuaBaseEntity::getItems(const sol::object& location) -> sol::table
{
    auto  table = lua.create_table();
    auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity);

    if (!PChar)
    {
        return table;
    }

    uint8 locationId = static_cast<uint8>(xi::Container::Inventory);
    if (location != sol::lua_nil && location.get_type() == sol::type::number)
    {
        locationId = location.as<uint8>();
        locationId = (locationId < MAX_CONTAINER_ID ? locationId : static_cast<uint8>(xi::Container::Inventory));
    }

    auto* PContainer = PChar->getStorage(static_cast<xi::Container>(locationId));
    PContainer->ForEachItem(
        [&](CItem* PItem)
        {
            table.add(PItem);
        });

    return table;
}

/************************************************************************
 *  Function: createShop()
 *  Purpose : Create a temporary shop for display to a player
 *  Example : player:createShop(Size, Nation);
 *  Notes   : Used solely in scripts/globals/shop.lua
 ************************************************************************/

void CLuaBaseEntity::createShop(uint8 size, const sol::object& arg1)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    PChar->Container->Clean();
    PChar->Container->setSize(size + 1);

    // Apply the vendor ID to the actual shop container not the tempoary one
    const auto* PVendor = [&]()
    {
        if (PChar->isInEvent())
        {
            return PChar->currentEvent->targetEntity;
        }

        return PChar->eventPreparation->targetEntity;
    }();
    PChar->Container->setShopVendorId(PVendor ? PVendor->id : 0);

    if (arg1 != sol::lua_nil && arg1.is<double>())
    {
        PChar->Container->setType(arg1.as<uint8>());
        PChar->Container->setShopFameArea(arg1.as<uint8>());
    }
}

/************************************************************************
 *  Function: addShopItem()
 *  Purpose : Adds an item and established price to an existing shop
 *          : Optionally accepts a job/level or guild/rank requirement
 *  Example : addShopItem(512, 8000)                                                                   -- Regular item
 *          : addShopItem(512, 8000, { job   = xi.job.PUP,          level = 80 })                      -- Job-locked item
 *          : addShopItem(512, 8000, { guild = xi.skill.CLOTHCRAFT, rank  = xi.craftRank.JOURNEYMAN }) -- Guild-rank locked item
 *  Notes   : Use with createShop() - 16 Max Items in Shop
 ************************************************************************/

void CLuaBaseEntity::addShopItem(const uint16 itemID, const double rawPrice, sol::optional<sol::table> requirements) const
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    const auto*  PChar  = static_cast<CCharEntity*>(m_PBaseEntity);
    const uint8  slotID = PChar->Container->getItemsCount();
    const uint32 price  = static_cast<uint32>(rawPrice);

    PChar->Container->setItem(slotID, itemID, 0, price);

    // Players can add items to the shop container during shop interaction,
    // so track the shop's number of items separately from the container's size.
    PChar->Container->setExSize(PChar->Container->getExSize() + 1);

    if (requirements)
    {
        if (auto job = requirements->get<sol::optional<uint8>>("job"))
        {
            // Job-locked: player cannot purchase unless they have the given job at the specified level.
            const auto level = std::clamp<uint8>(requirements->get_or<uint8>("level", 1), 1, 99);
            PChar->Container->setRestriction(slotID, JobRestriction{ *job, level });
        }
        else if (auto guild = requirements->get<sol::optional<uint8>>("guild"))
        {
            // Guild-locked: player cannot purchase unless they have the given guild rank.
            const auto rank = requirements->get_or<uint16>("rank", 0);
            PChar->Container->setRestriction(slotID, GuildRestriction{ *guild, rank });
        }
    }
}

/************************************************************************
 *  Function: getCurrentGPItem()
 *  Purpose : Returns the current Guild Point Item needed
 *  Example : player:getCurrentGPItem(guildID)
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getCurrentGPItem(const uint8 guildId) const -> std::tuple<uint16, uint16>
{
    if (auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        const CGuild* PGuild           = guildutils::GetGuild(guildId);
        auto [itemId, remainingPoints] = PGuild->getDailyGPItem(PChar);

        return { itemId, remainingPoints };
    }

    ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
    return { 0, 0 };
}

/************************************************************************
 *  Function: breakLinkshell()
 *  Purpose : Breaks linkshell and all pearls/sacks
 *  Example : player:breakLinkshell(LSname)
 *  Notes   : Used by GMs to break a linkshell
 ************************************************************************/

auto CLuaBaseEntity::breakLinkshell(const std::string& lsname) -> bool
{
    bool found = false;

    const auto rset = db::preparedStmt("SELECT broken, linkshellid FROM linkshells WHERE name = ?", lsname);
    if (rset && rset->rowsCount() && rset->next())
    {
        uint8 broken = rset->get<uint8>("broken");

        if (broken)
        {
            return true;
        }

        uint32      lsid       = rset->get<uint32>("linkshellid");
        CLinkshell* PLinkshell = linkshell::GetLinkshell(lsid);

        if (!PLinkshell)
        {
            PLinkshell = linkshell::LoadLinkshell(lsid);
        }

        PLinkshell->BreakLinkshell();
        linkshell::UnloadLinkshell(lsid);
        found = true;
    }

    return found;
}

/************************************************************************
 *  Function: addLinkpearl()
 *  Purpose : Adds a linkpearl (pearlsack for GMs) to inventory, optionally equips to slot 2
 *  Example : player:addLinkpearl("NewPlayers", true)
 ************************************************************************/

auto CLuaBaseEntity::addLinkpearl(const std::string& lsname, bool equip) -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    CCharEntity* PChar  = static_cast<CCharEntity*>(m_PBaseEntity);
    auto         PItem  = xi::items::spawn(PChar->m_GMlevel > 0 ? 514 : 515);
    LSTYPE       lstype = PChar->m_GMlevel > 0 ? LSTYPE_PEARLSACK : LSTYPE_LINKPEARL;
    if (PItem == nullptr)
    {
        return false;
    }
    auto* PItemLinkPearl = static_cast<CItemLinkshell*>(PItem.get());

    const auto rset = db::preparedStmt("SELECT linkshellid, color FROM linkshells WHERE name = ? AND broken = 0", lsname);
    if (!rset || !rset->rowsCount() || !rset->next())
    {
        return false;
    }

    PItemLinkPearl->setSignature(lsname);
    PItemLinkPearl->SetLSID(rset->get<uint32>("linkshellid"));
    PItemLinkPearl->SetLSColor(rset->get<uint16>("color"));
    PItemLinkPearl->SetLSType(lstype);
    PItemLinkPearl->setQuantity(1);

    auto transaction = ItemClaimTransaction::start(PChar);
    if (!transaction)
    {
        return false;
    }

    const uint8 slotID = transaction->give(xi::Container::Inventory, std::move(PItem)).value_or(ERROR_SLOTID);
    if (slotID == ERROR_SLOTID || !transaction->commit())
    {
        return false;
    }

    if (equip)
    {
        auto* PInserted = static_cast<CItemLinkshell*>(PChar->getStorage(xi::Container::Inventory)->GetItem(slotID));
        linkshell::AddOnlineMember(PChar, PInserted, 2);
        if (!PChar->bindEquip(SLOT_LINK2, PInserted))
        {
            linkshell::DelOnlineMember(PChar, PInserted);
            return false;
        }

        PChar->pushPacket<GP_SERV_COMMAND_ITEM_LIST>(PInserted, ItemLockFlg::Linkshell);
        charutils::SaveCharEquip(PChar);
        PChar->pushPacket<GP_SERV_COMMAND_GROUP_COMLINK>(PChar, PInserted->GetLSID());
        PChar->pushPacket<GP_SERV_COMMAND_ITEM_ATTR>(PInserted, xi::Container::Inventory, PInserted->getSlotID());
        PChar->pushPacket<GP_SERV_COMMAND_ITEM_SAME>(PChar);
        charutils::LoadInventory(PChar);
    }
    return true;
}

/************************************************************************
 *  Function: getContainerSize()
 *  Purpose : Returns the size of an item container
 *  Example : player:getContainerSize(xi.inv.INVENTORY)
 ************************************************************************/

auto CLuaBaseEntity::getContainerSize(uint8 locationID) -> uint8
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    const auto* PStorage = PChar->getStorage(static_cast<xi::Container>(locationID));
    return PStorage ? PStorage->GetSize() : 0;
}

/************************************************************************
 *  Function: changeContainerSize()
 *  Purpose : Upgrades the capacity of a container
 *  Example : player:changeContainerSize(container, newSize)
 *  Notes   : Used primarily for Gobbie Bag quests
 ************************************************************************/

void CLuaBaseEntity::changeContainerSize(uint8 locationID, int8 newSize)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    if (locationID < MAX_CONTAINER_ID)
    {
        auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

        PChar->getStorage(static_cast<xi::Container>(locationID))->AddBuff(newSize);
        PChar->pushPacket<GP_SERV_COMMAND_ITEM_MAX>(PChar);
        charutils::SaveCharInventoryCapacity(PChar);
    }
    else
    {
        ShowError("CLuaBaseEntity::changeContainerSize: bad container id (%u)", locationID);
    }
}

/************************************************************************
 *  Function: getFreeSlotsCount()
 *  Purpose : Returns the amount of free slots in a container
 *  Example : if player:getFreeSlotsCount() == 0 then
 *  Notes   : Default slot is inventory; add value to specify containers
 ************************************************************************/

auto CLuaBaseEntity::getFreeSlotsCount(const sol::object& locID) -> uint8
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    const auto locationID = (locID != sol::lua_nil) ? locID.as<xi::Container>() : xi::Container::Inventory;

    const auto* PStorage = static_cast<CCharEntity*>(m_PBaseEntity)->getStorage(locationID);
    return PStorage ? PStorage->GetFreeSlotsCount() : 0;
}

/************************************************************************
 *  Function: confirmTrade()
 *  Purpose : Completes a trade and takes ONLY confirmed items
 *  Example : player:confirmTrade()
 *  Notes   : Must use trade:confirmItem(slotID) first
 ************************************************************************/

auto CLuaBaseEntity::confirmTrade() const -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    auto* transaction = PChar->activeTransaction<NpcTradeTransaction>();
    if (!transaction)
    {
        ShowWarningFmt("CLuaBaseEntity::confirmTrade: {} has no trade to confirm", PChar->getName());
        return false;
    }

    const bool tookEverything = transaction->consumeConfirmed();
    if (!tookEverything)
    {
        ShowErrorFmt("CLuaBaseEntity::confirmTrade: {} kept the confirmed items", PChar->getName());
    }

    PChar->removeTransaction(transaction);
    PChar->TradeContainer->Clean();
    PChar->pushPacket<GP_SERV_COMMAND_ITEM_SAME>(PChar);

    return tookEverything;
}

/************************************************************************
 *  Function: tradeComplete()
 *  Purpose : Completes trade and removes all items in trade container
 *  Example : player:tradeComplete()
 ************************************************************************/

auto CLuaBaseEntity::tradeComplete() const -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    auto* transaction = PChar->activeTransaction<NpcTradeTransaction>();
    if (!transaction)
    {
        ShowWarningFmt("CLuaBaseEntity::tradeComplete: {} has no trade to complete", PChar->getName());
        return false;
    }

    const bool tookEverything = transaction->consumeAll();
    if (!tookEverything)
    {
        ShowErrorFmt("CLuaBaseEntity::tradeComplete: {} kept the traded items", PChar->getName());
    }

    PChar->removeTransaction(transaction);
    PChar->TradeContainer->Clean();
    PChar->pushPacket<GP_SERV_COMMAND_ITEM_SAME>(PChar);

    return tookEverything;
}

auto CLuaBaseEntity::getTrade() -> CLuaTradeContainer
{
    auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity);
    if (!PChar)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return CLuaTradeContainer(nullptr, nullptr);
    }

    return CLuaTradeContainer(PChar->TradeContainer, PChar);
}

/************************************************************************
 *  Function: canEquipItem()
 *  Purpose : Returns true if a player can equip the item
 *  Example : if player:canEquipItem(17652) then
 *  Notes   : CItemEquipment* is a pointer to weapons or armor
 ************************************************************************/

auto CLuaBaseEntity::canEquipItem(uint16 itemID, const sol::object& chkLevel) -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Attempt to check equippable item with non-player (%s).", m_PBaseEntity->getName());
        return false;
    }

    if (itemID > MAX_ITEMID)
    {
        ShowWarning("ItemID exceeds MAX_ITEMID (%d).", itemID);
    }

    bool checkLevel = (chkLevel != sol::lua_nil) ? chkLevel.as<bool>() : false;

    auto* PItem = xi::items::lookup<CItemEquipment>(itemID);
    auto* PChar = static_cast<CBattleEntity*>(m_PBaseEntity);

    if (PItem == nullptr)
    {
        ShowError("PItem was null, itemID = %d.", itemID);
        return false;
    }

    if (!PItem->isType(ITEM_EQUIPMENT))
    {
        return false;
    }

    if (!(PItem->getJobs() & (1 << (static_cast<uint8>(PChar->GetMJob()) - 1))))
    {
        return false;
    }
    if (!PItem->isEquippableByRace(PChar->look.race))
    {
        return false;
    }
    if (checkLevel && (PItem->getReqLvl() > PChar->GetMLevel()))
    {
        return false;
    }

    return true;
}

/************************************************************************
 *  Function: equipItem()
 *  Purpose : Equips an item on the player
 *  Example : equipItem(itemID, optional container ID, optional equip slot)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::equipItem(const uint16 itemID, const sol::object& container, const sol::object& equipSlot) const
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto*      PChar       = static_cast<CCharEntity*>(m_PBaseEntity);
    const auto containerID = container.is<uint8>() ? static_cast<xi::Container>(container.as<uint8>()) : xi::Container::Inventory;

    if (!PChar->getStorage(containerID))
    {
        // getStorage logs for invalid, so just bail out here
        return;
    }

    const uint8 slotId = PChar->getStorage(containerID)->SearchItem(itemID);
    if (slotId != ERROR_SLOTID)
    {
        if (const auto* PItem = dynamic_cast<CItemEquipment*>(PChar->getStorage(containerID)->GetItem(slotId)))
        {
            charutils::EquipItem(PChar, slotId, equipSlot.is<uint8>() ? equipSlot.as<uint8>() : PItem->getSlotType(), containerID);
        }
    }
}

/************************************************************************
 *  Function: unequipItem()
 *  Purpose : Unequips an item from player based on slot id
 *  Example : player:unequipItem(4) -- Head
 *  Notes   : Range 0 - 15
 ************************************************************************/

void CLuaBaseEntity::unequipItem(uint8 slotID)
{
    if (m_PBaseEntity->objtype == TYPE_PC)
    {
        auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
        charutils::UnequipItem(PChar, slotID);
    }
}

/************************************************************************
 *  Function: setEquipBlock()
 *  Purpose : Blocks player from equipping gear
 *  Example : target:setEquipBlock(effect:getPower())
 *  Notes   : Used exclusively for Encumbrance
 ************************************************************************/

void CLuaBaseEntity::setEquipBlock(uint16 equipBlock)
{
    if (m_PBaseEntity->objtype == TYPE_PC)
    {
        auto* PChar         = static_cast<CCharEntity*>(m_PBaseEntity);
        PChar->m_EquipBlock = equipBlock;
        PChar->pushPacket<GP_SERV_COMMAND_JOB_INFO>(PChar);
    }
}

/************************************************************************
 *  Function: lockEquipSlot()
 *  Purpose : Used to keep players from equipment certain equipment?
 *  Example : player:lockEquipSlot(xi.slot.MAIN)
 *  Notes   : Currently not implemented in any file, imagine this is for Salvage
 ************************************************************************/

void CLuaBaseEntity::lockEquipSlot(uint8 slot)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    if (slot > 15)
    {
        ShowWarning("Invalid slot passed to function.");
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    charutils::EquipItem(PChar, 0, slot, xi::Container::Inventory);

    PChar->m_EquipBlock |= 1 << slot;
    PChar->pushPacket<GP_SERV_COMMAND_GRAP_LIST>(PChar);
    PChar->pushPacket<GP_SERV_COMMAND_EQUIP_LIST>(0, static_cast<SLOTTYPE>(slot), xi::Container::Inventory);
    PChar->pushPacket<GP_SERV_COMMAND_JOB_INFO>(PChar);
    PChar->updatemask |= UPDATE_LOOK;
}

/************************************************************************
 *  Function: unlockEquipSlot()
 *  Purpose : Allows player to equip items in that slot again
 *  Example : player:unlockEquipSlot(xi.slot.MAIN)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::unlockEquipSlot(uint8 slot)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    if (slot > 15)
    {
        ShowWarning("Invalid slot passed to function.");
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    PChar->m_EquipBlock &= ~(1 << slot);
    PChar->pushPacket<GP_SERV_COMMAND_JOB_INFO>(PChar);
}

/************************************************************************
 *  Function: hasSlotEquipped()
 *  Purpose : Returns true if a player has an item equipped in the slot
 *  Example : if player:hasSlotEquipped(xi.slot.RING1) then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::hasSlotEquipped(uint8 slot) -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Attempt to check item slot for a non-player (%s).", m_PBaseEntity->getName());
        return false;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    return charutils::hasSlotEquipped(PChar, slot);
}

/************************************************************************
 *  Function: getShieldSize()
 *  Purpose : Return the shield size of the equipped shield
 *  Example : player:getShieldSize()
 *  Notes   : Returns 0 if player does not have shield equipped
 ************************************************************************/

auto CLuaBaseEntity::getShieldSize() -> int8
{
    int8 shieldSize = 0;

    switch (m_PBaseEntity->objtype)
    {
        case TYPE_PC:
        {
            return static_cast<CCharEntity*>(m_PBaseEntity)->getShieldSize();
        }
        case TYPE_TRUST:
        {
            return static_cast<CTrustEntity*>(m_PBaseEntity)->shieldSize();
        }
        default:
        {
            ShowWarning("Entity is not a Player or Trust (%s).", m_PBaseEntity->getName());
            shieldSize = 0;
        }
    }

    return shieldSize;
}

/************************************************************************
 *  Function: getShieldDefense()
 *  Purpose : Return the defense of the equipped shield
 *  Example : player:getShieldDefense()
 *  Notes   : Returns 0 if player does not have shield equipped
 ************************************************************************/

auto CLuaBaseEntity::getShieldDefense() -> int16
{
    if (m_PBaseEntity->objtype == TYPE_PC)
    {
        return static_cast<CCharEntity*>(m_PBaseEntity)->getShieldDefense();
    }
    else
    {
        ShowWarning("Entity is not a Player: (%s).", m_PBaseEntity->getName());
    }

    return 0;
}

/************************************************************************
 *  Function: addGearSetMod()
 *  Purpose : Need to research functionality more to provide description
 *  Example : player:addGearSetMod(setId, modId, modValue)
 *  Notes   : Used exclusively in scripts/globals/gear_sets.lua
 ************************************************************************/

void CLuaBaseEntity::addGearSetMod(uint8 setId, xi::Mod modId, uint16 modValue)
{
    CCharEntity* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity);

    if (!PChar)
    {
        ShowWarning("CLuaBaseEntity::addGearSetMod() - m_pBaseEntity is not of type Char.");
        return;
    }

    GearSetMod_t gearSetMod = {};
    gearSetMod.setId        = setId;
    gearSetMod.modId        = modId;
    gearSetMod.modValue     = modValue;

    PChar->m_GearSetMods.emplace_back(gearSetMod);
    PChar->addModifier(gearSetMod.modId, gearSetMod.modValue);
}

/************************************************************************
 *  Function: clearGearSetMods()
 *  Purpose : Clears all mods the player has from gear sets
 *  Example : player:clearGearSetMods()
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::clearGearSetMods()
{
    if (auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        for (std::size_t i = 0; i < PChar->m_GearSetMods.size(); ++i)
        {
            GearSetMod_t gearSetMod = PChar->m_GearSetMods.at(i);
            PChar->delModifier(gearSetMod.modId, gearSetMod.modValue);
        }
        PChar->m_GearSetMods.clear();
    }
}

/************************************************************************
 *  Function: getStorageItem()
 *  Purpose : Returns object data for an item in a container
 *  Example : player:getStorageItem(0, 0, xi.slot.RANGED)
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getStorageItem(uint8 container, uint8 slotID, uint8 equipID) -> CItem*
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("%s is trying to access their inventory, but is not TYPE_PC, so doesn't have one!", m_PBaseEntity->getName());
        return nullptr;
    }

    CCharEntity* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    CItem* PItem = nullptr;

    if (equipID == 255)
    {
        if (auto* PStorage = PChar->getStorage(static_cast<xi::Container>(container)))
        {
            PItem = PStorage->GetItem(slotID);
        }
    }
    else if (equipID >= SLOT_LINK1)
    {
        PItem = PChar->getLinkshell(static_cast<SLOTTYPE>(equipID));
    }
    else
    {
        PItem = PChar->getEquip(static_cast<SLOTTYPE>(equipID));
    }

    return PItem;
}

/************************************************************************
 *  Function: storeWithPorterMoogle()
 *  Purpose : Stores an item with a Porter Moogle
 *  Example : local result = player:storeWithPorterMoogle(slipId, extra, storableItemIds)
 *  Notes   : Sets an 'extra' value so item doesn't appear in inventory
 ************************************************************************/

auto CLuaBaseEntity::storeWithPorterMoogle(uint16 slipId, const sol::table& extraTable, const sol::table& storableItemIdsTable) -> uint8
{
    // an unknown slip leaves the gear alone and plays no cutscene
    constexpr uint8 storeFailed = 3;

    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("CLuaBaseEntity::storeWithPorterMoogle() - Non_PC passed to function.");
        return storeFailed;
    }

    auto* PChar      = static_cast<CCharEntity*>(m_PBaseEntity);
    auto  slipSlotId = PChar->getStorage(xi::Container::Inventory)->SearchItem(slipId);

    if (slipSlotId == 255)
    {
        return storeFailed;
    }

    auto* slip = PChar->getStorage(xi::Container::Inventory)->GetItem(slipSlotId);

    if (slip == nullptr)
    {
        ShowError("Slip Item was null.");
        return storeFailed;
    }

    // the gear is in the trade window, so it is consumed through the trade transaction
    auto* transaction = PChar->activeTransaction<NpcTradeTransaction>();
    if (!transaction)
    {
        ShowErrorFmt("CLuaBaseEntity::storeWithPorterMoogle: {} has no trade to take the gear from", PChar->getName());
        return storeFailed;
    }

    const auto extraVec        = extraTable.as<std::vector<uint8>>();
    const auto storableItemIds = storableItemIdsTable.as<std::vector<uint16>>();

    // confirm every piece before writing the slip, so it never records gear that was not taken
    for (size_t i = 0; i < extraVec.size() && i < CItem::extra_size; ++i)
    {
        if ((slip->m_extra[i] & extraVec[i]) != 0)
        {
            return extraVec[i];
        }
    }

    for (const auto itemId : storableItemIds)
    {
        if (itemId == 0)
        {
            continue;
        }

        // TODO: Items need to be checked for an in-progress magian trial before storing.
        if (!transaction->confirmById(itemId, 1))
        {
            ShowErrorFmt("CLuaBaseEntity::storeWithPorterMoogle: {} did not offer item {} for the slip", PChar->getName(), itemId);
            return storeFailed;
        }
    }

    // the gear rows and the slip that records them commit together, so a failed slip write takes the removals with it
    uint8      slipExtra[CItem::extra_size]{};
    const bool stored = db::transaction(
        [&]()
        {
            if (!transaction->consumeConfirmed())
            {
                throw std::runtime_error(fmt::format("storeWithPorterMoogle: {} kept the gear the slip was to record", PChar->getName()));
            }

            std::memcpy(slipExtra, slip->m_extra, CItem::extra_size);

            for (size_t i = 0; i < extraVec.size() && i < CItem::extra_size; ++i)
            {
                slipExtra[i] |= extraVec[i];
            }

            constexpr auto query = db::Query(
                "UPDATE char_inventory "
                "SET extra = ? "
                "WHERE charid = ? AND location = ? AND slot = ? "
                "LIMIT 1");

            if (!db::preparedStmt(query, slipExtra, PChar->id, slip->getLocationID(), slip->getSlotID()))
            {
                throw std::runtime_error(fmt::format("storeWithPorterMoogle: {} could not record the gear on the slip", PChar->getName()));
            }
        });

    PChar->removeTransaction(transaction);
    PChar->TradeContainer->Clean();

    if (!stored)
    {
        return storeFailed;
    }

    std::memcpy(slip->m_extra, slipExtra, CItem::extra_size);

    return 0;
}

/************************************************************************
 *  Function: getRetrievableItemsForSlip()
 *  Purpose : Returns listing of 'stored' items as Lua table
 *  Example : local extra = player:getRetrievableItemsForSlip(slipId)
 *  Notes   : See scripts/globals/porter_moogle.lua
 ************************************************************************/

auto CLuaBaseEntity::getRetrievableItemsForSlip(const uint16 slipId) const -> sol::table
{
    if (const auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        const auto slipSlotId = PChar->getStorage(xi::Container::Inventory)->SearchItem(slipId);

        if (slipSlotId == ERROR_SLOTID)
        {
            return {};
        }

        auto* slip = PChar->getStorage(xi::Container::Inventory)->GetItem(slipSlotId);

        if (slip == nullptr)
        {
            ShowError("Slip item was null.");
            return {};
        }

        sol::table table = lua.create_table();
        for (int i = 0; i < CItem::extra_size; i++)
        {
            table.add(slip->m_extra[i]);
        }

        return table;
    }

    ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
    return {};
}

/************************************************************************
 *  Function: retrieveItemFromSlip()
 *  Purpose : Retrieves an item stored with Porter Moogle
 *  Example : player:retrieveItemFromSlip(slipId, retrievedItemId, extraId, bitmask)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::retrieveItemFromSlip(uint16 slipId, uint16 itemId, uint16 extraId, uint8 extraData)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar      = static_cast<CCharEntity*>(m_PBaseEntity);
    auto  slipSlotId = PChar->getStorage(xi::Container::Inventory)->SearchItem(slipId);

    if (slipSlotId == 255)
    {
        return;
    }

    auto* slip = PChar->getStorage(xi::Container::Inventory)->GetItem(slipSlotId);

    if (slip == nullptr)
    {
        ShowError("Slip item was null.");
        return;
    }

    auto item = xi::items::spawn(itemId);
    if (!item)
    {
        ShowError("Failed to get item from item ID");
        return;
    }

    item->setQuantity(1);

    auto transaction = ItemClaimTransaction::start(PChar);
    if (!transaction || !transaction->give(xi::Container::Inventory, std::move(item)))
    {
        ShowErrorFmt("retrieveItemFromSlip: {} could not receive item {}, leaving it on the slip", PChar->getName(), itemId);
        return;
    }

    // cleared only after the item lands, so a full inventory does not lose it
    slip->m_extra[extraId] &= extraData;

    constexpr auto query = db::Query(
        "UPDATE char_inventory "
        "SET extra = ? "
        "WHERE charid = ? AND location = ? AND slot = ? "
        "LIMIT 1");

    db::preparedStmt(query, slip->m_extra, PChar->id, slip->getLocationID(), slip->getSlotID());

    (void)transaction->commit();
}

/************************************************************************
 *  Function: getRace()
 *  Purpose : Returns the integer value of the race of the character
 *  Example : player:getRace()
 ************************************************************************/

auto CLuaBaseEntity::getRace() -> uint8
{
    if (const auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        return PChar->look.race;
    }

    ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
    return 0;
}

/************************************************************************
 *  Function: getFace()
 *  Purpose : Returns the integer value of the face of a character
 *  Example : player:getFace()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getFace() -> uint8
{
    if (const auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        return PChar->look.face;
    }

    ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
    return 0;
}

/************************************************************************
 *  Function: getGender()
 *  Purpose : Returns the integer value of the gender of the character
 *  Female: 0, Male: 1
 *  Example : player:getGender()
 ************************************************************************/

auto CLuaBaseEntity::getGender() -> uint8
{
    if (auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        return PChar->GetGender();
    }

    ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
    return 0;
}

/************************************************************************
 *  Function: getSize()
 *  Purpose : Returns the integer value of the size of the character
 *  Small: 0, Medium: 1, Large: 2
 *  Example : player:getSize()
 ************************************************************************/

auto CLuaBaseEntity::getSize() -> uint8
{
    if (const auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        return PChar->look.size;
    }

    ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
    return 0;
}

/************************************************************************
 *  Function: raceChange()
 *  Purpose : Updates a character race, face and size.
 *  Example : player:raceChange(xi.race.HUME_F, 1, 0)
 *  Note    : Will force-zone the character after the change.
 ************************************************************************/

auto CLuaBaseEntity::raceChange(const CharRace newRace, const CharFace newFace, const CharSize newSize) -> bool
{
    if (auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        return charutils::raceChange(PChar, newRace, newFace, newSize);
    }

    ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
    return false;
}

/************************************************************************
 *  Function: getName()
 *  Purpose : Returns the string name of the character
 *  Example : player:getName()
 ************************************************************************/

auto CLuaBaseEntity::getName() -> std::string
{
    return m_PBaseEntity->name;
}

/************************************************************************
 *  Function: getPacketName()
 *  Purpose : Returns the string packet name of the character
 *  Example : mob:getPacketName()
 ************************************************************************/

auto CLuaBaseEntity::getPacketName() -> std::string
{
    return m_PBaseEntity->packetName;
}

/************************************************************************
 *  Function: renameEntity()
 *  Purpose : Overrides the visible name of the entity.
 *  Example : mob:renameEntity("NewName")
 *  Note    : This will set the packet name of the entity to a name of
 *          : your choosing.
 ************************************************************************/

void CLuaBaseEntity::renameEntity(const std::string& newName, const sol::object& arg2)
{
    if (m_PBaseEntity->objtype == TYPE_PC)
    {
        ShowWarning("Renaming player character entities isn't supported.");
        return;
    }

    auto oldName              = m_PBaseEntity->packetName.empty() ? "<empty>" : m_PBaseEntity->packetName;
    m_PBaseEntity->packetName = newName;
    m_PBaseEntity->updatemask |= UPDATE_NAME | UPDATE_HP;
    m_PBaseEntity->isRenamed = true;

    bool silent = arg2.get_type() == sol::type::boolean ? arg2.as<bool>() : false;
    if (!silent)
    {
        ShowInfo("Renaming %s: %s -> %s", m_PBaseEntity->name, oldName, newName);
    }
}

/************************************************************************
 *  Function: hideName()
 *  Purpose : Hides the name of the entity
 *  Example : mob:hideName()
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::hideName(bool isHidden)
{
    m_PBaseEntity->HideName(isHidden);
}

/************************************************************************
 *  Function: getModelId()
 *  Purpose : Returns the integer value of the entity's Model ID
 *  Example : mob:getModelId()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getModelId() -> uint16
{
    return m_PBaseEntity->GetModelId();
}

/************************************************************************
 *  Function: setModelId()
 *  Purpose : Updates the Model ID of the entity
 *  Example : mob:setModelId(1168)
 *  Notes   : Humanoid entities can be passed a slot to change the modelid of that equipment
 *              npc:setModelId(47, 5) -- Vermillion cloak
 ************************************************************************/

void CLuaBaseEntity::setModelId(uint16 modelId, const sol::object& slotObj)
{
    if (m_PBaseEntity->objtype == TYPE_PC || slotObj.is<uint8>())
    {
        SLOTTYPE slot = slotObj.is<uint8>() ? slotObj.as<SLOTTYPE>() : SLOT_MAIN;

        switch (slot)
        {
            case SLOT_MAIN:
                m_PBaseEntity->look.main = modelId;
                break;
            case SLOT_SUB:
                m_PBaseEntity->look.sub = modelId;
                break;
            case SLOT_RANGED:
                m_PBaseEntity->look.ranged = modelId;
                break;
            case SLOT_HEAD:
                m_PBaseEntity->look.head = modelId;
                break;
            case SLOT_BODY:
                m_PBaseEntity->look.body = modelId;
                break;
            case SLOT_HANDS:
                m_PBaseEntity->look.hands = modelId;
                break;
            case SLOT_LEGS:
                m_PBaseEntity->look.legs = modelId;
                break;
            case SLOT_FEET:
                m_PBaseEntity->look.feet = modelId;
                break;
            default:
                break;
        }

        if (m_PBaseEntity->objtype == TYPE_PC)
        {
            auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
            PChar->pushPacket<GP_SERV_COMMAND_GRAP_LIST>(PChar);
        }
    }
    else
    {
        m_PBaseEntity->SetModelId(modelId);
    }
    m_PBaseEntity->updatemask |= UPDATE_LOOK;
}

/************************************************************************
 *  Function: setLook()
 *  Purpose : Updates the look of an equipped NPC
 *  Example : npc:setLook({ race = xi.race.HUME_M, face = 1 })
 *  Note    : Only for equipped NPCs that dynamically change their race/face
 ************************************************************************/
void CLuaBaseEntity::setLook(const sol::table& look)
{
    if (auto* PNpc = dynamic_cast<CNpcEntity*>(m_PBaseEntity))
    {
        PNpc->look.size = MODEL_EQUIPPED;
        PNpc->look.face = look.get_or<uint32>("face", 0);
        PNpc->look.race = look.get_or<uint32>("race", 0);
        return;
    }

    ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
}

/************************************************************************
 *  Function: getEquipmentModelIds()
 *  Purpose : Returns the player's visible equipment model IDs
 *  Example : local equip = player:getEquipmentModelIds()
 *  Note    : Returns table with keys: head, body, hands, main, sub
 ************************************************************************/
auto CLuaBaseEntity::getEquipmentModelIds() -> sol::table
{
    auto table = lua.create_table();
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("getEquipmentModelIds: caller is not a player (%s).", m_PBaseEntity->getName());
        table["head"]  = 0;
        table["body"]  = 0;
        table["hands"] = 0;
        table["main"]  = 0;
        table["sub"]   = 0;
        return table;
    }
    auto* PChar    = static_cast<CCharEntity*>(m_PBaseEntity);
    table["head"]  = PChar->look.head;
    table["body"]  = PChar->look.body;
    table["hands"] = PChar->look.hands;
    table["main"]  = PChar->look.main;
    table["sub"]   = PChar->look.sub;
    return table;
}

/************************************************************************
 *  Function: getCostume()
 *  Purpose : Returns the PC's appearance
 *  Example : player:getCostume()
 ************************************************************************/

auto CLuaBaseEntity::getCostume() -> uint16
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    return PChar->m_Costume;
}

/************************************************************************
 *  Function: setCostume()
 *  Purpose : Updates the PC's appearance
 *  Example : player:setCostume( costumeId )
 ************************************************************************/

void CLuaBaseEntity::setCostume(uint16 costume)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    if (PChar->m_Costume != costume && PChar->status != xi::Status::Shutdown && PChar->status != xi::Status::Disappear)
    {
        PChar->m_Costume = costume;
        PChar->updatemask |= UPDATE_LOOK;
        PChar->pushPacket<CCharStatusPacket>(PChar);
    }
}

/************************************************************************
 *  Function: getCostume2()
 *  Purpose : Returns the PC's appearance
 *  Example : player:getCostume()
 ************************************************************************/

auto CLuaBaseEntity::getCostume2() -> uint16
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    return PChar->m_Costume2;
}

/************************************************************************
 *  Function: setCostume2()
 *  Purpose : Updates the PC's appearance
 *  Example : player:setCostume2( costumeId )
 ************************************************************************/

void CLuaBaseEntity::setCostume2(uint16 costume)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    if (PChar->m_Costume2 != costume && PChar->status != xi::Status::Shutdown && PChar->status != xi::Status::Disappear)
    {
        PChar->m_Costume2 = costume;
        PChar->updatemask |= UPDATE_LOOK;
        PChar->pushPacket<GP_SERV_COMMAND_GRAP_LIST>(PChar);
    }
}

/************************************************************************
 *  Function: getAnimation()
 *  Purpose : Returns the assigned default animation of an entity
 *  Example : GetNPCByID(ID.npc.TRAP_DOOR):getAnimation()
 ************************************************************************/

auto CLuaBaseEntity::getAnimation() -> xi::Animation
{
    return m_PBaseEntity->animation;
}

/************************************************************************
 *  Function: setAnimation()
 *  Purpose : Updates an animation for the entity
 *  Example : GetNPCByID(ID.npc.DOOR_OFFSET + 12):setAnimation(xi.anim.OPEN_DOOR)
 *  Notes   : Look at scripts/zones/VeLugannon_Palace/npcs/Monolith.lua
 ************************************************************************/

void CLuaBaseEntity::setAnimation(xi::Animation animation)
{
    if (m_PBaseEntity->animation != animation)
    {
        m_PBaseEntity->animation = animation;
        m_PBaseEntity->updatemask |= UPDATE_HP;
    }
}

/************************************************************************
 *  Function: getAnimationSub()
 *  Purpose : Returns animation sub for an entity
 *  Example :
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getAnimationSub() -> uint8
{
    return m_PBaseEntity->animationsub;
}

/************************************************************************
 *  Function: setAnimationSub()
 *  Purpose : Updates the animationsub for an entity and sends an update packet immediately if specified
 *  Example :
 *  Notes   : sendUpdate is true by default (false is the edge case.)
 ************************************************************************/

void CLuaBaseEntity::setAnimationSub(uint8 animationsub, const sol::object& sendUpdate)
{
    if (m_PBaseEntity->animationsub != animationsub)
    {
        bool sendPacket = (sendUpdate != sol::lua_nil) ? sendUpdate.as<bool>() : true;

        m_PBaseEntity->animationsub = animationsub;

        if (m_PBaseEntity->objtype == TYPE_PC)
        {
            auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
            if (sendPacket)
            {
                PChar->pushPacket<CCharStatusPacket>(PChar);
            }
        }
        else if (sendPacket && m_PBaseEntity->loc.zone)
        {
            m_PBaseEntity->loc.zone->UpdateEntityPacket(m_PBaseEntity, ENTITY_UPDATE, UPDATE_COMBAT);
        }
    }
}

void CLuaBaseEntity::setSpawnAnimation(xi::SpawnAnimation spawnAnimation)
{
    m_PBaseEntity->spawnAnimation = spawnAnimation;
}

/************************************************************************
 *  Function: getCallForHelpFlag()
 *  Purpose : Find out if CFH has been called on a mob.
 *  Example : mob:getCallForHelpFlag()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getCallForHelpFlag() const -> bool
{
    if (auto* PMob = dynamic_cast<CMobEntity*>(m_PBaseEntity))
    {
        return PMob->GetCallForHelpFlag();
    }
    ShowWarning("getCallForHelpFlag called on invalid entity.");
    return false;
}

/************************************************************************
 *  Function: setCallForHelpFlag(cfh)
 *  Purpose : Force-set the CFH flag on a mob.
 *  Example : mob:setCallForHelpFlag(true)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::setCallForHelpFlag(bool cfh)
{
    if (auto* PMob = dynamic_cast<CMobEntity*>(m_PBaseEntity))
    {
        PMob->SetCallForHelpFlag(cfh);
        return;
    }
    ShowWarning("setCallForHelpFlag called on invalid entity.");
}

/************************************************************************
 *  Function: getCallForHelpBlocked()
 *  Purpose : Find out if the CFH flag has been blocked for a mob.
 *  Example : mob:getCallForHelpBlocked()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getCallForHelpBlocked() const -> bool
{
    if (auto* PMob = dynamic_cast<CMobEntity*>(m_PBaseEntity))
    {
        return PMob->m_CallForHelpBlocked;
    }
    ShowWarning("getCallForHelpBlocked called on invalid entity.");
    return false;
}

/************************************************************************
 *  Function: setCallForHelpBlocked(blocked)
 *  Purpose : Block or unblock the m_CallForHelpBlocked flag for a mob.
 *  Example : mob:setCallForHelpBlocked(true)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::setCallForHelpBlocked(bool blocked)
{
    if (auto* PMob = dynamic_cast<CMobEntity*>(m_PBaseEntity))
    {
        PMob->m_CallForHelpBlocked = blocked;
        return;
    }
    ShowWarning("setCallForHelpBlocked called on invalid entity.");
}

/************************************************************************
 *  Function: getNation()
 *  Purpose : Returns the integer value of the player's nation
 *  Example : player:getNation()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getNation() -> xi::Nation
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return xi::Nation::Sandoria;
    }

    return static_cast<CCharEntity*>(m_PBaseEntity)->profile.nation;
}

/************************************************************************
 *  Function: setNation()
 *  Purpose : Changes a player's nation allegiance
 *  Example : player:setNation(xi.nation.WINDURST)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::setNation(const xi::Nation nation)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    PChar->profile.nation = nation;
    charutils::SaveCharNation(PChar);
}

/************************************************************************
 *  Function: getAllegiance()
 *  Purpose : Gets allegiance of entity (mob/player/ballista team)
 *  Example : if target:getAllegiance() == caster:getAllegiance() then
 ************************************************************************/

auto CLuaBaseEntity::getAllegiance() -> xi::Allegiance
{
    return m_PBaseEntity->allegiance;
}

/************************************************************************
 *  Function: setAllegiance()
 *  Purpose : Sets allegiance of entity (mob/player/ballista team)
 *  Example : target:setAllegiance(???)
 ************************************************************************/

void CLuaBaseEntity::setAllegiance(xi::Allegiance allegiance)
{
    m_PBaseEntity->allegiance = allegiance;
    m_PBaseEntity->updatemask |= UPDATE_HP | UPDATE_NAME;
}

/************************************************************************
 *  Function: getCampaignAllegiance()
 *  Purpose : Returns the integer value of a player's Campaign allegiance
 *  Example : if player:getCampaignAllegiance() > 0 then
 *  Notes   : A return of 0 means the player doesn't have any allegiances
 ************************************************************************/

auto CLuaBaseEntity::getCampaignAllegiance() -> uint8
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    return static_cast<CCharEntity*>(m_PBaseEntity)->profile.campaign_allegiance;
}

/************************************************************************
 *  Function: setCampaignAllegiance()
 *  Purpose : Affiliates the player with a particular nation in the past
 *  Example : targ:setCampaignAllegiance(nation)
 ************************************************************************/

void CLuaBaseEntity::setCampaignAllegiance(uint8 allegiance)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    PChar->profile.campaign_allegiance = allegiance;
    charutils::SaveCampaignAllegiance(PChar);
}

/************************************************************************
 *  Function: isSeekingParty()
 *  Purpose : Returns true if a player is seeking a party
 *  Example : if player:isSeekingParty() then
 ************************************************************************/

auto CLuaBaseEntity::isSeekingParty() -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    return (static_cast<CCharEntity*>(m_PBaseEntity)->isSeekingParty());
}

/************************************************************************
 *  Function: getNewPlayer()
 *  Purpose : Returns true if a player is new
 *  Example : if not player:getNewPlayer() then
 ************************************************************************/

auto CLuaBaseEntity::getNewPlayer() -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    return !static_cast<CCharEntity*>(m_PBaseEntity)->playerConfig.NewAdventurerOffFlg;
}

/************************************************************************
 *  Function: setNewPlayer()
 *  Purpose : Marks a player as being new and calls charutils to update DB
 *  Example : player:setNewPlayer(1)
 ************************************************************************/

void CLuaBaseEntity::setNewPlayer(bool newplayer)
{
    auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity);

    if (!PChar)
    {
        ShowWarning("CLuaBaseEntity::setNewPlayer() - m_pBaseEntity is not of type Char.");
        return;
    }

    if (newplayer)
    {
        PChar->playerConfig.NewAdventurerOffFlg = false;
    }
    else
    {
        PChar->playerConfig.NewAdventurerOffFlg = true;
    }

    PChar->updatemask |= UPDATE_HP;

    charutils::SavePlayerSettings(PChar);
}

/************************************************************************
 *  Function: getMentor()
 *  Purpose : Returns true if a player is flagged as a mentor
 *  Notes   : Test me!  Changing retval to bool
 ************************************************************************/

auto CLuaBaseEntity::getMentor() const -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    CCharEntity* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    return PChar->aman().hasMentorUnlocked();
}

/************************************************************************
 *  Function: setMentor()
 *  Purpose : Sets the mentor flag for a character
 *  Example : player:setMentor(true)
 ************************************************************************/

void CLuaBaseEntity::setMentor(bool mentor) const
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    CCharEntity* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    PChar->aman().setMentorUnlocked(mentor);

    PChar->updatemask |= UPDATE_HP;
}

/************************************************************************
 *  Function: getGMLevel()
 *  Purpose : Returns the GM level (0-5)
 *  Example : if player:getGMLevel() == 5 then
 ************************************************************************/

auto CLuaBaseEntity::getGMLevel() -> uint8
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    return PChar->m_GMlevel;
}

/************************************************************************
 *  Function: setGMLevel()
 *  Purpose : Updates a player's GM status (0-5)
 *  Example : player:setGMLevel(3)
 ************************************************************************/

void CLuaBaseEntity::setGMLevel(uint8 level)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    PChar->m_GMlevel = level;
    charutils::SaveCharGMLevel(PChar);
}

/************************************************************************
 *  Function: setVisibleGMLevel()
 *  Purpose : Updates a player's visible GM status (0-7), see https://github.com/atom0s/XiPackets/tree/main/world/server/0x0037
 *  Example : player:setVisibleGMLevel(4)
 ************************************************************************/

void CLuaBaseEntity::setVisibleGMLevel(uint8 level)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    PChar->visibleGmLevel = level;
    PChar->updatemask |= UPDATE_HP;
    charutils::SaveCharGMLevel(PChar);
}

/************************************************************************
 *  Function: getVisibleGMLevel()
 *  Purpose : Returns a players visible GM level
 *  Example : player:getVisibleGMLevel()
 ************************************************************************/

auto CLuaBaseEntity::getVisibleGMLevel() -> uint8
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    return PChar->visibleGmLevel;
}

/************************************************************************
 *  Function: getGMHidden()
 *  Purpose : Returns true if a GM is currently hidden
 *  Example : if player:getGMHidden() then
 ************************************************************************/

auto CLuaBaseEntity::getGMHidden() -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    return PChar->m_isGMHidden;
}

/************************************************************************
 *  Function: setGMHidden()
 *  Purpose : Sets a GM to hidden mode
 *  Example : player:setGMHidden(1)
 ************************************************************************/

void CLuaBaseEntity::setGMHidden(bool isHidden)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar         = static_cast<CCharEntity*>(m_PBaseEntity);
    PChar->m_isGMHidden = isHidden;

    PChar->updatemask |= UPDATE_HP;

    db::preparedStmt("UPDATE char_flags SET gmHiddenEnabled = ? WHERE charid = ?", isHidden ? 1 : 0, PChar->id);

    if (PChar->loc.zone && PChar->m_isGMHidden)
    {
        PChar->loc.zone->UpdateEntityPacket(PChar, ENTITY_DESPAWN, UPDATE_NONE);
    }
}

/************************************************************************
 *  Function: getWallhack()
 *  Purpose : gets the wallhack variable (true/false) from a target
 *  Example : player:getWallhack()
 ************************************************************************/

auto CLuaBaseEntity::getWallhack() -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    return PChar->wallhackEnabled;
}

/************************************************************************
 *  Function: setWallhack()
 *  Purpose : Sets a GM to have wallhacking enabled/disabled
 *  Example : player:setWallhack(1)
 ************************************************************************/

void CLuaBaseEntity::setWallhack(bool enabled)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar            = static_cast<CCharEntity*>(m_PBaseEntity);
    PChar->wallhackEnabled = enabled;
    PChar->updatemask |= UPDATE_HP;
}

/************************************************************************
 *  Function: setFreezeFlag()
 *  Purpose : Locks (or releases) a player, disallowing them from moving.
 *  Example : player:setFreezeFlag(true)
 ************************************************************************/

void CLuaBaseEntity::setFreezeFlag(bool isFrozen)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar            = static_cast<CCharEntity*>(m_PBaseEntity);
    PChar->isFrozenFlagged = isFrozen;
    PChar->updatemask |= UPDATE_HP;
}

/************************************************************************
 *  Function: isJailed()
 *  Purpose : Returns true if a player is a violent felon
 *  Example : if player:isJailed() then
 ************************************************************************/

auto CLuaBaseEntity::isJailed() -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    return jailutils::InPrison(static_cast<CCharEntity*>(m_PBaseEntity));
}

/************************************************************************
 *  Function: jail()
 *  Purpose : Locks up a misbehaving Elvaan
 *  Example : player:jail()
 ************************************************************************/

void CLuaBaseEntity::jail()
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    jailutils::Add(static_cast<CCharEntity*>(m_PBaseEntity));
}

/************************************************************************
 *  Function: canUseMisc()
 *  Purpose : Returns true if ZONEMISC contains flag being checked.
 *  Example : if player:canUseMisc(xi.zoneMisc.MOUNT) then
 *  Notes   : Checks if specified MISC flag is set in current zone
 ************************************************************************/

auto CLuaBaseEntity::canUseMisc(xi::ZoneMisc misc) -> bool
{
    if (m_PBaseEntity->loc.zone == nullptr)
    {
        ShowWarning("Player zone is null.");
        return false;
    }

    return m_PBaseEntity->loc.zone->CanUseMisc(misc);
}

/************************************************************************
 *  Function: getSpeed()
 *  Purpose : Gets a player's current speed
 *  Example : player:getSpeed()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getSpeed() -> uint8
{
    return m_PBaseEntity->GetSpeed();
}

/************************************************************************
 *  Function: getBaseSpeed()
 *  Purpose : Gets a player's base speed
 *  Example : player:getBaseSpeed()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getBaseSpeed() -> uint8
{
    return m_PBaseEntity->baseSpeed;
}

/************************************************************************
 *  Function: setBaseSpeed()
 *  Purpose : Sets a player's base speed
 *  Example : player:setBaseSpeed(40)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::setBaseSpeed(uint8 speedVal)
{
    auto speed = std::min<uint8>(speedVal, 255);

    if (m_PBaseEntity->baseSpeed != speed)
    {
        m_PBaseEntity->baseSpeed = speed;
        m_PBaseEntity->UpdateSpeed();

        if (m_PBaseEntity->objtype == TYPE_PC)
        {
            auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
            PChar->pushPacket<CCharStatusPacket>(PChar);
        }
        else if (m_PBaseEntity->loc.zone)
        {
            m_PBaseEntity->loc.zone->UpdateEntityPacket(m_PBaseEntity, ENTITY_UPDATE, UPDATE_POS);
        }
    }
}

/************************************************************************
 *  Function: setAnimationSpeed()
 *  Purpose : Sets a player's animation speed
 *  Example : player:setAnimationSpeed(40)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::setAnimationSpeed(uint8 speedVal)
{
    auto speed = std::min<uint8>(speedVal, 255);

    if (m_PBaseEntity->animationSpeed != speed)
    {
        m_PBaseEntity->animationSpeed = speed;

        if (m_PBaseEntity->objtype == TYPE_PC)
        {
            auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
            PChar->pushPacket<CCharStatusPacket>(PChar);
        }
        else if (m_PBaseEntity->loc.zone)
        {
            m_PBaseEntity->loc.zone->UpdateEntityPacket(m_PBaseEntity, ENTITY_UPDATE, UPDATE_POS);
        }
    }
}

/************************************************************************
 *  Function: getPlaytime()
 *  Purpose : Returns a player's total play time, or updates
 *  Example : player:getPlaytime()
 *  Notes   : See scripts/zones/Port_Bastok/Zone.lua for no playtime example
 ************************************************************************/

auto CLuaBaseEntity::getPlaytime(const sol::object& shouldUpdate) -> uint32
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    bool  update = (shouldUpdate != sol::lua_nil) ? shouldUpdate.as<bool>() : true;
    auto* PChar  = static_cast<CCharEntity*>(m_PBaseEntity);

    return static_cast<uint32>(timer::count_seconds(PChar->GetPlayTime(update)));
}

/************************************************************************
 *  Function: getTimeCreated()
 *  Purpose : Get unix timestamp of when character was created
 *  Example : player:getTimeCreated()
 ************************************************************************/

auto CLuaBaseEntity::getTimeCreated() -> uint32
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    return earth_time::timestamp(PChar->GetTimeCreated());
}

/************************************************************************
 *  Function: getMainJob()
 *  Purpose : Returns the integer value of the entity's main job
 *  Example : mob:getMainJob(); player:getMainJob()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getMainJob() -> xi::Job
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return xi::Job::NONE;
    }

    return static_cast<CBattleEntity*>(m_PBaseEntity)->GetMJob();
}

/************************************************************************
 *  Function: getSubJob()
 *  Purpose : Returns the integer value of the entity's sub job
 *  Example : mob:getSubJob(); player:getSubJob()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getSubJob() -> xi::Job
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return xi::Job::NONE;
    }

    return static_cast<CBattleEntity*>(m_PBaseEntity)->GetSJob();
}

/************************************************************************
 *  Function: changeJob()
 *  Purpose : Changes an entities main job
 *  Example : mob:changeJob(xi.job.RDM); player:changeJob(xi.job.MNK)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::changeJob(uint8 newJob)
{
    if (auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        xi::Job prevjob = PChar->GetMJob();

        PChar->resetPetZoningInfo();

        charutils::RemoveAllEquipMods(PChar);
        PChar->jobs.unlocked |= (1 << newJob);
        PChar->SetMJob(newJob);

        monstrosity::HandleJobChange(PChar, static_cast<xi::Job>(newJob));

        charutils::ApplyAllEquipMods(PChar);
        puppetutils::LoadAutomaton(PChar);

        if (newJob == static_cast<uint8>(xi::Job::BLU))
        {
            if (prevjob != xi::Job::BLU)
            {
                blueutils::LoadSetSpells(PChar);
            }
        }
        else if (PChar->GetSJob() != xi::Job::BLU)
        {
            blueutils::UnequipAllBlueSpells(PChar);
        }

        charutils::SetStyleLock(PChar, false);
        luautils::CheckForGearSet(PChar); // check for gear set on gear change
        jobpointutils::RefreshGiftMods(PChar);
        charutils::BuildingCharSkillsTable(PChar);
        charutils::CalculateStats(PChar);
        charutils::CheckValidEquipment(PChar);
        PChar->PRecastContainer->ChangeJob();
        charutils::BuildingCharAbilityTable(PChar);
        charutils::BuildingCharTraitsTable(PChar);

        // clang-format off
        PChar->ForParty([](CBattleEntity* PMember)
        {
            static_cast<CCharEntity*>(PMember)->PLatentEffectContainer->CheckLatentsPartyJobs();
        });
        // clang-format on

        PChar->UpdateHealth();
        PChar->health.hp = PChar->GetMaxHP();
        PChar->health.mp = PChar->GetMaxMP();

        charutils::SaveCharStats(PChar);
        charutils::SaveCharJob(PChar, PChar->GetMJob());
        charutils::SaveCharExp(PChar, PChar->GetMJob());
        PChar->updatemask |= UPDATE_HP;

        PChar->pushPacket<GP_SERV_COMMAND_JOB_INFO>(PChar);
        PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS>(PChar);
        PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS2>(PChar);
        PChar->pushPacket<GP_SERV_COMMAND_ABIL_RECAST>(PChar);
        PChar->pushPacket<GP_SERV_COMMAND_COMMAND_DATA>(PChar);
        PChar->pushPacket<CCharStatusPacket>(PChar);
        charutils::SendExtendedJobPackets(PChar);
        PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::MERITS>(PChar);
        PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::MONSTROSITY1>(PChar);
        PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::MONSTROSITY2>(PChar);
        PChar->pushPacket<CCharSyncPacket>(PChar);
    }
    else if (auto* PMob = dynamic_cast<CMobEntity*>(m_PBaseEntity))
    {
        PMob->SetMJob(newJob);

        // Change weapon type based on new job
        CItemWeapon* PWeapon = std::make_unique<CItemWeapon>(0).release();
        PWeapon->setDelay(240);
        PWeapon->setBaseDelay(240);

        switch (static_cast<xi::Job>(newJob))
        {
            case xi::Job::MNK:
            case xi::Job::PUP:
                PWeapon->setSkillType(xi::SkillType::HandToHand);
                PWeapon->setBaseDelay(480);
                PWeapon->setDelay(480);
                break;
            case xi::Job::THF:
            case xi::Job::BRD:
            case xi::Job::RNG:
            case xi::Job::COR:
                PWeapon->setSkillType(xi::SkillType::Dagger);
                break;
            case xi::Job::RDM:
            case xi::Job::PLD:
            case xi::Job::BLU:
                PWeapon->setSkillType(xi::SkillType::Sword);
                break;
            case xi::Job::RUN:
                PWeapon->setSkillType(xi::SkillType::GreatSword);
                PWeapon->setDelay(480);
                PWeapon->setBaseDelay(480);
                break;
            case xi::Job::WAR:
            case xi::Job::BST:
                PWeapon->setSkillType(xi::SkillType::Axe);
                break;
            case xi::Job::DRK:
                PWeapon->setSkillType(xi::SkillType::Scythe);
                PWeapon->setDelay(480);
                PWeapon->setBaseDelay(480);
                break;
            case xi::Job::DRG:
                PWeapon->setSkillType(xi::SkillType::Polearm);
                PWeapon->setDelay(480);
                PWeapon->setBaseDelay(480);
                break;
            case xi::Job::NIN:
                PWeapon->setSkillType(xi::SkillType::Katana);
                break;
            case xi::Job::SAM:
                PWeapon->setSkillType(xi::SkillType::GreatKatana);
                PWeapon->setDelay(480);
                PWeapon->setBaseDelay(480);
                break;
            case xi::Job::WHM:
            case xi::Job::BLM:
            case xi::Job::GEO:
                PWeapon->setSkillType(xi::SkillType::Club);
                break;
            case xi::Job::SMN:
                PWeapon->setSkillType(xi::SkillType::Staff);
                PWeapon->setDelay(480);
                PWeapon->setBaseDelay(480);
                break;
            default:
                break;
        }

        PMob->m_Weapons[SLOT_MAIN] = PWeapon;
        mobutils::CalculateMobStats(PMob);
    }
    else
    {
        ShowWarning("CLuaBaseEntity::changeJob() - m_pBaseEntity is not a supported entity.");
        return;
    }
}

/************************************************************************
 *  Function: changesJob()
 *  Purpose : Changes an entities sub job
 *  Example : mob:changesJob(xi.job.RDM); player:changesJob(xi.job.MNK)
 *  Notes   : To Do: Change name to changeSubJob for visual clarity?
 ************************************************************************/

void CLuaBaseEntity::changesJob(uint8 subJob)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    PChar->jobs.unlocked |= (1 << subJob);
    PChar->SetSJob(subJob);
    puppetutils::LoadAutomaton(PChar);
    charutils::UpdateSubJob(PChar);

    if (subJob == static_cast<uint8>(xi::Job::BLU))
    {
        blueutils::LoadSetSpells(PChar);
    }
    else
    {
        blueutils::UnequipAllBlueSpells(PChar);
    }

    charutils::SendExtendedJobPackets(PChar);
}

/************************************************************************
 *  Function: unlockJob()
 *  Purpose : Unlocks a new job for a player (updates char_jobs.sql)
 *  Example : player:unlockJob(xi.job.SAM)
 *  Notes   : Changes value of job from 0 (locked) to 1(unlocked)
 ************************************************************************/

void CLuaBaseEntity::unlockJob(uint8 JobID)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("CLuaBaseEntity::unlockJob() - Non-PC calling function.");
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    if (JobID < MAX_JOBTYPE)
    {
        PChar->jobs.unlocked |= (1 << static_cast<uint8>(JobID));

        if (JobID == static_cast<uint8>(xi::Job::NONE))
        {
            JobID = static_cast<uint8>(xi::Job::WAR);
        }
        if (PChar->jobs.job[static_cast<uint8>(JobID)] == 0)
        {
            PChar->jobs.job[static_cast<uint8>(JobID)] = 1;
        }

        charutils::SaveCharJob(PChar, static_cast<xi::Job>(JobID));
        PChar->pushPacket<GP_SERV_COMMAND_JOB_INFO>(PChar);
    }
}

/************************************************************************
 *  Function: hasJob()
 *  Purpose : Check to see if JOBTYPE is unlocked
 *  Example : player:hasJob(xi.job.BRD)
 ************************************************************************/

auto CLuaBaseEntity::hasJob(uint8 job) -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC || job >= MAX_JOBTYPE)
    {
        ShowWarning("CLuaBaseEntity::unlockJob() - Non-PC calling function or invalid JOBTYPE");
        return false;
    }

    xi::Job JobID = static_cast<xi::Job>(job);
    auto*   PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    return (PChar->jobs.unlocked >> static_cast<uint8>(JobID)) & 1;
}

/************************************************************************
 *  Function: getMainLvl()
 *  Purpose : Returns the main level of entity's current job
 *  Example : player:getMainLvl()
 ************************************************************************/

auto CLuaBaseEntity::getMainLvl() -> uint8
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    return static_cast<CBattleEntity*>(m_PBaseEntity)->GetMLevel();
}

/************************************************************************
 *  Function: getSubLvl()
 *  Purpose : Returns the level of entity's current sub job
 *  Example : player:getSubLvl()
 ************************************************************************/

auto CLuaBaseEntity::getSubLvl() -> uint8
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    return static_cast<CBattleEntity*>(m_PBaseEntity)->GetSLevel();
}

/************************************************************************
 *  Function: getJobLevel()
 *  Purpose : Return the levle of job specified by JOBTYPE
 *  Example : player:getJobLevel(xi.job.BRD)
 ************************************************************************/

auto CLuaBaseEntity::getJobLevel(uint8 JobID) -> uint8
{
    if (m_PBaseEntity->objtype != TYPE_PC || JobID >= MAX_JOBTYPE)
    {
        ShowWarning("CLuaBaseEntity::getJobLevel() - Non-PC or Invalid JobID passed to function.");
        return 0;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    return PChar->jobs.job[static_cast<uint8>(JobID)];
}

/************************************************************************
 *  Function: setLevel()
 *  Purpose : Updates the level of the entity's main job
 *  Example : player:setLevel(50)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::setLevel(uint8 level)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Attempt to change Main Job level for non-PC (%s).", m_PBaseEntity->getName());
        return;
    }

    if (level > 99)
    {
        ShowWarning("Attempt to set player level (%d) that exceeds maximum.", level);
        return;
    }

    if (auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity))
    {
        charutils::RemoveAllEquipMods(PChar);
        PChar->SetMLevel(level);
        PChar->jobs.job[static_cast<uint8>(PChar->GetMJob())] = level;
        PChar->SetSLevel(PChar->jobs.job[static_cast<uint8>(PChar->GetSJob())]);

        // A Monipulator's level lives per species, so record it there or zoning restores the old one.
        if (PChar->m_PMonstrosity)
        {
            PChar->m_PMonstrosity->levels[PChar->m_PMonstrosity->MonstrosityId] = level;
            monstrosity::WriteMonstrosityData(PChar);
        }

        PChar->jobs.exp[static_cast<uint8>(PChar->GetMJob())] = charutils::GetExpNEXTLevelForChar(PChar, level) - 1;
        charutils::ApplyAllEquipMods(PChar);

        charutils::SetStyleLock(PChar, false);
        blueutils::ValidateBlueSpells(PChar);
        charutils::CalculateStats(PChar);
        charutils::CheckValidEquipment(PChar);
        jobpointutils::RefreshGiftMods(PChar);
        charutils::BuildingCharSkillsTable(PChar);
        charutils::BuildingCharAbilityTable(PChar);
        charutils::BuildingCharWeaponSkills(PChar);
        charutils::BuildingCharTraitsTable(PChar);

        PChar->UpdateHealth();
        PChar->health.hp = PChar->GetMaxHP();
        PChar->health.mp = PChar->GetMaxMP();

        charutils::SaveCharStats(PChar);
        charutils::SaveCharJob(PChar, PChar->GetMJob());
        charutils::SaveCharExp(PChar, PChar->GetMJob());
        PChar->updatemask |= UPDATE_HP;

        PChar->pushPacket<GP_SERV_COMMAND_JOB_INFO>(PChar);
        PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS>(PChar);
        PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS2>(PChar);
        PChar->pushPacket<GP_SERV_COMMAND_ABIL_RECAST>(PChar);
        PChar->pushPacket<GP_SERV_COMMAND_COMMAND_DATA>(PChar);
        PChar->pushPacket<CCharStatusPacket>(PChar);
        PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::MERITS>(PChar);
        PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::MONSTROSITY1>(PChar);
        PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::MONSTROSITY2>(PChar);
        PChar->pushPacket<CCharSyncPacket>(PChar);
    }
}

/************************************************************************
 *  Function: setsLevel()
 *  Purpose : Updates the level of the entity's sub job
 *  Example : player:setsLvl(30)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::setsLevel(uint8 slevel)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    if (slevel > 99)
    {
        ShowWarning("Invalid slevel (%d) passed to function.", slevel);
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    PChar->jobs.job[static_cast<uint8>(PChar->GetSJob())] = slevel;
    PChar->SetSLevel(PChar->jobs.job[static_cast<uint8>(PChar->GetSJob())]);
    PChar->jobs.exp[static_cast<uint8>(PChar->GetSJob())] = charutils::GetExpNEXTLevel(PChar->jobs.job[static_cast<uint8>(PChar->GetSJob())]) - 1;

    charutils::SetStyleLock(PChar, false);
    jobpointutils::RefreshGiftMods(PChar);
    charutils::BuildingCharSkillsTable(PChar);
    charutils::CalculateStats(PChar);
    charutils::CheckValidEquipment(PChar);
    charutils::BuildingCharAbilityTable(PChar);
    charutils::BuildingCharTraitsTable(PChar);

    PChar->UpdateHealth();
    PChar->health.hp = PChar->GetMaxHP();
    PChar->health.mp = PChar->GetMaxMP();

    charutils::SaveCharStats(PChar);
    charutils::SaveCharJob(PChar, PChar->GetMJob());
    charutils::SaveCharJob(PChar, PChar->GetSJob());
    charutils::SaveCharExp(PChar, PChar->GetMJob());

    PChar->pushPacket<GP_SERV_COMMAND_JOB_INFO>(PChar);
    PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS>(PChar);
    PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS2>(PChar);
    PChar->pushPacket<GP_SERV_COMMAND_ABIL_RECAST>(PChar);
    PChar->pushPacket<GP_SERV_COMMAND_COMMAND_DATA>(PChar);
    PChar->pushPacket<CCharStatusPacket>(PChar);
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::MERITS>(PChar);
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::MONSTROSITY1>(PChar);
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::MONSTROSITY2>(PChar);
    PChar->pushPacket<CCharSyncPacket>(PChar);
}

/************************************************************************
 *  Function: getLevelCap()
 *  Purpose : Returns the player's level cap (genkai)
 *  Example : player:getLevelCap()
 ************************************************************************/

auto CLuaBaseEntity::getLevelCap() -> uint8
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    return PChar->jobs.genkai;
}

/************************************************************************
 *  Function: setLevelCap()
 *  Purpose : Sets the player's level cap (genkai)
 *  Example : player:setLevelCap(55)
 ************************************************************************/

void CLuaBaseEntity::setLevelCap(uint8 cap)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    if (PChar->jobs.genkai != cap)
    {
        PChar->jobs.genkai = cap;
        db::preparedStmt("UPDATE char_jobs SET genkai = ? WHERE charid = ? LIMIT 1", PChar->jobs.genkai, PChar->id);
    }
}

/************************************************************************
 *  Function: levelRestriction()
 *  Purpose : Places a level restriction on the PC and recalculates stats
 *  Example : player:levelRestriction(50)
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::levelRestriction(const sol::object& level) -> uint8
{
    if (m_PBaseEntity == nullptr || m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("CLuaBaseEntity::levelRestriction() - Entity is null, or not PC.");
        return 0;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    if ((level != sol::lua_nil) && level.is<int>())
    {
        PChar->m_LevelRestriction = level.as<uint32>();

        uint8 NewMLevel = 0;

        if (PChar->m_LevelRestriction != 0 && PChar->m_LevelRestriction < PChar->jobs.job[static_cast<uint8>(PChar->GetMJob())])
        {
            NewMLevel = PChar->m_LevelRestriction;
        }
        else
        {
            NewMLevel = PChar->jobs.job[static_cast<uint8>(PChar->GetMJob())];
        }

        if (PChar->GetMLevel() != NewMLevel)
        {
            if (PChar->PPet && PChar->PPet->objtype == TYPE_PET && static_cast<CPetEntity*>(PChar->PPet)->getPetType() == PET_TYPE::AUTOMATON)
            {
                // Call each attachment onUnequip handler and zero out localVars tracking applied buffs
                puppetutils::PreLevelRestriction(PChar);
            }
            charutils::RemoveAllEquipMods(PChar);
            PChar->SetMLevel(NewMLevel);
            PChar->SetSLevel(PChar->jobs.job[static_cast<uint8>(PChar->GetSJob())]);

            charutils::ApplyAllEquipMods(PChar);
            blueutils::ValidateBlueSpells(PChar);
            jobpointutils::RefreshGiftMods(PChar);
            charutils::BuildingCharSkillsTable(PChar);
            charutils::CalculateStats(PChar);
            charutils::BuildingCharTraitsTable(PChar);
            charutils::BuildingCharAbilityTable(PChar);
            charutils::CheckValidEquipment(PChar);
            luautils::CheckForGearSet(PChar);

            PChar->updatemask |= UPDATE_HP;

            // Update the character's Automaton capacity bonus regardless if the pet is out or not
            PChar->setAutomatonElementalCapacityBonus(PChar->getMod(xi::Mod::AUTO_ELEM_CAPACITY));

            if (PChar->status != xi::Status::Disappear)
            {
                PChar->pushPacket<GP_SERV_COMMAND_JOB_INFO>(PChar);
                PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS>(PChar);
                PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS2>(PChar);
                PChar->pushPacket<GP_SERV_COMMAND_ABIL_RECAST>(PChar);
                PChar->pushPacket<GP_SERV_COMMAND_COMMAND_DATA>(PChar);
                PChar->pushPacket<GP_SERV_COMMAND_MAGIC_DATA>(PChar);
                PChar->pushPacket<CCharStatusPacket>(PChar);
                PChar->pushPacket<CCharSyncPacket>(PChar);
            }

            if (PChar->PPet)
            {
                if (PChar->PPet->objtype == TYPE_MOB)
                {
                    // Charmed mobs only detach if they are above the level restriction
                    if (PChar->PPet->GetMLevel() > NewMLevel)
                    {
                        petutils::DetachPet(PChar);
                    }
                    return PChar->m_LevelRestriction;
                }

                CPetEntity* PPet = static_cast<CPetEntity*>(PChar->PPet);

                // Preserve pet's HP and MP
                int32 hp = PPet->health.hp;
                int32 mp = PPet->health.mp;

                // Reset pet to a clean slate
                PPet->StatusEffectContainer->KillAllStatusEffect();
                PPet->restoreModifiers();
                PPet->restoreMobModifiers();
                PPet->TraitList.clear();

                switch (PPet->getPetType())
                {
                    case PET_TYPE::AVATAR:
                        petutils::CalculateAvatarStats(PChar, PPet);
                        break;
                    case PET_TYPE::WYVERN:
                        petutils::CalculateWyvernStats(PChar, PPet);
                        break;
                    case PET_TYPE::JUG_PET:
                        petutils::CalculateJugPetStats(PChar, PPet);
                        break;
                    case PET_TYPE::AUTOMATON:
                        if (isExceedingElementalCapacity())
                        {
                            // Reset Activate if Automaton is full HP
                            if (PPet->health.hp == PPet->GetMaxHP())
                            {
                                resetRecast(std::to_underlying(xi::RecastType::Ability), std::to_underlying(xi::Recast::Activate));
                            }

                            PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 0, xi::MsgBasic::AutoExceedsCapacity);
                            petutils::DespawnPet(PChar);
                            return PChar->m_LevelRestriction;
                        }
                        petutils::CalculateAutomatonStats(PChar, PPet);

                        // Call each attachment onEquip handler and replay maneuvers against the new stats
                        puppetutils::PostLevelRestriction(PChar);
                        break;
                    case PET_TYPE::LUOPAN:
                        petutils::CalculateLuopanStats(PChar, PPet);
                        break;
                    default:
                        petutils::DespawnPet(PChar);
                        return PChar->m_LevelRestriction;
                }

                // Allow global pet script to handle the level restriction
                luautils::OnPetLevelRestriction(PPet);

                // Setup pet with master since traits, abilities and some status effects need to be reapplied
                petutils::SetupPetWithMaster(PChar, PPet);

                // Restore pet's HP and MP to what it was before the stat recalculation
                PPet->health.hp = std::min(hp, PPet->GetMaxHP());
                PPet->health.mp = std::min(mp, PPet->GetMaxMP());
                PPet->updatemask |= UPDATE_HP;
            }
        }
    }

    return PChar->m_LevelRestriction;
}

/************************************************************************
 *  Function: addWyvernJobTraits
 *  Purpose : Add job traits to dragoon wyvern pet
 *  Example : wyvern:addWyvernJobTraits(xi.job.SAM, 49)
 ************************************************************************/

void CLuaBaseEntity::addWyvernJobTraits(uint8 jobID, uint8 level)
{
    auto* PPet = dynamic_cast<CPetEntity*>(m_PBaseEntity);

    // Under no circumstances should this be called for anything but a dragoon pet wyvern
    if (PPet && PPet->getPetType() == PET_TYPE::WYVERN)
    {
        battleutils::AddTraits(PPet, traits::GetTraits(static_cast<xi::Job>(jobID)), level);
    }
    else
    {
        ShowWarning("Invalid entity type calling addWyvernJobTraits (%s).", m_PBaseEntity->getName());
    }
}

auto CLuaBaseEntity::getMonstrosityData() -> sol::table
{
    auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity);
    if (PChar == nullptr)
    {
        return sol::lua_nil;
    }

    if (PChar->m_PMonstrosity != nullptr)
    {
        return luautils::GetMonstrosityLuaTable(*PChar->m_PMonstrosity);
    }

    return luautils::GetMonstrosityLuaTable(*monstrosity::LoadMonstrosityData(PChar->id));
}

void CLuaBaseEntity::setMonstrosityData(sol::table table)
{
    auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity);
    if (PChar == nullptr)
    {
        return;
    }

    if (PChar->m_PMonstrosity != nullptr)
    {
        luautils::SetMonstrosityLuaTable(*PChar->m_PMonstrosity, std::move(table));
        monstrosity::WriteMonstrosityData(PChar);
        monstrosity::SendFullMonstrosityUpdate(PChar);
        return;
    }

    // Outside MON only the saved progress changes.
    auto data = monstrosity::LoadMonstrosityData(PChar->id);
    luautils::SetMonstrosityLuaTable(*data, std::move(table));
    monstrosity::SaveMonstrosityData(PChar->id, *data);
}

auto CLuaBaseEntity::getBelligerencyFlag() -> bool
{
    auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity);
    if (PChar == nullptr)
    {
        return false;
    }

    if (PChar->m_PMonstrosity == nullptr)
    {
        return false;
    }

    return PChar->m_PMonstrosity->Belligerency;
}

void CLuaBaseEntity::setBelligerencyFlag(bool flag)
{
    auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity);
    if (PChar == nullptr)
    {
        return;
    }

    monstrosity::SetBelligerencyFlag(PChar, flag);
}

// Takes a species the Monipulator owns, as the Feretory menu would.
void CLuaBaseEntity::changeMonstrositySpecies(const uint16 speciesCode)
{
    auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity);
    if (PChar == nullptr || PChar->m_PMonstrosity == nullptr)
    {
        return;
    }

    monstrosity::ChangeSpecies(PChar, speciesCode);
}

auto CLuaBaseEntity::getMonstrositySize() -> uint8
{
    auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity);
    if (PChar == nullptr)
    {
        return 0;
    }

    if (PChar->m_PMonstrosity == nullptr)
    {
        return 0;
    }

    return PChar->m_PMonstrosity->Size;
}

void CLuaBaseEntity::setMonstrosityEntryData(float x, float y, float z, uint8 rot, uint16 zoneId, uint8 mjob, uint8 sjob)
{
    auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity);
    if (PChar == nullptr)
    {
        return;
    }

    // Outside MON only the saved progress changes.
    auto  loaded = std::unique_ptr<monstrosity::MonstrosityData_t>{};
    auto* data   = PChar->m_PMonstrosity.get();
    if (data == nullptr)
    {
        loaded = monstrosity::LoadMonstrosityData(PChar->id);
        data   = loaded.get();
    }

    data->EntryPos.x        = x;
    data->EntryPos.y        = y;
    data->EntryPos.z        = z;
    data->EntryPos.rotation = rot;
    data->EntryZoneId       = zoneId;
    data->EntryMainJob      = mjob;
    data->EntrySubJob       = sjob;

    monstrosity::SaveMonstrosityData(PChar->id, *data);
}

auto CLuaBaseEntity::getMonstrosityShop() -> sol::table
{
    auto shop = lua.create_table();
    for (const auto& [page, slots] : monstrosity::GetStaticData().teyrnonShop)
    {
        auto pageTable = lua.create_table();
        for (std::size_t slotIdx = 0; slotIdx < slots.size(); ++slotIdx)
        {
            const auto& slot = slots[slotIdx];

            auto requirements = lua.create_table();
            for (const auto& [family, level] : slot.requirements)
            {
                requirements.add(lua.create_table_with(1, static_cast<uint8>(family), 2, level));
            }

            auto slotTable            = lua.create_table();
            slotTable["infamyCost"]   = slot.infamy;
            slotTable["requirements"] = requirements;
            if (slot.species)
            {
                slotTable["monSpecies"] = static_cast<uint8>(*slot.species);
            }

            if (slot.variant)
            {
                slotTable["monVariant"] = static_cast<uint8>(*slot.variant);
            }

            pageTable[slotIdx] = slotTable;
        }

        shop[page] = pageTable;
    }

    return shop;
}

auto CLuaBaseEntity::isMonstrosityPassageZone(const xi::ZoneId zoneId) -> bool
{
    return monstrosity::IsPassageZone(zoneId);
}

auto CLuaBaseEntity::getMonstrosityExits(const xi::ZoneId zoneId) -> sol::table
{
    auto exits = lua.create_table();

    for (const auto& [x, y, z, rot] : monstrosity::GetFeretoryExits(zoneId))
    {
        exits.add(lua.create_table_with(1, x, 2, y, 3, z, 4, static_cast<uint8>(rot)));
    }

    return exits;
}

/************************************************************************
 *  Function: getTitle()
 *  Purpose : Returns the integer value of the player's current title
 *  Example : if player:getTitle()) == xi.title.FAKE_MOUSTACHED_INVESTIGATOR then
 ************************************************************************/

auto CLuaBaseEntity::getTitle() -> xi::Title
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return xi::Title::None;
    }

    return static_cast<CCharEntity*>(m_PBaseEntity)->profile.title;
}

/************************************************************************
 *  Function: hasTitle()
 *  Purpose : Returns true if a player's current title matches a value
 *  Example : if player:hasTitle(xi.title.AWESOME_SAUCE) then
 ************************************************************************/

auto CLuaBaseEntity::hasTitle(xi::Title titleID) -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    return charutils::hasTitle(static_cast<CCharEntity*>(m_PBaseEntity), titleID) != 0;
}

/************************************************************************
 *  Function: addTitle()
 *  Purpose : Adds a title to the character's profile only (doesn't change current)
 *  Example : player:addTitle(xi.title.BLACK_DRAGON_SLAYER)
 *  Notes   : Use setTitle to both change and add
 ************************************************************************/

void CLuaBaseEntity::addTitle(xi::Title titleID)
{
    if (!(m_PBaseEntity->objtype & TYPE_PC))
    {
        ShowError("function call on invalid entity! (name: %s type: %d)", m_PBaseEntity->name, m_PBaseEntity->objtype);
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    PChar->profile.title = titleID;
    PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS>(PChar);

    charutils::addTitle(PChar, titleID);
    charutils::SaveTitles(PChar);
}

/************************************************************************
 *  Function: setTitle()
 *  Purpose : Updates the player's current title and adds to their profile
 *  Example : player:setTitle(xi.title.SOB_SUPER_HERO)
 ************************************************************************/

void CLuaBaseEntity::setTitle(xi::Title titleID)
{
    if (!(m_PBaseEntity->objtype & TYPE_PC))
    {
        ShowError("function call on invalid entity! (name: %s type: %d)", m_PBaseEntity->name, m_PBaseEntity->objtype);
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    charutils::setTitle(PChar, titleID);
}

/************************************************************************
 *  Function: delTitle()
 *  Purpose : Deletes a title from a character's profile
 *  Example : player:delTitle(xi.title.FODDERCHIEF_FLAYER)
 ************************************************************************/

void CLuaBaseEntity::delTitle(xi::Title titleID)
{
    if (!(m_PBaseEntity->objtype & TYPE_PC))
    {
        ShowError("function call on invalid entity! (name: %s type: %d)", m_PBaseEntity->name, m_PBaseEntity->objtype);
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    if (charutils::delTitle(PChar, titleID))
    {
        if (PChar->profile.title == titleID)
        {
            PChar->profile.title = xi::Title::None;
        }

        PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS>(PChar);
        charutils::SaveTitles(PChar);
    }
}

/************************************************************************
 *  Function: getFame()
 *  Purpose : Returns the current fame level of the player
 *  Example : player:getFame(area)
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getFame(const xi::FameArea area) const -> uint16
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarningFmt("Invalid entity type calling function ({}).", m_PBaseEntity->getName());
        return 0;
    }

    const auto& fame = static_cast<CCharEntity*>(m_PBaseEntity)->profile.fame;

    uint16 points = 0;

    switch (area)
    {
        case xi::FameArea::Sandoria:
            points = fame.Sandoria;
            break;
        case xi::FameArea::Bastok:
            points = fame.Bastok;
            break;
        case xi::FameArea::Windurst:
            points = fame.Windurst;
            break;
        case xi::FameArea::Jeuno:
            points = (fame.Sandoria + fame.Bastok + fame.Windurst) / 2;
            break;
        case xi::FameArea::SelbinaRabao:
            points = (fame.Sandoria + fame.Bastok) * 2 / 3;
            break;
        case xi::FameArea::Norg:
            points = fame.Norg;
            break;
        case xi::FameArea::AbysseaKonschtat:
            points = fame.AbysseaKonschtat;
            break;
        case xi::FameArea::AbysseaTahrongi:
            points = fame.AbysseaTahrongi;
            break;
        case xi::FameArea::AbysseaLatheine:
            points = fame.AbysseaLaTheine;
            break;
        case xi::FameArea::AbysseaMisareaux:
            points = fame.AbysseaMisareaux;
            break;
        case xi::FameArea::AbysseaVunkerl:
            points = fame.AbysseaVunkerl;
            break;
        case xi::FameArea::AbysseaAttohwa:
            points = fame.AbysseaAttohwa;
            break;
        case xi::FameArea::AbysseaAltepa:
            points = fame.AbysseaAltepa;
            break;
        case xi::FameArea::AbysseaGrauberg:
            points = fame.AbysseaGrauberg;
            break;
        case xi::FameArea::AbysseaUleguerand:
            points = fame.AbysseaUleguerand;
            break;
        case xi::FameArea::Adoulin:
            points = fame.Adoulin;
            break;
        default:
            ShowErrorFmt("Invalid fame area ({}).", static_cast<uint8>(area));
            break;
    }

    return std::min<uint16>(points, 2500); // Fame cap is 2500
}

/************************************************************************
 *  Function: addFame()
 *  Purpose : Adds a specified amount of fame to the player's balance
 *  Example : player:addFame(xi.fameArea.WINDURST, 30)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::addFame(const xi::FameArea area, const uint16 fame)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarningFmt("Invalid entity type calling function ({}).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar  = static_cast<CCharEntity*>(m_PBaseEntity);
    auto& stored = PChar->profile.fame;

    // Fame cap is 2500

    switch (area)
    {
        case xi::FameArea::Sandoria:
            stored.Sandoria = std::min<uint16>(stored.Sandoria + fame, 2500);
            break;
        case xi::FameArea::Bastok:
            stored.Bastok = std::min<uint16>(stored.Bastok + fame, 2500);
            break;
        case xi::FameArea::Windurst:
            stored.Windurst = std::min<uint16>(stored.Windurst + fame, 2500);
            break;
        case xi::FameArea::Jeuno:
        case xi::FameArea::SelbinaRabao:
            ShowWarningFmt("Fame area ({}) is derived from nation fame and cannot be awarded directly.", static_cast<uint8>(area));
            return;
        case xi::FameArea::Norg:
            stored.Norg = std::min<uint16>(stored.Norg + fame, 2500);
            break;
        case xi::FameArea::AbysseaKonschtat:
            stored.AbysseaKonschtat = std::min<uint16>(stored.AbysseaKonschtat + fame, 2500);
            break;
        case xi::FameArea::AbysseaTahrongi:
            stored.AbysseaTahrongi = std::min<uint16>(stored.AbysseaTahrongi + fame, 2500);
            break;
        case xi::FameArea::AbysseaLatheine:
            stored.AbysseaLaTheine = std::min<uint16>(stored.AbysseaLaTheine + fame, 2500);
            break;
        case xi::FameArea::AbysseaMisareaux:
            stored.AbysseaMisareaux = std::min<uint16>(stored.AbysseaMisareaux + fame, 2500);
            break;
        case xi::FameArea::AbysseaVunkerl:
            stored.AbysseaVunkerl = std::min<uint16>(stored.AbysseaVunkerl + fame, 2500);
            break;
        case xi::FameArea::AbysseaAttohwa:
            stored.AbysseaAttohwa = std::min<uint16>(stored.AbysseaAttohwa + fame, 2500);
            break;
        case xi::FameArea::AbysseaAltepa:
            stored.AbysseaAltepa = std::min<uint16>(stored.AbysseaAltepa + fame, 2500);
            break;
        case xi::FameArea::AbysseaGrauberg:
            stored.AbysseaGrauberg = std::min<uint16>(stored.AbysseaGrauberg + fame, 2500);
            break;
        case xi::FameArea::AbysseaUleguerand:
            stored.AbysseaUleguerand = std::min<uint16>(stored.AbysseaUleguerand + fame, 2500);
            break;
        case xi::FameArea::Adoulin:
            stored.Adoulin = std::min<uint16>(stored.Adoulin + fame, 2500);
            break;
        default:
            ShowErrorFmt("Invalid fame area ({}).", static_cast<uint8>(area));
            return;
    }

    charutils::SaveFame(PChar);
}

/************************************************************************
 *  Function: setFame()
 *  Purpose : Sets the fame level for a player to a specified amount
 *  Example : player:setFame(xi.fameArea.BASTOK, 1500)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::setFame(const xi::FameArea area, const uint16 fame)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarningFmt("Invalid entity type calling function ({}).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar  = static_cast<CCharEntity*>(m_PBaseEntity);
    auto& stored = PChar->profile.fame;

    const uint16 points = std::min<uint16>(fame, 2500); // Fame cap is 2500

    switch (area)
    {
        case xi::FameArea::Sandoria:
            stored.Sandoria = points;
            break;
        case xi::FameArea::Bastok:
            stored.Bastok = points;
            break;
        case xi::FameArea::Windurst:
            stored.Windurst = points;
            break;
        case xi::FameArea::Jeuno:
        case xi::FameArea::SelbinaRabao:
            ShowWarningFmt("Fame area ({}) is derived from nation fame and cannot be set directly.", static_cast<uint8>(area));
            return;
        case xi::FameArea::Norg:
            stored.Norg = points;
            break;
        case xi::FameArea::AbysseaKonschtat:
            stored.AbysseaKonschtat = points;
            break;
        case xi::FameArea::AbysseaTahrongi:
            stored.AbysseaTahrongi = points;
            break;
        case xi::FameArea::AbysseaLatheine:
            stored.AbysseaLaTheine = points;
            break;
        case xi::FameArea::AbysseaMisareaux:
            stored.AbysseaMisareaux = points;
            break;
        case xi::FameArea::AbysseaVunkerl:
            stored.AbysseaVunkerl = points;
            break;
        case xi::FameArea::AbysseaAttohwa:
            stored.AbysseaAttohwa = points;
            break;
        case xi::FameArea::AbysseaAltepa:
            stored.AbysseaAltepa = points;
            break;
        case xi::FameArea::AbysseaGrauberg:
            stored.AbysseaGrauberg = points;
            break;
        case xi::FameArea::AbysseaUleguerand:
            stored.AbysseaUleguerand = points;
            break;
        case xi::FameArea::Adoulin:
            stored.Adoulin = points;
            break;
        default:
            ShowErrorFmt("Invalid fame area ({}).", static_cast<uint8>(area));
            return;
    }

    charutils::SaveFame(PChar);
}

/************************************************************************
 *  Function: getFameLevel()
 *  Purpose : Returns the player's baseline fame level for an area
 *  Example : player:getFameLevel(TENSHODO)
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getFameLevel(const xi::FameArea area) const -> uint8
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarningFmt("Invalid entity type calling function ({}).", m_PBaseEntity->getName());
        return 0;
    }

    // Rank thresholds live in xi.data.fame.rankPoints
    uint8 fameLevel = luautils::callGlobal<uint8>("xi.data.fame.getRankFromPoints", this->getFame(area));

    if (fameLevel == 0)
    {
        fameLevel = 1; // Lua error fallback
    }

    if (area >= xi::FameArea::AbysseaKonschtat && area <= xi::FameArea::AbysseaUleguerand)
    {
        fameLevel = std::min<uint8>(fameLevel, 6); // Abyssea areas cap out at level 6 fame
    }

    return fameLevel;
}

/************************************************************************
 *  Function: getRank()
 *  Purpose : Returns the rank of a player's current nation
 *  Example : player:getRank(xi.nation.WINDURST)
 ************************************************************************/

auto CLuaBaseEntity::getRank(const xi::Nation nation) -> uint8
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    return PChar->profile.rank[static_cast<uint8>(nation)];
}

/************************************************************************
 *  Function: setRank()
 *  Purpose : Sets the player's nation rank to a specified value
 *  Example : player:setRank(10)
 ************************************************************************/

void CLuaBaseEntity::setRank(uint8 rank)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    PChar->profile.rank[static_cast<uint8>(PChar->profile.nation)] = rank;

    charutils::SaveMissionsList(PChar);
}

/************************************************************************
 *  Function: getRankPoints()
 *  Purpose : Returns the current rank points (rank bar) of a player
 *  Example : player:getRankPoints()
 ************************************************************************/

auto CLuaBaseEntity::getRankPoints() -> uint16
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    return static_cast<CCharEntity*>(m_PBaseEntity)->profile.rankpoints;
}

/************************************************************************
 *  Function: addRankPoints()
 *  Purpose : Adds a set amount of rank points to the player's balance
 *  Example : player:addRankPoints(10)
 *  Notes   : Like, when you trade crystals
 ************************************************************************/

void CLuaBaseEntity::addRankPoints(uint16 rankPoints)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    PChar->profile.rankpoints = std::min<uint16>(PChar->profile.rankpoints + rankPoints, 4000);

    charutils::SaveMissionsList(PChar);
}

/************************************************************************
 *  Function: setRankPoints()
 *  Purpose : Sets the current rank points of a player to a specified value
 *  Example : player:setRankPoints(100)
 *  Notes   : player:setRankPoints(0) is called after switching nations
 ************************************************************************/

void CLuaBaseEntity::setRankPoints(uint16 rankPoints)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    // NOTE: Any value over 4000 currently causes visual defects in the client; therefore, is
    // hard-coded here and in the above function to limit values.
    PChar->profile.rankpoints = std::min<uint16>(rankPoints, 4000);
    charutils::SaveMissionsList(PChar);
}

/************************************************************************
 *  Function: addQuest()
 *  Purpose : Adds a new quest to the character's in-progress quest log
 *  Example : player:addQuest(xi.quest.log_id.BASTOK, xi.quest.id.bastok.LURE_OF_THE_WILDCAT)
 ************************************************************************/

void CLuaBaseEntity::addQuest(const xi::QuestLog logId, const uint16 questId) const
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    if (static_cast<uint8_t>(logId) < MAX_QUESTAREA && questId < MAX_QUESTID)
    {
        uint8 current = PChar->m_questLog[static_cast<uint8_t>(logId)].current[questId / 8] & (1 << (questId % 8));

        if (current == 0)
        {
            PChar->m_questLog[static_cast<uint8_t>(logId)].current[questId / 8] |= (1 << (questId % 8));
            charutils::SendPartialQuestLog(PChar, logId, false);
            charutils::SaveQuestsList(PChar);
        }
    }
    else
    {
        ShowError("Lua::addQuest: questLogID %i or QuestID %i is invalid", static_cast<uint8_t>(logId), questId);
    }
}

/************************************************************************
 *  Function: delCurrentQuest()
 *  Purpose : Deletes an accepted quest for the player, but does not remove Completed state
 *  Notes   : This duplicates delQuest with the above exception
 ************************************************************************/

void CLuaBaseEntity::delCurrentQuest(const xi::QuestLog logId, const uint16 questID) const
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    if (static_cast<uint8_t>(logId) < MAX_QUESTAREA && questID < MAX_QUESTID)
    {
        const uint8 current = PChar->m_questLog[static_cast<uint8_t>(logId)].current[questID / 8] & (1 << (questID % 8));

        if (current != 0)
        {
            PChar->m_questLog[static_cast<uint8_t>(logId)].current[questID / 8] &= ~(1 << (questID % 8));
            charutils::SendPartialQuestLog(PChar, logId, false);
            charutils::SendPartialQuestLog(PChar, logId, true);
            charutils::SaveQuestsList(PChar);
        }
    }
    else
    {
        ShowError("Lua::delCurrentQuest: questLogID %i or QuestID %i is invalid", static_cast<uint8_t>(logId), questID);
    }
}

/************************************************************************
 *  Function: delQuest()
 *  Purpose : Deletes all records of a quest from a character's quest log
 *  Example : player:delQuest(xi.quest.log_id.WINDURST, xi.quest.id.windurst.LURE_OF_THE_WILDCAT)
 *  Notes   : Doesn't delete any player variables associated with quest
 ************************************************************************/

void CLuaBaseEntity::delQuest(const xi::QuestLog logId, const uint16 questID) const
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    if (static_cast<uint8_t>(logId) < MAX_QUESTAREA && questID < MAX_QUESTID)
    {
        uint8 current  = PChar->m_questLog[static_cast<uint8_t>(logId)].current[questID / 8] & (1 << (questID % 8));
        uint8 complete = PChar->m_questLog[static_cast<uint8_t>(logId)].complete[questID / 8] & (1 << (questID % 8));

        if ((current != 0) || (complete != 0))
        {
            PChar->m_questLog[static_cast<uint8_t>(logId)].current[questID / 8] &= ~(1 << (questID % 8));
            PChar->m_questLog[static_cast<uint8_t>(logId)].complete[questID / 8] &= ~(1 << (questID % 8));
            charutils::SendPartialQuestLog(PChar, logId, false);
            charutils::SendPartialQuestLog(PChar, logId, true);
            charutils::SaveQuestsList(PChar);
        }
    }
    else
    {
        ShowError("Lua::delQuest: questLogID %i or QuestID %i is invalid", static_cast<uint8_t>(logId), questID);
    }
}

/************************************************************************
 *  Function: getQuestStatus()
 *  Purpose : Gets the current quest status of the player
 *  Example : player:getQuestStatus(xi.quest.log_id.WINDURST, xi.quest.id.windurst.MAKING_THE_GRADE)
 ************************************************************************/

auto CLuaBaseEntity::getQuestStatus(const xi::QuestLog logId, const uint16 questID) const -> uint8
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    if (static_cast<uint8_t>(logId) < MAX_QUESTAREA && questID < MAX_QUESTID)
    {
        const auto* PChar    = static_cast<CCharEntity*>(m_PBaseEntity);
        const uint8 current  = PChar->m_questLog[static_cast<uint8_t>(logId)].current[questID / 8] & (1 << (questID % 8));
        const uint8 complete = PChar->m_questLog[static_cast<uint8_t>(logId)].complete[questID / 8] & (1 << (questID % 8));

        return (complete != 0 ? 2 : (current != 0 ? 1 : 0));
    }
    else
    {
        ShowError("Lua::getQuestStatus: questLogID %i or QuestID %i is invalid", static_cast<uint8_t>(logId), questID);
        return 0;
    }
}

/************************************************************************
 *  Function: hasCompletedQuest()
 *  Purpose : Returns true if a player has completed a quest
 *  Example : if (player:hasCompletedQuest(xi.quest.log_id.JEUNO, xi.quest.id.jeuno.BEYOND_INFINITY)) then
 ************************************************************************/

auto CLuaBaseEntity::hasCompletedQuest(const xi::QuestLog logId, const uint16 questID) const -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    if (static_cast<uint8_t>(logId) < MAX_QUESTAREA && questID < MAX_QUESTID)
    {
        const uint8 complete = static_cast<CCharEntity*>(m_PBaseEntity)->m_questLog[static_cast<uint8_t>(logId)].complete[questID / 8] & (1 << (questID % 8));

        return complete != 0;
    }

    ShowError("Lua::hasCompletedQuest: questLogID %i or QuestID %i is invalid", static_cast<uint8_t>(logId), questID);
    return false;
}

/************************************************************************
 *  Function: completeQuest()
 *  Purpose : Completes a current quest for the player
 *  Example : player:completeQuest(xi.quest.log_id.OTHER_AREAS, xi.quest.id.otherAreas.ONLY_THE_BEST)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::completeQuest(const xi::QuestLog logId, const uint16 questID) const
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    if (static_cast<uint8_t>(logId) < MAX_QUESTAREA && questID < MAX_QUESTID)
    {
        uint8 complete = PChar->m_questLog[static_cast<uint8_t>(logId)].complete[questID / 8] & (1 << (questID % 8));

        if (!complete)
        {
            PChar->m_questLog[static_cast<uint8_t>(logId)].current[questID / 8] &= ~(1 << (questID % 8));
            PChar->m_questLog[static_cast<uint8_t>(logId)].complete[questID / 8] |= (1 << (questID % 8));
            charutils::SendPartialQuestLog(PChar, logId, false);
            charutils::SendPartialQuestLog(PChar, logId, true);
            charutils::SaveQuestsList(PChar);
            roeutils::event(ROE_QUEST_COMPLETE, PChar, RoeDatagramList{});
        }
    }
    else
    {
        ShowError("Lua::completeQuest: questLogID %i or QuestID %i is invalid", static_cast<uint8_t>(logId), questID);
    }
}

/************************************************************************
 *  Function: addMission()
 *  Purpose : Adds a mission to the player's mission log
 *  Example : player:addMission(xi.mission.log_id.SANDORIA, xi.mission.id.sandoria.JOURNEY_TO_BASTOK)
 *  Notes   : This function no longer accepts tables!
 ************************************************************************/

void CLuaBaseEntity::addMission(MissionLog logId, uint16 missionID) const
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        return;
    }

    if (static_cast<uint8_t>(logId) < MAX_MISSIONAREA && missionID < MAX_MISSIONID)
    {
        auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

        if (PChar->m_missionLog[static_cast<uint8_t>(logId)].current != (static_cast<uint8_t>(logId) > 2 ? 0 : std::numeric_limits<uint16>::max()))
        {
            ShowWarning("Lua::addMission: player has a current mission (%d)", static_cast<uint8_t>(logId));
        }

        PChar->m_missionLog[static_cast<uint8_t>(logId)].current = missionID;
        charutils::SendPartialMissionLog(PChar, logId, false);
        charutils::SaveMissionsList(PChar);
    }
    else
    {
        ShowError("Lua::addMission: missionLogID %i or Mission %i is invalid", static_cast<uint8_t>(logId), missionID);
    }
}

/************************************************************************
 *  Function: delMission()
 *  Purpose : Delets a mission from a player's mission log
 *  Example : player:delMission(xi.mission.log_id.TOAU, xi.mission.id.toau.KNIGHT_OF_GOLD)
 *  Notes   : Doesn't delete any player variables associated with mission
 *          : This function no longer accepts tables!
 ************************************************************************/

void CLuaBaseEntity::delMission(MissionLog logId, uint16 missionID) const
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    if (static_cast<uint8_t>(logId) < MAX_MISSIONAREA && missionID < MAX_MISSIONID)
    {
        auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

        const uint16 current  = PChar->m_missionLog[static_cast<uint8_t>(logId)].current;
        const bool   complete = (logId == MissionLog::CoP || missionID >= 64) ? false : PChar->m_missionLog[static_cast<uint8_t>(logId)].complete[missionID];

        if (current == missionID)
        {
            PChar->m_missionLog[static_cast<uint8_t>(logId)].current = static_cast<uint8_t>(logId) > 2 ? 0 : -1;
            charutils::SendPartialMissionLog(PChar, logId, false);
        }
        if (complete)
        {
            PChar->m_missionLog[static_cast<uint8_t>(logId)].complete[missionID] = false;
            charutils::SendPartialMissionLog(PChar, logId, true);
        }
        charutils::SaveMissionsList(PChar);
    }
    else
    {
        ShowError("Lua::delMission: missionLogID %i or Mission %i is invalid", static_cast<uint8_t>(logId), missionID);
    }
}

/************************************************************************
 *  Function: getCurrentMission()
 *  Purpose : Returns the integer associated with the player's current mission
 *  Example : player:getCurrentMission(xi.mission.log_id.TOAU)
 *  Notes   : Specify the area to pass a Lua table object
 ************************************************************************/

auto CLuaBaseEntity::getCurrentMission(const sol::object& missionLogObj) const -> uint16
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    uint8  missionLogID = 0;
    uint16 MissionID    = 0;

    if (missionLogObj.is<lua_Number>())
    {
        missionLogID = missionLogObj.as<uint8>();
    }
    else if (missionLogObj.is<sol::table>())
    {
        missionLogID = missionLogObj.as<sol::table>()["mission_log"];
    }

    if (missionLogID < MAX_MISSIONAREA)
    {
        MissionID = PChar->m_missionLog[missionLogID].current;
    }
    else
    {
        ShowError("Lua::getCurrentMission: missionLogID %i is invalid", missionLogID);
    }

    return MissionID;
}

/************************************************************************
 *  Function: hasCompletedMission()
 *  Purpose : Returns true if a player has completed a specified mission
 *  Example : if player:hasCompletedMission(xi.mission.log_id.TOAU, xi.mission.id.toau.PRESIDENT_SALAHEEM) then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::hasCompletedMission(MissionLog logId, const uint16 missionID) const -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    bool complete = false;

    if (static_cast<uint8_t>(logId) < MAX_MISSIONAREA && missionID < MAX_MISSIONID)
    {
        const auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
        complete          = (logId == MissionLog::CoP || missionID >= 64) ? missionID < PChar->m_missionLog[static_cast<uint8_t>(logId)].current
                                                                          : PChar->m_missionLog[static_cast<uint8_t>(logId)].complete[missionID];
    }
    else
    {
        ShowError("Lua::hasCompletedMission: missionLogID %i or Mission %i is invalid", static_cast<uint8_t>(logId), missionID);
    }

    return complete;
}

/************************************************************************
 *  Function: completeMission()
 *  Purpose : Completes a specified mission for the player
 *  Example : player:completeMission(xi.mission.log_id.COP, xi.mission.id.cop.THREE_PATHS)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::completeMission(MissionLog logId, const uint16 missionID) const
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    if (static_cast<uint8_t>(logId) < MAX_MISSIONAREA && missionID < MAX_MISSIONID)
    {
        auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

        if (PChar->m_missionLog[static_cast<uint8_t>(logId)].current != missionID)
        {
            ShowWarning("Lua::completeMission: can't complete non current mission", static_cast<uint8_t>(logId));
        }
        else
        {
            PChar->m_missionLog[static_cast<uint8_t>(logId)].current = static_cast<uint8_t>(logId) > 2 ? 0 : std::numeric_limits<uint16>::max();
            if (logId != MissionLog::CoP && (missionID < 64))
            {
                PChar->m_missionLog[static_cast<uint8_t>(logId)].complete[missionID] = true;
                charutils::SendPartialMissionLog(PChar, logId, true);
            }

            charutils::SendPartialMissionLog(PChar, logId, false);
            charutils::SaveMissionsList(PChar);
            roeutils::event(ROE_MISSION_COMPLETE, PChar, RoeDatagramList{});
        }
    }
    else
    {
        ShowError("Lua::completeMission: missionLogID %i or Mission %i is invalid", static_cast<uint8_t>(logId), missionID);
    }
}

/************************************************************************
 *  Function: setMissionStatus()
 *  Purpose : Sets mission progress data.
 *  Example : player:setMissionStatus(player:getNation(), 14)
 *  Notes   : setMissionStatus(log id,value[,index 0-7])
 *            If optional index is used, value must be between 0-15.
 ************************************************************************/

void CLuaBaseEntity::setMissionStatus(MissionLog logId, const sol::object& arg2Obj, const sol::object& arg3Obj) const
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    if (static_cast<uint8_t>(logId) >= MAX_MISSIONAREA)
    {
        ShowError("Lua::setMissionStatus: missionLogID %i is invalid", static_cast<uint8_t>(logId));
        return;
    }

    if (arg3Obj.is<uint8>())
    {
        const uint8 missionStatusPos = arg3Obj.as<uint8>();
        if (missionStatusPos > 7)
        {
            ShowError("Lua::setMissionStatus: position %i is invalid", missionStatusPos);
            return;
        }
        const uint8 missionStatusValue = arg2Obj.as<uint8>();
        if (missionStatusValue > 0xF)
        {
            ShowError("Lua::setMissionStatus: value %i is invalid", missionStatusValue);
            return;
        }
        uint32       missionStatus = (PChar->m_missionLog[static_cast<uint8_t>(logId)].statusUpper << 16) | PChar->m_missionLog[static_cast<uint8_t>(logId)].statusLower;
        const uint32 mask          = ~(0xF << (4 * missionStatusPos));

        missionStatus &= mask;
        missionStatus |= missionStatusValue << (4 * missionStatusPos);
        PChar->m_missionLog[static_cast<uint8_t>(logId)].statusLower = missionStatus;
        PChar->m_missionLog[static_cast<uint8_t>(logId)].statusUpper = missionStatus >> 16;
        charutils::SendPartialMissionLog(PChar, logId, false);
    }
    else
    {
        const uint32 missionStatusValue                              = arg2Obj.as<uint32>();
        PChar->m_missionLog[static_cast<uint8_t>(logId)].statusLower = missionStatusValue;
        PChar->m_missionLog[static_cast<uint8_t>(logId)].statusUpper = missionStatusValue >> 16;
    }

    charutils::SaveMissionsList(PChar);
}

/************************************************************************
 *  Function: getMissionStatus()
 *  Purpose : Gets mission progress data.
 *  Example : player:getMissionStatus(player:getNation())
 *  Notes   : getMissionStatus(log id[,index 0-7])
 ************************************************************************/

auto CLuaBaseEntity::getMissionStatus(MissionLog logId, const sol::object& missionStatusPosObj) const -> uint32
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    const auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    if (static_cast<uint8_t>(logId) < MAX_MISSIONAREA)
    {
        uint32 missionStatus = (PChar->m_missionLog[static_cast<uint8_t>(logId)].statusUpper << 16) | PChar->m_missionLog[static_cast<uint8_t>(logId)].statusLower;
        if (missionStatusPosObj.is<uint8>())
        {
            uint8 missionStatusPos = missionStatusPosObj.as<uint8>();
            if (missionStatusPos > 7)
            {
                ShowError("Lua::getMissionStatus: position %i is invalid", missionStatusPos);
                return 0;
            }
            return ((missionStatus >> (4 * missionStatusPos)) & 0xF);
        }
        else
        {
            return missionStatus;
        }
    }

    ShowError("Lua::getMissionStatus: missionLogID %i is invalid", static_cast<uint8_t>(logId));
    return 0;
}

/************************************************************************
 *  Function: sendPartialMissionLog()
 *  Purpose : Sends the packet for mission log
 *  Example : player:sendPartialMissionLog(player:getNation())
 *  Notes   : getMissionStatus(log id[,index 0-7])
 ************************************************************************/

void CLuaBaseEntity::sendPartialMissionLog(MissionLog logId, bool completed) const
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    if (static_cast<uint8_t>(logId) < MAX_MISSIONAREA)
    {
        charutils::SendPartialMissionLog(PChar, logId, completed);
    }
}

/************************************************************************
 *  Function: setEminenceCompleted()
 *  Purpose :
 *  Example : player:setEminenceCompleted(1)
 *  Notes   : optional arg 1 flags for repeat record (1/0) (Does not remove from log)
 *            optional arg 2 can set completion state explicitly (1/0)
 ************************************************************************/

void CLuaBaseEntity::setEminenceCompleted(uint16 recordID, const sol::object& arg1, const sol::object& arg2)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    bool repeat = (arg1 != sol::lua_nil) ? arg1.as<bool>() : false;
    bool status = (arg2 != sol::lua_nil) ? arg2.as<bool>() : true;

    if (repeat)
    {
        roeutils::SetEminenceRecordProgress(PChar, recordID, 0);
    }
    else
    {
        roeutils::DelEminenceRecord(PChar, recordID);
    }

    roeutils::SetEminenceRecordCompletion(PChar, recordID, status);
}

/************************************************************************
 *  Function: getEminenceCompleted()
 *  Purpose : Returns true if eminence is flagged complete for player
 *  Example : player:getEminenceCompleted(1)
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getEminenceCompleted(uint16 recordID) -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    return roeutils::GetEminenceRecordCompletion(PChar, recordID);
}

auto CLuaBaseEntity::getNumEminenceCompleted() -> uint16
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    return roeutils::GetNumEminenceCompleted(PChar);
}

/************************************************************************
 *  Function: setEminenceProgress(record, progress, total)
 *  Purpose :
 *  Example : player:setEminenceProgress(12, 3, 200)
 *  Notes   : The 3rd param is optional. However, no message will be shown if not given.
 ************************************************************************/

auto CLuaBaseEntity::setEminenceProgress(uint16 recordID, uint32 progress, const sol::object& arg2) -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    auto*  PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    uint32 total = arg2.get_type() == sol::type::number ? arg2.as<uint32>() : 0;

    // Determine threshold for sending progress messages
    bool progressNotify{ true };
    if (uint32 threshold = roeutils::RoeSystem.NotifyThresholds[recordID]; threshold > 1)
    {
        uint32 prevStep = roeutils::GetEminenceRecordProgress(PChar, recordID) / threshold;
        uint32 nextStep = progress / threshold;
        progressNotify  = nextStep > prevStep;
    }

    bool result = roeutils::SetEminenceRecordProgress(PChar, recordID, progress);

    if (total && progressNotify)
    {
        PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, recordID, 0, xi::MsgBasic::RoeRecord);
        PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, progress, total, xi::MsgBasic::RoeProgress);
    }

    return result;
}

/************************************************************************
 *  Function: getEminenceProgress(record)
 *  Purpose :
 *  Example : player:getEminenceProgress(19)
 *  Notes   : returns nil if player does not have the record.
 ************************************************************************/

auto CLuaBaseEntity::getEminenceProgress(uint16 recordID) -> Maybe<uint32>
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return std::nullopt;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    if (roeutils::HasEminenceRecord(PChar, recordID))
    {
        return roeutils::GetEminenceRecordProgress(PChar, recordID);
    }

    // TODO: Verify that 0-return is acceptable in previous nil-cases (Its not)
    return std::nullopt;
}

/************************************************************************
 *  Function: hasEminenceRecord(record)
 *  Purpose : Returns true if the record is active
 *  Example : player:hasEminenceRecord(19)
 ************************************************************************/

auto CLuaBaseEntity::hasEminenceRecord(uint16 recordID) -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    return roeutils::HasEminenceRecord(PChar, recordID);
}

/************************************************************************
 *  Function: triggerRoeEvent(eventID, {["reqName"] = value})
 *  Purpose : Triggers roeutils::event()
 *  Example : player:triggerRoeEvent(19)
 *  Note    : This only supports int/string datagram events at the moment!
 ************************************************************************/

void CLuaBaseEntity::triggerRoeEvent(uint8 eventNum, const sol::object& reqTable)
{
    RoeDatagramList roeEventData({});
    ROE_EVENT       eventID = static_cast<ROE_EVENT>(eventNum);

    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        return;
    }

    if (reqTable.get_type() == sol::type::table)
    {
        for (const auto& kv : reqTable.as<sol::table>())
        {
            if (kv.first.get_type() == sol::type::string)
            {
                if (kv.second.get_type() == sol::type::number)
                {
                    roeEventData.emplace_back(kv.first.as<std::string>(), kv.second.as<uint32>());
                }
                else if (kv.second.get_type() == sol::type::string)
                {
                    roeEventData.emplace_back(kv.first.as<std::string>(), kv.second.as<std::string>());
                }
            }
        }
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    roeutils::event(eventID, PChar, roeEventData);
}

/************************************************************************
 *  Function: setUnityLeader(leaderID)
 *  Purpose : Sets a player's Unity Leader
 *  Example : player:setUnityLeader(4)
 ************************************************************************/

void CLuaBaseEntity::setUnityLeader(uint8 leaderID)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    // Update Unity Trust, assumes that values have been cleared
    if (PChar->profile.unity_leader > 0)
    {
        uint8 oldUnity = PChar->profile.unity_leader - 1;
        charutils::delSpell(PChar, ROE_TRUST_ID[oldUnity]);
        charutils::DeleteSpell(PChar, ROE_TRUST_ID[oldUnity]);
    }

    charutils::SetUnityLeader(PChar, leaderID);
    roeutils::UpdateUnityTrust(PChar);
}

/************************************************************************
 *  Function: getUnityLeader()
 *  Purpose : Gets a player's Unity Leader
 *  Example : player:getUnityLeader()
 ************************************************************************/

auto CLuaBaseEntity::getUnityLeader() -> uint8
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    return PChar->profile.unity_leader;
}

/************************************************************************
 *  Function: getUnityRank()
 *  Purpose : Gets the current rank of the player's Unity, if a parameter
 *          : is specified, returns the rank of that unity
 *  Example : player:getUnityRank()
 ************************************************************************/

auto CLuaBaseEntity::getUnityRank(const sol::object& unityObj) -> Maybe<uint8>
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return std::nullopt;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    uint8 unity = (unityObj != sol::lua_nil) ? unityObj.as<uint8>() : PChar->profile.unity_leader;

    if (unity >= 1 && unity <= 11)
    {
        return roeutils::RoeSystem.unityLeaderRank[unity - 1];
    }

    return std::nullopt;
}

/************************************************************************
 *  Function: getClaimedDeedMask()
 *  Purpose : Gets a table of uint32 corresponding to claimed deeds of
 *            heroism rewards.
 *  Example : player:getClaimedDeedMask()
 ************************************************************************/

auto CLuaBaseEntity::getClaimedDeedMask() -> sol::table
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Attempt to get claimed deed mask for Non-PC.");
        return sol::lua_nil;
    }

    auto* PChar     = static_cast<CCharEntity*>(m_PBaseEntity);
    auto  maskTable = lua.create_table();
    for (uint8 i = 0; i < 5; ++i)
    {
        maskTable.add(PChar->m_claimedDeeds[i]);
    }

    return maskTable;
}

/************************************************************************
 *  Function: toggleReceivedDeedRewards()
 *  Purpose : Sets bit corresponding to showing or hiding received deed rewards
 *  Example : player:toggleReceivedDeedRewards()
 ************************************************************************/

void CLuaBaseEntity::toggleReceivedDeedRewards()
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Attempt to toggle hide/show received rewards for Non-PC.");
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    // Bit0 is unused in the 1st and 5th array value.  Packing this setting into
    // the first bit of the first array index.
    PChar->m_claimedDeeds[0] ^= 1;

    constexpr auto query = db::Query("UPDATE char_unlocks SET claimed_deeds = ? WHERE charid = ? LIMIT 1");
    db::preparedStmt(query, PChar->m_claimedDeeds, PChar->id);
}

/************************************************************************
 *  Function: setClaimedDeed()
 *  Purpose : Sets bit corresponding to a deed of heroism reward as claimed
 *  Example : player:setClaimedDeed(1)
 ************************************************************************/

void CLuaBaseEntity::setClaimedDeed(uint16 deedBitNum)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Attempt to set claimed deed mask for Non-PC.");
        return;
    }

    auto* PChar  = static_cast<CCharEntity*>(m_PBaseEntity);
    uint8 index  = deedBitNum / 32;
    uint8 setBit = deedBitNum % 32;

    PChar->m_claimedDeeds[index] |= (1 << setBit);

    constexpr auto query = db::Query("UPDATE char_unlocks SET claimed_deeds = ? WHERE charid = ? LIMIT 1");
    db::preparedStmt(query, PChar->m_claimedDeeds, PChar->id);
}

/************************************************************************
 *  Function: resetClaimedDeeds()
 *  Purpose : Clears existing rewards that can be reset, and increments the reset
 *            value to increase future cost for the player.
 *  Example : player:resetClaimedDeeds()
 ************************************************************************/

void CLuaBaseEntity::resetClaimedDeeds()
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Attempt to set claimed deed mask for Non-PC.");
        return;
    }

    auto*  PChar     = static_cast<CCharEntity*>(m_PBaseEntity);
    uint32 numResets = (PChar->m_claimedDeeds[4] >> 18) + 1;

    // First two bits of m_claimedDeeds[3] are not resettable.
    PChar->m_claimedDeeds[3] = PChar->m_claimedDeeds[3] & 0b11;
    PChar->m_claimedDeeds[4] = numResets << 18;

    constexpr auto query = db::Query("UPDATE char_unlocks SET claimed_deeds = ? WHERE charid = ? LIMIT 1");
    db::preparedStmt(query, PChar->m_claimedDeeds, PChar->id);
}

/************************************************************************
 *  Function: setUniqueEvent()
 *  Purpose : Sets and saves unique event tracking value into database
 *  Example : player:setUniqueEvent(xi.uniqueEvent.TUCKER_INTRO_DIALOGUE)
 ************************************************************************/
void CLuaBaseEntity::setUniqueEvent(uint16 uniqueEventId)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Attempt to set Unique Event mask for Non-PC.");
        return;
    }

    auto* PChar  = static_cast<CCharEntity*>(m_PBaseEntity);
    uint8 index  = uniqueEventId / 32;
    uint8 setBit = uniqueEventId % 32;

    PChar->m_uniqueEvents[index] |= (1 << setBit);

    constexpr auto query = db::Query("UPDATE char_unlocks SET unique_event = ? WHERE charid = ? LIMIT 1");
    db::preparedStmt(query, PChar->m_uniqueEvents, PChar->id);
}

/************************************************************************
 *  Function: delUniqueEvent()
 *  Purpose : Removes and saves unique event tracking value into database
 *  Example : player:delUniqueEvent(xi.uniqueEvent.TUCKER_INTRO_DIALOGUE)
 *  NOTE    : This should never be used outside of debugging!
 ************************************************************************/
void CLuaBaseEntity::delUniqueEvent(uint16 uniqueEventId)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Attempt to del from Unique Event mask for Non-PC.");
        return;
    }

    auto* PChar  = static_cast<CCharEntity*>(m_PBaseEntity);
    uint8 index  = uniqueEventId / 32;
    uint8 setBit = uniqueEventId % 32;

    PChar->m_uniqueEvents[index] &= ~(1 << setBit);

    constexpr auto query = db::Query("UPDATE char_unlocks SET unique_event = ? WHERE charid = ? LIMIT 1");
    db::preparedStmt(query, PChar->m_uniqueEvents, PChar->id);
}

/************************************************************************
 *  Function: hasCompletedUniqueEvent()
 *  Purpose : Returns true if the player has seen his event before
 *  Example : if player:hasUniqueEvent(xi.uniqueEvent.TUCKER_INTRO_DIALOGUE) then
 *  NOTE    : This should never be used outside of debugging!
 ************************************************************************/
auto CLuaBaseEntity::hasCompletedUniqueEvent(uint16 uniqueEventId) -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Attempt to compare Unique Event mask for Non-PC.");
        return false;
    }

    auto* PChar  = static_cast<CCharEntity*>(m_PBaseEntity);
    uint8 index  = uniqueEventId / 32;
    uint8 setBit = uniqueEventId % 32;

    return PChar->m_uniqueEvents[index] & (1 << setBit);
}

/************************************************************************
 *  Function: addAssault()
 *  Purpose : Adds an assault mission to the player's log
 *  Example : player:addAssault(bit.rshift(option,4))
 *  Notes   : See scripts/zones/Aht_Urhgan_Whitegate/npcs/Famad.lua
 ************************************************************************/

void CLuaBaseEntity::addAssault(const uint8 missionID) const
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    if (PChar->m_assaultLog.current != 0)
    {
        ShowWarning("Lua::addAssault: player has a current assault");
    }

    PChar->m_assaultLog.current = missionID;
    charutils::SendPartialMissionLog(PChar, MissionLog::Assault, false);
    charutils::SaveMissionsList(PChar);
}

/************************************************************************
 *  Function: delAssault()
 *  Purpose : Deletes an assault mission from a player's log
 *  Example : player:delAssault(currentAssault)
 ************************************************************************/

void CLuaBaseEntity::delAssault(uint8 missionID)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar   = static_cast<CCharEntity*>(m_PBaseEntity);
    auto  current = static_cast<uint8>(PChar->m_assaultLog.current);

    if (current == missionID)
    {
        PChar->m_assaultLog.current = 0;
        charutils::SendPartialMissionLog(PChar, MissionLog::Assault, false);
    }

    charutils::SaveMissionsList(PChar);
}

/************************************************************************
 *  Function: getCurrentAssault()
 *  Purpose : Returns the current assault mission for the player
 *  Example : local assaultid = player:getCurrentAssault()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getCurrentAssault() -> uint8
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    return static_cast<uint8>(PChar->m_assaultLog.current);
}

/************************************************************************
 *  Function: hasCompletedAssault()
 *  Purpose : Returns true if a player has completed a specified assault
 *  Example : if v:hasCompletedAssault(v:getCurrentAssault()) then
 *  Notes   : See scripts/zones/Leujaoam_Sanctum/npcs/rune_of_release.lua
 ************************************************************************/

auto CLuaBaseEntity::hasCompletedAssault(uint8 missionID) -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    return static_cast<CCharEntity*>(m_PBaseEntity)->m_assaultLog.complete[missionID];
}

/************************************************************************
 *  Function: completeAssault()
 *  Purpose : Completes the current assault mission for the player
 *  Example : player:completeAssault(currentAssault)
 *  Notes   : See scripts/zones/Aht_Urhgan_Whitegate/npcs/Rytaal.lua
 ************************************************************************/

void CLuaBaseEntity::completeAssault(const uint8 missionID) const
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    if (PChar->m_assaultLog.current != missionID)
    {
        ShowWarning("Lua::completeAssault: completion of not current assault");
    }

    PChar->m_assaultLog.current             = 0;
    PChar->m_assaultLog.complete[missionID] = true;
    charutils::SendPartialMissionLog(PChar, MissionLog::Assault, false);
    charutils::SendPartialMissionLog(PChar, MissionLog::Assault, true);
    charutils::SaveMissionsList(PChar);
}

/************************************************************************
 *  Function: addKeyItem()
 *  Purpose : Adds a key item to the player
 *  Example : player:addKeyItem(xi.keyItem.MOGHANCEMENT_FIRE)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::addKeyItem(const xi::KeyItem keyItemID) const
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    uint8 table = static_cast<uint16_t>(keyItemID) >> 9;

    if (table >= PChar->keys.tables.size())
    {
        ShowErrorFmt("CLuaBaseEntity::addKeyItem() - Index {} exceeds key items table capacity.", table);
        return;
    }

    charutils::addKeyItem(PChar, keyItemID);
    PChar->pushPacket<GP_SERV_COMMAND_SCENARIOITEM>(PChar, table);

    if (table == 6)
    {
        PChar->pushPacket<GP_SERV_COMMAND_MOUNT_DATA>(PChar);
    }

    charutils::SaveKeyItems(PChar);
}

/************************************************************************
 *  Function: hasKeyItem()
 *  Purpose : Returns true if a player has a specified key item
 *  Example : if (player:hasKeyItem(xi.keyItem.TORN_PAPER)) then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::hasKeyItem(const xi::KeyItem keyItemID) const -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    return charutils::hasKeyItem(static_cast<CCharEntity*>(m_PBaseEntity), keyItemID) != 0;
}

/************************************************************************
 *  Function: delKeyItem()
 *  Purpose : Deletes a key item from the player
 *  Example : player:delKeyItem(xi.keyItem.SUNBEAM_FRAGMENT)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::delKeyItem(const xi::KeyItem keyItemID) const
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    uint8 table = static_cast<uint16_t>(keyItemID) >> 9;

    if (table >= PChar->keys.tables.size())
    {
        ShowErrorFmt("CLuaBaseEntity::delKeyItem() - Index {} exceeds key items table capacity.", table);
        return;
    }

    charutils::delKeyItem(PChar, keyItemID);
    PChar->pushPacket<GP_SERV_COMMAND_SCENARIOITEM>(PChar, table);

    charutils::SaveKeyItems(PChar);
}

/************************************************************************
 *  Function: seenKeyItem()
 *  Purpose : Returns true if a player has peeked at the key item
 *  Example : if player:seenKeyItem(xi.keyItem.LETTER_FROM_ROH_LATTEH) then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::seenKeyItem(const xi::KeyItem keyItemID) const -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("CLuaBaseEntity::seenKeyItem() - Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    return charutils::seenKeyItem(static_cast<CCharEntity*>(m_PBaseEntity), keyItemID) != 0;
}

/************************************************************************
 *  Function: unseenKeyItem()
 *  Purpose : Restores a key item to unseen status
 *  Example : player:unseenKeyItem(xi.keyItem.MOGHANCEMENT_FIRE)
 *  Notes   : Some things just can't be unseen... (not implemented though)
 ************************************************************************/

void CLuaBaseEntity::unseenKeyItem(const xi::KeyItem keyItemID) const
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    uint8 table = static_cast<uint16_t>(keyItemID) >> 9;

    if (table >= PChar->keys.tables.size())
    {
        ShowErrorFmt("CLuaBaseEntity::unseenKeyItem() - Index {} exceeds key items table capacity.", table);
        return;
    }

    charutils::unseenKeyItem(PChar, keyItemID);
    PChar->pushPacket<GP_SERV_COMMAND_SCENARIOITEM>(PChar, table);

    charutils::SaveKeyItems(PChar);
}

/************************************************************************
 *  Function: addExp()
 *  Purpose : Adds a set amount of XP to the player
 *  Example : player:addExp(math.randomInt(500, 1000), false)
 *  Notes   : allowLimitPoints defaults to true. Set false for EXP only.
 *            The script must send the gain message when false.
 ************************************************************************/

void CLuaBaseEntity::addExp(uint32 exp, const sol::object& allowLimitPointsObj)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto*      PChar            = static_cast<CCharEntity*>(m_PBaseEntity);
    const bool allowLimitPoints = allowLimitPointsObj.is<bool>() ? allowLimitPointsObj.as<bool>() : true;

    charutils::AddExperiencePoints(false, false, true, PChar, m_PBaseEntity, exp, EMobDifficulty::TooWeak, false, allowLimitPoints);
}

/************************************************************************
 *  Function: addCapacityPoints()
 *  Purpose : Adds a set amount of Capacity Points to the player
 *  Example : player:addCapacity(1000)
 *  Notes   : Used for RoE rewards
 ************************************************************************/

void CLuaBaseEntity::addCapacityPoints(uint32 capacity)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    charutils::AddCapacityPoints(PChar, m_PBaseEntity, capacity);
}

/************************************************************************
 *  Function: delExp()
 *  Purpose : Takes XP from a player
 *  Example : player:delExp(amount)
 *  Notes   : Used only in GM command takexp.lua
 ************************************************************************/

void CLuaBaseEntity::delExp(uint32 exp)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    charutils::DelExperiencePoints(PChar, 0, std::clamp<uint16>(exp, 0, 65535));
}

/************************************************************************
 *  Function: getMerit()
 *  Purpose : Checks for the existence of a merit and returns the value
 *  Example : caster:getMerit(xi.merit.DOTON_EFFECT)
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getMerit(uint16 merit) -> int32
{
    if (m_PBaseEntity->objtype == TYPE_PC)
    {
        auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

        return PChar->PMeritPoints->GetMeritValue(static_cast<xi::Merit>(merit), PChar);
    }

    return 0;
}

/************************************************************************
 *  Function: getMeritCount()
 *  Purpose : Returns the current value of merits a player has
 *  Example : player:getMeritCount()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getMeritCount() -> uint8
{
    if (m_PBaseEntity->objtype == TYPE_PC)
    {
        auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

        return PChar->PMeritPoints->GetMeritPoints();
    }

    return 0;
}

/************************************************************************
 *  Function: setMerits()
 *  Purpose : Sets the merit points for a player to a specified amount
 *  Example : player:setMerits(30)
 *  Notes   : Used in GM command and Nomad Moogle for Genkai quest
 ************************************************************************/

void CLuaBaseEntity::setMerits(uint8 numPoints)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    PChar->PMeritPoints->SetMeritPoints(numPoints);
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::MERITS>(PChar);
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::MONSTROSITY1>(PChar);
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::MONSTROSITY2>(PChar);

    charutils::SaveCharExp(PChar, PChar->GetMJob());
}

/************************************************************************
 *  Function: getSpentJobPoints()
 *  Purpose : Returns the total value of all job points spent
 *  Example : player:getSpentJobPoints()
 *  Notes   :
 ************************************************************************/
auto CLuaBaseEntity::getSpentJobPoints() -> uint16
{
    if (m_PBaseEntity->objtype == TYPE_PC)
    {
        CCharEntity* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

        if (PChar->GetMLevel() < 99) // account for Level Sync
        {
            return 0;
        }
        return PChar->PJobPoints->GetJobPointsSpent();
    }

    return 0;
}

/************************************************************************
 *  Function: getJobPointLevel()
 *  Purpose : Returns the current value a specific job point
 *  Example : player:getJobPointLevel(xi.jp.MIGHTY_STRIKES_EFFECT)
 *  Notes   :
 ************************************************************************/
auto CLuaBaseEntity::getJobPointLevel(uint16 jpType) -> uint8
{
    if (m_PBaseEntity->objtype == TYPE_PC)
    {
        CCharEntity* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
        return PChar->PJobPoints->GetJobPointValue(static_cast<xi::JobPoint>(jpType));
    }

    return 0;
}

/************************************************************************
 *  Function: setCapacityPoints()
 *  Purpose : Sets the capacity points for a player to a specified amount
 *  Example : player:setCapacityPoints(5000)
 *  Notes   : Used in GM command
 ************************************************************************/

void CLuaBaseEntity::setCapacityPoints(uint16 amount)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowDebug("Warning: Attempt to set Capacity Points for non-PC type!");
        return;
    }

    CCharEntity* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    PChar->PJobPoints->SetCapacityPoints(amount);
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::JOB_POINTS>(PChar);
}

/************************************************************************
 *  Function: setJobPoints()
 *  Purpose : Sets the job points for a player to a specified amount
 *  Example : player:setJobPoints(30)
 *  Notes   : Used in GM command
 ************************************************************************/

void CLuaBaseEntity::setJobPoints(uint16 amount)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowDebug("Warning: Attempt to set Job Points for non-PC type!");
        return;
    }

    CCharEntity* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    PChar->PJobPoints->SetJobPoints(amount);
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::JOB_POINTS>(PChar);
}

/************************************************************************
 *  Function: addJobPoints()
 *  Purpose : Adds job points to a player based on job, amount entered
 *  Example : player:addJobPoints(17, 30)
 *  Notes   : Used for GM command
 ************************************************************************/
void CLuaBaseEntity::addJobPoints(uint8 jobID, uint16 amount)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowDebug("Warning: Attempt to add Job Points for non-PC type!");
        return;
    }

    CCharEntity* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    PChar->PJobPoints->AddJobPoints(jobID, amount);
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::JOB_POINTS>(PChar);
}

/************************************************************************
 *  Function: delJobPoints()
 *  Purpose : Deletes job points from a player based on job, amount entered
 *  Example : player:delJobPoints(17, 30)
 *  Notes   : Used in NPC Oboro
 ************************************************************************/
void CLuaBaseEntity::delJobPoints(uint8 jobID, uint16 amount)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowDebug("Warning: Attempt to delete Job Points from non-PC type!");
        return;
    }

    CCharEntity* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    PChar->PJobPoints->DelJobPoints(jobID, amount);
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::JOB_POINTS>(PChar);
}

/************************************************************************
 *  Function: getJobPoints()
 *  Purpose : Gets the jobs points from a player based on a specific job entered
 *  Example : player:getJobPoints(17)
 *  Notes   : Used in NPC Oboro
 ************************************************************************/
auto CLuaBaseEntity::getJobPoints(xi::Job jobID) -> uint16
{
    if (m_PBaseEntity->objtype == TYPE_PC)
    {
        CCharEntity* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
        return PChar->PJobPoints->GetJobPointsByJob(static_cast<uint8>(jobID));
    }
    return 0;
}

/************************************************************************
 *  Function: masterJob()
 *  Purpose : Fully masters / unlocks player's current job
 *  Example : player:masterJob()
 *  Notes   : Used in GM command
 ************************************************************************/

void CLuaBaseEntity::masterJob()
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowDebug("Warning: Attempt to master job for non-PC type!");
        return;
    }

    CCharEntity* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    auto jpCategory = 0x020 * static_cast<uint8>(PChar->GetMJob());
    for (auto i = jpCategory; i < jpCategory + 0xA; i++)
    {
        auto points       = PChar->PJobPoints->GetJobPointType(static_cast<xi::JobPoint>(i));
        auto pointsNeeded = 20 - points->value;
        auto currentJP    = PChar->PJobPoints->GetJobPoints();

        for (auto x = 0; x < pointsNeeded; x++)
        {
            auto cost = JobPointCost(points->value);
            PChar->PJobPoints->SetJobPoints(currentJP + cost);
            PChar->PJobPoints->RaiseJobPoint(static_cast<xi::JobPoint>(i));
        }
    }

    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::JOB_POINTS>(PChar);
}

/************************************************************************
 *  Function: getGil()
 *  Purpose : Returns the total amount of a gil a player has
 *  Example : player:getGil()
 *  Notes   : Used mostly as a control to make sure player has enough gil
 ************************************************************************/

auto CLuaBaseEntity::getGil() -> uint32
{
    if (m_PBaseEntity->objtype == TYPE_PC)
    {
        CItem* item = static_cast<CCharEntity*>(m_PBaseEntity)->getStorage(xi::Container::Inventory)->GetItem(0);

        if (item == nullptr) // Player has no money
        {
            return 0;
        }
        else if (!item->isType(ITEM_CURRENCY))
        {
            ShowCritical("lua::getGil : Item in currency slot is not gil!");
            return 0;
        }

        return item->getQuantity();
    }

    if (m_PBaseEntity->objtype == TYPE_MOB)
    {
        auto* PMob = dynamic_cast<CMobEntity*>(m_PBaseEntity);
        if (PMob && PMob->CanStealGil())
        {
            return PMob->GetRandomGil();
        }
    }

    return 0;
}

namespace
{

auto adjustGil(ItemClaimTransaction& transaction, const int32 gil) -> bool
{
    if (gil >= 0)
    {
        return transaction.earn(static_cast<uint32>(gil));
    }

    return transaction.pay(static_cast<uint32>(-gil));
}

} // namespace

/************************************************************************
 *  Function: addGil()
 *  Purpose : Add a specified amount of gil to the player
 *  Example : player:addGil(500)
 *  Notes   : Use messageSpecial() to display the 'obtained' message
 ************************************************************************/

void CLuaBaseEntity::addGil(int32 gil)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    CItem* item = static_cast<CCharEntity*>(m_PBaseEntity)->getStorage(xi::Container::Inventory)->GetItem(0);

    if (item == nullptr || !item->isType(ITEM_CURRENCY))
    {
        ShowCritical("lua::addGil : No Gil in currency slot");
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    auto transaction = ItemClaimTransaction::start(PChar);
    if (!transaction || !adjustGil(*transaction, gil) || !transaction->commit())
    {
        ShowErrorFmt("CLuaBaseEntity: could not adjust gil for {}", PChar->getName());
    }
}

/************************************************************************
 *  Function: setGil()
 *  Purpose : Sets a player's current gil to a specified value
 *  Example : player:setGil(1)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::setGil(int32 amount)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    CItem* item = static_cast<CCharEntity*>(m_PBaseEntity)->getStorage(xi::Container::Inventory)->GetItem(0);

    if (item == nullptr || !item->isType(ITEM_CURRENCY))
    {
        ShowCritical("lua::setGil : No Gil in currency slot");
        return;
    }

    int32 gil   = amount - item->getQuantity();
    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    auto transaction = ItemClaimTransaction::start(PChar);
    if (!transaction || !adjustGil(*transaction, gil) || !transaction->commit())
    {
        ShowErrorFmt("CLuaBaseEntity: could not adjust gil for {}", PChar->getName());
    }
}

/************************************************************************
 *  Function: delGil()
 *  Purpose : Takes a specified amount of gil from the player
 *  Example : player:delGil(100)
 *  Notes   : Returns false and takes nothing if the player cannot afford it
 ************************************************************************/

auto CLuaBaseEntity::delGil(int32 gil) -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    if (gil < 0)
    {
        ShowError("lua::delGil : Negative Gil (%i) passed to function", gil);
        return false;
    }

    auto*  PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    CItem* PItem = PChar->getStorage(xi::Container::Inventory)->GetItem(0);

    if (PItem == nullptr || !PItem->isType(ITEM_CURRENCY))
    {
        ShowCritical("lua::delGil : No Gil in currency slot");
        return false;
    }

    if (static_cast<int32>(PItem->getQuantity()) < gil)
    {
        return false;
    }

    auto transaction = ItemClaimTransaction::start(PChar);

    return transaction && transaction->pay(gil) && transaction->commit();
}

/************************************************************************
 *  Function: getCurrency()
 *  Purpose : Get a player's current balance of a specified type
 *  Example : player:getCurrency("cruor") -- Must pass a string value
 *  Notes   : See char_points.sql for all currency types
 ************************************************************************/

auto CLuaBaseEntity::getCurrency(const std::string& currencyType) -> int32
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    return charutils::GetPoints(PChar, currencyType.c_str());
}

/************************************************************************
 *  Function: addCurrency()
 *  Purpose : Add a specified amount to a player's currency balance
 *  Example : player:addCurrency("traverser_stones",3)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::addCurrency(const std::string& currencyType, int32 amount, const sol::object& maxObj)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    int32 maxPoints = maxObj.get_type() == sol::type::number ? maxObj.as<int32>() : std::numeric_limits<int32>::max();

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    charutils::AddPoints(PChar, currencyType.c_str(), amount, maxPoints);
}

/************************************************************************
 *  Function: setCurrency()
 *  Purpose : Set a player's currency to a specified amount
 *  Example : player:setCurrency("zeni_points",400)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::setCurrency(const std::string& currencyType, int32 amount)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    charutils::SetPoints(PChar, currencyType.c_str(), amount);
}

/************************************************************************
 *  Function: delCurrency()
 *  Purpose : Remove a specified amount from a player's currency balance
 *  Example : player:delCurrency("traverser_stones",2)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::delCurrency(const std::string& currencyType, int32 amount)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    charutils::AddPoints(PChar, currencyType.c_str(), -amount);
}

/************************************************************************
 *  Function: getCP()
 *  Purpose : Returns the current amount of conquest points for a player
 *  Example : player:getCP()
 *  Notes   : Current nation only
 ************************************************************************/

auto CLuaBaseEntity::getCP() -> int32
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    return charutils::GetPoints(PChar, charutils::GetConquestPointsName(PChar).c_str());
}

/************************************************************************
 *  Function: addCP()
 *  Purpose : Adds a specified amount of conquest points to the player
 *  Example : player:addCP(50)
 *  Notes   : Current nation only
 ************************************************************************/

void CLuaBaseEntity::addCP(int32 cp)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    charutils::AddPoints(PChar, charutils::GetConquestPointsName(PChar).c_str(), cp);
    PChar->pushPacket<GP_SERV_COMMAND_CONQUEST>(PChar);
}

/************************************************************************
 *  Function: delCP()
 *  Purpose : Takes conquest points from a player
 *  Example : player:delCP(2500)
 *  Notes   : Current nation only
 ************************************************************************/

void CLuaBaseEntity::delCP(int32 cp)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    charutils::AddPoints(PChar, charutils::GetConquestPointsName(PChar).c_str(), -cp);
    PChar->pushPacket<GP_SERV_COMMAND_CONQUEST>(PChar);
}

/************************************************************************
 *  Function: gainConquestInfluence()
 *  Purpose : Adds conquest influence to the player's nation and current region
 *  Example : player:gainConquestInfluence(50)
 *  Notes   : Applies the player's Moghancement region bonus.
 ************************************************************************/

void CLuaBaseEntity::gainConquestInfluence(int32 points)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    if (points <= 0)
    {
        ShowWarning("gainConquestInfluence: non-positive amount (%d) ignored.", points);
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    conquest::GainInfluencePoints(PChar, static_cast<uint32>(points));
}

/************************************************************************
 *  Function: addConquestMobKills()
 *  Purpose : Adds mob kills to the player's current region
 *  Example : player:addConquestMobKills(25)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::addConquestMobKills(int32 count)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    conquest::AddMobKills(count, zoneutils::GetCurrentRegion(m_PBaseEntity->getZone()));
}

/************************************************************************
 *  Function: getSeals()
 *  Purpose : Returns the current seal balance for a player
 *  Example : player:getSeals(type)
 *  Notes   : 0 = Beast; 1 = Kindred; 2 = KCrest; 3 = HKCrest; 4 = SKCrest
 ************************************************************************/

auto CLuaBaseEntity::getSeals(uint8 sealType) -> int32
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    auto* PChar  = static_cast<CCharEntity*>(m_PBaseEntity);
    int32 amount = 0;

    switch (sealType)
    {
        case 0:
            amount = charutils::GetPoints(PChar, "beastman_seal");
            break;
        case 1:
            amount = charutils::GetPoints(PChar, "kindred_seal");
            break;
        case 2:
            amount = charutils::GetPoints(PChar, "kindred_crest");
            break;
        case 3:
            amount = charutils::GetPoints(PChar, "high_kindred_crest");
            break;
        case 4:
            amount = charutils::GetPoints(PChar, "sacred_kindred_crest");
            break;
        default:
            break;
    }

    return amount;
}

/************************************************************************
 *  Function: addSeals()
 *  Purpose : Adds to the player's seal balance
 *  Example : player:addSeals(amount, type)
 *  Notes   : 0 = Beast; 1 = Kindred; 2 = KCrest; 3 = HKCrest; 4 = SKCrest
 ************************************************************************/

void CLuaBaseEntity::addSeals(int32 points, uint8 sealType)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    switch (sealType)
    {
        case 0:
            charutils::AddPoints(PChar, "beastman_seal", points);
            break;
        case 1:
            charutils::AddPoints(PChar, "kindred_seal", points);
            break;
        case 2:
            charutils::AddPoints(PChar, "kindred_crest", points);
            break;
        case 3:
            charutils::AddPoints(PChar, "high_kindred_crest", points);
            break;
        case 4:
            charutils::AddPoints(PChar, "sacred_kindred_crest", points);
            break;
        default:
            break;
    }
}

/************************************************************************
 *  Function: delSeals()
 *  Purpose : Takes seals from a player's balance
 *  Example : player:delSeals(amount, type)
 *  Notes   : 0 = Beast; 1 = Kindred; 2 = KCrest; 3 = HKCrest; 4 = SKCrest
 ************************************************************************/

void CLuaBaseEntity::delSeals(int32 points, uint8 sealType)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    switch (sealType)
    {
        case 0:
            charutils::AddPoints(PChar, "beastman_seal", -points);
            break;
        case 1:
            charutils::AddPoints(PChar, "kindred_seal", -points);
            break;
        case 2:
            charutils::AddPoints(PChar, "kindred_crest", -points);
            break;
        case 3:
            charutils::AddPoints(PChar, "high_kindred_crest", -points);
            break;
        case 4:
            charutils::AddPoints(PChar, "sacred_kindred_crest", -points);
            break;
        default:
            break;
    }
}

/************************************************************************
 *  Function: getAssaultPoint()
 *  Purpose : Get the player's current assault points balance
 *  Example : player:getAssaultPoint(4)
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getAssaultPoint(uint8 region) -> int32
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    auto* PChar  = static_cast<CCharEntity*>(m_PBaseEntity);
    int32 points = 0;

    switch (region)
    {
        case 0:
            points = charutils::GetPoints(PChar, "leujaoam_assault_point");
            break;
        case 1:
            points = charutils::GetPoints(PChar, "mamool_assault_point");
            break;
        case 2:
            points = charutils::GetPoints(PChar, "lebros_assault_point");
            break;
        case 3:
            points = charutils::GetPoints(PChar, "periqia_assault_point");
            break;
        case 4:
            points = charutils::GetPoints(PChar, "ilrusi_assault_point");
            break;
        default:
            break;
    }

    return points;
}

/************************************************************************
 *  Function: addAssaultPoint()
 *  Purpose : Add a specified amount of Assault points to a defined region
 *  Example : player:addAssaultPoint(0,300)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::addAssaultPoint(uint8 region, int32 points)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    switch (region)
    {
        case 0:
            charutils::AddPoints(PChar, "leujaoam_assault_point", points);
            break;
        case 1:
            charutils::AddPoints(PChar, "mamool_assault_point", points);
            break;
        case 2:
            charutils::AddPoints(PChar, "lebros_assault_point", points);
            break;
        case 3:
            charutils::AddPoints(PChar, "periqia_assault_point", points);
            break;
        case 4:
            charutils::AddPoints(PChar, "ilrusi_assault_point", points);
            break;
        default:
            break;
    }
}

/************************************************************************
 *  Function: delAssaultPoint()
 *  Purpose : Subtract Assault points from a particular region
 *  Example : player:delAssaultPoint(0,300)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::delAssaultPoint(uint8 region, int32 points)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    switch (region)
    {
        case 0:
            charutils::AddPoints(PChar, "leujaoam_assault_point", -points);
            break;
        case 1:
            charutils::AddPoints(PChar, "mamool_assault_point", -points);
            break;
        case 2:
            charutils::AddPoints(PChar, "lebros_assault_point", -points);
            break;
        case 3:
            charutils::AddPoints(PChar, "periqia_assault_point", -points);
            break;
        case 4:
            charutils::AddPoints(PChar, "ilrusi_assault_point", -points);
            break;
        default:
            break;
    }
}

/************************************************************************
 *  Function: addGuildPoints()
 *  Purpose : Add guild points based on the item in a specified slot ID
 *  Example : player:addGuildPoints(GuildID,SlotID)
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::addGuildPoints(const uint8 guildId, const uint8 slotId) const -> std::tuple<uint8, int16>
{
    if (auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        auto* transaction = PChar->activeTransaction<NpcTradeTransaction>();
        if (!transaction)
        {
            return { 0, 0 };
        }

        const CGuild* PGuild              = guildutils::GetGuild(guildId);
        auto [itemQuantity, earnedPoints] = PGuild->addGuildPoints(PChar, transaction->item(slotId), transaction->quantity(slotId));

        return { itemQuantity, earnedPoints };
    }

    ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
    return { 0, 0 };
}

/************************************************************************
 *  Function: getHP()
 *  Purpose : Returns current Hit Points of an Entity
 *  Example : player:getHP()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getHP() -> int32
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    return static_cast<CBattleEntity*>(m_PBaseEntity)->health.hp;
}

/************************************************************************
 *  Function: getHPP()
 *  Purpose : Returns current Hit Points Percentage of Entity
 *  Example : player:getHPP()
 *  Notes   : Hit Points / Max Hit Points, rounded up to whole integer
 ************************************************************************/

auto CLuaBaseEntity::getHPP() -> uint8
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    return static_cast<CBattleEntity*>(m_PBaseEntity)->GetHPP();
}

/************************************************************************
 *  Function: getMaxHP()
 *  Purpose : Returns the Max Hit Points of an Entity
 *  Example : player:getMaxHP()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getMaxHP() -> int32
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    return static_cast<CBattleEntity*>(m_PBaseEntity)->GetMaxHP();
}

/************************************************************************
 *  Function: getBaseHP()
 *  Purpose : Returns the Base Hit Points of an Entity
 *  Example : player:getBaseHP()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getBaseHP() -> int32
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    auto* PEntity = static_cast<CBattleEntity*>(m_PBaseEntity);

    return PEntity->health.maxhp;
}

/************************************************************************
 *  Function: addHP()
 *  Purpose : Adds to the Hit Points of an Entity
 *  Example : player:addHP(500)
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::addHP(int32 hpAdd) -> int32
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    auto* PBattle = static_cast<CBattleEntity*>(m_PBaseEntity);

    int32 result = PBattle->addHP(hpAdd);

    // will always remove sleep effect
    PBattle->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::SleepI);
    PBattle->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::SleepIi);
    PBattle->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Lullaby);

    return result;
}

/************************************************************************
 *  Function: addHPLeaveSleeping()
 *  Purpose : Adds to the Hit Points of an Entity but does not wake it up
 *  Example : player:addHPLeaveSleeping(500)
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::addHPLeaveSleeping(int32 hpAdd) -> int32
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    auto* PBattle = static_cast<CBattleEntity*>(m_PBaseEntity);

    return PBattle->addHP(hpAdd);
}

/************************************************************************
 *  Function: setHP()
 *  Purpose : Sets the Hit Points of an Entity
 *  Example : player:setHP(player:getMaxHP())
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::setHP(int32 value)
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return;
    }

    auto* PBattle = static_cast<CBattleEntity*>(m_PBaseEntity);

    PBattle->health.hp = 0;
    PBattle->addHP(value);
    m_PBaseEntity->updatemask |= UPDATE_HP;

    // When setting the HP to 0 the entity "falls to the ground" so the last attacker needs to be cleared
    if (value == 0)
    {
        PBattle->lastAttackerId_.clean();
    }
}

/************************************************************************
 *  Function: die()
 *  Purpose : Kills a player, describing the circumstances of the death
 *  Example : player:die({ expLoss = false, mijin = true })
 *  Notes   : Only the given keys are changed. Death will occur on the next tick.
 ************************************************************************/

void CLuaBaseEntity::die(const sol::object& params)
{
    auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity);
    if (!PChar)
    {
        ShowWarning("Invalid Entity (%s) calling function.", m_PBaseEntity->getName());
        return;
    }

    if (params.is<sol::table>())
    {
        const auto table  = params.as<sol::table>();
        auto       staged = PChar->nextDeath().value_or(DeathParams{});

        staged.losesExp = table.get_or("expLoss", staged.losesExp);
        staged.mijin    = table.get_or("mijin", staged.mijin);

        PChar->setNextDeath(staged);
    }

    setHP(0);
}

/************************************************************************
 *  Function: setMaxHP()
 *  Purpose : Sets the Maximum Hit Points of an Entity
 *  Example : player:setMaxHP(100)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::setMaxHP(int32 value)
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return;
    }

    auto* PBattle = static_cast<CBattleEntity*>(m_PBaseEntity);

    PBattle->health.maxhp = std::max(1, value);
    PBattle->UpdateHealth();
}

/************************************************************************
 *  Function: restoreHP()
 *  Purpose : Restores the Hit Points of an Entity by a specified amount
 *  Example : player:restoreHP(1000)
 *  Notes   : Returns amount restored if not dead
 ************************************************************************/

auto CLuaBaseEntity::restoreHP(int32 restoreAmt) -> int32
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    if (m_PBaseEntity->animation != xi::Animation::Death)
    {
        int32 result = static_cast<CBattleEntity*>(m_PBaseEntity)->addHP(restoreAmt);

        return result;
    }

    return 0;
}

/************************************************************************
 *  Function: delHP()
 *  Purpose : Subtracts from the Hit Points of an Entity
 *  Example : player:delHP(500)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::delHP(int32 delAmt)
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return;
    }

    static_cast<CBattleEntity*>(m_PBaseEntity)->takeDamage(delAmt);
}

/************************************************************************
 *  Function: takeDamage()
 *  Purpose : Takes damage from the provided attacker. If no attacker is provided then it clears the last attacker.
 *  Example : target:takeDamage(500, attacker=nil, attackType=ATTACK_NONE, damageType=DAMAGE_NONE, flags={wakeUp=true})
 ************************************************************************/

void CLuaBaseEntity::takeDamage(int32 damage, const sol::object& attacker, const sol::object& atkType, const sol::object& dmgType, const sol::object& flags)
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return;
    }

    // Attempt to retrieve the attacker
    CBattleEntity* PAttacker = nullptr;
    if (attacker != sol::lua_nil)
    {
        CLuaBaseEntity* PLuaAttacker = attacker.as<CLuaBaseEntity*>();

        if (PLuaAttacker == nullptr || PLuaAttacker->m_PBaseEntity->objtype == TYPE_NPC)
        {
            ShowWarning("CLuaBaseEntity::takeDamage() - PLuaAttacker was null, or was NPC.");
            return;
        }

        PAttacker = dynamic_cast<CBattleEntity*>(PLuaAttacker->m_PBaseEntity);
    }

    CBattleEntity* PDefender = static_cast<CBattleEntity*>(m_PBaseEntity);

    // Check for special flags which may prevent damage from waking up the target
    bool wakeUp        = true;
    bool breakBind     = true;
    bool removePetrify = false;

    // TODO: Unused in current code, needs testing; change type to sol::table?
    //       Find a way to make this better! (Optional keys as well?)
    if (flags != sol::lua_nil)
    {
        auto flag_map = flags.as<std::map<std::string, bool>>();

        wakeUp        = flag_map["wakeUp"];
        removePetrify = flag_map["removePetrify"];
        breakBind     = flag_map["breakBind"];
    }

    // Check to see if the target has a nightmare effect active, reset wakeUp accordingly
    // see mobskills/nightmare.lua for full explanation
    if (PDefender->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::SleepI) &&
        PDefender->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::SleepI)->GetTier() >= 4) // Tier 4 = Player Avatar Nightmare
    {
        // Don't break nightmare sleep from any dmg that doesn't break bind (DoT damage)
        if (breakBind == false)
        {
            wakeUp = false;
        }

        // Diabolos NM/mob ability
        // "Damage will not wake you up from Nightmare, only Cure and Benediction (Benediction will also remove the Bio effect)."
        if (wakeUp == true &&
            PDefender->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::SleepI)->GetTier() >= 11) // Tier 11 = Diabolos NM Nightmare
        {
            wakeUp = false;
        }
    }

    if (PDefender->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Petrification) &&
        PDefender->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Petrification)->GetSubPower() == 1)
    {
        removePetrify = true;
    }

    xi::AttackType attackType = (atkType != sol::lua_nil) ? static_cast<xi::AttackType>(atkType.as<uint8>()) : xi::AttackType::None;
    xi::DamageType damageType = (dmgType != sol::lua_nil) ? static_cast<xi::DamageType>(dmgType.as<uint8>()) : xi::DamageType::None;

    PDefender->takeDamage(damage, PAttacker, attackType, damageType);

    // liberate target when applicable
    if (damage > 0)
    {
        if (wakeUp)
        {
            PDefender->StatusEffectContainer->WakeUp();
        }

        if (removePetrify)
        {
            PDefender->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Petrification);
        }
    }

    // Bind has a chance to break from all direct attacks, even if they don't deal damage
    if (PAttacker && breakBind)
    {
        battleutils::BindBreakCheck(PAttacker, PDefender);
    }
}

/************************************************************************
 *  Function: hideHP()
 *  Purpose : Toggles the display of the Hit Points bar for a Mob or NPC
 *  Example : mob:hideHP(true)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::hideHP(bool value)
{
    if (m_PBaseEntity->objtype != TYPE_MOB && m_PBaseEntity->objtype != TYPE_NPC)
    {
        ShowWarning("Attempt to hide HP for invalid entity (%s)", m_PBaseEntity->getName());
        return;
    }

    if (m_PBaseEntity->objtype == TYPE_MOB)
    {
        static_cast<CMobEntity*>(m_PBaseEntity)->HideHP(value);
    }
    else if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        static_cast<CNpcEntity*>(m_PBaseEntity)->hideHP(value);
    }
    m_PBaseEntity->updatemask |= UPDATE_HP;
}

auto CLuaBaseEntity::getDeathType() -> int32
{
    return static_cast<CMobEntity*>(m_PBaseEntity)->GetDeathType();
}

void CLuaBaseEntity::setDeathType(int32 value)
{
    static_cast<CMobEntity*>(m_PBaseEntity)->SetDeathType(value);
}

/************************************************************************
 *  Function: getMP()
 *  Purpose : Returns the current Mana Points of an entity
 *  Example : player:getMP()
 ************************************************************************/

auto CLuaBaseEntity::getMP() -> int32
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    return static_cast<CBattleEntity*>(m_PBaseEntity)->health.mp;
}

/************************************************************************
 *  Function: getMPP()
 *  Purpose : Returns current Mana Points Percentage of Entity
 *  Example : player:getMPP()
 *  Notes   : Mana Points / Max Mana Points, rounded up to whole integer
 ************************************************************************/

auto CLuaBaseEntity::getMPP() -> uint8
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    return static_cast<CBattleEntity*>(m_PBaseEntity)->GetMPP();
}

/************************************************************************
 *  Function: getMaxMP()
 *  Purpose : Returns the Max Mana Points of an entity
 *  Example : player:getMaxMP()
 ************************************************************************/

auto CLuaBaseEntity::getMaxMP() -> int32
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    return static_cast<CBattleEntity*>(m_PBaseEntity)->GetMaxMP();
}

/************************************************************************
 *  Function: getBaseMP()
 *  Purpose : Returns the Base Mana Points of an entity
 *  Example : player:getBaseMP()
 ************************************************************************/

auto CLuaBaseEntity::getBaseMP() -> int32
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    auto* PEntity = static_cast<CBattleEntity*>(m_PBaseEntity);
    return PEntity->health.maxmp;
}

/************************************************************************
 *  Function: addMP()
 *  Purpose : Adds Mana Points to an entity
 *  Example : player:addMP(50)
 ************************************************************************/

auto CLuaBaseEntity::addMP(int32 amount) -> int32
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    return static_cast<CBattleEntity*>(m_PBaseEntity)->addMP(amount);
}

/************************************************************************
 *  Function: setMP()
 *  Purpose : Sets the Mana Points of an entity to a specified amount
 *  Example : player:setMP(player:getMaxMP())
 ************************************************************************/

void CLuaBaseEntity::setMP(int32 value)
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return;
    }

    auto* PBattle = static_cast<CBattleEntity*>(m_PBaseEntity);

    PBattle->health.mp = 0;
    PBattle->addMP(value);
}

/************************************************************************
 *  Function: setMaxMP()
 *  Purpose : Sets the Maximum Mana Points of an Entity
 *  Example : player:setMaxMP(100)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::setMaxMP(int32 value)
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return;
    }

    auto* PBattle = static_cast<CBattleEntity*>(m_PBaseEntity);

    PBattle->health.maxmp = std::max(0, value);
    PBattle->UpdateHealth();
}

/************************************************************************
 *  Function: restoreMP()
 *  Purpose : Restores Mana Points to a player
 *  Example : player:restoreMP(player:getMaxHP() - player:getHP())
 *  Notes   : Returns the restored amount if not dead
 ************************************************************************/

auto CLuaBaseEntity::restoreMP(int32 amount) -> int32
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    if (m_PBaseEntity->animation != xi::Animation::Death)
    {
        return static_cast<CBattleEntity*>(m_PBaseEntity)->addMP(amount);
    }

    return 0;
}

/************************************************************************
 *  Function: delMP()
 *  Purpose : Subtracts Mana Points from an Entity
 *  Example : player:delMP(1000)
 ************************************************************************/

auto CLuaBaseEntity::delMP(int32 amount) -> int32
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    return static_cast<CBattleEntity*>(m_PBaseEntity)->addMP(-amount);
}

/************************************************************************
 *  Function: getTP()
 *  Purpose : Returns the current Tactical Points of an Entity
 *  Example : if player:getTP() > 1000 then
 ************************************************************************/

auto CLuaBaseEntity::getTP() -> float
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    auto* PBattle = static_cast<CBattleEntity*>(m_PBaseEntity);
    return static_cast<float>(PBattle->health.tp);
}

/************************************************************************
 *  Function: addTP()
 *  Purpose : Adds Tactical Points to an Entity
 *  Example : player:addTP(1000) - Icarus Wing
 ************************************************************************/

auto CLuaBaseEntity::addTP(int16 amount) -> int16
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    return static_cast<CBattleEntity*>(m_PBaseEntity)->addTP(amount);
}

/************************************************************************
 *  Function: setTP()
 *  Purpose : Sets the Tactical Points of an entity
 *  Example : player:setTP(1000)
 ************************************************************************/

void CLuaBaseEntity::setTP(int16 value)
{
    if (auto* PBattle = dynamic_cast<CBattleEntity*>(m_PBaseEntity))
    {
        PBattle->health.tp = value;
        PBattle->updatemask |= UPDATE_HP;
    }
}

/************************************************************************
 *  Function: delTP()
 *  Purpose : Subtracts Tactical Points from an Entity
 *  Example : player:delTP(50)
 ************************************************************************/

auto CLuaBaseEntity::delTP(int16 amount) -> int16
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    return static_cast<CBattleEntity*>(m_PBaseEntity)->addTP(-amount);
}

/************************************************************************
 *  Function: updateHealth()
 *  Purpose : Forces a health update for an Entity
 *  Example : target:updateHealth()
 *  Notes   : Currently only used in Spirit Surge; Health update for
 *  Notes   : Level Sync is handled by CParty::SetSyncTarget
 ************************************************************************/

void CLuaBaseEntity::updateHealth()
{
    if (auto* PBattle = dynamic_cast<CBattleEntity*>(m_PBaseEntity))
    {
        PBattle->UpdateHealth();
    }
    else
    {
        ShowError("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
    }
}

/************************************************************************
 *  Function: getAverageItemLevel()
 *  Purpose : Returns the weighted item level value displayed in stats
 *  Example : target:getAverageItemLevel()
 ************************************************************************/
auto CLuaBaseEntity::getAverageItemLevel() -> uint8
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        return 0;
    }

    return charutils::getItemLevelDifference(static_cast<CCharEntity*>(m_PBaseEntity)) + 99;
}

/************************************************************************
 *  Function: capSkill()
 *  Purpose : Caps a particular skill for a PC
 *  Example : player:capSkill(xi.skill.DAGGER)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::capSkill(uint8 skill)
{
    if (skill < MAX_SKILLTYPE)
    {
        auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity);

        if (!PChar)
        {
            ShowWarning("CLuaBaseEntity::capSkill() - m_PBaseEntity is not a player.");
            return;
        }

        // CItemWeapon* PItem = ((CBattleEntity*)m_PBaseEntity)->m_Weapons[SLOT_MAIN];
        /* let's just ignore this part for the moment
        //remove modifiers if valid
        if(skill>=1 && skill<=12 && PItem!=nullptr && static_cast<uint8>(PItem->getSkillType())==skill){
            PChar->delModifier(Mod::ATT, PChar->GetSkill(skill));
            PChar->delModifier(Mod::ACC, PChar->GetSkill(skill));
        }
        */
        uint16 maxSkill                   = 10 * battleutils::GetMaxSkill((xi::SkillType)skill, PChar->GetMJob(), PChar->GetMLevel());
        PChar->RealSkills.skill[skill]    = maxSkill; // set to capped
        PChar->WorkingSkills.skill[skill] = maxSkill / 10;
        PChar->WorkingSkills.skill[skill] |= 0x8000; // set blue capped flag
        PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS2>(PChar);
        charutils::CheckWeaponSkill(PChar, skill);
        /* and ignore this part
        //reapply modifiers if valid
        if(skill>=1 && skill<=12 && PItem!=nullptr && static_cast<uint8>(PItem->getSkillType())==skill){
            PChar->addModifier(Mod::ATT, PChar->GetSkill(skill));
            PChar->addModifier(Mod::ACC, PChar->GetSkill(skill));
        }
        */
        charutils::SaveCharSkills(PChar, skill); // save to db
    }
}

/************************************************************************
 *  Function: capAllSkills()
 *  Purpose : Cap all skills for a PC
 *  Example : player:capAllSkills()
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::capAllSkills() const
{
    if (auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        for (uint8 i = static_cast<uint8>(xi::SkillType::HandToHand); i <= static_cast<uint8>(xi::SkillType::Handbell); ++i) // For xi::SkillType::HandToHand (1) - xi::SkillType::Handbell (45)
        {
            constexpr auto query = db::Query(
                "INSERT INTO char_skills "
                "SET "
                "charid = ?, "
                "skillid = ?, "
                "value = ?, "
                "rank = ? "
                "ON DUPLICATE KEY UPDATE value = ?, rank = ?");

            db::preparedStmt(query, PChar->id, i, 5000, PChar->RealSkills.rank[i], 5000, PChar->RealSkills.rank[i]);

            uint16 maxSkill               = 10 * battleutils::GetMaxSkill(static_cast<xi::SkillType>(i), PChar->GetMJob(), PChar->GetMLevel());
            PChar->RealSkills.skill[i]    = maxSkill; // set to capped
            PChar->WorkingSkills.skill[i] = maxSkill / 10;
            PChar->WorkingSkills.skill[i] |= 0x8000; // set blue capped flag
        }

        charutils::CheckWeaponSkill(PChar, static_cast<uint8>(xi::SkillType::None));
        PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS2>(PChar);
        return;
    }

    ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
}

/************************************************************************
 *  Function: getSkillLevel()
 *  Purpose : Returns the level for a specified skill of a PC
 *  Example : player:getSkillLevel(xi.skill.ENHANCING_MAGIC)
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getSkillLevel(uint16 skillId) -> uint16
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid entity calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    if (skillId >= MAX_SKILLTYPE)
    {
        ShowWarning("skillId (%d) exceeds MAX_SKILLTYPE.", skillId);
        return 0;
    }

    return static_cast<CBattleEntity*>(m_PBaseEntity)->GetSkill(static_cast<xi::SkillType>(skillId));
}

/************************************************************************
 *  Function: setSkillLevel()
 *  Purpose : Sets a particular skill for a PC
 *  Example : player:setSkillLevel(xi.skill.ENHANCING_MAGIC, 200)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::setSkillLevel(uint8 SkillID, uint16 SkillAmount)
{
    if (m_PBaseEntity->objtype != TYPE_PC || SkillID >= MAX_SKILLTYPE)
    {
        ShowWarning("CLuaBaseEntity::setSkillLevel() - Non-PC or Invalid SkillID passed to function.");
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    PChar->RealSkills.skill[SkillID]    = SkillAmount;
    PChar->WorkingSkills.skill[SkillID] = (SkillAmount / 10) * 0x20 + PChar->WorkingSkills.rank[SkillID];

    jobpointutils::RefreshGiftMods(PChar);
    charutils::BuildingCharSkillsTable(PChar);
    charutils::CheckWeaponSkill(PChar, SkillID);
    charutils::SaveCharSkills(PChar, SkillID);

    PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS2>(PChar);
}

/************************************************************************
 *  Function: getMaxSkillLevel()
 *  Purpose : Returns the Max Skill Level for a PC's current main job
 *  Example : master:getMaxSkillLevel(avatar:getMainLvl(), xi.job.SMN, xi.skill.SUMMONING_MAGIC)
 *  Notes   : Used in Meteor, summons, and some Mob TP moves
 ************************************************************************/

auto CLuaBaseEntity::getMaxSkillLevel(uint8 level, uint8 jobId, uint8 skillId) -> uint16
{
    auto skill = static_cast<xi::SkillType>(skillId);
    auto job   = static_cast<xi::Job>(jobId);

    return battleutils::GetMaxSkill(skill, job, level);
}

/************************************************************************
 *  Function: getSkillRank()
 *  Purpose : Returns the Real Rank for a particular skill
 *  Example : player:getSkillRank(craftID)
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getSkillRank(uint8 rankID) -> uint8
{
    auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity);
    if (PChar)
    {
        return PChar->RealSkills.rank[rankID];
    }
    return 0;
}

/************************************************************************
 *  Function: setSkillRank()
 *  Purpose : Sets a Skill Rank for a particular skill
 *  Example : player:setSkillRank(xi.skill.DIG, 20)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::setSkillRank(uint8 skillID, uint8 newrank)
{
    if (auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        PChar->WorkingSkills.rank[skillID]  = newrank;
        PChar->WorkingSkills.skill[skillID] = (PChar->RealSkills.skill[skillID] / 10) * 0x20 + newrank;
        PChar->RealSkills.rank[skillID]     = newrank;

        jobpointutils::RefreshGiftMods(PChar);
        charutils::BuildingCharSkillsTable(PChar);
        charutils::SaveCharSkills(PChar, skillID);
        PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS2>(PChar);
    }
}

/************************************************************************
 *  Function: getCharSkillLevel()
 *  Purpose : Returns the level for a particular skill
 *  Example : player:getCharSkillLevel(xi.skill.DIG)
 *  Notes   : Only used for Chocobo Digging currently
 ************************************************************************/

auto CLuaBaseEntity::getCharSkillLevel(uint8 skillID) -> uint16
{
    if (m_PBaseEntity->objtype == TYPE_PC)
    {
        auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

        return PChar->RealSkills.skill[skillID];
    }

    return 0;
}

/************************************************************************
 *  Function: addLearnedWeaponskill()
 *  Purpose : Manually add a new weaponskill for the player using WSID
 *  Example : player:addLearnedWeaponskill(xi.wsUnlock.DECIMATION)
 *  Notes   : Do not see implemented in any script
 ************************************************************************/

void CLuaBaseEntity::addLearnedWeaponskill(uint8 wsUnlockId)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    charutils::addLearnedWeaponskill(PChar, wsUnlockId);
    charutils::BuildingCharWeaponSkills(PChar);
    charutils::SaveLearnedAbilities(PChar);
    PChar->pushPacket<GP_SERV_COMMAND_COMMAND_DATA>(PChar);
}

/************************************************************************
 *  Function: hasLearnedWeaponskill()
 *  Purpose : Returns true if a player has learned a particular weaponskill
 *  Example : if player:hasLearnedWeaponskill(xi.wsUnlock.DECIMATION) then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::hasLearnedWeaponskill(uint8 wsUnlockId) -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    return (charutils::hasLearnedWeaponskill(static_cast<CCharEntity*>(m_PBaseEntity), wsUnlockId) != 0);
}

/************************************************************************
 *  Function: delLearnedWeaponskill()
 *  Purpose : Removes a learned weaponskill from the player
 *  Example : player:delLearnedWeaponskill(xi.wsUnlock.ASURAN_FISTS)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::delLearnedWeaponskill(uint8 wsUnlockId)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    charutils::delLearnedWeaponskill(PChar, wsUnlockId);
    charutils::BuildingCharWeaponSkills(PChar);
    charutils::SaveLearnedAbilities(PChar);
    PChar->pushPacket<GP_SERV_COMMAND_COMMAND_DATA>(PChar);
}

/************************************************************************
 *  Function: trySkillUp()
 *  Purpose : Attempts to increase skill for <skill> based on compared mob <level>
 *  Example : player:trySkillUp(xi.skill.HAND_TO_HAND, 50)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::trySkillUp(uint8 skill, uint8 level, const sol::object& forceSkillUpObj, const sol::object& useSubSkillObj)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        // Do not attempt to skillup for non-PCs
        return;
    }

    bool forceSkillUp = (forceSkillUpObj != sol::lua_nil) ? forceSkillUpObj.as<bool>() : false;
    bool useSubSkill  = (useSubSkillObj != sol::lua_nil) ? forceSkillUpObj.as<bool>() : false;

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    charutils::TrySkillUP(PChar, static_cast<xi::SkillType>(skill), level, forceSkillUp, useSubSkill);
}

/************************************************************************
 *  Function: addWeaponSkillPoints()
 *  Purpose : Removes a learned weaponskill from the player
 *  Example : player:addWeaponSkillPoints(xi.slot.MAIN, 300)
 *  Notes   : Returns true if points were successfully added.
 ************************************************************************/

auto CLuaBaseEntity::addWeaponSkillPoints(uint8 slotID, uint16 points) -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    auto  slot  = static_cast<SLOTTYPE>(slotID);

    return charutils::AddWeaponSkillPoints(PChar, slot, points);
}

/************************************************************************
 *  Function: addLearnedAbility()
 *  Purpose : Adds a new learned ability to the player
 *  Example : target:addLearnedAbility(89) -- Chaos Roll
 *  Notes   : Used exclusively for Corsair Die usage
 ************************************************************************/

void CLuaBaseEntity::addLearnedAbility(uint16 abilityID)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    if (charutils::addLearnedAbility(PChar, abilityID))
    {
        charutils::addAbility(PChar, abilityID);
        charutils::SaveLearnedAbilities(PChar);
        PChar->pushPacket<GP_SERV_COMMAND_COMMAND_DATA>(PChar);
        PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 0, xi::MsgBasic::LearnsNewAbility);
    }
}

/************************************************************************
 *  Function: hasLearnedAbility()
 *  Purpose : Returns true if player has a particular learned ability
 *  Example : target:hasLearnedAbility(84) -- Healer's Roll
 *  Notes   : Although canLearnAbility is similar, they have distinct diff
 ************************************************************************/

auto CLuaBaseEntity::hasLearnedAbility(uint16 abilityID) -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    return charutils::hasLearnedAbility(static_cast<CCharEntity*>(m_PBaseEntity), abilityID) != 0;
}

/************************************************************************
 *  Function: canLearnAbility()
 *  Purpose : Returns true if player can learn the ability
 *  Example : if player:canLearnAbility(89) then -- Chaos Roll
 *  Notes   : Purpose doesn't match function, returns uint32 Message,
 *          : not bool type, according to header, 0 is can learn
 ************************************************************************/

auto CLuaBaseEntity::canLearnAbility(uint16 abilityID) -> uint32
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    uint32 Message = 0;

    if (charutils::hasLearnedAbility(static_cast<CCharEntity*>(m_PBaseEntity), abilityID))
    {
        Message = 444;
    }
    else if (!ability::CanLearnAbility(static_cast<CCharEntity*>(m_PBaseEntity), abilityID))
    {
        Message = 443;
    }

    return Message;
}

/************************************************************************
 *  Function: delLearnedAbility()
 *  Purpose : Removes a learned ability from the player
 *  Example : player:delLearnedAbility(89) -- Chaos Roll
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::delLearnedAbility(uint16 abilityID)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    if (charutils::delLearnedAbility(PChar, abilityID))
    {
        charutils::SaveLearnedAbilities(PChar);
        PChar->pushPacket<GP_SERV_COMMAND_COMMAND_DATA>(PChar);
    }
}

/************************************************************************
 *  Function: addSpell()
 *  Purpose : Adds a specified spell to the player
 *  Example : player:addSpell(128, { silentLog = true, saveToDB = false })
 *  Notes   : Optional config table accepts bools for: silentLog, saveToDB, sendUpdate.
 ************************************************************************/

void CLuaBaseEntity::addSpell(uint16 spellID, const sol::optional<sol::table>& paramTable)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    const auto coalesceParam = [](const sol::optional<sol::table>& maybeParamTable, const std::string& key, bool defaultValue) -> bool
    {
        if (maybeParamTable.has_value())
        {
            const auto& paramTable = *maybeParamTable;
            if (paramTable[key].valid())
            {
                return paramTable[key].get_or<bool>(defaultValue);
            }
        }
        return defaultValue;
    };

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    const bool silentLog  = coalesceParam(paramTable, "silentLog", /*defaultValue=*/false);
    const bool saveToDB   = coalesceParam(paramTable, "saveToDB", /*defaultValue=*/true);
    const bool sendUpdate = coalesceParam(paramTable, "sendUpdate", /*defaultValue=*/true);

    // Add spell to player's active spell list
    if (charutils::addSpell(PChar, spellID))
    {
        // Update player's client spell list
        if (sendUpdate)
        {
            PChar->pushPacket<GP_SERV_COMMAND_MAGIC_DATA>(PChar);
        }

        // Send a chat update "Player learns a new spell!"
        if (!silentLog)
        {
            PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 0, xi::MsgBasic::LearnsNewSpell);
        }

        if (saveToDB)
        {
            // Add spell to player's permanent learned spell list
            charutils::SaveSpell(PChar, spellID);
        }
    }
}

/************************************************************************
 *  Function: hasSpell()
 *  Purpose : Returns true if a player has learned a particular spell
 *  Example : if player:hasSpell(125) then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::hasSpell(uint16 spellID) -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    return charutils::hasSpell(static_cast<CCharEntity*>(m_PBaseEntity), spellID) != 0;
}

/************************************************************************
 *  Function: canLearnSpell()
 *  Purpose : Returns true if a player can learn a particular spell
 *  Example : if player:canLearnSpell(528) then
 *  Notes   : Just like learned ability, message or 0 (for can learn), not bool
 ************************************************************************/

auto CLuaBaseEntity::canLearnSpell(uint16 spellID) -> uint32
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    auto*  PChar   = static_cast<CCharEntity*>(m_PBaseEntity);
    uint32 Message = 0;

    if (charutils::hasSpell(PChar, spellID))
    {
        Message = 96;
    }
    else if (!spell::CanUseSpell(PChar, static_cast<xi::Spell>(spellID)))
    {
        Message = 95;
    }

    return Message;
}

/************************************************************************
 *  Function: delSpell()
 *  Purpose : Deletes a spell from a player's spell list
 *  Example : player:delSpell(528, { sendUpdate = false })
 *  Notes   : Optional config table accepts bools for: saveToDB, sendUpdate.
 ************************************************************************/

void CLuaBaseEntity::delSpell(uint16 spellID, const sol::optional<sol::table>& paramTable)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    const auto coalesceParam = [](const sol::optional<sol::table>& maybeParamTable, const std::string& key, bool defaultValue) -> bool
    {
        if (maybeParamTable.has_value())
        {
            const auto& paramTable = *maybeParamTable;
            if (paramTable[key].valid())
            {
                return paramTable[key].get_or<bool>(defaultValue);
            }
        }
        return defaultValue;
    };

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    const bool saveToDB   = coalesceParam(paramTable, "saveToDB", /*defaultValue=*/true);
    const bool sendUpdate = coalesceParam(paramTable, "sendUpdate", /*defaultValue=*/true);

    // Remove spell from player's active spell list
    if (charutils::delSpell(PChar, spellID))
    {
        // Update player's client spell list
        if (sendUpdate)
        {
            PChar->pushPacket<GP_SERV_COMMAND_MAGIC_DATA>(PChar);
        }

        // Remove spell from player's permanent learned spell list
        if (saveToDB)
        {
            charutils::DeleteSpell(PChar, spellID);
        }
    }
}

/************************************************************************
 *  Function: getSetBlueSpells()
 *  Purpose : Retrieves a players set BLU spell list (in the form of IDs)
 *  Example : local spells = player:getSetBlueSpells()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getSetBlueSpells() -> sol::table
{
    auto spellList = lua.create_table();

    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling getSetBlueSpells (%s).", m_PBaseEntity->getName());
        return spellList;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    for (auto spellId : PChar->m_SetBlueSpells)
    {
        if (spellId != 0)
        {
            spellList.add(spellId + 0x200); // 0x200 magic offset also in blueutils
        }
    }

    return spellList;
}

/************************************************************************
 *  Function: recalculateSkillsTable()
 *  Purpose : Recalculates skill tables to get new values and calculations
 *  Example : target:recalculateSkillsTable()
 *  Notes   : Used exclusively for Scholar abilities
 ************************************************************************/

void CLuaBaseEntity::recalculateSkillsTable()
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    charutils::BuildingCharSkillsTable(PChar);
    charutils::BuildingCharWeaponSkills(PChar);

    PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS2>(PChar);
    PChar->pushPacket<GP_SERV_COMMAND_ABIL_RECAST>(PChar);
    PChar->pushPacket<GP_SERV_COMMAND_COMMAND_DATA>(PChar);
}

/************************************************************************
 *  Function: recalculateAbilitiesTable()
 *  Purpose : Recalculates ability tables to get new values and calculations
 *  Example : target:recalculateAbilitiesTable()
 *  Notes   : Used exlusively for Scholar abilities and Astral Flow
 ************************************************************************/

void CLuaBaseEntity::recalculateAbilitiesTable()
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    charutils::BuildingCharAbilityTable(PChar);
    charutils::BuildingCharTraitsTable(PChar);
    charutils::BuildingCharWeaponSkills(PChar);

    if (PChar->PPet != nullptr && PChar->PPet->objtype == TYPE_PET)
    {
        auto* PPetEntity = static_cast<CPetEntity*>(PChar->PPet);

        charutils::BuildingCharPetAbilityTable(PChar, PPetEntity, PPetEntity->petID());
    }

    PChar->pushPacket<GP_SERV_COMMAND_COMMAND_DATA>(PChar);
}

/************************************************************************
 *  Function: getEntitiesInRange()
 *  Purpose : Returns a Lua table of entities within range of the base entity
 *  Example : local players = npc:getEntitiesInRange(target, aoeType, radiusOrigin, distance, findFlags, validTargets)
 *
 *  WARNING : APART FROM THIS ONE EXCEPTION, ALL TARGET AND PATH FINDING SHOULD BE DONE EXCLUSIVELY IN CORE
 *
 *  Notes   : This is primarily made for Dark Ixion's trample, but there may be valid uses for other mob sequences
 *               IN GENERAL, this function should not be used in persistent on-tick logic
 *            if the passed distance is nil or 0 (as well as many other combinations), empty table will be returned
 *            examples
 *      mob:getEntitiesInRange(nearbyPlayer, xi.aoeType.ROUND, xi.aoeRadius.ATTACKER, trampleRange, xi.findFlag.HIT_ALL, xi.targetType.PLAYER + xi.targetType.PLAYER_PARTY)
 *              The parameters should all be enums from xi.aoeType, xi.aoeRadius, xi.findFlag, and xi.targetType
 ************************************************************************/

auto CLuaBaseEntity::getEntitiesInRange(CLuaBaseEntity* PLuaEntityTarget, sol::variadic_args va) -> sol::table
{
    auto* baseEntity = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    auto  entities   = lua.create_table();
    if (!baseEntity || !baseEntity->PAI || !baseEntity->PAI->TargetFind)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return entities;
    }

    auto* PTarget = dynamic_cast<CBattleEntity*>(PLuaEntityTarget->GetBaseEntity());
    if (!PTarget)
    {
        ShowWarning("Invalid target entity in function (%s).", m_PBaseEntity->getName());
        return entities;
    }

    // Reset targetfind
    baseEntity->PAI->TargetFind->reset();

    // Standard targetfind call: AOE_RADIUS::TARGET, distance, flags, PSpell->getValidTarget()
    auto distance = va[2].is<float>() ? va[2].as<float>() : 0;
    if (distance < 0)
    {
        ShowWarning("Invalid distance in function call (%s).", m_PBaseEntity->getName());
        return entities;
    }

    auto findFlags    = va[3].is<uint8>() ? va[3].as<uint8>() : 0;
    auto validTargets = va[4].is<uint16>() ? static_cast<xi::TargetType>(va[4].as<uint16>()) : xi::TargetType::None;

    // Mob buff abilities also hit monster's pets
    if ((validTargets & xi::TargetType::Self) != xi::TargetType::None)
    {
        findFlags |= FINDFLAGS_PET;
    }

    if ((validTargets & xi::TargetType::IgnoreBattleid) == xi::TargetType::IgnoreBattleid)
    {
        findFlags |= FINDFLAGS_IGNORE_BATTLEID;
    }

    auto aoeType      = va[0].is<uint16>() ? va[0].as<uint16>() : 0;
    auto radiusOrigin = static_cast<AOE_RADIUS>(va[1].is<uint8>() ? va[1].as<uint8>() : 0);
    // Targetfind always adds the primary target, ensure that is valid
    if (radiusOrigin == AOE_RADIUS::TARGET || baseEntity->PAI->TargetFind->isWithinRange(&PTarget->loc.p, distance))
    {
        if (aoeType == AOE_TYPE::ROUND)
        {
            baseEntity->PAI->TargetFind->findWithinArea(PTarget, radiusOrigin, distance, findFlags, validTargets);
        }
        else if (aoeType == AOE_TYPE::ROUND || aoeType == AOE_TYPE::CONE)
        {
            float angle = 45.0f;
            baseEntity->PAI->TargetFind->findWithinCone(PTarget, distance, angle, findFlags, validTargets, aoeType);
        }
        else
        {
            if (baseEntity->objtype == TYPE_MOB && PTarget->objtype == TYPE_PC)
            {
                CBattleEntity* PCoverAbilityUser = battleutils::GetCoverAbilityUser(PTarget, baseEntity);
                if (PCoverAbilityUser != nullptr)
                {
                    PTarget = PCoverAbilityUser;
                }
            }

            baseEntity->PAI->TargetFind->findSingleTarget(PTarget, findFlags, validTargets);
        }
    }

    for (auto&& PTargetFound : baseEntity->PAI->TargetFind->m_targets)
    {
        entities.add(CLuaBaseEntity(PTargetFound));
    }

    return entities;
}

/************************************************************************
 *  Function: getParty()
 *  Purpose : Returns a Lua table of party member Entity objects
 *  Example : local party = player:getParty()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getParty() -> sol::table
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return sol::lua_nil;
    }

    // clang-format off
    auto table = lua.create_table();
    static_cast<CBattleEntity*>(m_PBaseEntity)->ForParty([&table](CBattleEntity* member)
    {
        table.add(CLuaBaseEntity(member));
    });
    // clang-format on

    return table;
}

/************************************************************************
 *  Function: getPartyWithTrusts()
 *  Purpose : Returns a Lua table of party member and trust Entity objects
 *  Example : local party = player:getPartyWithTrusts()
 *  Notes   : Removed index id, this might break things (idx started at 1)
 ************************************************************************/

auto CLuaBaseEntity::getPartyWithTrusts() -> sol::table
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return sol::lua_nil;
    }

    // clang-format off
    auto table = lua.create_table();
    static_cast<CCharEntity*>(m_PBaseEntity)->ForPartyWithTrusts([&table](CBattleEntity* member)
    {
        table.add(CLuaBaseEntity(member));
    });
    // clang-format on

    return table;
}

/************************************************************************
 *  Function: getPartySize()
 *  Purpose : Returns the count of members in the party
 *  Example : local count = player:getPartySize()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getPartySize(const sol::object& arg0) -> uint8
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    uint8 allianceparty = (arg0 == sol::lua_nil) ? 0 : arg0.as<uint8>();
    uint8 partysize     = 1;

    auto* PBattle = static_cast<CBattleEntity*>(m_PBaseEntity);

    if (PBattle->PParty != nullptr)
    {
        if (allianceparty == 0)
        {
            partysize = static_cast<uint8>(PBattle->PParty->members.size());
        }
        else if (PBattle->PParty->m_PAlliance != nullptr)
        {
            partysize = static_cast<uint8>(PBattle->PParty->m_PAlliance->partyList.at(allianceparty)->members.size());
        }
    }

    return partysize;
}

// A member who is zoning or on another map process can be absent from the local roster.
auto CLuaBaseEntity::isPartyOfTwoWith(const uint32 memberId) const -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC || memberId == m_PBaseEntity->id)
    {
        return false;
    }

    const auto rset = db::preparedStmt(
        "SELECT 1 FROM accounts_parties AS requester "
        "JOIN accounts_parties AS partner USING (partyid, allianceid) "
        "WHERE requester.charid = ? AND partner.charid = ? AND requester.partyid <> 0 "
        "AND (SELECT COUNT(*) FROM accounts_parties WHERE partyid = requester.partyid) = 2 "
        "AND (requester.allianceid = 0 OR NOT EXISTS "
        "(SELECT 1 FROM accounts_parties WHERE allianceid = requester.allianceid AND partyid <> requester.partyid))",
        m_PBaseEntity->id,
        memberId);
    return rset && rset->next();
}

/************************************************************************
 *  Function: hasPartyJob()
 *  Purpose : Loops over party members and returns true if job is found
 *  Example : if caster:hasPartyJob(xi.job.DRK) then
 *  Notes   : Highly useful for future addition of features
 ************************************************************************/

auto CLuaBaseEntity::hasPartyJob(uint8 job) -> bool
{
    auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity);
    if (!PChar)
    {
        if (auto* PTrust = dynamic_cast<CTrustEntity*>(m_PBaseEntity))
        {
            PChar = dynamic_cast<CCharEntity*>(PTrust->PMaster);
        }
    }

    if (!PChar || !PChar->PParty)
    {
        return false;
    }

    for (const auto& member : PChar->PParty->members)
    {
        if (auto* PTarget = dynamic_cast<CCharEntity*>(member))
        {
            if (static_cast<uint8>(PTarget->GetMJob()) == job)
            {
                return true;
            }

            for (auto* PTrust : PTarget->PTrusts)
            {
                if (static_cast<uint8>(PTrust->GetMJob()) == job)
                {
                    return true;
                }
            }
        }
    }

    return false;
}

/************************************************************************
 *  Function: getPartyMember()
 *  Purpose : Returns the object Entity of a Party Member from another Party/Alliance
 *  Example : player:getPartyMember(4?)
 *  Notes   : Passed value is position in party? What is this used for?
 ************************************************************************/

auto CLuaBaseEntity::getPartyMember(uint8 member, uint8 allianceparty) -> CBaseEntity*
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("CLuaBaseEntity::getPartyMember() - NPC calling function.");
        return nullptr;
    }

    CBattleEntity* PBattle     = static_cast<CBattleEntity*>(m_PBaseEntity);
    CBattleEntity* PTargetChar = nullptr;

    if (allianceparty == 0 && member == 0)
    {
        PTargetChar = PBattle;
    }
    else if (PBattle->PParty != nullptr)
    {
        if (allianceparty == 0 && member < PBattle->PParty->members.size())
        {
            PTargetChar = PBattle->PParty->members[member];
        }
        else if (PBattle->PParty->m_PAlliance != nullptr &&
                 member <= PBattle->PParty->m_PAlliance->partyList.at(allianceparty)->members.size())
        {
            PTargetChar = PBattle->PParty->m_PAlliance->partyList.at(allianceparty)->members[member];
        }
    }

    if (PTargetChar != nullptr)
    {
        return PTargetChar;
    }

    ShowError("Lua::getPartyMember :: Member or Alliance Number is not valid.");
    return nullptr;
}

/************************************************************************
 *  Function: getPartyLeader()
 *  Purpose : Returns the entity object of the party leader
 *  Example : local leader = player:getPartyLeader()
 *  Notes   : Todo: also add ability for find Alliance Leader via lua?
 ************************************************************************/

auto CLuaBaseEntity::getPartyLeader() -> CBaseEntity*
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("CLuaBaseEntity::getPartyLeader() - Non-PC called function.");
        return nullptr;
    }

    CCharEntity* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    if (PChar->PParty)
    {
        CBattleEntity* PLeader = PChar->PParty->GetLeader();
        if (PLeader != nullptr)
        {
            return PLeader;
        }
    }

    return nullptr;
}

/************************************************************************
 *  Function: forMembersInRange()
 *  Purpose : Apply function to party members within range
 *  Example : target:forMembersInRange(distance, function() end)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::forMembersInRange(float range, sol::function function)
{
    auto* target = static_cast<CBattleEntity*>(m_PBaseEntity);

    // clang-format off
    target->ForParty([&target, &range, &function](CBattleEntity* member)
    {
        if (target->loc.zone == member->loc.zone && isWithinDistance(target->loc.p, member->loc.p, range))
        {
            function(CLuaBaseEntity(member));
        }
    });
    // clang-format on
}

/************************************************************************
 *  Function: addPartyEffect()
 *  Purpose : Adds effect to members of the entire party
 *  Example : player:addPartyEffect(effect, 1, 2, 3, ...)?
 *  Notes   : Must have at least three members, scales to six max
 ************************************************************************/

void CLuaBaseEntity::addPartyEffect(sol::variadic_args va)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("CLuaBaseEntity::addPartyEffect() - Non-PC called function.");
        return;
    }

    std::vector<uint16> args(7, 0);

    uint8 idx = 0;
    for (const auto& v : va)
    {
        args[idx++] = v.get<uint16>();
    }

    CBattleEntity* PEntity = static_cast<CBattleEntity*>(m_PBaseEntity);

    PEntity->ForParty(
        [&](CBattleEntity* PMember)
        {
            PMember->StatusEffectContainer->AddStatusEffect(static_cast<xi::StatusEffect>(args[0]), args[1], args[2], std::chrono::seconds(args[3]), std::chrono::seconds(args[4]), args[5], args[6]);
        });
}

/************************************************************************
 *  Function: hasPartyEffect()
 *  Purpose : Returns true if all members of party have a specified effect
 *  Example : if player:hasPartyEffect(effect) then
 *  Notes   : Currently not used in any script
 ************************************************************************/

auto CLuaBaseEntity::hasPartyEffect(uint16 effectid) -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("CLuaBaseEntity::hasPartyEffect() - Non-PC called function.");
        return false;
    }

    CCharEntity* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    if (PChar->PParty != nullptr)
    {
        for (const auto& member : PChar->PParty->members)
        {
            if (member->loc.zone == PChar->loc.zone)
            {
                // Bail out if someone DOESN'T have the desired effect
                if (!member->StatusEffectContainer->HasStatusEffect(static_cast<xi::StatusEffect>(effectid)))
                {
                    return false;
                }
            }
        }
    }
    return true;
}

/************************************************************************
 *  Function: removePartyEffect()
 *  Purpose : Deletes specified effect from all party members
 *  Example : player:removePartyEffect(effect)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::removePartyEffect(uint16 effectid)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("CLuaBaseEntity::removePartyEffect() - Non-PC called function.");
        return;
    }

    CCharEntity* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    for (const auto& member : PChar->PParty->members)
    {
        if (member->loc.zone == PChar->loc.zone)
        {
            member->StatusEffectContainer->DelStatusEffect(static_cast<xi::StatusEffect>(effectid));
        }
    }
}

/************************************************************************
 *  Function: getAlliance()
 *  Purpose : Returns a Lua table of all members of the alliance
 *  Example : local alliance = player:getAlliance()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getAlliance() -> sol::table
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("CLuaBaseEntity::getAlliance() - NPC passed to function.");
        return lua.create_table();
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    auto table = lua.create_table();

    // clang-format off
    PChar->ForAlliance([&table](CBattleEntity* PMember)
    {
        table.add(CLuaBaseEntity(PMember));
    });
    // clang-format on

    return table;
}

/************************************************************************
 *  Function: getAllianceSize()
 *  Purpose : Returns the number of members in the alliance
 *  Example : local count = player:getAllianceSize()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getAllianceSize() -> uint8
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("CLuaBaseEntity::getAllianceSize() - NPC passed to function.");
        return 1;
    }

    auto* PBattle      = static_cast<CBattleEntity*>(m_PBaseEntity);
    uint8 alliancesize = 1;

    if (PBattle->PParty != nullptr)
    {
        if (PBattle->PParty->m_PAlliance != nullptr)
        {
            // Reset to use as counter..
            alliancesize = 0;
            for (const CParty* PParty : PBattle->PParty->m_PAlliance->partyList)
            {
                alliancesize += static_cast<uint8>(PParty->members.size());
            }
        }
        else
        {
            return static_cast<uint8>(PBattle->PParty->members.size());
        }
    }

    return alliancesize;
}

/************************************************************************
 *  Function: getLeaderID()
 *  Purpose : Returns the fallback id of the Alliance/Party or player
 *  Example : local leaderid = player:getLeaderID()
 *  Notes   : if the player is in an alliance, returns alliance ID
 *  Notes   : if the player is in a party and no alliance, returns party ID
 *  Notes   : if the player is not in a party, returns player ID
 ************************************************************************/

auto CLuaBaseEntity::getLeaderID() -> uint32
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    if (const CCharEntity* PChar = static_cast<CCharEntity*>(m_PBaseEntity))
    {
        if (PChar->PParty != nullptr)
        {
            if (PChar->PParty->m_PAlliance != nullptr)
            {
                return PChar->PParty->m_PAlliance->m_AllianceID;
            }

            return PChar->PParty->GetPartyID();
        }

        return PChar->id;
    }

    return 0;
}

/************************************************************************
 *  Function: getPartyLastMemberJoinedTime()
 *  Purpose : Get the epoch time point in seconds that the last PC joined the party (if any)
 *  Example : seconds_since_last_member_joined = GetSystemTime() - player:getPartyLastMemberJoinedTime()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getPartyLastMemberJoinedTime() -> uint32
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    if (PChar->PParty != nullptr)
    {
        return earth_time::timestamp(timer::to_utc(PChar->PParty->GetTimeLastMemberJoined()));
    }

    return 0;
}

/************************************************************************
 *  Function: reloadParty()
 *  Purpose : Display a new party in the event of alliance form/disband
 *  Example : Creates/Destroys the other parties being displayed
 *  Notes   : Only a function of the core at the moment - future plans?
 ************************************************************************/

void CLuaBaseEntity::reloadParty()
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    static_cast<CCharEntity*>(m_PBaseEntity)->ReloadPartyInc();
}

/************************************************************************
 *  Function: disableLevelSync()
 *  Purpose : Disables...wait for it...Level Sync
 *  Example : target:disableLevelSync()
 *  Notes   : Only used in scripts/effects/level_sync.lua
 ************************************************************************/

void CLuaBaseEntity::disableLevelSync()
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    if (PChar->PParty)
    {
        if (PChar->PParty->GetSyncTarget() == PChar)
        {
            PChar->PParty->SetSyncTarget("", MsgStd::LevelSyncRemoveLeftParty);
        }
        else
        {
            PChar->PParty->DisableSync();
        }
    }

    if (PChar->loc.zone)
    {
        PChar->loc.zone->PushPacket(PChar, CHAR_INRANGE, std::make_unique<CCharSyncPacket>(PChar, CharSyncRecipient::Others));
    }
}

/************************************************************************
 *  Function: checkSoloPartyAlliance()
 *  Purpose : Checks if Entity is solo, in a party, or in an alliance
 *  Example : local popularityCheck = player:checkSoloPartyAlliance()
 *  Notes   : Returns 0 (Solo), 1 (Party), or 2 (Alliance)
 ************************************************************************/

auto CLuaBaseEntity::checkSoloPartyAlliance() -> uint8
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    uint8 SoloPartyAlliance = 0;

    if (PChar->PParty != nullptr)
    {
        SoloPartyAlliance = 1;
        if (PChar->PParty->m_PAlliance != nullptr)
        {
            SoloPartyAlliance = 2;
        }
    }

    return SoloPartyAlliance;
}

/************************************************************************
 *  Function: checkKillCredit()
 *  Purpose : Used to determine if kill counts towards regimes/etc.
 *  Example : if player:checkKillCredit(mob) then
 *          : optionally specify lv diff and distance e.g.
 *          : player:checkKillCredit(mob, 15, 100)
 *  Notes   : Returns true if player is in range of sync target upon kill
 *  Notes   : and the mob is able to give exp to the members
 ************************************************************************/

auto CLuaBaseEntity::checkKillCredit(CLuaBaseEntity* PLuaBaseEntity, const sol::object& minRange) -> bool
{
    if (PLuaBaseEntity == nullptr)
    {
        ShowWarning("CLuaBaseEntity::checkKillCredit() - PLuaBaseEntity received null value.");
        return false;
    }

    if (m_PBaseEntity->objtype != TYPE_PC || (PLuaBaseEntity && PLuaBaseEntity->GetBaseEntity()->objtype != TYPE_MOB))
    {
        ShowWarning("CLuaBaseEntity::checkKillCredit() - Non-PC type calling function, or PLuaBaseEntity is not a MOB.");
        return false;
    }

    CCharEntity* PChar  = static_cast<CCharEntity*>(m_PBaseEntity);
    CMobEntity*  PMob   = static_cast<CMobEntity*>(PLuaBaseEntity->GetBaseEntity());
    float        range  = minRange.is<float>() ? minRange.as<float>() : 100;
    bool         credit = false;

    if (charutils::CheckMob(PMob->m_HiPCLvl, PMob) > EMobDifficulty::TooWeak && distance(PMob->loc.p, PChar->loc.p) < range && !PMob->GetCallForHelpFlag())
    {
        if (PChar->PParty && PChar->PParty->GetSyncTarget())
        {
            if (distance(PMob->loc.p, PChar->PParty->GetSyncTarget()->loc.p) < range && PChar->PParty->GetSyncTarget()->health.hp)
            {
                credit = true;
            }
        }
        else
        {
            credit = true;
        }
    }

    return credit;
}

/************************************************************************
 *  Function: checkDifficulty()
 *  Purpose : Checks the mobs difficulty
 *  Example : local difficulty = player:checkDifficulty(mob)
 *  Notes   : Returns a value based on the enum EMobDifficulty
 ************************************************************************/
auto CLuaBaseEntity::checkDifficulty(CLuaBaseEntity* PLuaBaseEntity) -> uint8
{
    if (PLuaBaseEntity == nullptr)
    {
        ShowWarning("CLuaBaseEntity::checkDifficulty() - PLuaBaseEntity received null value.");
        return 0;
    }

    CMobEntity*  PMob  = dynamic_cast<CMobEntity*>(PLuaBaseEntity->GetBaseEntity());
    CCharEntity* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity);

    if (PChar && PMob)
    {
        return static_cast<uint8>(charutils::CheckMob(PChar->GetMLevel(), PMob));
    }

    ShowError("Value is not valid");
    return 0;
}

/************************************************************************
 *  Function: getInstance()
 *  Purpose : Get the instance object that the Entity is part of
 *  Example : local instance = door:getInstance()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getInstance() -> CInstance*
{
    return m_PBaseEntity->PInstance;
}

/************************************************************************
 *  Function: setInstance()
 *  Purpose : Registers a character for an established instance
 *  Example : player:setInstance()
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::setInstance(CLuaInstance* PLuaInstance)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    CInstance*   PInstance   = PLuaInstance->GetInstance();
    CCharEntity* PChar       = static_cast<CCharEntity*>(m_PBaseEntity);
    m_PBaseEntity->PInstance = PInstance;

    if (PInstance && PChar)
    {
        PInstance->RegisterChar(PChar);
    }
}

/************************************************************************
 *  Function: createInstance()
 *  Purpose : Creates a new instance for a PC
 *  Example : player:createInstance(player:getCurrentAssault())
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::createInstance(uint16 instanceID)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    if (!instanceutils::IsValidInstanceID(instanceID))
    {
        ShowError("CLuaBaseEntity::createInstance: Invalid instanceID: %d", instanceID);
        return;
    }

    instanceutils::LoadInstance(instanceID, static_cast<CCharEntity*>(m_PBaseEntity));
}

/************************************************************************
 *  Function: instanceEntry()
 *  Purpose : Creates an instance entry packet for the player
 *  Example : player:instanceEntry(target,1)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::instanceEntry(CLuaBaseEntity* PLuaBaseEntity, uint32 response)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    CBaseEntity* PTarget = PLuaBaseEntity->m_PBaseEntity;

    static_cast<CCharEntity*>(m_PBaseEntity)->pushPacket<GP_SERV_COMMAND_REGISTRATION>(PTarget, response);
}

/************************************************************************
 *  Function: getConfrontationEffect()
 *  Purpose : None yet
 *  Example :
 *  Notes   : Not moved to scripts
 ************************************************************************/

auto CLuaBaseEntity::getConfrontationEffect() -> uint16
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    return static_cast<CBattleEntity*>(m_PBaseEntity)->StatusEffectContainer->GetConfrontationEffect();
}

/************************************************************************
 *  Function: copyConfrontationEffect()
 *  Purpose : None yet
 *  Example :
 *  Notes   : Not moved to scripts
 ************************************************************************/

auto CLuaBaseEntity::copyConfrontationEffect(uint16 targetID) -> uint16
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    auto*  PEntity = static_cast<CBattleEntity*>(m_PBaseEntity->GetEntity(targetID, TYPE_PC | TYPE_MOB));
    uint16 power   = 0;

    if (PEntity && PEntity->StatusEffectContainer->GetConfrontationEffect())
    {
        static_cast<CBattleEntity*>(m_PBaseEntity)->StatusEffectContainer->CopyConfrontationEffect(PEntity);
        power = PEntity->StatusEffectContainer->GetConfrontationEffect();
    }

    return power;
}

/************************************************************************
 *  Function: getBattlefield()
 *  Purpose : Returns a Battlefield Instance Object to the entity
 *  Example : local battlefield = player:getBattlefield()
 *  Notes   : Used to check if entity is inside a battlefield
 ************************************************************************/

auto CLuaBaseEntity::getBattlefield() const -> CBattlefield*
{
    return m_PBaseEntity->PBattlefield;
}

/************************************************************************
 *  Function: getRegisteredBattlefield()
 *  Purpose : Returns the battlefield the player is registered for, whether or not they still hold clearance
 *  Example : local battlefield = player:getRegisteredBattlefield()
 *  Notes   : Tells a member whose fight locked apart from someone who never had clearance
 ************************************************************************/

auto CLuaBaseEntity::getRegisteredBattlefield() const -> CBattlefield*
{
    if (m_PBaseEntity->objtype != TYPE_PC || m_PBaseEntity->loc.zone == nullptr || m_PBaseEntity->loc.zone->battlefieldHandler() == nullptr)
    {
        return nullptr;
    }

    return m_PBaseEntity->loc.zone->battlefieldHandler()->GetRegisteredBattlefield(static_cast<CCharEntity*>(m_PBaseEntity));
}

/************************************************************************
 *  Function: getBattlefieldID()
 *  Purpose : Returns the integer ID for the battlefield, -1 if not found
 *  Example : local battlefieldId = player:getBattlefieldID()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getBattlefieldID() const -> int32
{
    return m_PBaseEntity->PBattlefield ? m_PBaseEntity->PBattlefield->GetID() : -1;
}

/************************************************************************
 *  Function: registerBattlefield()
 *  Purpose : Attempts to register an existing battlefield or create a new one.
 *  Example : local returnCode = player:registerBattlefield(id, area, initiatorId)
 *  Notes   : Returns BATTLEFIELD_RETURNCODE (see scripts/globals/battlefield.lua or src/map/battlefield.h)
 ************************************************************************/

auto CLuaBaseEntity::registerBattlefield(const sol::object& arg0, const sol::object& arg1, const sol::object& arg2, const sol::object& arg3) const -> uint8
{
    if (!m_PBaseEntity->loc.zone)
    {
        ShowWarning("Attempted to register %s without valid zone.", m_PBaseEntity->getName());
        return BATTLEFIELD_RETURN_CODE_BATTLEFIELD_FULL;
    }

    if (m_PBaseEntity->loc.zone->battlefieldHandler() == nullptr)
    {
        ShowWarning("m_BattlefieldHandler was null for %s.", m_PBaseEntity->getName());
        return BATTLEFIELD_RETURN_CODE_BATTLEFIELD_FULL;
    }

    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return BATTLEFIELD_RETURN_CODE_BATTLEFIELD_FULL;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    auto* PZone = PChar->loc.zone == nullptr ? zoneutils::GetZone(PChar->loc.destination) : PChar->loc.zone;

    if (PZone == nullptr)
    {
        ShowWarning("PZone was null for ZoneID %d.", PChar->loc.destination);
        return BATTLEFIELD_RETURN_CODE_BATTLEFIELD_FULL;
    }

    // TODO: Verify what happens if -1 makes it to the cast below
    if (arg0 == sol::lua_nil)
    {
        ShowError("CLuaBaseEntity::registerBattlefield() - Battlefield State was < 0.  Investigate!");
        return BATTLEFIELD_RETURN_CODE_BATTLEFIELD_FULL; // For safety, if we hit this condition, return battlefield full.
    }

    BattlefieldRegistration registration;
    registration.id        = arg0.as<int>();
    registration.area      = (arg1 != sol::lua_nil) ? arg1.as<uint8>() : 1;
    registration.initiator = (arg2 != sol::lua_nil) ? arg2.as<uint32>() : 0;

    if (arg3 != sol::lua_nil)
    {
        sol::table battlefield  = arg3.as<sol::table>();
        registration.maxPlayers = battlefield["maxPlayers"];
        registration.levelCap   = battlefield["levelCap"];
        registration.timeLimit  = std::chrono::seconds(battlefield.get<int32>("timeLimit"));
        registration.isMission  = battlefield.get_or("isMission", false);

        if (registration.isMission && settings::get<uint8>("map.LV_CAP_MISSION_BCNM") == 0)
        {
            registration.levelCap = settings::get<uint8>("main.MAX_LEVEL");
        }

        registration.showTimer = battlefield.get_or("showTimer", true);
        registration.rules |= battlefield.get<bool>("allowSubjob") ? RULES_ALLOW_SUBJOBS : 0;
        registration.rules |= battlefield.get<bool>("canLoseExp") ? RULES_LOSE_EXP : 0;
    }

    return PZone->battlefieldHandler()->RegisterBattlefield(PChar, registration);
}

auto CLuaBaseEntity::battlefieldAtCapacity(const int battlefieldID) const -> bool
{
    if (!m_PBaseEntity->loc.zone)
    {
        ShowError("battlefieldAtCapacity: loc.zone was null for %s", m_PBaseEntity->getName());
        return true;
    }

    if (m_PBaseEntity->loc.zone->battlefieldHandler() == nullptr)
    {
        ShowWarning("m_BattlefieldHandler was null for %s.", m_PBaseEntity->getName());
        return true;
    }

    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return true;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    auto* PZone = PChar->loc.zone == nullptr ? zoneutils::GetZone(PChar->loc.destination) : PChar->loc.zone;

    if (!PZone || PZone->battlefieldHandler() == nullptr)
    {
        ShowWarning("CLuaBaseEntity::battlefieldAtCapacity() - Battlefield Handler is null.");
        return true; // NOTE: We were previously breaking here, so return full in this case.
    }

    bool full = false;
    if (PZone->battlefieldHandler()->ReachedMaxCapacity(battlefieldID))
    {
        full = true;
    }

    return full;
}

/************************************************************************
 *  Function: enterBattlefield(area)
 *  Purpose : Places an entity into a battlefield they are registered for (or tries enter a specific area if not full)
 *  Example : player:enterBattlefield(area)
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::enterBattlefield(const sol::object& area) const -> bool
{
    if (m_PBaseEntity->loc.zone == nullptr)
    {
        ShowError("CLuaBaseEntity::enterBattlefield() - loc.zone was null for %s", m_PBaseEntity->getName());
        return false;
    }

    if (m_PBaseEntity->objtype != TYPE_PC || m_PBaseEntity->loc.zone->battlefieldHandler() == nullptr)
    {
        ShowWarning("CLuaBaseEntity::enterBattlefield() - Non-PC calling function, or Battlefield Handler is null.");
        return false;
    }

    CBattlefield* PBattlefield = nullptr;
    if (area == sol::lua_nil)
    {
        PBattlefield = m_PBaseEntity->loc.zone->battlefieldHandler()->GetBattlefield(m_PBaseEntity, true);
    }
    else
    {
        PBattlefield = m_PBaseEntity->loc.zone->battlefieldHandler()->GetBattlefieldByArea(area.as<uint8>());
    }

    return PBattlefield ? PBattlefield->InsertEntity(m_PBaseEntity, true) : false;
}

/************************************************************************
 *  Function: leaveBattlefield()
 *  Purpose : Removes an entity from battlefield and removes battlefield status
 *  Example : player:leaveBattlefield(leaveCode)
 *  Notes   : leaveCode can be found in scripts/globals/battlefield.lua or src/map/battlefield.h
 ************************************************************************/

auto CLuaBaseEntity::leaveBattlefield(const uint8 leavecode) const -> bool
{
    if (m_PBaseEntity->loc.zone == nullptr)
    {
        ShowError("CLuaBaseEntity::leaveBattlefield() - loc.zone was null for %s", m_PBaseEntity->getName());
        return false;
    }

    if (m_PBaseEntity->objtype == TYPE_NPC || m_PBaseEntity->loc.zone->battlefieldHandler() == nullptr)
    {
        ShowWarning("CLuaBaseEntity::leaveBattlefield() - NPC calling function, or Battlefield Handler is null.");
        return false;
    }

    return m_PBaseEntity->loc.zone->battlefieldHandler()->RemoveFromBattlefield(m_PBaseEntity, m_PBaseEntity->PBattlefield, leavecode);
}

/************************************************************************
 *  Function: isInDynamis()
 *  Purpose : Returns true if an entity is in Dynamis
 *  Example : if player:isInDynamis() then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::isInDynamis() const -> bool
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return false;
    }

    return static_cast<CBattleEntity*>(m_PBaseEntity)->isInDynamis();
}

/************************************************************************
 *  Function: setEnteredBattlefield()
 *  Purpose : Sets if the player has entered the battlefield or not
 *  Example : player:setEnteredBattlefield(true)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::setEnteredBattlefield(const bool entered) const
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    if (PChar->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Battlefield))
    {
        CBattlefield::setPlayerEntered(PChar, entered);
    }
}

/************************************************************************
 *  Function: hasEnteredBattlefield()
 *  Purpose : Checks if the player has entered the battlefield or not
 *  Example : if player:hasEnteredBattlefield() then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::hasEnteredBattlefield() const -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    return CBattlefield::hasPlayerEntered(PChar);
}

/************************************************************************
 *  Function: isAlive()
 *  Purpose : Returns true if an Entity is alive
 *  Example : if mob:isAlive() then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::isAlive() -> bool
{
    if (auto* PBattle = dynamic_cast<CBattleEntity*>(m_PBaseEntity))
    {
        return PBattle->isAlive();
    }

    ShowError("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
    return false;
}

/************************************************************************
 *  Function: isDead()
 *  Purpose : Returns true if an Entity is dead
 *  Example : if pet:isDead() then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::isDead() -> bool
{
    if (auto* PBattle = dynamic_cast<CBattleEntity*>(m_PBaseEntity))
    {
        return PBattle->isDead();
    }

    ShowError("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
    return false;
}

/************************************************************************
 *  Function: hasRaiseTractorMenu()
 *  Purpose : Returns true if player has Raise or Tractor menu. Used to block casting on players with menu.
 *  Example : if target:hasRaiseTractorMenu() then
 ************************************************************************/
auto CLuaBaseEntity::hasRaiseTractorMenu() -> bool
{
    if (auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        if (PChar->m_hasTractor == 0 && PChar->m_hasRaise == 0)
        {
            return false;
        }
    }

    return true;
}

/************************************************************************
 *  Function: sendRaise()
 *  Purpose : Updates the m_hasRaise private member with the Raise Level
 *  Example : target:sendRaise(1) -- 2, 3 or 4 for R2, R3, Arise
 *  Notes   : Sending the Raise menu is handled by CDeathState::Update
 ************************************************************************/

void CLuaBaseEntity::sendRaise(uint8 raiseLevel)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    if (raiseLevel == 0 || raiseLevel > 4)
    {
        ShowDebug("lua::sendRaise raise value is not valid!");
    }
    else if (PChar->m_hasTractor == 0 && PChar->m_hasRaise == 0)
    {
        PChar->m_hasRaise = raiseLevel;
        if (raiseLevel == 4)
        {
            PChar->m_hasArise = true;
        }

        PChar->pushPacket<GP_SERV_COMMAND_RES>(PChar, GP_SERV_COMMAND_RES_TYPE::Raise);
    }
}

/************************************************************************
 *  Function: sendReraise()
 *  Purpose : Updates the m_hasRaise private member with the Reraise Level
 *  Example : target:sendReraise(effect:getPower())
 *  Notes   : Sending the Reraise menu is handled by CDeathState::Update
 ************************************************************************/

void CLuaBaseEntity::sendReraise(uint8 raiseLevel)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    if (raiseLevel == 0 || raiseLevel > 4)
    {
        ShowDebug("lua::sendRaise raise value is not valide!");
    }
    else if (PChar->m_hasRaise == 0)
    {
        PChar->m_hasRaise = raiseLevel;
    }
}

/************************************************************************
 *  Function: sendTractor()
 *  Purpose : Sends a Tractor request to a PC
 *  Example : target:sendTractor(caster:getXPos(), caster:getYPos(), caster:getZPos()
 *  Notes   : Sets position to Tractor to, Tractor available flag, and shows menu to PC
 ************************************************************************/

void CLuaBaseEntity::sendTractor(float xPos, float yPos, float zPos, uint8 rotation)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    if (PChar->m_hasTractor == 0 && PChar->m_hasRaise == 0)
    {
        PChar->m_hasTractor = 1;

        PChar->m_StartActionPos.x        = xPos;
        PChar->m_StartActionPos.y        = yPos;
        PChar->m_StartActionPos.z        = zPos;
        PChar->m_StartActionPos.rotation = rotation;

        PChar->pushPacket<GP_SERV_COMMAND_RES>(PChar, GP_SERV_COMMAND_RES_TYPE::Tractor);
    }
}

/************************************************************************
 *  Function: allowSendRaisePrompt()
 *  Purpose : Allows the raise prompt to be sent again to client
 *            if for example player was moved while dead (thus removing the prompt)
 *  Example : player:allowSendRaisePrompt()
 ************************************************************************/

void CLuaBaseEntity::allowSendRaisePrompt()
{
    if (m_PBaseEntity == nullptr || m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowError("m_PBaseEntity is null or not a Player.");
        return;
    }

    if (m_PBaseEntity->PAI->IsCurrentState<CDeathState>())
    {
        auto deathState = static_cast<CDeathState*>(m_PBaseEntity->PAI->GetCurrentState());
        deathState->allowSendRaise();
    }
}

/************************************************************************
 *  Function: countdown()
 *  Purpose : Starts or clears a visible countdown bar for player
 *  Example : player:countdown(60)
 *  Notes   : Using 0 or no argument removes the countdown bar from the player
 ************************************************************************/
void CLuaBaseEntity::countdown(const sol::object& secondsObj) const
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    CCharEntity* PChar  = static_cast<CCharEntity*>(m_PBaseEntity);
    auto         packet = std::make_unique<GP_SERV_COMMAND_BATTLEFIELD>();

    if (secondsObj.is<uint32>())
    {
        packet->addCountdown(secondsObj.as<uint32>(), 0);
    }

    PChar->pushPacket(std::move(packet));
}

/************************************************************************
 *  Function: objectiveUtility()
 *  Purpose : Manages countdown, progress bars, battle fence, help text
 *  Example :
        local objective = {
            -- countdown = 1800, -- countdown duration with default warning (60s)
            countdown = {
                duration = 3600, -- countdown length in seconds
                warning = 300 -- remaining duration after which the timer starts flashing red
            },
            bars = {
                [1] = {
                    title = "Izzat", -- bar title, empty string hides bar
                    value = 100 -- % bar progress
                },
            },
            scoreboard = { -- Yorcia Alluvion Skirmish
                marchlandScore = 0,
                strongholdScore = 0,
                marchlandProgress = 50180,
                marchlandProgressMax = 50180,
                strongholdProgress = 500180,
                strongholdProgressMax = 500180,
                strongholdNameOverride = 0
            },
            fence = {
                pos    = {x = 0.000, z = 0.000}, -- center of fence
                radius = 25.00,                  -- radius from pos in yalms
                render = 25.00,                  -- distance from fence it becomes visible
                blue   = true,                   -- optional, turns default red fence bars blue
                gateId = 13                      -- optional content culling ID (hides non-participants while inside)
            },
            help = {
                title = 1, -- string index from ROM\333\16.DAT
                description = 62 -- same as above, must be 19 or higher
            }
        }
        player:objectiveUtility(objective)
 *  Notes   : Bars and scoreboard are mutually exclusive.
        Can have up to 6 bars. Many of these items are optional.
        Calling without arguments will clear everything.
 ************************************************************************/
void CLuaBaseEntity::objectiveUtility(const sol::object& obj) const
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    CCharEntity* PChar  = static_cast<CCharEntity*>(m_PBaseEntity);
    auto         packet = std::make_unique<GP_SERV_COMMAND_BATTLEFIELD>();

    if (obj.is<sol::table>())
    {
        sol::object countdownObj = obj.as<sol::table>()["countdown"];
        if (countdownObj.valid())
        {
            if (countdownObj.is<sol::table>())
            {
                const uint32 duration = countdownObj.as<sol::table>().get<uint32>("duration");
                const uint32 warning  = countdownObj.as<sol::table>().get_or<uint32>("warning", 0);
                packet->addCountdown(duration, warning);
            }
            else if (countdownObj.is<uint32>())
            {
                packet->addCountdown(countdownObj.as<uint32>(), 0);
            }
        }

        const sol::object barsObj = obj.as<sol::table>()["bars"];
        if (barsObj.valid() && barsObj.is<sol::table>())
        {
            std::vector<std::pair<std::string, uint32>> bars;
            for (uint8 i = 1; i <= 6; ++i)
            {
                sol::object barObj = barsObj.as<sol::table>()[i];
                if (barObj.valid() && barObj.is<sol::table>())
                {
                    auto   barTitle = barObj.as<sol::table>().get<std::string>("title");
                    uint32 barValue = barObj.as<sol::table>().get<uint32>("value");
                    bars.emplace_back(barTitle, barValue);
                }
                else
                {
                    bars.emplace_back("", 0);
                }
            }
            packet->addBars(std::move(bars));
        }

        sol::object scoreboardObj = obj.as<sol::table>()["scoreboard"];
        if (scoreboardObj.valid() && scoreboardObj.is<sol::table>())
        {
            const std::pair<int32, int32> score = {
                static_cast<int32>(scoreboardObj.as<sol::table>().get_or<uint32>("marchlandScore", 0)),
                static_cast<int32>(scoreboardObj.as<sol::table>().get_or<uint32>("strongholdScore", 0))
            };
            const std::vector<uint32> data = {
                scoreboardObj.as<sol::table>().get_or<uint32>("marchlandProgress", 0),
                scoreboardObj.as<sol::table>().get_or<uint32>("marchlandProgressMax", 0),
                scoreboardObj.as<sol::table>().get_or<uint32>("strongholdProgress", 0),
                scoreboardObj.as<sol::table>().get_or<uint32>("strongholdProgressMax", 0),
                scoreboardObj.as<sol::table>().get_or<uint32>("marchlandNameOverride", 0),
                scoreboardObj.as<sol::table>().get_or<uint32>("strongholdNameOverride", 0),
            };
            packet->addScoreboard(score, data);
        }

        const sol::object fenceObj = obj.as<sol::table>()["fence"];
        if (fenceObj.valid() && fenceObj.is<sol::table>())
        {
            const sol::object fencePosObj = fenceObj.as<sol::table>()["pos"];
            float             posX        = 0.000;
            float             posZ        = 0.000;
            if (fencePosObj.valid() && fencePosObj.is<sol::table>())
            {
                posX = fencePosObj.as<sol::table>().get<float>("x");
                posZ = fencePosObj.as<sol::table>().get<float>("z");
            }

            const float radius = fenceObj.as<sol::table>().get_or<float>("radius", 0.00);
            const float render = fenceObj.as<sol::table>().get_or<float>("render", 25.00);
            const bool  blue   = fenceObj.as<sol::table>().get_or<bool, std::string, bool>("blue", false);
            const uint8 gateId = fenceObj.as<sol::table>().get_or<uint8>("gateId", PChar->StatusEffectContainer->GetConfrontationSubPower() & 0x0F);

            packet->addFence(posX, posZ, radius, render, blue, gateId);
        }

        const sol::object helpObj = obj.as<sol::table>()["help"];
        if (helpObj.valid() && helpObj.is<sol::table>())
        {
            const uint16 title       = helpObj.as<sol::table>().get<uint16>("title");
            const uint16 description = helpObj.as<sol::table>().get<uint16>("description");
            packet->addHelpText(title, description);
        }
    }

    PChar->pushPacket(std::move(packet));
}

/************************************************************************
 *  Function: enableEntities()
 *  Purpose : Enables/disables the list of given special hidden entities for just the target char
 *  Example : player:enableEntities({ 17207972, 17207973})
 *  Notes   : Default is all off, so sending the ID enables the special entity
 ************************************************************************/
void CLuaBaseEntity::enableEntities(const sol::object& obj)
{
    if (auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        if (obj.is<std::vector<uint32>>())
        {
            PChar->pushPacket<GP_SERV_COMMAND_ENTITY_VIS>(obj.as<std::vector<uint32>>());
        }
    }
    else
    {
        ShowWarning(fmt::format("enableEntities called on invalid type ({})", m_PBaseEntity->name).c_str());
    }
}

/************************************************************************
 *  Function: independentAnimation()
 *  Purpose : Play an animation independent of action messages
 *  Example : player:independentAnimation(player, 251, 4) -- Plays little hearts
 *  Notes   :
 ************************************************************************/
void CLuaBaseEntity::independentAnimation(CLuaBaseEntity* PTarget, uint16 animId, uint8 mode)
{
    if (m_PBaseEntity->loc.zone)
    {
        m_PBaseEntity->loc.zone->PushPacket(m_PBaseEntity, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_MAGICSCHEDULOR>(m_PBaseEntity, PTarget->GetBaseEntity(), animId, static_cast<GP_SERV_COMMAND_MAGICSCHEDULOR_TYPE>(mode)));
    }
}

/************************************************************************
 *  Function: engage()
 *  Purpose : Instructs a Battle Entity to engage in combat
 *  Example : pet:engage(target)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::engage(uint16 requestedTarget)
{
    auto* PBattle = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (PBattle && requestedTarget > 0)
    {
        PBattle->PAI->Engage(EntityId(PBattle->GetEntity(requestedTarget)));
    }
}

/************************************************************************
 *  Function: isEngaged()
 *  Purpose : Returns true if an Entity is engaged in battle
 *  Example : if mob:isEngaged() then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::isEngaged() -> bool
{
    return m_PBaseEntity->PAI->IsEngaged();
}

/************************************************************************
 *  Function: disengage()
 *  Purpose : Instructs the Battle Entity to disengage from combat
 *  Example : mob:disengage()
 *  Notes   : Used for Mobs and Pets
 ************************************************************************/

void CLuaBaseEntity::disengage()
{
    if (auto* PBattle = dynamic_cast<CBattleEntity*>(m_PBaseEntity))
    {
        PBattle->PAI->Disengage();
    }
    else
    {
        ShowError("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
    }
}

namespace
{

// Adapts a Lua function into an action-queue callable, adding the
// invoke-and-log-errors boilerplate.
auto wrapLuaAction(sol::function func) -> queueAction_t::EntityFunc_t
{
    return [func = std::move(func)](CBaseEntity* PEntity)
    {
        if (!func.valid())
        {
            return;
        }

        auto result = func(PEntity);
        if (!result.valid())
        {
            sol::error err = result;
            ShowError("CAIActionQueue Lua action for %s (%i): %s", PEntity->name, PEntity->id, err.what());
        }
    };
}

} // namespace

/************************************************************************
 *  Function: timer()
 *  Purpose : Inserts a pre-defined Lua fuction into the queue and executes
 *          : once a defined amount of time has expired (pauses Lua execution)
 *  Example : npc:timer(respawnTime * 1000, function(npc)
 *  Notes   : See scripts/zones/Nyzul_Isle/mobs/Raubahn.lua
 ************************************************************************/

void CLuaBaseEntity::timer(int ms, sol::function func)
{
    m_PBaseEntity->PAI->QueueAction(queueAction_t(std::chrono::milliseconds(ms), false, wrapLuaAction(std::move(func))));
}

/************************************************************************
 *  Function: queue()
 *  Purpose : Queues a Lua function
 *  Example :
 *  Notes   : For instance, Sic can be used before a Pet reaches 100% TP.
 *          : Once the Pet reaches 100%, it will use it's Special Ability.
 *          : See scripts/actions/abilities/sic.lua for how the Special
 *          : Ability is delayed until 100% (essentially loops into Action Queue)
 ************************************************************************/

void CLuaBaseEntity::queue(int ms, sol::function func)
{
    m_PBaseEntity->PAI->QueueAction(queueAction_t(std::chrono::milliseconds(ms), true, wrapLuaAction(std::move(func))));
}

/************************************************************************
 *  Function: addRecast()
 *  Purpose : Manually adds a cooldown for a particular Ability
 *  Example : automaton:addRecast(xi.recast.ABILITY, skill:getID(), 180)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::addRecast(uint8 recastCont, uint16 recastID, uint32 duration)
{
    CBattleEntity* PBattleEntity = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (PBattleEntity)
    {
        xi::RecastType recastContainer = static_cast<xi::RecastType>(recastCont);

        PBattleEntity->PRecastContainer->Add(recastContainer, static_cast<xi::Recast>(recastID), std::chrono::seconds(duration));
        if (PBattleEntity->objtype == TYPE_PC)
        {
            CCharEntity* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
            PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS2>(PChar);
            PChar->pushPacket<GP_SERV_COMMAND_ABIL_RECAST>(PChar);
        }
    }
}

/************************************************************************
 *  Function: hasRecast()
 *  Purpose : Checks to see if a particular Ability is on cooldown
 *  Example : automaton:hasRecast(xi.recast.ABILITY, skill:getID(), recast)
 *  Notes   : Recast parameter is optional to check charges
 ************************************************************************/

auto CLuaBaseEntity::hasRecast(uint8 rType, uint16 recastID, const sol::object& arg2) -> bool
{
    bool  hasRecast     = false;
    auto* PBattleEntity = dynamic_cast<CBattleEntity*>(m_PBaseEntity);

    if (PBattleEntity)
    {
        xi::RecastType recastContainer = static_cast<xi::RecastType>(rType);
        auto           recast          = (arg2 != sol::lua_nil) ? std::chrono::seconds(arg2.as<uint32>()) : 0s;

        hasRecast = PBattleEntity->PRecastContainer->HasRecast(recastContainer, static_cast<xi::Recast>(recastID), recast);
    }

    return hasRecast;
}

/************************************************************************
 *  Function: resetRecast()
 *  Purpose : Resets the cooldown for a specified Ability to 0
 *  Example : player:resetRecast(xi.recast.ABILITY, 231)
 *  Notes   : Must call the particular container (Ability Container in above example)
 *          : I imagine the Magic container can be specified?
 ************************************************************************/

void CLuaBaseEntity::resetRecast(uint8 rType, uint16 recastID)
{
    // only reset for players
    if (m_PBaseEntity->objtype == TYPE_PC)
    {
        auto*          PChar           = static_cast<CCharEntity*>(m_PBaseEntity);
        xi::RecastType recastContainer = static_cast<xi::RecastType>(rType);

        if (PChar->PRecastContainer->Has(recastContainer, static_cast<xi::Recast>(recastID)))
        {
            PChar->PRecastContainer->Del(recastContainer, static_cast<xi::Recast>(recastID));
            PChar->PRecastContainer->Add(recastContainer, static_cast<xi::Recast>(recastID), 0s);
        }

        PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS2>(PChar);
        PChar->pushPacket<GP_SERV_COMMAND_ABIL_RECAST>(PChar);
    }
}

/************************************************************************
 *  Function: resetRecasts()
 *  Purpose : Resets all Ability cooldowns to 0 for an Entity
 *  Example : target:resetRecasts()
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::resetRecasts()
{
    // only reset for players
    if (m_PBaseEntity->objtype == TYPE_PC)
    {
        auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

        PChar->PRecastContainer->Del(xi::RecastType::Magic);
        PChar->PRecastContainer->Del(xi::RecastType::Ability);
        PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS2>(PChar);
        PChar->pushPacket<GP_SERV_COMMAND_ABIL_RECAST>(PChar);
    }
}

/************************************************************************
 *  Function: addListener()
 *  Purpose : Instructs the Event Handler to monitor for an Event, then
 *            execute a prepared Lua function once the Event has occurred
 *  Example : See: scripts/mixins/families/chigoe.lua
 *  Notes   : Function along with statements must be passed in L3
 ************************************************************************/

void CLuaBaseEntity::addListener(const std::string& eventName, const std::string& identifier, const sol::function& func)
{
    m_PBaseEntity->PAI->EventHandler.addListener(eventName, func, identifier);
}

/************************************************************************
 *  Function: removeListener()
 *  Purpose : Instructs the Event Handler to stop monitoring for an Event
 *  Example : pet:removeListener("AUTO_PATTERN_READER_TICK")
 *  Notes   : Used heavily in PUP Ability scripts
 ************************************************************************/

void CLuaBaseEntity::removeListener(const std::string& identifier)
{
    m_PBaseEntity->PAI->EventHandler.removeListener(identifier);
}

/************************************************************************
 *  Function: triggerListener()
 *  Purpose : Instructs Lua to execute an Event Function once a Trigger has
 *            been identified by the Event Handler
 *  Example : mob:triggerListener("AERN_RERAISE", mob, curr_reraise + 1)
 *  Notes   : Manually triggered through Aern scripts for some reason
 ************************************************************************/

void CLuaBaseEntity::triggerListener(const std::string& eventName, sol::variadic_args args)
{
    m_PBaseEntity->PAI->EventHandler.triggerListener(eventName, sol::as_args(args));
}

/************************************************************************
 *  Function: hasListener()
 *  Purpose : true/false of whether or not the Event Handler is monitoring
 *          : for a particular Event
 *  Example : if mob:hasListener("COMBAT_TICK") then ...
 *  Notes   : This uses the event name, not the unique identifier!
 *          : This is just for the presence of an event in general, not a specific one
 ************************************************************************/

auto CLuaBaseEntity::hasListener(const std::string& eventName) -> bool
{
    return m_PBaseEntity->PAI->EventHandler.hasListener(eventName);
}

/************************************************************************
 *  Function: getEntity()
 *  Purpose : Returns the object of the Entity targeted
 *  Example : local new_target = mob:getEntity(targetid)
 *  Notes   : Currently used in Assault Missions and some Mobs
 ************************************************************************/

auto CLuaBaseEntity::getEntity(uint16 targetID) -> CBaseEntity*
{
    return m_PBaseEntity->GetEntity(targetID);
}

/************************************************************************
 *  Function: canChangeState()
 *  Purpose : Returns true if a mob isn't even in it's final form, bro
 *  Example : if mob:canChangeState() then
 *  Notes   : Only used in scripts/mixins/abyssea_nm.lua currently
 ************************************************************************/

auto CLuaBaseEntity::canChangeState() -> bool
{
    return m_PBaseEntity->PAI->CanChangeState();
}

/************************************************************************
 *  Function: wakeUp()
 *  Purpose : Removes any Sleep Effect from the Entity's Status Effect Container
 *  Example : target:wakeUp()
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::wakeUp()
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return;
    }

    auto* PEntity = static_cast<CBattleEntity*>(m_PBaseEntity);

    PEntity->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::SleepI);
    PEntity->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::SleepIi);
    PEntity->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Lullaby);
}

/************************************************************************
 *  Function: setBattleID()
 *  Purpose : Sets the battle ID on the entity. Only entities with the same battle ID can interact with each other.
 *  Example : target:setBattleID(1)
 *  Notes   : Default value for battle ID is 0.
 ************************************************************************/

void CLuaBaseEntity::setBattleID(uint16 battleID)
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return;
    }

    auto* PEntity = static_cast<CBattleEntity*>(m_PBaseEntity);
    PEntity->setBattleID(battleID);
}

/************************************************************************
 *  Function: getBattleID()
 *  Purpose : Gets the battle ID on the entity
 *  Example : target:getBattleID()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getBattleID() -> uint16
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    auto* PEntity = static_cast<CBattleEntity*>(m_PBaseEntity);
    return PEntity->getBattleID();
}

/************************************************************************
 *  Function: recalculateStats()
 *  Purpose : Recalculate the total Stats for a PC (force update)
 *  Example : target:recalculateStats()
 *  Notes   : See scripts/effects/obliviscence.lua
 ************************************************************************/

void CLuaBaseEntity::recalculateStats()
{
    if (m_PBaseEntity->objtype == TYPE_PC)
    {
        auto* PChar{ static_cast<CCharEntity*>(m_PBaseEntity) };

        jobpointutils::RefreshGiftMods(PChar);
        charutils::BuildingCharSkillsTable(PChar);
        charutils::CalculateStats(PChar);
        charutils::BuildingCharTraitsTable(PChar);
        charutils::CheckValidEquipment(PChar);
        charutils::BuildingCharAbilityTable(PChar);

        PChar->UpdateHealth();

        PChar->pushPacket<GP_SERV_COMMAND_JOB_INFO>(PChar);
        PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS>(PChar);
        PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS2>(PChar);
        PChar->pushPacket<GP_SERV_COMMAND_ABIL_RECAST>(PChar);
        PChar->pushPacket<GP_SERV_COMMAND_COMMAND_DATA>(PChar);
        PChar->pushPacket<CCharStatusPacket>(PChar);
        PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::MERITS>(PChar);
        PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::MONSTROSITY1>(PChar);
        PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::MONSTROSITY2>(PChar);
        PChar->pushPacket<CCharSyncPacket>(PChar);
    }
}

/************************************************************************
 *  Function: checkImbuedItems()
 *  Purpose : Returns true if an Imbued Item is found in a PC's inventory
 *  Example : if v:checkImbuedItems() then
 *  Notes   : See scripts/zones/Alzadaal_Undersea_Ruins/npcs/_20t.lua
 ************************************************************************/

auto CLuaBaseEntity::checkImbuedItems() -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    auto* PChar{ static_cast<CCharEntity*>(m_PBaseEntity) };

    for (uint8 LocID = 0; LocID < MAX_CONTAINER_ID; ++LocID)
    {
        bool found = false;
        // clang-format off
        PChar->getStorage(static_cast<xi::Container>(LocID))->ForEachItem([&found](CItem* PItem)
        {
            if (PItem->getID() >= 5365 && PItem->getID() <= 5384)
            {
                found = true;
            }
        });
        // clang-format on

        if (found)
        {
            return true;
        }
    }

    return false;
}

/************************************************************************
 *  Function: isDualWielding()
 *  Purpose : Returns true if entity is wielding two weapons
 *  Example : if player:isDualWielding() then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::isDualWielding() -> bool
{
    CBattleEntity* PBattleEntity = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (PBattleEntity)
    {
        return PBattleEntity->IsDualWielding();
    }
    else
    {
        ShowError("lua::isDualWielding :: NPCs don't wield weapons!");
    }

    return false;
}

/************************************************************************
 *  Function: isUsingH2H()
 *  Purpose : Returns true if entity is using H2H
 *  Example : if player:isDualWielding() then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::isUsingH2H() -> bool
{
    CCharEntity* PCharEntity   = dynamic_cast<CCharEntity*>(m_PBaseEntity);
    CMobEntity*  PBattleEntity = dynamic_cast<CMobEntity*>(m_PBaseEntity);

    if (PCharEntity)
    {
        CItemWeapon* PMainWeapon = dynamic_cast<CItemWeapon*>(PCharEntity->getEquip(SLOT_MAIN));

        if (PMainWeapon)
        {
            if (PMainWeapon->getSkillType() == xi::SkillType::HandToHand)
            {
                return true;
            }
        }
        else // bare handed
        {
            return true;
        }
    }
    else if (PBattleEntity)
    {
        CItemWeapon* PWeapon = dynamic_cast<CItemWeapon*>(PBattleEntity->m_Weapons[SLOT_MAIN]);
        if (PWeapon && PWeapon->getSkillType() == xi::SkillType::HandToHand)
        {
            return true;
        }
    }

    return false;
}

/************************************************************************
 *  Function: getBaseWeaponDelay(bool offhand)
 *  Purpose : Returns the unmodified base delay of an PCs's melee attack without any form of delay reduction
 *  Example : local delay = player:getBaseWeaponDelay(false)
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getBaseWeaponDelay(uint16 slot) -> uint16
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }
    CCharEntity* PCharEntity = static_cast<CCharEntity*>(m_PBaseEntity);

    if (PCharEntity)
    {
        CItemWeapon* PWeapon = dynamic_cast<CItemWeapon*>(PCharEntity->getEquip(static_cast<SLOTTYPE>(slot)));

        if (PWeapon)
        {
            return PWeapon->getBaseDelay();
        }
    }

    return 0;
}

/************************************************************************
 *  Function: getBaseDelay()
 *  Purpose : Returns the unmodified base delay of an entity's melee attack without any form of delay reduction
 *  Example : local delay = player:getBaseDelay()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getBaseDelay() -> uint16
{
    uint16 baseDelay = 0;

    if (m_PBaseEntity == nullptr)
    {
        ShowWarning("CLuaBaseEntity::getBaseDelay() - Entity called is nullptr (%s).");
        return 0;
    }

    if (CCharEntity* PCharEntity = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        baseDelay = battleutils::GetBaseDelay(PCharEntity);
    }
    else if (CBattleEntity* PBattleEntity = dynamic_cast<CBattleEntity*>(m_PBaseEntity))
    {
        baseDelay = battleutils::GetBaseDelay(PBattleEntity);
    }

    return baseDelay;
}

/************************************************************************
 *  Function: getBaseRangedDelay()
 *  Purpose : Returns the unmodified base delay of an entity's ranged attack without any form of delay reduction
 *  Example : local delay = player:getBaseRangedDelay()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getBaseRangedDelay() -> uint16
{
    uint16 baseRangedDelay = 0;

    if (m_PBaseEntity == nullptr)
    {
        ShowWarning("CLuaBaseEntity::getBaseRangedDelay() - Entity called is nullptr (%s).");
        return 0;
    }

    if (CCharEntity* PCharEntity = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        baseRangedDelay = battleutils::GetBaseRangedDelay(PCharEntity);
    }
    else if (CBattleEntity* PBattleEntity = dynamic_cast<CBattleEntity*>(m_PBaseEntity))
    {
        baseRangedDelay = battleutils::GetBaseRangedDelay(PBattleEntity);
    }

    return baseRangedDelay;
}

/************************************************************************
 *  Function: checkLiementAbsorb()
 *  Purpose : Returns 1.0 if Liement is not up or didn't absorb, -1.0 or less if it did
 *  Example : liementAbsorbPct = player:checkLiementAbsorb(xi.damageType.FIRE)
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::checkLiementAbsorb(xi::DamageType damageType) -> float
{
    CBattleEntity* PBattleEntity = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (PBattleEntity)
    {
        return battleutils::CheckLiementAbsorb(PBattleEntity, damageType);
    }

    return 1.0f;
}

/************************************************************************
 *  Function: getCE()
 *  Purpose : Returns the current Cumulative Enmity a Mob has against an Entity
 *  Example : local playerCE = target:getCE(player)
 *  Notes   : See Ventriloquy and Atonement
 ************************************************************************/

auto CLuaBaseEntity::getCE(const CLuaBaseEntity* target) -> int32
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Attempting to get CE for invalid entity type (%s).", m_PBaseEntity->getName());
        return 0;
    }

    return static_cast<CMobEntity*>(m_PBaseEntity)->PEnmityContainer->GetCE(static_cast<CBattleEntity*>(target->GetBaseEntity()));
}

/************************************************************************
 *  Function: getVE()
 *  Purpose : Returns the current Volatile Enmity a Mob has against an Entity
 *  Example : local playerVE = target:getVE(player)
 *  Notes   : See Ventriloquy and Atonement
 ************************************************************************/

auto CLuaBaseEntity::getVE(const CLuaBaseEntity* target) -> int32
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Attempting to get VE for invalid entity type (%s).", m_PBaseEntity->getName());
        return 0;
    }

    return static_cast<CMobEntity*>(m_PBaseEntity)->PEnmityContainer->GetVE(static_cast<CBattleEntity*>(target->GetBaseEntity()));
}

/************************************************************************
 *  Function: setCE()
 *  Purpose : Sets a specified amount of Cumulative Enmity against an Entity
 *  Example : target:setCE(player, newEnmity)
 *  Notes   : See Enmity Douse and Ventriloquy
 ************************************************************************/

void CLuaBaseEntity::setCE(CLuaBaseEntity* target, uint16 amount)
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Attempting to set CE for invalid entity type (%s).", m_PBaseEntity->getName());
        return;
    }

    static_cast<CMobEntity*>(m_PBaseEntity)->PEnmityContainer->SetCE(static_cast<CBattleEntity*>(target->GetBaseEntity()), amount);
}

/************************************************************************
 *  Function: setVE()
 *  Purpose : Sets a specified amount of Volatile Enmity against an Entity
 *  Example : target:setVE(player, newEnmity)
 *  Notes   : See Enmity Douse and Ventriloquy
 ************************************************************************/

void CLuaBaseEntity::setVE(CLuaBaseEntity* target, uint16 amount)
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Attempting to set VE for invalid entity type (%s).", m_PBaseEntity->getName());
        return;
    }

    static_cast<CMobEntity*>(m_PBaseEntity)->PEnmityContainer->SetVE(static_cast<CBattleEntity*>(target->GetBaseEntity()), amount);
}

/************************************************************************
 *  Function: addBaseEnmity()
 *  Purpose : Adds entity to the Mob's Enmity table
 *  Example : mob:addBaseEnmity(player)
 *  Notes   : Unlike addEnmity, this adds the target in a passive state with 0 CE and 0 VE
 ************************************************************************/

void CLuaBaseEntity::addBaseEnmity(CLuaBaseEntity* PEntity)
{
    if (auto* PMob = dynamic_cast<CMobEntity*>(m_PBaseEntity))
    {
        if (PEntity != nullptr)
        {
            PMob->PEnmityContainer->AddBaseEnmity(static_cast<CBattleEntity*>(PEntity->GetBaseEntity()));
        }
    }
    else
    {
        ShowWarning("Attempting to add base enmity to invalid entity type (%s).", m_PBaseEntity->getName());
    }
}

/************************************************************************
 *  Function: addEnmity()
 *  Purpose : Adds CE and VE Enmity to the Mobs Enmity table against that Entity
 *  Example : target:addEnmity(automaton, 450, 900)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::addEnmity(CLuaBaseEntity* PEntity, int32 CE, int32 VE)
{
    auto* PMob = static_cast<CMobEntity*>(m_PBaseEntity);

    if (m_PBaseEntity->objtype == TYPE_PC || m_PBaseEntity->objtype == TYPE_PET || (m_PBaseEntity->objtype == TYPE_MOB && PMob->isCharmed))
    {
        if (PEntity && PEntity->GetBaseEntity() && PEntity->GetBaseEntity()->objtype == TYPE_MOB)
        {
            static_cast<CMobEntity*>(PEntity->GetBaseEntity())->PEnmityContainer->UpdateEnmity(static_cast<CBattleEntity*>(m_PBaseEntity), CE, VE);
        }
    }
    else if (m_PBaseEntity->objtype == TYPE_MOB)
    {
        if (PEntity != nullptr && (CE > 0 || VE > 0) && PEntity->GetBaseEntity()->objtype != TYPE_NPC)
        {
            PMob->PEnmityContainer->UpdateEnmity(static_cast<CBattleEntity*>(PEntity->GetBaseEntity()), CE, VE);
        }
    }
}

/************************************************************************
 *  Function: lowerEnmity()
 *  Purpose : Lowers Enmity towards an Entity by a specified percent
 *  Example : mob:lowerEnmity(target, 45)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::lowerEnmity(CLuaBaseEntity* PEntity, uint8 percent)
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Attempting to lower enmity for invalid entity type (%s).", m_PBaseEntity->getName());
        return;
    }

    if (PEntity != nullptr && PEntity->GetBaseEntity()->objtype != TYPE_NPC)
    {
        static_cast<CMobEntity*>(m_PBaseEntity)->PEnmityContainer->LowerEnmityByPercent(static_cast<CBattleEntity*>(PEntity->GetBaseEntity()), percent, nullptr);
    }
}

/************************************************************************
 *  Function: updateEnmity()
 *  Purpose : Unlike updateClaim(), this function only causes a mob to fight the target
 *  Example : mob:updateEnmity(target)
 *  Notes   : Mob will engage an entity, but be unclaimed until acted upon
 ************************************************************************/

void CLuaBaseEntity::updateEnmity(CLuaBaseEntity* PEntity)
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Attempting to update enmity for invalid entity type (%s).", m_PBaseEntity->getName());
        return;
    }

    if (PEntity != nullptr && PEntity->GetBaseEntity()->objtype != TYPE_NPC)
    {
        m_PBaseEntity->PAI->Engage(PEntity->GetBaseEntity()->entityId());
    }
}

/************************************************************************
 *  Function: transferEnmity()
 *  Purpose : Used to transfer an amount of Enmity from one Entity to another
 *  Example : target:transferEnmity(player, 50, 20.6)
 *  Notes   : See scripts/actions/abilities/accomplice.lua
 ************************************************************************/

void CLuaBaseEntity::transferEnmity(CLuaBaseEntity* entity, uint8 percent, float range)
{
    CBaseEntity* PEntity = entity->GetBaseEntity();

    auto* PIterEntity = [&]() -> CCharEntity*
    {
        if (m_PBaseEntity->objtype == TYPE_PC)
        {
            return static_cast<CCharEntity*>(m_PBaseEntity);
        }
        else if (m_PBaseEntity->objtype == TYPE_PET)
        {
            auto* PMaster = static_cast<CPetEntity*>(m_PBaseEntity)->PMaster;
            if (PMaster->objtype == TYPE_PC)
            {
                return static_cast<CCharEntity*>(PMaster);
            }
        }
        else if (PEntity->objtype == TYPE_PC)
        {
            return static_cast<CCharEntity*>(PEntity);
        }
        else if (PEntity->objtype == TYPE_PET)
        {
            auto* PMaster = static_cast<CPetEntity*>(PEntity)->PMaster;
            if (PMaster->objtype == TYPE_PC)
            {
                return static_cast<CCharEntity*>(PMaster);
            }
        }
        return nullptr;
    }();

    if (PIterEntity)
    {
        FOR_EACH_PAIR_CAST_SECOND(CMobEntity*, PMob, PIterEntity->SpawnMOBList)
        {
            if (isWithinDistance(PMob->loc.p, PEntity->loc.p, range))
            {
                battleutils::TransferEnmity(static_cast<CBattleEntity*>(PEntity), static_cast<CBattleEntity*>(m_PBaseEntity), PMob, percent);
            }
        }
    }
}

/************************************************************************
 *  Function: updateEnmityFromDamage()
 *  Purpose : Generates Enmity from moves that damage the Mob
 *  Example : target:updateEnmityFromDamage(player, damage)
 *  Notes   : Used in most Weaponskills and damaging abilities scripts
 ************************************************************************/

void CLuaBaseEntity::updateEnmityFromDamage(CLuaBaseEntity* PEntity, const int32 damage) const
{
    if (m_PBaseEntity->id == PEntity->getID())
    {
        ShowWarning(fmt::format("updateEnmityFromDamage(): Attempting to add enmity from damage to self ({}, {})!", PEntity->getName(), PEntity->getID()));
        return;
    }

    auto* PBaseMob = dynamic_cast<CMobEntity*>(m_PBaseEntity);

    // This is a mob attacking a target and losing enmity from doing damage
    if (m_PBaseEntity->objtype == TYPE_PC || m_PBaseEntity->objtype == TYPE_PET || (PBaseMob && PBaseMob->isCharmed))
    {
        if (auto* PTargetMob = dynamic_cast<CMobEntity*>(PEntity->GetBaseEntity()))
        {
            PTargetMob->PEnmityContainer->UpdateEnmityFromAttack(static_cast<CBattleEntity*>(m_PBaseEntity), damage);
        }
    }
    // This is a mob being attacked and gaining enmity on the attacker
    else if (PBaseMob)
    {
        if (PEntity->GetBaseEntity() && damage > 0 && PEntity->GetBaseEntity()->objtype != TYPE_NPC)
        {
            PBaseMob->PEnmityContainer->UpdateEnmityFromDamage(static_cast<CBattleEntity*>(PEntity->GetBaseEntity()), damage);
        }
    }
}

/************************************************************************
 *  Function: updateEnmityFromCure()
 *  Purpose : Generates Enmity from use of Cure spells/abilities
 *  Example : caster:updateEnmityFromCure(target, final)
 *  Notes   : Used in nearly all Cure scripts and abilities which heal
 ************************************************************************/

void CLuaBaseEntity::updateEnmityFromCure(CLuaBaseEntity* PEntity, int32 amount, const sol::object& optionalFixedCE, const sol::object& optionalFixedVE)
{
    int32 fixedCE = optionalFixedCE.is<int32>() ? optionalFixedCE.as<int32>() : 0;
    int32 fixedVE = optionalFixedVE.is<int32>() ? optionalFixedVE.as<int32>() : 0;

    if (amount < 0)
    {
        ShowWarning("Received negative cure amount.");
        return;
    }

    auto* PCurer = static_cast<CBattleEntity*>(m_PBaseEntity);

    if (PEntity && PCurer)
    {
        battleutils::GenerateCureEnmity(PCurer, static_cast<CBattleEntity*>(PEntity->GetBaseEntity()), amount, fixedCE, fixedVE);
    }
}

/************************************************************************
 *  Function: resetEnmity()
 *  Purpose : Used to clear all Enmity from the target
 *  Example : mob:resetEnmity(target)
 *  Notes   : Used in Mob special abilities which reset Enmity
 ************************************************************************/

void CLuaBaseEntity::resetEnmity(CLuaBaseEntity* PEntity)
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Attempting to reset enmity for invalid entity type (%s).", m_PBaseEntity->getName());
        return;
    }

    if (PEntity != nullptr && PEntity->GetBaseEntity()->objtype != TYPE_NPC)
    {
        static_cast<CMobEntity*>(m_PBaseEntity)->PEnmityContainer->LowerEnmityByPercent(static_cast<CBattleEntity*>(PEntity->GetBaseEntity()), 100, nullptr);
    }
}

/************************************************************************
 *  Function: setEnmityActive()
 *  Purpose : Used to set enmity active or not
 *  Example : mob:setEnmityActive(target, true)
 *  Notes   : Used in certain mob special abilities which set enmity inactive
 ************************************************************************/

void CLuaBaseEntity::setEnmityActive(CLuaBaseEntity* PEntity, bool active)
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Attempting to reset enmity for invalid entity type (%s).", m_PBaseEntity->getName());
        return;
    }

    if (PEntity != nullptr && PEntity->GetBaseEntity()->objtype != TYPE_NPC)
    {
        static_cast<CMobEntity*>(m_PBaseEntity)->PEnmityContainer->SetActive(PEntity->m_PBaseEntity->id, active);
    }
}

/************************************************************************
 *  Function: updateClaim()
 *  Purpose : Marks a Mob as claimed once popped by a Player
 *  Example : mob:updateClaim(player)
 *  Notes   : Used mostly in QM (???) scripts
 ************************************************************************/

void CLuaBaseEntity::updateClaim(const sol::object& entity)
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        return;
    }

    if ((entity == sol::lua_nil) || !entity.is<CLuaBaseEntity*>())
    {
        static_cast<CMobEntity*>(m_PBaseEntity)->m_OwnerID.clean();
        static_cast<CMobEntity*>(m_PBaseEntity)->updatemask |= UPDATE_STATUS;
        return;
    }

    CLuaBaseEntity* PEntity = entity.as<CLuaBaseEntity*>();

    if (PEntity != nullptr && PEntity->GetBaseEntity()->objtype != TYPE_NPC)
    {
        battleutils::ClaimMob(static_cast<CMobEntity*>(m_PBaseEntity), static_cast<CBattleEntity*>(PEntity->GetBaseEntity()));
    }
}

/************************************************************************
 *  Function: hasClaim()
 *  Purpose :
 *  Example : player:hasClaim(mob)
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::hasClaim(CLuaBaseEntity* PTarget) -> bool
{
    auto* PBattleEntity = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (!PBattleEntity)
    {
        ShowWarning("Attempting to check claim for invalid entity type (%s).", m_PBaseEntity->getName());
        return false;
    }

    auto* PTargetBattleEntity = dynamic_cast<CBattleEntity*>(PTarget->GetBaseEntity());
    if (!PTargetBattleEntity)
    {
        ShowWarning("Attempting to check claim against invalid target entity type (%s).", PTarget->GetBaseEntity()->getName());
        return false;
    }

    return battleutils::HasClaim(PBattleEntity, PTargetBattleEntity);
}

/************************************************************************
 *  Function: hasEnmity()
 *  Purpose : Check if a an entity is on any mob's enmity list or is supertanked by
 *  Example : if player:hasEnmity() then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::hasEnmity() -> bool
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return false;
    }

    return static_cast<CBattleEntity*>(m_PBaseEntity)->hasEnmityEXPENSIVE();
}

/************************************************************************
 *  Function: getNotorietyList()
 *  Purpose : Return a list of mobs that hold enmity towards the player
 *  Example : local list = player:getNotorietyList()
 *  Notes   : Key removed from table, this might break things
 ************************************************************************/

auto CLuaBaseEntity::getNotorietyList() -> sol::table
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return sol::lua_nil;
    }

    auto& notorietyContainer = static_cast<CBattleEntity*>(m_PBaseEntity)->PNotorietyContainer;

    auto table = lua.create_table();
    for (auto* entry : *notorietyContainer)
    {
        table.add(CLuaBaseEntity(entry));
    }

    return table;
}

/************************************************************************
 *  Function: getMasterThreatMob(rangeOverride)
 *  Purpose : Returns a mob in the master's notoriety list that threatens
 *            the master's owner, preferring non-master-target mobs first.
 *  Example : local target = entity:getMasterThreatMob(22)
 *  Notes   : Intended for trust combat scripts that need efficient target
 *            selection without Lua-side entity/enmity table iteration.
 ************************************************************************/

auto CLuaBaseEntity::getMasterThreatMob(const sol::object& rangeOverride) -> CBaseEntity*
{
    auto* PBattleEntity = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (!PBattleEntity)
    {
        ShowWarning("Attempting to get master threat target for invalid entity type (%s).", m_PBaseEntity->getName());
        return nullptr;
    }

    auto* PMaster = PBattleEntity->PMaster;

    if (!PMaster)
    {
        return nullptr;
    }

    const auto maxDistance = rangeOverride.is<float>() ? rangeOverride.as<float>() : 22.0f;
    auto*      PMastersTarget{ PMaster->battleTarget().resolve() };

    auto isMasterTopEnmityOnMob = [PMaster](CMobEntity* PMob) -> bool
    {
        if (!PMob)
        {
            return false;
        }

        auto* enmityList = PMob->PEnmityContainer->GetEnmityList();
        if (!enmityList)
        {
            return false;
        }

        CBattleEntity* PTopEntity = nullptr;
        int32          topHate    = std::numeric_limits<int32>::min();

        for (const auto& [_, enmityObject] : *enmityList)
        {
            if (!enmityObject.active || !enmityObject.PEnmityOwner || !enmityObject.PEnmityOwner->isAlive())
            {
                continue;
            }

            const auto totalHate = enmityObject.CE + enmityObject.VE;
            if (totalHate > topHate)
            {
                topHate    = totalHate;
                PTopEntity = enmityObject.PEnmityOwner;
            }
        }

        return PTopEntity && PTopEntity->id == PMaster->id;
    };

    CMobEntity* threateningTarget = nullptr;

    for (auto* entity : *PMaster->PNotorietyContainer)
    {
        auto* PMob = dynamic_cast<CMobEntity*>(entity);
        if (!PMob || !PMob->isAlive() || distance(PMaster->loc.p, PMob->loc.p) > maxDistance)
        {
            continue;
        }

        auto* PTarget            = PMob->battleTarget().resolve();
        bool  isTargetingMaster  = PTarget && PTarget->id == PMaster->id;
        bool  masterHasTopEnmity = isMasterTopEnmityOnMob(PMob);

        if (isTargetingMaster || masterHasTopEnmity)
        {
            if (!PMastersTarget || PMob->id != PMastersTarget->id)
            {
                return PMob;
            }

            if (!threateningTarget)
            {
                threateningTarget = PMob;
            }
        }
    }

    return threateningTarget;
}

/************************************************************************
 *  Function: clearEnmityForEntity(...)
 *  Purpose :
 *  Example : mob:clearEnmityForEntity(player)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::clearEnmityForEntity(CLuaBaseEntity* PEntity)
{
    if (auto* PMob = dynamic_cast<CMobEntity*>(m_PBaseEntity))
    {
        PMob->PEnmityContainer->Clear(PEntity->getID());
        return;
    }
    ShowError("lua::clearEnmityForEntity called on invalid entity");
}

/************************************************************************
 *  Function: addStatusEffect(effectId, params)
 *  Purpose : Adds a Status Effect
 *  Example : target:addStatusEffect(xi.effect.ACCURACY_DOWN, {
 *                power    = 20,
 *                tick     = 3,
 *                duration = 60,
 *                origin   = caster,
 *            })
 *  Notes   :
 ************************************************************************/
auto CLuaBaseEntity::addStatusEffect(const xi::StatusEffect effectId, sol::table params) const -> bool
{
    auto* PBattleEntity = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (!PBattleEntity)
    {
        return false;
    }

    // Required parameters
    auto originEntity = params["origin"].get<CLuaBaseEntity>();

    // Optional parameters
    const auto duration        = params["duration"].get_or(0.0);
    const auto power           = static_cast<uint16>(static_cast<int64>(params["power"].get_or(0.0)));
    const auto tick            = static_cast<uint32>(static_cast<int64>(params["tick"].get_or(0.0)));
    const auto icon            = params["icon"].get_or(static_cast<uint16>(effectId));
    const auto subType         = params["subType"].get_or(0u);
    const auto subPower        = static_cast<uint16>(static_cast<int64>(params["subPower"].get_or(0.0)));
    const auto subIcon         = params["subIcon"].get_or(0u);
    const auto tier            = params["tier"].get_or<uint16>(0);
    const auto flag            = params["flag"].get_or(0u);
    const auto sourceType      = params["sourceType"].get_or<uint16>(0);
    const auto sourceTypeParam = params["sourceTypeParam"].get_or(0u);
    const auto slot            = params["slot"].get_or<uint8>(0);
    const auto silent          = params["silent"].get_or(false);

    auto effectDuration = std::chrono::milliseconds(static_cast<uint64>(duration * 1000));

    if (effectId == xi::StatusEffect::Food)
    {
        if (const auto durationModifier = PBattleEntity->getMod(xi::Mod::FOOD_DURATION))
        {
            effectDuration += std::chrono::floor<std::chrono::milliseconds>(effectDuration * (durationModifier / 100.0f));
        }
    }

    auto& PSEC = PBattleEntity->StatusEffectContainer;

    // The CStatusEffect constructor takes sourceType/sourceTypeParam/originID directly, so the
    // previous SetSource/SetOriginID post-construction steps fold into the call.
    if (silent)
    {
        return PSEC->AddStatusEffectSilent(effectId, icon, power, std::chrono::seconds(tick), effectDuration, subType, subPower, subIcon, tier, static_cast<xi::StatusEffectFlag>(flag), sourceType, sourceTypeParam, originEntity.getID(), slot);
    }

    return PSEC->AddStatusEffect(effectId, icon, power, std::chrono::seconds(tick), effectDuration, subType, subPower, subIcon, tier, static_cast<xi::StatusEffectFlag>(flag), sourceType, sourceTypeParam, originEntity.getID(), slot);
}

/************************************************************************
 *  Function: copyStatusEffect(effect)
 *  Purpose : Copies a Status Effect to this entity
 *  Example : target:getPet():copyStatusEffect(effect)
 *  Notes   :
 ************************************************************************/
auto CLuaBaseEntity::copyStatusEffect(const CLuaStatusEffect* PStatusEffect) const -> bool
{
    auto* PBattleEntity = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (!PBattleEntity || !PStatusEffect)
    {
        return false;
    }

    auto* POriginal = PStatusEffect->GetStatusEffect();

    // Calculate remaining duration
    auto remainingDuration = 0s;
    if (POriginal->GetDuration() > 0s)
    {
        const auto duration = POriginal->GetStartTime() - timer::now() + POriginal->GetDuration();
        remainingDuration   = std::chrono::duration_cast<std::chrono::seconds>(duration);
        remainingDuration   = std::max(remainingDuration, 0s);
    }

    return PBattleEntity->StatusEffectContainer->AddStatusEffect(
        POriginal->GetStatusID(),
        POriginal->GetIcon(),
        POriginal->GetPower(),
        POriginal->GetTickTime(),
        remainingDuration,
        POriginal->GetSubID(),
        POriginal->GetSubPower(),
        POriginal->GetSubIcon(),
        POriginal->GetTier(),
        POriginal->GetEffectFlags(),
        POriginal->GetSourceType(),
        POriginal->GetSourceTypeParam(),
        POriginal->GetOriginID());
}

/************************************************************************
 *  Function: getStatusEffect()
 *  Purpose : Returns the Object of a specified Status ID
 *  Example : local debilitation = target:getStatusEffect(xi.effect.DEBILITATION)
 *  Notes   : Can specify Power of the Effect as an option or the Source (will use power if both specified)
 ************************************************************************/

auto CLuaBaseEntity::getStatusEffect(xi::StatusEffect StatusID, const sol::object& SubType, const sol::object& SourceType, const sol::object& SourceTypeParam) -> CStatusEffect*
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return nullptr;
    }

    if (SubType != sol::lua_nil && SourceType != sol::lua_nil)
    {
        ShowWarning("Cannot specify both SubType and SourceType.");
        return nullptr;
    }

    auto* PBattleEntity = static_cast<CBattleEntity*>(m_PBaseEntity);

    CStatusEffect* PStatusEffect   = nullptr;
    auto           effect_StatusID = StatusID;

    if (SubType != sol::lua_nil)
    {
        auto uint16_SubType = SubType.as<uint16>();
        PStatusEffect       = PBattleEntity->StatusEffectContainer->GetStatusEffect(effect_StatusID, uint16_SubType);
    }
    else if (SourceType != sol::lua_nil && SourceTypeParam != sol::lua_nil)
    {
        auto EffectSourceType_SourceType = SourceType.as<EffectSourceType>();
        auto uint16_SourceTypeParam      = SourceTypeParam.as<uint16>();
        PStatusEffect                    = PBattleEntity->StatusEffectContainer->GetStatusEffectBySource(effect_StatusID, EffectSourceType_SourceType, uint16_SourceTypeParam);
    }
    else
    {
        PStatusEffect = PBattleEntity->StatusEffectContainer->GetStatusEffect(effect_StatusID);
    }

    return PStatusEffect;
}

/************************************************************************
 *  Function: getStatusEffectBySource()
 *  Purpose : Returns the Object of a specified Status ID by source type and param
 *  Example : local aiming_gloves_enchantment = target:getStatusEffectBySource(xi.effect.ENCHANTMENT, xi.effectSourceType.EQUIPPED_ITEM, xi.item.AIMING_GLOVES)
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getStatusEffectBySource(xi::StatusEffect StatusID, EffectSourceType SourceType, uint16 SourceTypeParam) -> CStatusEffect*
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return nullptr;
    }

    auto* PBattleEntity = static_cast<CBattleEntity*>(m_PBaseEntity);

    return PBattleEntity->StatusEffectContainer->GetStatusEffectBySource(StatusID, SourceType, SourceTypeParam);
}

/************************************************************************
 *  Function: getStatusEffects()
 *  Purpose : Returns a Lua table of all Status Effects an Entity has
 *  Example : local effects = caster:getStatusEffects() -- can iterate over table
 *  Notes   : Currently only used to check for Snake Eyes in ability.lua
 ************************************************************************/

auto CLuaBaseEntity::getStatusEffects() -> sol::table
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return sol::lua_nil;
    }

    auto table = lua.create_table();

    auto func = [&table](CStatusEffect& PEffect)
    {
        table.add(CLuaStatusEffect(&PEffect));
    };

    static_cast<CBattleEntity*>(m_PBaseEntity)->StatusEffectContainer->ForEachEffect(func);

    return table;
}

/************************************************************************
 *  Function: getStatusEffectElement()
 *  Purpose : Returns the Element associated with a Status Effect
 *  Example : local element = mob:getStatusEffectElement(typeEffect)
 *  Notes   : For instnace, Bind = Ice, Slow = Earth
 ************************************************************************/

auto CLuaBaseEntity::getStatusEffectElement(uint16 statusId) -> int16
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    return effects::GetEffectElement(statusId);
}

/************************************************************************
 *  Function: canGainStatusEffect()
 *  Purpose : Returns true if an Entity can gain a Status Effect
 *  Example : if target:canGainStatusEffect(xi.effect.STR_DOWN) then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::canGainStatusEffect(xi::StatusEffect effect, const sol::object& powerObj) -> bool
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return false;
    }

    uint16 power = powerObj.is<uint16>() ? powerObj.as<uint16>() : 0;

    auto* PBattleEntity = static_cast<CBattleEntity*>(m_PBaseEntity);

    CStatusEffect statusEffect(effect, 0, power, 0s, 0s);

    return PBattleEntity->StatusEffectContainer->CanGainStatusEffect(&statusEffect);
}

/************************************************************************
 *  Function: hasStatusEffect()
 *  Purpose : Returns true if an Entity has a specific Status Effect active
 *  Example : if player:hasStatusEffect(xi.effect.REFRESH) then
 *  Notes   : More specific in scope than hasStatusEffectByFlag()
 ************************************************************************/

auto CLuaBaseEntity::hasStatusEffect(xi::StatusEffect StatusID, const sol::object& SubType) -> bool
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return false;
    }

    auto* PBattleEntity = static_cast<CBattleEntity*>(m_PBaseEntity);

    bool hasEffect = false;

    if (SubType != sol::lua_nil)
    {
        auto uint16_SubType = SubType.as<uint16>();
        hasEffect           = PBattleEntity->StatusEffectContainer->HasStatusEffect(StatusID, uint16_SubType);
    }
    else
    {
        hasEffect = PBattleEntity->StatusEffectContainer->HasStatusEffect(StatusID);
    }

    return hasEffect;
}

/************************************************************************
 *  Function: hasStatusEffectByFlag()
 *  Purpose : Returns true if an Entity has a Status Effect of a specified Flag
 *  Example : if target:hasStatusEffectByFlag(xi.effectFlag.INVISIBLE) then
 *  Notes   : More broad in scope than hasStatusEffect()
 ************************************************************************/

auto CLuaBaseEntity::hasStatusEffectByFlag(uint16 StatusID) -> bool
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    auto* PBattleEntity = static_cast<CBattleEntity*>(m_PBaseEntity);

    return PBattleEntity->StatusEffectContainer->HasStatusEffectByFlag(static_cast<xi::StatusEffectFlag>(StatusID));
}

/************************************************************************
 *  Function: countEffect()
 *  Purpose : Returns the number of Effects an Entity has in their container
 *  Example : if target:countEffect() > 3 then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::countEffect(xi::StatusEffect StatusID) -> uint8
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    auto* PBattleEntity = static_cast<CBattleEntity*>(m_PBaseEntity);

    auto effect_StatusID = StatusID;
    return PBattleEntity->StatusEffectContainer->GetEffectsCount(effect_StatusID);
}

/************************************************************************
 *  Function: countEffectWithFlag(xi::StatusEffectFlag)
 *  Purpose : Returns the number of Effects an Entity has in their container that matches the provided flag
 *  Example : if target:countEffectWithFlag(xi.effectFlag.DISPELABLE) > 3 then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::countEffectWithFlag(uint32 flag) -> uint8
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    auto* PBattleEntity = static_cast<CBattleEntity*>(m_PBaseEntity);

    auto effectFlag = static_cast<xi::StatusEffectFlag>(flag);
    return PBattleEntity->StatusEffectContainer->GetEffectsCountWithFlag(effectFlag);
}

/************************************************************************
 *  Function: delStatusEffect()
 *  Purpose : Deletes a specified Effect from the Entity's Status Effect Container
 *  Example : target:delStatusEffect(xi.effect.RERAISE)
 *  Notes   : Can specify Power of the Effect as an option or the Source (will use power if both specified)
 ************************************************************************/

auto CLuaBaseEntity::delStatusEffect(xi::StatusEffect StatusID, const sol::object& SubType, const sol::object& SourceType, const sol::object& SourceTypeParam) -> bool
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return false;
    }
    if (SubType != sol::lua_nil && SourceType != sol::lua_nil)
    {
        ShowWarning("Cannot specify both SubType and SourceType.");
        return false;
    }

    auto* PBattleEntity = static_cast<CBattleEntity*>(m_PBaseEntity);

    bool result = false;

    auto effect_StatusID = StatusID;

    if (SubType != sol::lua_nil)
    {
        auto uint16_SubType = SubType.as<uint16>();
        result              = PBattleEntity->StatusEffectContainer->DelStatusEffect(effect_StatusID, uint16_SubType);
    }
    else if (SourceType != sol::lua_nil && SourceTypeParam != sol::lua_nil)
    {
        auto EffectSourcetype_SourceType = SourceType.as<EffectSourceType>();
        auto uint16_SourceTypeParam      = SourceTypeParam.as<uint16>();
        result                           = PBattleEntity->StatusEffectContainer->DelStatusEffectBySource(effect_StatusID, EffectSourcetype_SourceType, uint16_SourceTypeParam);
    }
    else
    {
        result = PBattleEntity->StatusEffectContainer->DelStatusEffect(effect_StatusID);
    }

    return result;
}

/************************************************************************
 *  Function: delStatusEffectsByFlag()
 *  Purpose : Removes all Status Effects of a specified flag
 *  Example : target:delStatusEffectsByFlag(xi.effectFlag.DEATH)
 *  Notes   : Used for removal of multiple effects with matching flag
 ************************************************************************/

void CLuaBaseEntity::delStatusEffectsByFlag(uint32 flag, const sol::object& silent)
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return;
    }

    auto* PBattleEntity = static_cast<CBattleEntity*>(m_PBaseEntity);

    auto removalNotice = (silent.is<bool>() && silent.as<bool>()) ? EffectNotice::Silent : EffectNotice::ShowMessage;

    PBattleEntity->StatusEffectContainer->DelStatusEffectsByFlag(static_cast<xi::StatusEffectFlag>(flag), removalNotice);
}

/************************************************************************
 *  Function: delStatusEffectsByType()
 *  Purpose : Removes all Status Effects of a specified type
 *  Example : target:delStatusEffectsByType(xi.effectType.SPIKES)
 *  Notes   : Used for removal of multiple effects with matching type
 ************************************************************************/

void CLuaBaseEntity::delStatusEffectsByType(uint16 type)
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return;
    }

    auto* PBattleEntity = static_cast<CBattleEntity*>(m_PBaseEntity);

    PBattleEntity->StatusEffectContainer->DelStatusEffectsByType(type);
}

/************************************************************************
 *  Function: delStatusEffectSilent()
 *  Purpose : Removes a Status Effect from the Entity without showing a message
 *  Example : target:delStatusEffectSilent(xi.effect.SANDSTORM)
 *  Notes   : Used specifically for Status Effects that are not supposed to show a message once worn
 ************************************************************************/

auto CLuaBaseEntity::delStatusEffectSilent(xi::StatusEffect StatusID) -> bool
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return false;
    }

    auto* PBattleEntity = static_cast<CBattleEntity*>(m_PBaseEntity);

    auto effect_StatusID = StatusID;
    return PBattleEntity->StatusEffectContainer->DelStatusEffectSilent(effect_StatusID);
}

/************************************************************************
 *  Function: eraseStatusEffect()
 *  Purpose : Removes an Erasable Status Effect from the Entity's Status Effect Container
 *  Example : target:eraseStatusEffect()
 *  Notes   : Can specify which type to remove, if Erasable
 ************************************************************************/

auto CLuaBaseEntity::eraseStatusEffect() -> uint16
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    auto* PBattleEntity = static_cast<CBattleEntity*>(m_PBaseEntity);

    auto effect = PBattleEntity->StatusEffectContainer->EraseStatusEffect();
    return static_cast<uint16>(effect);
}

/************************************************************************
 *  Function: eraseAllStatusEffect()
 *  Purpose : Removes an Erasable Status Effect from the Entity's Status Effect Container
 *  Example : target:eraseAllStatusEffect() -- Benediction
 *  Notes   : Can specify which type to remove, if Erasable
 ************************************************************************/

auto CLuaBaseEntity::eraseAllStatusEffect() -> uint8
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    auto* PBattleEntity = static_cast<CBattleEntity*>(m_PBaseEntity);

    return PBattleEntity->StatusEffectContainer->EraseAllStatusEffect();
}

/************************************************************************
 *  Function: dispelStatusEffect()
 *  Purpose : Removes a Dispelable Status Effect from the Entity's Status Effect Container
 *  Example : target:dispelStatusEffect()
 *  Notes   : Can specify which type to remove, if Dispelable
 ************************************************************************/

auto CLuaBaseEntity::dispelStatusEffect(const sol::object& flagObj) -> int32
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    auto* PBattleEntity = static_cast<CBattleEntity*>(m_PBaseEntity);

    uint32 flag = flagObj.is<uint32>() ? flagObj.as<uint32>() : (uint32)xi::StatusEffectFlag::Dispelable;

    return static_cast<int32>(PBattleEntity->StatusEffectContainer->DispelStatusEffect(static_cast<xi::StatusEffectFlag>(flag)));
}

/************************************************************************
 *  Function: dispelAllStatusEffect()
 *  Purpose : Removes all Status Effects from an Entity
 *  Example : target:dispelAllStatusEffect()
 *  Notes   : Can specify which types to remove, if Dispelable
 ************************************************************************/

auto CLuaBaseEntity::dispelAllStatusEffect(const sol::object& flagObj) -> uint8
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    auto* PBattleEntity = static_cast<CBattleEntity*>(m_PBaseEntity);

    uint32 flag = flagObj.is<uint32>() ? flagObj.as<uint32>() : (uint32)xi::StatusEffectFlag::Dispelable;

    return PBattleEntity->StatusEffectContainer->DispelAllStatusEffect(static_cast<xi::StatusEffectFlag>(flag));
}

/************************************************************************
 *  Function: stealStatusEffect()
 *  Purpose : Removes a dispellable status effect from one Entity and transfers it to the other
 *  Example : target:stealStatusEffect()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::stealStatusEffect(CLuaBaseEntity* PTargetEntity, const sol::object& flagObj, const sol::object& silentObj) -> uint16
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    auto* PBattleEntity = static_cast<CBattleEntity*>(m_PBaseEntity);

    auto* PTargetBattleEntity = dynamic_cast<CBattleEntity*>(PTargetEntity->GetBaseEntity());
    if (!PTargetBattleEntity)
    {
        return 0;
    }

    uint32 flag          = flagObj.is<uint32>() ? flagObj.as<uint32>() : (uint32)xi::StatusEffectFlag::Dispelable;
    auto   removalNotice = (silentObj.is<bool>() && silentObj.as<bool>()) ? EffectNotice::Silent : EffectNotice::ShowMessage;

    if (auto PStatusEffect = PTargetBattleEntity->StatusEffectContainer->StealStatusEffect(static_cast<xi::StatusEffectFlag>(flag), removalNotice))
    {
        const auto stolenId = static_cast<uint16>(PStatusEffect->GetStatusID());

        PBattleEntity->StatusEffectContainer->AddStatusEffect(
            PStatusEffect->GetStatusID(),
            PStatusEffect->GetIcon(),
            PStatusEffect->GetPower(),
            PStatusEffect->GetTickTime(),
            PStatusEffect->GetDuration(),
            PStatusEffect->GetSubID(),
            PStatusEffect->GetSubPower(),
            PStatusEffect->GetSubIcon(),
            PStatusEffect->GetTier(),
            PStatusEffect->GetEffectFlags(),
            PStatusEffect->GetSourceType(),
            PStatusEffect->GetSourceTypeParam(),
            PStatusEffect->GetOriginID());

        return stolenId;
    }
    else
    {
        return 0;
    }
}

/************************************************************************
 *  Function: addMod()
 *  Purpose : Adds a Mod to the Entity
 *  Example : target:addMod(xi.mod.INT, 10)
 *  Notes   : If Mod ID already exists, adds the amount to existing amount
 ************************************************************************/

void CLuaBaseEntity::addMod(uint16 type, int16 amount)
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return;
    }

    auto* PBattleEntity = static_cast<CBattleEntity*>(m_PBaseEntity);

    PBattleEntity->addModifier(static_cast<xi::Mod>(type), amount);
}

/************************************************************************
 *  Function: getMod()
 *  Purpose : Returns the integer value of a specified Mod on the Entity
 *  Example : if target:getMod(xi.mod.MND) > 10 then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getMod(uint16 modID) -> int16
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    if (modID == 0)
    {
        return 0;
    }

    return static_cast<CBattleEntity*>(m_PBaseEntity)->getMod(static_cast<xi::Mod>(modID));
}

/************************************************************************
 *  Function: setMod()
 *  Purpose : Sets a specified Mod and Amount for the Entity
 *  Example : target:setMod(xi.mod.STR, 20)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::setMod(uint16 modID, int16 value)
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return;
    }

    if (modID == 0)
    {
        return;
    }

    static_cast<CBattleEntity*>(m_PBaseEntity)->setModifier(static_cast<xi::Mod>(modID), value);
}

/************************************************************************
 *  Function: delMod()
 *  Purpose : Removes a specified Mod and amount from the Entity
 *  Example : target:delMod(xi.mod.STR,4)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::delMod(uint16 modID, int16 value)
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return;
    }

    if (modID == 0)
    {
        return;
    }

    static_cast<CBattleEntity*>(m_PBaseEntity)->delModifier(static_cast<xi::Mod>(modID), value);
}

/************************************************************************
 *  Function: printAllMods()
 *  Purpose : Prints all mods that have a non-zero value
 *  Example : target:printAllMods()
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::printAllMods()
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return;
    }

    const auto longestEnumLength = [&]()
    {
        std::size_t longest = 0U;
        for (auto modId : magic_enum::enum_values<xi::Mod>())
        {
            if (auto length = magic_enum::enum_name(modId).size(); length > longest)
            {
                longest = length;
            }
        }
        return longest;
    }();

    auto* PEntity = static_cast<CBattleEntity*>(m_PBaseEntity);
    ShowInfo(fmt::format("{}'s ({}) mods:", PEntity->getName(), PEntity->id).c_str());
    for (const auto& modId : magic_enum::enum_values<xi::Mod>())
    {
        if (const auto& value = PEntity->getMod(modId); value != 0)
        {
            ShowInfo(fmt::format("| {:<{}} | {:<8} |", magic_enum::enum_name(modId), longestEnumLength, value).c_str());
        }
    };
}

/************************************************************************
 *  Function: addLatent()
 *  Purpose : Adds the specified latent to the player
 *  Example : player:addLatent(xi.latent.LATENT_HP_UNDER_PERCENT, 95, xi.mod.REGEN, 1)
 ************************************************************************/

void CLuaBaseEntity::addLatent(uint16 condID, uint16 conditionValue, uint16 mID, int16 modValue)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    xi::Latent conditionID = static_cast<xi::Latent>(condID);
    xi::Mod    modID       = static_cast<xi::Mod>(mID);

    static_cast<CCharEntity*>(m_PBaseEntity)->PLatentEffectContainer->AddLatentEffect(conditionID, conditionValue, modID, modValue);
}

/************************************************************************
 *  Function: delLatent()
 *  Purpose : Removes the specified latent to the player. Returns if successfully removed or not.
 *  Example : player:delLatent(xi.latent.LATENT_HP_UNDER_PERCENT, 95, xi.mod.REGEN, 1)
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::delLatent(uint16 condID, uint16 conditionValue, uint16 mID, int16 modValue) -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    xi::Latent conditionID = static_cast<xi::Latent>(condID);
    xi::Mod    modID       = static_cast<xi::Mod>(mID);

    return static_cast<CCharEntity*>(m_PBaseEntity)->PLatentEffectContainer->DelLatentEffect(conditionID, conditionValue, modID, modValue);
}

/************************************************************************
 *  Function: hasAllLatentsActive()
 *  Purpose : Returns false if any latents for the slot are not active
 *  Example : player:hasAllLatentsActive(xi.slot.NECK)
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::hasAllLatentsActive(uint8 slot) -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    return static_cast<CCharEntity*>(m_PBaseEntity)->PLatentEffectContainer->HasAllLatentsActive(slot);
}

/************************************************************************
 *  Function: getMaxGearMod()
 *  Purpose : Returns the highest integer value of a specified Mod on all equipped items
 *  Example : local maxValue = player:getMaxGearMod(xi.mod.GEOMANCY_BONUS)
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getMaxGearMod(xi::Mod modId) -> int16
{
    if (m_PBaseEntity->objtype == TYPE_NPC || m_PBaseEntity->objtype == TYPE_SHIP)
    {
        return 0;
    }

    return static_cast<CBattleEntity*>(m_PBaseEntity)->getMaxGearMod(static_cast<xi::Mod>(modId));
}

/************************************************************************
 *  Function: getGearModFromSlot()
 *  Purpose : Returns mod value from a specific item equipped
 *  Example : local maxValue = player:getGearModFromSlot(xi.slot.HEAD, xi.mod.GEOMANCY_BONUS)
 *  Notes   :
 ************************************************************************/
auto CLuaBaseEntity::getGearModFromSlot(uint8 slot, xi::Mod modId) -> int16
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid Entity (Non-PC: %s) calling function getGearModFromSlot.", m_PBaseEntity->getName());

        return 0;
    }

    auto*           PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    CItemEquipment* PItem = PChar->getEquip(static_cast<SLOTTYPE>(slot));

    // TODO: support gear scaling
    if (PItem && PItem->getReqLvl() <= PChar->GetMLevel())
    {
        return PItem->getModifier(modId);
    }

    return 0;
}

/************************************************************************
 *  Function: doWildCard()
 *  Purpose : Executes the Wild Card two hour for a COR
 *  Example : caster:doWildCard(target,total)
 *  Notes   : Calls the DoWildCardToEntity member of battleutils
 ************************************************************************/

void CLuaBaseEntity::doWildCard(CLuaBaseEntity* PEntity, uint8 total)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    battleutils::DoWildCardToEntity(static_cast<CCharEntity*>(m_PBaseEntity), static_cast<CCharEntity*>(PEntity->m_PBaseEntity), total);
}

/************************************************************************
 *  Function: doRandomDeal()
 *  Purpose : Executes the Random Deal job ability
 *  Example : player:doRandomDeal(target)
 *  Notes   : Calls the DoRandomDealToEntity function of battleutils
 ************************************************************************/
auto CLuaBaseEntity::doRandomDeal(CLuaBaseEntity* PTarget) -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    if (!PTarget || !PTarget->m_PBaseEntity)
    {
        ShowWarning("Invalid entity type passed as target (%s).", m_PBaseEntity->getName());
        return false;
    }

    if (auto PBattleTarget = dynamic_cast<CBattleEntity*>(PTarget->m_PBaseEntity))
    {
        return battleutils::DoRandomDealToEntity(static_cast<CCharEntity*>(m_PBaseEntity), PBattleTarget);
    }

    return false;
}

/************************************************************************
 *  Function: hasBustEffect()
 *  Purpose : Returns true if an Entity has a Bust Effect of a specified type
 *  Example : if target:hasBustEffect(effect) then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::hasBustEffect(uint16 id) -> bool
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return false;
    }

    auto* PBattleEntity = static_cast<CBattleEntity*>(m_PBaseEntity);
    return PBattleEntity->StatusEffectContainer->HasBustEffect(static_cast<uint16>(id));
}

/************************************************************************
 *  Function: numBustEffects()
 *  Purpose : Returns the count of how many Bust Effects are in the Entity's container
 *  Example : if player:numBustEffects() == 2 then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::numBustEffects() -> uint8
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    auto* PBattleEntity = static_cast<CBattleEntity*>(m_PBaseEntity);
    return PBattleEntity->StatusEffectContainer->GetEffectsCount(xi::StatusEffect::Bust);
}

/************************************************************************
 *  Function: healingWaltz()
 *  Purpose : Executes the Healing Waltz effect on Status Effect Container
 *  Example : target:healingWaltz()
 *  Notes   : Erases one random effect if it's 'Waltzable'
 ************************************************************************/

auto CLuaBaseEntity::healingWaltz() -> uint16
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    auto* PBattleEntity = static_cast<CBattleEntity*>(m_PBaseEntity);
    return static_cast<uint16>(PBattleEntity->StatusEffectContainer->HealingWaltz());
}

/************************************************************************
 *  Function: addBardSong()
 *  Purpose : Adds a song effect to Player(s') Status Effect Container(s); returns true if sucess
 *  Example : target:addBardSong(caster, xi.effect.BALLAD, power, 0, duration, caster:getID(), 0, 1)
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::addBardSong(CLuaBaseEntity* PEntity, xi::StatusEffect effectID, uint16 power, uint16 tick, uint16 duration, uint16 subType, uint16 subPower, uint16 tier) -> bool
{
    auto* PBattle = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (!PBattle)
    {
        ShowError("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    CStatusEffect* PEffect = new CStatusEffect(effectID,                       // Effect ID
                                               static_cast<uint16>(effectID),  // Effect Icon (Associated with ID)
                                               power,                          // Power
                                               std::chrono::seconds(tick),     // Tick
                                               std::chrono::seconds(duration), // Duration
                                               subType,                        // SubType
                                               subPower,                       // SubPower
                                               0,                              // SubIcon (songs have no sub-icon)
                                               tier                            // Tier
    );

    uint8 maxSongs = 2;

    if (PEntity && PEntity->m_PBaseEntity && PEntity->m_PBaseEntity->objtype == TYPE_PC)
    {
        CCharEntity* PCaster = static_cast<CCharEntity*>(PEntity->m_PBaseEntity);
        CItemWeapon* PItem   = static_cast<CItemWeapon*>(PCaster->getEquip(SLOT_RANGED));

        if (PItem == nullptr || PItem->getID() == 65535 ||
            !(PItem->getSkillType() == xi::SkillType::StringInstrument || PItem->getSkillType() == xi::SkillType::WindInstrument))
        {
            maxSongs = 1;
        }

        maxSongs += PCaster->getMod(xi::Mod::MAXIMUM_SONGS_BONUS);
    }

    return PBattle->StatusEffectContainer->ApplyBardEffect(PEffect, maxSongs);
}

/************************************************************************
 *  Function: charm()
 *  Purpose : Charms an entity target
 *  Example : mob:charm(target)
 *  Notes: optional parameter specifying the duration in seconds
 *         (default duration of 0 implies duration is controlled
 *         by the status effect charm, which is the case for charmed players)
 ************************************************************************/

void CLuaBaseEntity::charm(const CLuaBaseEntity* target, const sol::object& p0)
{
    auto* PBattle = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (!PBattle)
    {
        ShowError("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto charmDuration = std::chrono::seconds(p0 != sol::lua_nil ? p0.as<uint32>() : 0);
    battleutils::applyCharm(PBattle, static_cast<CBattleEntity*>(target->GetBaseEntity()), charmDuration);
}

/************************************************************************
 *  Function: uncharm()
 *  Purpose : Removes charm from an entity
 *  Example : target:uncharm()
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::uncharm()
{
    if (auto* PBattle = dynamic_cast<CBattleEntity*>(m_PBaseEntity))
    {
        battleutils::unCharm(PBattle);
    }
    else
    {
        ShowError("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
    }
}

/************************************************************************
 *  Function: isCharmed()
 *  Purpose : Is entity currently charmed?
 *  Example : target:isCharmed()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::isCharmed() const -> bool
{
    if (auto* PBattle = dynamic_cast<CBattleEntity*>(m_PBaseEntity))
    {
        return PBattle->isCharmed;
    }

    ShowError("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
    return false;
}

/************************************************************************
 *  Function: isTandemActive()
 *  Purpose : If entity is pet or master, checks to see if both are fighting same target
 *  Example : player:isTandemActive()
 *  Notes   : used for BST traits Tandem Strike / Tandem Blow
 ************************************************************************/

auto CLuaBaseEntity::isTandemActive() -> bool
{
    auto* PBattle = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (!PBattle)
    {
        ShowError("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }
    return petutils::IsTandemActive(static_cast<CBattleEntity*>(m_PBaseEntity));
}

/************************************************************************
 *  Function: addBurden()
 *  Purpose : Adds a Burden to a Target
 *  Example : local overload = target:addBurden(xi.magic.ele.EARTH - 1, burden)
 *  Notes   : Used for Automation abilities
 *  TODO    : Make these multiple casts easier to read
 ************************************************************************/

auto CLuaBaseEntity::addBurden(uint8 element, uint8 burden) -> uint8
{
    if (static_cast<CBattleEntity*>(m_PBaseEntity)->PPet && static_cast<CPetEntity*>(static_cast<CBattleEntity*>(m_PBaseEntity)->PPet)->getPetType() == PET_TYPE::AUTOMATON)
    {
        return (static_cast<CAutomatonEntity*>(static_cast<CBattleEntity*>(m_PBaseEntity)->PPet))->addBurden(element, burden);
    }

    return 0;
}

/************************************************************************
 *  Function: getOverloadChance()
 *  Purpose : Gets percentage chance of overload for automaton element
 *  Example : local overload = target:getOverloadChance(xi.magic.ele.EARTH - 1)
 *  Notes   : Used for Automation abilities
 *  TODO    : Make these multiple casts easier to read
 ************************************************************************/
auto CLuaBaseEntity::getOverloadChance(uint8 element) -> uint8
{
    if (static_cast<CBattleEntity*>(m_PBaseEntity)->PPet && static_cast<CPetEntity*>(static_cast<CBattleEntity*>(m_PBaseEntity)->PPet)->getPetType() == PET_TYPE::AUTOMATON)
    {
        return (static_cast<CAutomatonEntity*>(static_cast<CBattleEntity*>(m_PBaseEntity)->PPet))->overloadChance(element);
    }

    return 0;
}

/************************************************************************
 *  Function: setStatDebilitation()
 *  Purpose : Updates the private member m_StatsDebilitation in CCharEntity
 *  Example : target:setStatDebilitation(power)
 *  Notes   : Used only through scripts/effects/debilitation.lua
 ************************************************************************/

void CLuaBaseEntity::setStatDebilitation(uint16 statDebil)
{
    if (m_PBaseEntity->objtype == TYPE_PC)
    {
        auto* PChar{ static_cast<CCharEntity*>(m_PBaseEntity) };
        PChar->m_StatsDebilitation = statDebil;
        PChar->pushPacket<GP_SERV_COMMAND_JOB_INFO>(PChar);
    }
}

/************************************************************************
 *  Function: getStat()
 *  Purpose : Returns a particular stat for an Entity
 *  Example : caster:getStat(xi.mod.INT)
 *  Notes   : weaponSlot param is used only for ATT (optional and defaults to SLOT_MAIN)
 ************************************************************************/

auto CLuaBaseEntity::getStat(uint16 statId, sol::variadic_args va) -> uint16
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    auto*  PEntity = static_cast<CBattleEntity*>(m_PBaseEntity);
    uint16 value   = 0;

    switch (static_cast<xi::Mod>(statId))
    {
        case xi::Mod::STR:
            value = PEntity->STR();
            break;
        case xi::Mod::DEX:
            value = PEntity->DEX();
            break;
        case xi::Mod::VIT:
            value = PEntity->VIT();
            break;
        case xi::Mod::AGI:
            value = PEntity->AGI();
            break;
        case xi::Mod::INT:
            value = PEntity->INT();
            break;
        case xi::Mod::MND:
            value = PEntity->MND();
            break;
        case xi::Mod::CHR:
            value = PEntity->CHR();
            break;
        case xi::Mod::ATT:
        {
            SLOTTYPE weaponSlot = va[0].is<uint32>() ? va[0].as<SLOTTYPE>() : SLOTTYPE::SLOT_MAIN;
            value               = PEntity->ATT(weaponSlot);
        }
        break;
        case xi::Mod::ACC:
        {
            uint8_t attackNumber = va[0].is<uint8>() ? va[0].as<uint8>() : 0;
            value                = PEntity->ACC(attackNumber, 0);
        }
        break;
        case xi::Mod::RATT:
            value = PEntity->RATT();
            break;
        case xi::Mod::RACC:
            value = PEntity->RACC();
            break;
        case xi::Mod::DEF:
            value = PEntity->DEF();
            break;
        case xi::Mod::EVA:
            value = PEntity->EVA();
            break;
        default:
            // We should probably show a warning here
            break;
    }

    return value;
}

/************************************************************************
 *  Function: getACC()
 *  Purpose : Returns the  Accuracy of an Entity
 *  Example : player:getACC()
 *  Notes   : Uses the ACC member of CBattleEntity for calculation
 ************************************************************************/

auto CLuaBaseEntity::getACC(const sol::object& maybeAttackNumber) -> uint16
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    uint8_t attackNumber = maybeAttackNumber.is<uint8_t>() ? maybeAttackNumber.as<uint8_t>() : 0;

    auto* PEntity = static_cast<CBattleEntity*>(m_PBaseEntity);
    return PEntity->ACC(attackNumber, 0); // (attackNumber = 0, offsetAcc = 0)
}

/************************************************************************
 *  Function: getEVA()
 *  Purpose : Returns the Evasion of an Entity
 *  Example : player:getEVA()
 *  Notes   : Uses the EVA member of CBattleEntity for calculation
 ************************************************************************/

auto CLuaBaseEntity::getEVA() -> uint16
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    return static_cast<CBattleEntity*>(m_PBaseEntity)->EVA();
}

/************************************************************************
 *  Function: getRACC()
 *  Purpose : Calculates and returns the Ranged Accuracy of a Weapon euipped in the Ranged slot
 *  Example : player:getRACC()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getRACC() -> int
{
    auto* PEntity = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (!PEntity)
    {
        ShowError("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    return PEntity->RACC(0);
}

/************************************************************************
 *  Function: getRATT()
 *  Purpose : Returns the Ranged Attack value of an equipped Ranged weapon
 *  Example : player:getRATT()
 *  Notes   : Calls the RATT member function of CBattleEntity for calculation
 ************************************************************************/

auto CLuaBaseEntity::getRATT() -> uint16
{
    auto* PEntity = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (!PEntity)
    {
        ShowError("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    return PEntity->RATT(0);
}

/************************************************************************
 *  Function: getILvlMacc()
 *  Purpose : Returns the Magic Accuracy value of an equipped Main Weapon
 *  Example : caster:getILvlMacc()
 *  Notes   : Value of m_iLvlMacc (private member of CItemWeapon)
 ************************************************************************/

auto CLuaBaseEntity::getILvlMacc() -> uint16
{
    auto* PBattle = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (!PBattle)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    if (auto* weapon = dynamic_cast<CItemWeapon*>(PBattle->m_Weapons[SLOT_MAIN]))
    {
        return weapon->getILvlMacc();
    }

    return 0;
}

/************************************************************************
 *  Function: getILvlSkill()
 *  Purpose : Returns the Weapon Skill Bonus value of an equipped Main Weapon
 *  Example : player:getILvlSkill()
 *  Notes   : Value of m_iLvlSkill (private member of CItemWeapon)
 ************************************************************************/

auto CLuaBaseEntity::getILvlSkill() -> uint16
{
    auto* PBattle = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (!PBattle)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    if (auto* weapon = dynamic_cast<CItemWeapon*>(PBattle->m_Weapons[SLOT_MAIN]))
    {
        return weapon->getILvlSkill();
    }

    return 0;
}

/************************************************************************
 *  Function: getILvlParry()
 *  Purpose : Returns the parry skill Bonus value of an equipped Main Weapon
 *  Example : player:getILvlParry()
 *  Notes   : Value of m_iLvlParry (private member of CItemWeapon)
 ************************************************************************/

auto CLuaBaseEntity::getILvlParry() -> uint16
{
    auto* PBattle = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (!PBattle)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    if (auto* weapon = dynamic_cast<CItemWeapon*>(PBattle->m_Weapons[SLOT_MAIN]))
    {
        return weapon->getILvlParry();
    }

    return 0;
}

/************************************************************************
 *  Function: physicalDmgTaken()
 *  Purpose : Returns the value of Physical Damage taken after calculation
 *  Example : dmg = target:physicalDmgTaken(dmg, damageType)
 *  Notes   : Passes argument to PhysicalDmgTaken member of battleutils.
 *            DamageType is optional and defaults to weapon type if not provided.
 ************************************************************************/

auto CLuaBaseEntity::physicalDmgTaken(double damage, sol::variadic_args va) -> int32
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    xi::DamageType damageType = va[0].is<uint32>() ? va[0].as<xi::DamageType>() : xi::DamageType::None;

    return battleutils::PhysicalDmgTaken(static_cast<CBattleEntity*>(m_PBaseEntity), static_cast<int32>(damage), damageType);
}

/************************************************************************
 *  Function: rangedDmgTaken()
 *  Purpose : Returns the value of Ranged Damage taken after calculation
 *  Example : dmg = target:rangedDmgTaken(dmg)
 *  Notes   : Passes argument to RangedDmgTaken member of battleutils
 ************************************************************************/

auto CLuaBaseEntity::rangedDmgTaken(double damage, sol::variadic_args va) -> int32
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    xi::DamageType damageType = va[0].is<uint32>() ? va[0].as<xi::DamageType>() : xi::DamageType::None;

    return battleutils::RangedDmgTaken(static_cast<CBattleEntity*>(m_PBaseEntity), static_cast<int32>(damage), damageType);
}

/************************************************************************
 *  Function: handleAfflatusMiseryDamage()
 *  Purpose : Passes an argument to the HandleAfflatusMiseryDamage member of battleutils
 *  Example : target:handleAfflatusMiseryDamage(dmg)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::handleAfflatusMiseryDamage(double damage)
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return;
    }

    battleutils::HandleAfflatusMiseryDamage(static_cast<CBattleEntity*>(m_PBaseEntity), static_cast<int32>(damage));
}

/************************************************************************
 *  Function: isWeaponTwoHanded()
 *  Purpose : Returns true if the Weapon in the Main Slot is two-handed
 *  Example : if player:isWeaponTwoHanded() then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::isWeaponTwoHanded() -> bool
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return false;
    }

    auto* weapon = dynamic_cast<CItemWeapon*>(static_cast<CBattleEntity*>(m_PBaseEntity)->m_Weapons[SLOT_MAIN]);

    if (weapon == nullptr)
    {
        ShowDebug("lua::getWeaponDmg weapon in main slot is nullptr!");
        return 0;
    }

    return weapon->isTwoHanded();
}

/************************************************************************
 *  Function: getWeaponDmg()
 *  Purpose : Returns the real damage value of a Weapon in the Main slot
 *  Example : local weaponDamage = attacker:getWeaponDmg()
 *  Notes   : Also used in Mob damage calculations
 ************************************************************************/

auto CLuaBaseEntity::getWeaponDmg() -> uint16
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    return static_cast<CBattleEntity*>(m_PBaseEntity)->GetMainWeaponDmg();
}

/************************************************************************
 *  Function: getWeaponDmgRank()
 *  Purpose : Returns the damage rating for the Weapon in the Main slot
 *  Example : attacker:getWeaponDmgRank()
 *  Notes   : Primarily used in fSTR calculation in scripts/globals/weaponskills.lua
 ************************************************************************/

auto CLuaBaseEntity::getWeaponDmgRank() -> uint16
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    return static_cast<CBattleEntity*>(m_PBaseEntity)->GetMainWeaponRank();
}

/************************************************************************
 *  Function: getOffhandDmg()
 *  Purpose : Returns the damage rating for the Weapon in the Offhand slot
 *  Example : if player:getOffhandDmg() > 0 then
 *  Notes   : Mainly used to add an extra TP Hit in Weaponskills
 ************************************************************************/

auto CLuaBaseEntity::getOffhandDmg() -> uint16
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    return static_cast<CBattleEntity*>(m_PBaseEntity)->GetSubWeaponDmg();
}

/************************************************************************
 *  Function: getOffhandDmgRank()
 *  Purpose : Returns the damage rank for the weapon in the Offhand slot
 *  Example : player:getOffhandDmgRank()
 *  Notes   : Not currently being used in any script calculation
 ************************************************************************/

auto CLuaBaseEntity::getOffhandDmgRank() -> uint16
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    return static_cast<CBattleEntity*>(m_PBaseEntity)->GetSubWeaponRank();
}

/************************************************************************
 *  Function: getRangedDmg()
 *  Purpose : Returns the damage rating for the weapon in the Ranged slot
 *  Example : local dmg = (2 * player:getRangedDmg() + player:getAmmoDmg())
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getRangedDmg() -> uint16
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    return static_cast<CBattleEntity*>(m_PBaseEntity)->GetRangedWeaponDmg();
}

/************************************************************************
 *  Function: getRangedDmgRank()
 *  Purpose : Used in determining fSTR caculcation in weaponskills.lua
 *  Example : attacker:getRangedDmgRank()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getRangedDmgRank() -> uint16
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    return static_cast<CBattleEntity*>(m_PBaseEntity)->GetRangedWeaponRank();
}

/************************************************************************
 *  Function: getAmmoDmg()
 *  Purpose : Returns the damage rating for the weapon in Ammo slot
 *  Example : local dmg = (2 * player:getRangedDmg() + player:getAmmoDmg()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getAmmoDmg() -> uint16
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    auto* PBattle = static_cast<CBattleEntity*>(m_PBaseEntity);
    auto* weapon  = dynamic_cast<CItemWeapon*>(PBattle->m_Weapons[SLOT_AMMO]);

    if (weapon == nullptr)
    {
        ShowDebug("lua::getAmmoDmg weapon in ammo slot is nullptr!");
        return 0;
    }

    return weapon->getDamage();
}

/************************************************************************
 *  Function: getWeaponHitCount(false)
 *  Purpose : Gets the number of hits from a weapon
 *  Example : local numMainHandHits = player:getWeaponHitCount(false)
 ************************************************************************/

auto CLuaBaseEntity::getWeaponHitCount(bool offhand) -> uint16
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    if (CCharEntity* PChar = static_cast<CCharEntity*>(m_PBaseEntity))
    {
        CItemWeapon* PMain = dynamic_cast<CItemWeapon*>(PChar->getEquip(SLOT_MAIN));
        CItemWeapon* PSub  = dynamic_cast<CItemWeapon*>(PChar->getEquip(SLOT_SUB));

        if (offhand && PSub)
        {
            return PSub->getHitCount();
        }
        else if (PMain)
        {
            return PMain->getHitCount();
        }
    }

    return 0;
}

/************************************************************************
 *  Function: addDamageFromMultipliers()
 *  Purpose : Adds damage multipliers from relics, etc.
 *  Example : damage = attacker:addDamageFromMultipliers(damage, physicalAttackType, slot, isFirstSwing)
 ************************************************************************/

auto CLuaBaseEntity::addDamageFromMultipliers(uint32 damage, PHYSICAL_ATTACK_TYPE attackType, uint8 weaponSlot, bool allowProc) -> uint32
{
    if (CCharEntity* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        CItemWeapon* PWeapon = dynamic_cast<CItemWeapon*>(PChar->getEquip((SLOTTYPE)weaponSlot));

        return attackutils::CheckForDamageMultiplier(PChar, PWeapon, damage, attackType, weaponSlot, allowProc);
    }

    return damage;
}

/************************************************************************
 *  Function: removeAmmo()
 *  Purpose : Expends one item in the ammo slot (arrow,bullet, etc)
 *  Example : player:removeAmmo()
 *  Notes   : Ammo consumed is calculated in charentity.cpp and passed to battleutils
 *            Defaults to 1 if no argument is given
 ************************************************************************/

void CLuaBaseEntity::removeAmmo(const sol::object& ammoUsed) const
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    battleutils::RemoveAmmo(static_cast<CCharEntity*>(m_PBaseEntity), ammoUsed.is<uint8>() ? ammoUsed.as<uint8>() : 1);
}

/************************************************************************
 *  Function: getWeaponSkillLevel()
 *  Purpose : Returns the player's skill level for the weapon in a slot
 *  Example : caster:getWeaponSkillLevel(xi.slot.RANGED)
 *  Notes   : Mainly used to determine String/Wind level, but can be used for others
 ************************************************************************/

auto CLuaBaseEntity::getWeaponSkillLevel(uint8 slotID) -> uint16
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    if (m_PBaseEntity->objtype == TYPE_PC)
    {
        if (slotID > 3)
        {
            ShowWarning("Invalid slotID (%d) passed to function.", slotID);
            return 0;
        }

        auto* PChar   = static_cast<CCharEntity*>(m_PBaseEntity);
        auto* PWeapon = dynamic_cast<CItemWeapon*>(PChar->m_Weapons[slotID]);

        if ((PWeapon != nullptr) && PWeapon->isType(ITEM_WEAPON))
        {
            return PChar->GetSkill(PWeapon->getSkillType());
        }
    }

    return 0;
}

/************************************************************************
 *  Function: getWeaponDamageType()
 *  Purpose : Returns the primary type of a weapon in a slot
 *  Example : if attacker:getWeaponDamageType(xi.slot.MAIN) == xi.damageType.PIERCING then
 *  Notes   : Used to identify which damage type is the weapon
 ************************************************************************/

auto CLuaBaseEntity::getWeaponDamageType(uint8 slotID) -> uint16
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    if (slotID <= 3)
    {
        auto* PBattle = static_cast<CBattleEntity*>(m_PBaseEntity);
        auto* PWeapon = dynamic_cast<CItemWeapon*>(PBattle->m_Weapons[slotID]);

        if (PWeapon)
        {
            return static_cast<uint16>(PWeapon->getDmgType());
        }
        else
        {
            return 0;
        }
    }

    ShowError("lua::getWeaponDamageType :: Invalid slot specified!");
    return 0;
}

/************************************************************************
 *  Function: getWeaponSkillType()
 *  Purpose : Returns the primary type of a weapon in a slot
 *  Example : if attacker:getWeaponSkillType(xi.slot.MAIN) == xi.skill.HAND_TO_HAND then
 *  Notes   : Used to identify which type of weapon it is (Katana, Sword, etc)
 ************************************************************************/

auto CLuaBaseEntity::getWeaponSkillType(uint8 slotID) -> uint8
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    if (slotID <= 3)
    {
        auto* PBattle = static_cast<CBattleEntity*>(m_PBaseEntity);
        auto* PWeapon = dynamic_cast<CItemWeapon*>(PBattle->m_Weapons[slotID]);

        if (PWeapon)
        {
            return static_cast<uint8>(PWeapon->getSkillType());
        }
        else
        {
            // nothing in offhand or non-weapon (shield/grip)
            return 0;
        }
    }

    ShowError("lua::getWeaponSkillType :: Invalid slot specified!");
    return 0;
}

/************************************************************************
 *  Function: getWeaponSubSkillType()
 *  Purpose : Returns the integer value of the Weapon's Sub Type
 *  Example : if player:getWeaponSubSkillType(xi.slot.RANGED) == 10 then
 *  Notes   : Mainly used to differentiate between ammo and ranged equipment
 ************************************************************************/

auto CLuaBaseEntity::getWeaponSubSkillType(uint8 slotID) -> uint8
{
    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    if (!PChar)
    {
        ShowWarning("Invalid Entity (%s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    if (slotID <= 3)
    {
        auto  slot    = static_cast<SLOTTYPE>(slotID);
        auto* PWeapon = dynamic_cast<CItemWeapon*>(PChar->getEquip(slot));

        if (PWeapon)
        {
            return PWeapon->getSubSkillType();
        }
        else
        {
            return 0;
        }
    }

    ShowError("lua::getWeaponSubskillType :: Invalid slot specified!");
    return 0;
}

/************************************************************************
*  Function: getWSSkillchainProp()
*  Purpose : For the current weaponskill in use, returns the properties of Primary,
             Secondary, and Tertiary skillchains associated with that weaponskill
*  Example : attacker:getWSSkillchainProp()
*  Notes   : Used in determining Obi/Gorget bonuses (scripts/globals/weaponskills.lua)
************************************************************************/

auto CLuaBaseEntity::getWSSkillchainProp() -> std::tuple<uint8, uint8, uint8>
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return { 0, 0, 0 };
    }

    auto* state = dynamic_cast<CWeaponSkillState*>(m_PBaseEntity->PAI->GetCurrentState());

    if (state)
    {
        return {
            state->GetSkill()->getPrimarySkillchain(),
            state->GetSkill()->getSecondarySkillchain(),
            state->GetSkill()->getTertiarySkillchain()
        };
    }

    return { 0, 0, 0 }; // TODO: Verify this condition to make sure failed case is acceptable
}

/************************************************************************
 *  Function: takeWeaponskillDamage()
 *  Purpose : Calls Battle Utils to calculate final weapon skill damage against a foe
 *  Example : defender:takeWeaponskillDamage(attacker, finaldmg, attackType, damageType, slot, primary, tpHitsLanded, (extraHitsLanded * 10) + bonusTP,
 *targetTPMult) Notes   : Global function of same name in weaponskills.lua, calls this member function from within
 ************************************************************************/

auto CLuaBaseEntity::takeWeaponskillDamage(CLuaBaseEntity* attacker, int32 damage, uint8 atkType, xi::DamageType dmgType, uint8 slot, bool primary, float tpMultiplier, uint16 bonusTP, float targetTPMultiplier) -> int32
{
    auto* PBattleDefender = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (!PBattleDefender)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    auto* PBattleAttacker = dynamic_cast<CBattleEntity*>(attacker->m_PBaseEntity);
    if (!PBattleAttacker)
    {
        ShowWarning("Invalid entity type passed as Attacker (%s).", m_PBaseEntity->getName());
        return 0;
    }

    xi::AttackType attackType = static_cast<xi::AttackType>(atkType);

    return battleutils::TakeWeaponskillDamage(PBattleAttacker, PBattleDefender, damage, attackType, dmgType, slot, primary, tpMultiplier, bonusTP, targetTPMultiplier);
}

/************************************************************************
 *  Function: void TakeSpellDamage()
 *  Purpose : Calls Battle Utils to calculate final spell damage against a foe
 *  Example : target:takeSpellDamage(caster, spell, finaldmg, attackType, damageType)
 *  Notes   : Global function of same name in bluemagic.lua, calls this member function from within
 ************************************************************************/

void CLuaBaseEntity::takeSpellDamage(CLuaBaseEntity* caster, CLuaSpell* spell, int32 damage, uint8 atkType, uint8 dmgType)
{
    auto* PBattleDefender = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (!PBattleDefender)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PBattleAttacker = dynamic_cast<CBattleEntity*>(caster->m_PBaseEntity);
    if (!PBattleAttacker)
    {
        ShowWarning("Invalid entity type passed as Attacker (%s).", m_PBaseEntity->getName());
        return;
    }

    auto*          PSpell     = spell->GetSpell();
    xi::AttackType attackType = static_cast<xi::AttackType>(atkType);
    xi::DamageType damageType = static_cast<xi::DamageType>(dmgType);

    battleutils::TakeSpellDamage(PBattleDefender, PBattleAttacker, PSpell, damage, attackType, damageType);
}

/************************************************************************
 *  Function: int32 TakeSwipeLungeDamage()
 *  Purpose : Applies damage to target from Swipe/Lunge
 *  Example : target:takeSwipeLungeDamage(caster, spell, finaldmg, attackType, damageType)
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::takeSwipeLungeDamage(CLuaBaseEntity* caster, int32 damage, uint8 atkType, xi::DamageType dmgType) -> int32
{
    auto* PBattleDefender = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (!PBattleDefender)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    auto* PBattleAttacker = dynamic_cast<CBattleEntity*>(caster->m_PBaseEntity);
    if (!PBattleAttacker)
    {
        ShowWarning("Invalid entity type passed as Attacker (%s).", m_PBaseEntity->getName());
        return 0;
    }

    xi::AttackType attackType = static_cast<xi::AttackType>(atkType);

    return battleutils::TakeSwipeLungeDamage(PBattleDefender, PBattleAttacker, damage, attackType, dmgType);
}

/************************************************************************
 *  Function: checkDamageCap()
 *  Purpose : Checks to see if the mob has a damage cap value
 *  Example : target:checkDamageCap(damage)
 *  Notes   : This is used for mobs like Suttung that have a damage cap
 ************************************************************************/

auto CLuaBaseEntity::checkDamageCap(int32 damage) -> int32
{
    if (auto* PBattle = dynamic_cast<CBattleEntity*>(m_PBaseEntity))
    {
        return battleutils::CheckAndApplyDamageCap(damage, PBattle);
    }

    ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
    return 0;
}

auto CLuaBaseEntity::handleSevereDamage(int32 damage, bool isPhysical) -> int32
{
    if (auto* PBattle = dynamic_cast<CBattleEntity*>(m_PBaseEntity))
    {
        return battleutils::HandleSevereDamage(PBattle, damage, isPhysical);
    }

    ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
    return 0;
}

/************************************************************************
 *  Function: spawnPet()
 *  Purpose : Spawns a pet if a few correct conditions are met
 *  Example : caster:spawnPet(xi.petId.CARBUNCLE)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::spawnPet(const sol::object& arg0)
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("CLuaBaseEntity::spawnPet() - NPC calling function.");
        return;
    }

    if (m_PBaseEntity->objtype == TYPE_PC)
    {
        auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
        if ((arg0 != sol::lua_nil) && arg0.is<int>())
        {
            uint32 petId = arg0.as<uint32>();
            if (petId == PETID_HARLEQUINFRAME)
            {
                petId = static_cast<uint32>(PETID_HARLEQUINFRAME) + static_cast<uint32>(PChar->getAutomatonFrame()) - 0x20;
            }

            // Note: arg1 of SpawnPet below was arg0 and not petId
            petutils::SpawnPet(static_cast<CBattleEntity*>(m_PBaseEntity), petId, false);
        }
        else
        {
            ShowError("CLuaBaseEntity::spawnPet : PetID is nullptr");
        }
    }
    else if (m_PBaseEntity->objtype == TYPE_MOB)
    {
        auto* PMob = static_cast<CMobEntity*>(m_PBaseEntity);

        if (PMob->PPet == nullptr)
        {
            ShowError("lua_baseentity::spawnPet PMob (%d) trying to spawn pet but its nullptr", PMob->id);
            return;
        }

        CMobEntity* PPet = static_cast<CMobEntity*>(PMob->PPet);

        // if a number is given its an avatar or elemental spawn
        if ((arg0 != sol::lua_nil) && arg0.is<int>())
        {
            petutils::SpawnMobPet(PMob, arg0.as<uint32>());
        }

        // always spawn on master
        PPet->m_SpawnPoint = nearPosition(PMob->loc.p, 2.2f, static_cast<float>(M_PI));

        // setup AI
        PPet->Spawn();
    }
}

/************************************************************************
 *  Function: setPetStats()
 *  Purpose : Applies the chosen spirit's model, jobs, spells and stats without changing the pet's name
 *  Example : mob:setPetStats(xi.petId.ICE_SPIRIT)
 *  Notes   : Called from the pet's onMobSpawn
 ************************************************************************/

void CLuaBaseEntity::setPetStats(uint8 petId)
{
    auto* PMob = dynamic_cast<CMobEntity*>(m_PBaseEntity);
    if (!PMob || !PMob->PMaster || PMob->PMaster->PPet != PMob || petId > PETID_DARKSPIRIT)
    {
        ShowError("setPetStats: expected a linked mob pet and a spirit ID.");
        return;
    }

    petutils::SpawnMobPet(PMob->PMaster, petId, true);
    PMob->TraitList.clear();
    mobutils::CalculateMobStats(PMob);
    mobutils::GetAvailableSpells(PMob);
}

/************************************************************************
 *  Function: spawnTrust()
 *  Purpose : Spawns a Trust if a few correct conditions are met
 *  Example : caster:spawnTrust(spell:getID())
 ************************************************************************/

auto CLuaBaseEntity::spawnTrust(uint16 trustId) -> CBaseEntity*
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return nullptr;
    }

    return trustutils::SpawnTrust(static_cast<CCharEntity*>(m_PBaseEntity), trustId);
}

/************************************************************************
 *  Function: clearTrusts()
 *  Purpose :
 *  Example : caster:clearTrusts()
 ************************************************************************/

void CLuaBaseEntity::clearTrusts()
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    static_cast<CCharEntity*>(m_PBaseEntity)->ClearTrusts();
}

/************************************************************************
 *  Function: getTrustID()
 *  Purpose :
 *  Example : trust:getTrustID()
 ************************************************************************/

auto CLuaBaseEntity::getTrustID() -> uint32
{
    if (m_PBaseEntity->objtype != TYPE_TRUST)
    {
        ShowWarning("Invalid Entity calling function (%s).", m_PBaseEntity->getName());
        return 0;
    }

    return static_cast<CTrustEntity*>(m_PBaseEntity)->trustID();
}

/************************************************************************
 *  Function: trustPartyMessage()
 *  Purpose :
 *  Example : mob:trustPartyMessage(message_id)
 ************************************************************************/

void CLuaBaseEntity::trustPartyMessage(uint32 message_id) const
{
    if (m_PBaseEntity->objtype != TYPE_TRUST)
    {
        ShowWarning("Invalid Entity calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PTrust = static_cast<CTrustEntity*>(m_PBaseEntity);
    if (auto* PMaster = dynamic_cast<CCharEntity*>(PTrust->PMaster))
    {
        // clang-format off
        PMaster->ForParty([&](CBattleEntity* PMember)
        {
            auto* PCharMember = static_cast<CCharEntity*>(PMember);
            PCharMember->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE2>(PTrust, PMember, message_id, 0, xi::MsgBasic::TrustPartyMessage);
        });
        // clang-format on
    }
}

/************************************************************************
 *  Function: addGambit(targetSelector, conditionsTable, actionsTable, retry)
 *  conditionsTable: { condition, arg1 }
 *  actionsTable: { reactionType, selector, selectorArg }
 *  Purpose  : Adds a behavior to the gambit system with an arbitrary number of predicates and reactions
 *  Examples : trust:addGambit(ai.t.CASTER, {
 *                  { ai.c.NOT_STATUS, xi.effect.REFRESH },
 *                  { ai.c.NOT_STATUS, xi.effect.SUBLIMATION_ACTIVATED },
 *            }, { ai.r.MA, ai.s.HIGHEST, xi.magic.spellFamily.REFRESH })
 *            trust:addGambit(ai.t.SELF, { ai.c.NOT_STATUS, xi.effect.HASTE }, { ai.r.MA, ai.s.HIGHEST, xi.magic.spellFamily.HASTE })
 *            trust:addGambit(ai.t.TARGET, { ai.c.NOT_STATUS, xi.effect.FLASH }, {
 *                  { ai.r.JA, ai.s.SPECIFIC, xi.ja.DIVINE_EMBLEM },
 *                  { ai.r.MA, ai.s.SPECIFIC, xi.magic.spellFamily.FLASH } })
 *  Notes   : Adds a behavior to the gambit system
 ************************************************************************/

auto CLuaBaseEntity::addGambit(uint16 targ, const sol::table& predicates, const sol::table& reactions, const sol::object& retry) -> std::string
{
    const auto* PTrust = dynamic_cast<CTrustEntity*>(m_PBaseEntity);
    if (!PTrust)
    {
        ShowWarning("Invalid Entity calling function (%s).", m_PBaseEntity->getName());
        return {};
    }

    using namespace gambits;
    Gambit_t g;

    const auto targetSelector = static_cast<G_TARGET>(targ);

    auto extractPredicates = [](const sol::table& conditionsTable) -> std::vector<PredicateGroup_t>
    {
        std::vector<PredicateGroup_t> predicateGroups;

        if (conditionsTable.get_type() == sol::type::table)
        {
            // Check if we're dealing with a table of conditions
            // { { condition, arg1 }, { condition, arg1 } }
            if (conditionsTable.get<sol::optional<sol::table>>(1))
            {
                // Iterate over each table in the main table
                for (const auto& conditionEntry : conditionsTable)
                {
                    std::vector<Predicate_t> wrappedPredicates;
                    G_LOGIC                  logic = G_LOGIC::AND; // Predicates are AND by default, all must be true

                    auto conditionTable = conditionEntry.second.as<sol::table>();
                    // Check if we're dealing with conditions wrapped in a logic operator
                    // { ai.l.OR({ condition, arg1 }, { condition, arg1 }) }
                    //
                    // The logic function will wrap the conditions in a table
                    // { logic = ai.l.OR, conditions = { { condition, arg1 }, { condition, arg1 } } }
                    if (conditionTable["logic"].valid())
                    {
                        logic                 = static_cast<G_LOGIC>(conditionTable.get<uint16>("logic"));
                        auto nestedPredicates = conditionTable.get<sol::table>("conditions");
                        for (const auto& predicateDefinitionPair : nestedPredicates)
                        {
                            const sol::table& predicateTable = predicateDefinitionPair.second.as<sol::table>();
                            auto              predicateType  = static_cast<G_CONDITION>(predicateTable.get<uint16>(1));
                            auto              predicateArg   = predicateTable.get<uint32>(2);
                            wrappedPredicates.emplace_back(predicateType, predicateArg);
                        }
                        predicateGroups.emplace_back(logic, wrappedPredicates);
                    }
                    else
                    {
                        // Else we're dealing with unwrapped predicates, assumed to be AND together:
                        // { { condition, arg1 }, { condition, arg1 } }
                        auto predicateType = static_cast<G_CONDITION>(conditionTable.get<uint16>(1));
                        auto predicateArg  = conditionTable.get<uint32>(2);
                        wrappedPredicates.emplace_back(predicateType, predicateArg);
                    }
                    predicateGroups.emplace_back(logic, wrappedPredicates);
                }
            }
            else if (conditionsTable.size() == 2)
            {
                // Single predicate
                // { condition, arg1 }
                auto condition     = static_cast<G_CONDITION>(conditionsTable.get<uint16>(1));
                auto condition_arg = conditionsTable.get<uint32>(2);
                predicateGroups.emplace_back(G_LOGIC::AND, std::vector<Predicate_t>{ { condition, condition_arg } });
            }
        }
        return predicateGroups;
    };

    auto extractReactions = [](const sol::table& reactionsTable) -> std::vector<Action_t>
    {
        std::vector<Action_t> actions;

        if (reactionsTable.get_type() == sol::type::table)
        {
            // Process table of reactions
            // { { reactionType, selector, selectorArg }, { reactionType, selector, selectorArg } }
            if (reactionsTable.get<sol::optional<sol::table>>(1))
            {
                for (const auto& reactionDefinitionPair : reactionsTable)
                {
                    auto reactionTable       = reactionDefinitionPair.second.as<sol::table>();
                    auto reactionType        = static_cast<G_REACTION>(reactionTable.get<uint16>(1));
                    auto reactionSelector    = static_cast<G_SELECT>(reactionTable.get<uint16>(2));
                    auto reactionSelectorArg = reactionTable.get<uint32>(3);
                    actions.emplace_back(reactionType, reactionSelector, reactionSelectorArg);
                }
            }
            else if (reactionsTable.size() == 3)
            {
                // Single reaction
                // { reactionType, selector, selectorArg }
                auto reactionType        = static_cast<G_REACTION>(reactionsTable.get<uint16>(1));
                auto reactionSelector    = static_cast<G_SELECT>(reactionsTable.get<uint16>(2));
                auto reactionSelectorArg = reactionsTable.get<uint32>(3);
                actions.emplace_back(reactionType, reactionSelector, reactionSelectorArg);
            }
        }
        return actions;
    };

    g.predicate_groups = extractPredicates(predicates);
    g.actions          = extractReactions(reactions);

    // Optional
    const uint16 retryDelay = (retry != sol::lua_nil) ? retry.as<uint16>() : 0;
    const auto*  controller = static_cast<CTrustController*>(PTrust->PAI->GetController());

    g.retry_delay     = retryDelay;
    g.target_selector = targetSelector;
    g.identifier      = controller->m_GambitsContainer->NewGambitIdentifier(g);

    return controller->m_GambitsContainer->AddGambit(g);
}

/************************************************************************
 *  Function: removeGambit()
 *  Purpose :
 *  Example : trust:removeGambit(id)
 *  Notes   : Removes a behavior from the gambit system, using the id returned
 *          : from addGambit
 ************************************************************************/

void CLuaBaseEntity::removeGambit(const std::string& id)
{
    const auto* PTrust = dynamic_cast<CTrustEntity*>(m_PBaseEntity);
    if (!PTrust)
    {
        ShowWarning("Invalid Entity calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* controller = static_cast<CTrustController*>(PTrust->PAI->GetController());

    controller->m_GambitsContainer->RemoveGambit(id);
}

/************************************************************************
 *  Function: removeAllGambits()
 *  Purpose :
 *  Example : trust:removeAllGambits()
 *  Notes   : Removes all gambits from a trust.
 ************************************************************************/

void CLuaBaseEntity::removeAllGambits()
{
    const auto* PTrust = dynamic_cast<CTrustEntity*>(m_PBaseEntity);
    if (!PTrust)
    {
        ShowWarning("Invalid Entity calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* controller = static_cast<CTrustController*>(PTrust->PAI->GetController());

    controller->m_GambitsContainer->RemoveAllGambits();
}

/************************************************************************
 *  Function: setTrustTPSkillSettings(trigger, select, value)
 *  Purpose :
 *  Example : mob:setTrustTPSkillSettings(ai.tp.CLOSER_UNTIL_TP, ai.s.HIGHEST, 1500)
 *  Notes   : value is optional TP Value
 ************************************************************************/

void CLuaBaseEntity::setTrustTPSkillSettings(uint16 trigger, uint16 select, const sol::object& value)
{
    if (m_PBaseEntity->objtype != TYPE_TRUST)
    {
        ShowWarning("Invalid Entity calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    using namespace gambits;

    // Optional
    uint16 tp_value = (value != sol::lua_nil) ? value.as<uint16>() : 0;

    auto* trust      = static_cast<CTrustEntity*>(m_PBaseEntity);
    auto* controller = static_cast<CTrustController*>(trust->PAI->GetController());

    controller->m_GambitsContainer->tp_trigger = static_cast<G_TP_TRIGGER>(trigger);
    controller->m_GambitsContainer->tp_select  = static_cast<G_SELECT>(select);
    controller->m_GambitsContainer->tp_value   = tp_value;
}

/************************************************************************
 *  Function: despawnPet()
 *  Purpose : Despawns a Pet Entity
 *  Example : target:despawnPet()
 *  Notes   : Upon death or dismissal or similar
 ************************************************************************/

void CLuaBaseEntity::despawnPet()
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return;
    }

    auto* PBattle = static_cast<CBattleEntity*>(m_PBaseEntity);

    if (PBattle->PPet != nullptr)
    {
        petutils::DespawnPet(PBattle);
    }
}

/************************************************************************
 *  Function: setJugRemainingTime()
 *  Purpose : Sets remaining jug pet duration
 *  Example : pet:setJugRemainingTime(300)
 ************************************************************************/

void CLuaBaseEntity::setJugRemainingTime(uint32 remainingSeconds)
{
    auto* PPetEntity = dynamic_cast<CPetEntity*>(m_PBaseEntity);

    if (!PPetEntity || PPetEntity->getPetType() != PET_TYPE::JUG_PET)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return;
    }

    auto previousJugLifetime = timer::now() - PPetEntity->getJugSpawnTime();

    PPetEntity->setJugDuration(previousJugLifetime + std::chrono::seconds(remainingSeconds));
}

/************************************************************************
 *  Function: hasPet()
 *  Purpose : Returns true if an entity has a pet spawned
 *  Example : if target:hasPet() then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::hasPet() -> bool
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return false;
    }

    auto* PTarget = static_cast<CBattleEntity*>(m_PBaseEntity);

    return PTarget->PPet != nullptr && PTarget->PPet->status != xi::Status::Disappear;
}

/************************************************************************
 *  Function: hasJugPet()
 *  Purpose : Returns true if player has a jug pet
 *  Example : if player:hasJugPet() then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::hasJugPet() -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid Entity (%s) calling function.", m_PBaseEntity->getName());
        return false;
    }

    auto* PBattle = static_cast<CBattleEntity*>(m_PBaseEntity);

    if (auto* PPet = dynamic_cast<CPetEntity*>(PBattle->PPet); PPet && PPet->status != xi::Status::Disappear)
    {
        return PPet->getPetType() == PET_TYPE::JUG_PET;
    }

    return false;
}

/************************************************************************
 *  Function: getPet()
 *  Purpose : Returns the Entity Object of a Pet-type entity
 *  Example : local pet = getPet()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getPet() -> CBaseEntity*
{
    auto* PBattle = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (!PBattle)
    {
        ShowWarning("Invalid Entity (%s) calling function.", m_PBaseEntity->getName());
        return nullptr;
    }

    return PBattle->PPet;
}

/************************************************************************
 *  Function: getPetID()
 *  Purpose : Returns the Pet ID of an entity
 *  Example : local PetID = pet:getPetID()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getPetID() -> uint32
{
    if (m_PBaseEntity->objtype == TYPE_PET)
    {
        return static_cast<CPetEntity*>(m_PBaseEntity)->petID();
    }

    return 0;
}

/************************************************************************
 *  Function: isAutomaton()
 *  Purpose : Returns true if entity is an automaton
 *  Example : local isAutomaton = pet:isAutomaton()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::isAutomaton() -> bool
{
    if (m_PBaseEntity->objtype == TYPE_PET)
    {
        uint32 petID = static_cast<CPetEntity*>(m_PBaseEntity)->petID();
        if (petID >= PETID_HARLEQUINFRAME && petID <= PETID_STORMWAKERFRAME)
        {
            return true;
        }
    }

    return false;
}

/************************************************************************
 *  Function: isAvatar()
 *  Purpose : Returns true if entity is an avatar
 *  Example : local isAvatar = pet:isAvatar()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::isAvatar() -> bool
{
    if (m_PBaseEntity->objtype == TYPE_PET)
    {
        uint32 petID = static_cast<CPetEntity*>(m_PBaseEntity)->petID();
        if ((petID >= PETID_CARBUNCLE && petID <= PETID_CAIT_SITH) || petID == PETID_SIREN)
        {
            return true;
        }
    }

    return false;
}

/************************************************************************
 *  Function: isJugPet()
 *  Purpose : Returns true if entity is a BST jug pet.
 *  Example : local isJugPet = pet:isJugPet()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::isJugPet() -> bool
{
    if (m_PBaseEntity->objtype == TYPE_PET)
    {
        uint32 petID = static_cast<CPetEntity*>(m_PBaseEntity)->petID();
        if ((petID >= PETID_SHEEP_FAMILIAR && petID <= PETID_TURBID_TOLOI) ||
            (petID >= PETID_SWEET_CAROLINE && petID <= PETID_ENERGIZED_SEFINA))
        {
            return true;
        }
    }

    return false;
}

/************************************************************************
 *  Function: getPetElement()
 *  Purpose : Returns the elemental affinity of a pet entity
 *  Example : pet:getPetElement()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getPetElement() -> uint8
{
    auto* PBattle = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (!PBattle)
    {
        ShowWarning("Invalid Entity (%s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    if (PBattle->PPet)
    {
        return static_cast<CPetEntity*>(PBattle->PPet)->m_Element;
    }

    return 0;
}

/************************************************************************
 *  Function: setPet()
 *  Purpose : Sets Pet outside of DB interaction
 *  Example : mob:setPet(mobObject)
 ************************************************************************/

void CLuaBaseEntity::setPet(const sol::object& petObj)
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        return;
    }

    CBattleEntity*  PTarget        = static_cast<CBattleEntity*>(m_PBaseEntity);
    CLuaBaseEntity* PLuaBaseEntity = petObj.is<CLuaBaseEntity*>() ? petObj.as<CLuaBaseEntity*>() : nullptr;

    if (PLuaBaseEntity == nullptr)
    {
        if (PTarget->PPet)
        {
            PTarget->PPet->PMaster = nullptr;
            PTarget->PPet          = nullptr;
        }
        return;
    }

    CBattleEntity* pet = dynamic_cast<CBattleEntity*>(PLuaBaseEntity->GetBaseEntity());
    if (pet)
    {
        PTarget->PPet = pet;
        pet->PMaster  = PTarget;
    }

    return;
}

// Returns the minimum level of the pet, such as level 23 for Courier Carrie or 0 if non applicable.
auto CLuaBaseEntity::getMinimumPetLevel() -> uint8
{
    CPetEntity* PPet = dynamic_cast<CPetEntity*>(m_PBaseEntity);

    if (PPet)
    {
        Pet_t* petInfo = petutils::GetPetInfo(PPet->petID());
        if (petInfo)
        {
            return petInfo->minLevel;
        }
    }
    else
    {
        ShowWarning("Non-CPetEntity called this function");
    }

    return 0;
}

/************************************************************************
 *  Function: getMaster()
 *  Purpose : Returns the Entity object for a pet's master
 *  Example : local master = pet:petMaster()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getMaster() -> CBaseEntity*
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return nullptr;
    }

    auto* PBattle = static_cast<CBattleEntity*>(m_PBaseEntity);

    if (PBattle->PMaster != nullptr)
    {
        CBaseEntity* PMaster = PBattle->PMaster;
        return PMaster;
    }

    return nullptr;
}

/************************************************************************
 *  Function: getPetName()
 *  Purpose : Returns the string name of a pet (empty string if not a pet)
 *  Example : local hairball = pet:getPetName()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getPetName() -> std::string
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return {};
    }

    auto* PBattle = static_cast<CBattleEntity*>(m_PBaseEntity);

    if (PBattle->PPet)
    {
        return PBattle->PPet->name;
    }

    ShowWarning("PPet does not exist.");
    return {}; // Check this!
}

/************************************************************************
 *  Function: setPetName()
 *  Purpose : Passes a string to name a new pet
 *  Example : player:setPetName(xi.petType.WYVERN, xi.petName.ROVER)
 *  Notes   : Updates char_pet.sql
 ************************************************************************/

void CLuaBaseEntity::setPetName(uint8 pType, uint16 value, const sol::object& arg2)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    PET_TYPE petType = static_cast<PET_TYPE>(pType);

    if (arg2 == sol::lua_nil)
    {
        if (petType == PET_TYPE::WYVERN)
        {
            db::preparedStmt("INSERT INTO char_pet SET charid = ?, wyvernid = ? ON DUPLICATE KEY UPDATE wyvernid = ?", m_PBaseEntity->id, value, value);
        }
        else if (petType == PET_TYPE::AUTOMATON)
        {
            db::preparedStmt("INSERT INTO char_pet SET charid = ?, automatonid = ? ON DUPLICATE KEY UPDATE automatonid = ?", m_PBaseEntity->id, value, value);
            puppetutils::LoadAutomaton(static_cast<CCharEntity*>(m_PBaseEntity));
        }
    }
    else if (arg2.is<int>())
    {
        if (petType == PET_TYPE::CHOCOBO)
        {
            uint32 chocoboname1 = value & 0x0000FFFF;
            uint32 chocoboname2 = arg2.as<uint32>() << 16;

            uint32 nameValue = chocoboname1 + chocoboname2;

            db::preparedStmt("INSERT INTO char_pet SET charid = ?, chocoboid = ? ON DUPLICATE KEY UPDATE chocoboid = ?", m_PBaseEntity->id, nameValue, nameValue);
        }
    }
}

namespace
{

// An upsert, like setPetName, so a missing char_pet row cannot drop the write.
void saveChocoboUserData(CCharEntity* PChar)
{
    const auto rset = db::preparedStmt("INSERT INTO char_pet SET charid = ?, chocobo_user_data = ? "
                                       "ON DUPLICATE KEY UPDATE chocobo_user_data = VALUES(chocobo_user_data)",
                                       PChar->id,
                                       PChar->m_chocoboUserData);
    if (!rset)
    {
        ShowErrorFmt("Failed to save chocobo user data ({})", PChar->getName());
    }
}

} // namespace

/************************************************************************
 *  Function: registerChocobo()
 *  Purpose : Registers a raised chocobo as the player's personal chocobo
 *  Example : player:registerChocobo({ color = 1, largeBeak = true, speed = 90, minutes = 40 })
 *  Notes   : Values beyond a field's width are clamped. Stats left out are stored as 0.
 ************************************************************************/

void CLuaBaseEntity::registerChocobo(const sol::table& chocobo) const
{
    if (auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        auto newChocobo = ChocoboCustomProperties{};

        newChocobo.largeBeak   = chocobo.get_or("largeBeak", false);
        newChocobo.fullTail    = chocobo.get_or("fullTail", false);
        newChocobo.largeTalons = chocobo.get_or("largeTalons", false);
        newChocobo.color       = std::min<uint32>(chocobo.get_or<uint32>("color", 0), 4);
        newChocobo.speed       = std::min<uint32>(chocobo.get_or<uint32>("speed", 0), 0x7F);
        newChocobo.minutes     = std::min<uint32>(chocobo.get_or<uint32>("minutes", 0), 0x3F);

        const auto byteField = [&](const char* key) -> uint8
        {
            return static_cast<uint8>(std::min<uint32>(chocobo.get_or<uint32>(key, 0), 0xFF));
        };

        auto& userData                 = PChar->m_chocoboUserData;
        userData.fieldChocobo          = newChocobo.properties;
        userData.registeredAbility1    = byteField("ability1");
        userData.registeredAbility2    = byteField("ability2");
        userData.registeredStrength    = byteField("strength");
        userData.registeredEndurance   = byteField("endurance");
        userData.registeredDiscernment = byteField("discernment");
        userData.registeredReceptivity = byteField("receptivity");
        userData.registeredWeather     = byteField("weather");
        userData.silksSpeedBonus       = byteField("silksSpeedBonus");

        PChar->m_mountId = xi::Mount::Chocobo;
        saveChocoboUserData(PChar);
        return;
    }

    ShowWarning("CLuaBaseEntity::registerChocobo() - Entity is null, or not PC.");
}

/************************************************************************
 *  Function: getFieldChocobo()
 *  Purpose : Returns the registered chocobo's appearance, speed and minutes
 *  Example : local chocobo = player:getFieldChocobo()
 *  Notes   : Returns nil when no chocobo is registered
 ************************************************************************/

auto CLuaBaseEntity::getFieldChocobo() const -> sol::object
{
    const auto* PChar = dynamic_cast<const CCharEntity*>(m_PBaseEntity);
    if (!PChar)
    {
        ShowWarning("CLuaBaseEntity::getFieldChocobo() - Entity is null, or not PC.");
        return sol::lua_nil;
    }

    if (!PChar->m_chocoboUserData.fieldChocobo)
    {
        return sol::lua_nil;
    }

    const auto chocobo = ChocoboCustomProperties{ .properties = PChar->m_chocoboUserData.fieldChocobo };

    auto table           = lua.create_table();
    table["color"]       = static_cast<uint8>(chocobo.color);
    table["largeBeak"]   = static_cast<bool>(chocobo.largeBeak);
    table["fullTail"]    = static_cast<bool>(chocobo.fullTail);
    table["largeTalons"] = static_cast<bool>(chocobo.largeTalons);
    table["speed"]       = static_cast<uint8>(chocobo.speed);
    table["minutes"]     = static_cast<uint8>(chocobo.minutes);
    table["properties"]  = PChar->m_chocoboUserData.fieldChocobo;

    return table;
}

/************************************************************************
 *  Function: getChocoboUserData()
 *  Purpose : Returns the chocobo raising state that outlives any one chocobo
 *  Example : local raised = player:getChocoboUserData().chocobosRaised
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getChocoboUserData() const -> sol::object
{
    const auto* PChar = dynamic_cast<const CCharEntity*>(m_PBaseEntity);
    if (!PChar)
    {
        ShowWarning("CLuaBaseEntity::getChocoboUserData() - Entity is null, or not PC.");
        return sol::lua_nil;
    }

    const auto& data = PChar->m_chocoboUserData;

    auto table                     = lua.create_table();
    table["flags"]                 = data.flags;
    table["chocobosRaised"]        = data.chocobosRaised;
    table["registeredAbility1"]    = data.registeredAbility1;
    table["registeredAbility2"]    = data.registeredAbility2;
    table["registeredStrength"]    = data.registeredStrength;
    table["registeredEndurance"]   = data.registeredEndurance;
    table["registeredDiscernment"] = data.registeredDiscernment;
    table["registeredReceptivity"] = data.registeredReceptivity;
    table["registeredWeather"]     = data.registeredWeather;
    table["silksSpeedBonus"]       = data.silksSpeedBonus;

    return table;
}

/************************************************************************
 *  Function: setChocoboUserData()
 *  Purpose : Sets the chocobo raising flags and the count of chocobos raised
 *  Example : player:setChocoboUserData({ flags = flags })
 *  Notes   : registerChocobo writes the registered chocobo. Fields left out keep their values.
 ************************************************************************/

void CLuaBaseEntity::setChocoboUserData(const sol::table& data) const
{
    auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity);
    if (!PChar)
    {
        ShowWarning("CLuaBaseEntity::setChocoboUserData() - Entity is null, or not PC.");
        return;
    }

    auto& userData = PChar->m_chocoboUserData;

    userData.flags          = data.get_or<uint32>("flags", userData.flags);
    userData.chocobosRaised = static_cast<uint16>(std::min<uint32>(data.get_or<uint32>("chocobosRaised", userData.chocobosRaised), 0xFFFF));

    saveChocoboUserData(PChar);
}

/************************************************************************
 *  Function: petAttack()
 *  Purpose : Engages a pet with a target
 *  Example : pet:petAttack(target)
 *  Notes   : Sic
 ************************************************************************/

void CLuaBaseEntity::petAttack(CLuaBaseEntity* PEntity)
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return;
    }

    if (static_cast<CBattleEntity*>(m_PBaseEntity)->PPet != nullptr)
    {
        petutils::AttackTarget(static_cast<CBattleEntity*>(m_PBaseEntity), static_cast<CBattleEntity*>(PEntity->GetBaseEntity()));
    }
}

/************************************************************************
 *  Function: petAbility()
 *  Purpose : Manually inserts the use of a pet ability into the queue
 *  Example : pet:petAbility(ABILITY)
 *  Notes   : If I had to guess, it's not coded
 ************************************************************************/

void CLuaBaseEntity::petAbility(uint16 abilityID)
{
    ShowWarning("CLuaBaseEntity::petAbility() - Non-implemented function called with parameter %d", abilityID);
}

/************************************************************************
 *  Function: petRetreat()
 *  Purpose : Disengages a pet from battle, returns to master
 *  Example : player:petRetreat()
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::petRetreat()
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return;
    }

    auto* PBattle = static_cast<CBattleEntity*>(m_PBaseEntity);

    if (PBattle->PPet != nullptr)
    {
        petutils::RetreatToMaster(PBattle);
    }
}

/************************************************************************
 *  Function: extendCharm()
 *  Purpose : Increases the charm duration of the entity by a random number of seconds
 *  Example : player:getPet():extendCharm(15, 30)
 *  Notes   : Set min and max to the same value to remove rng
 ************************************************************************/

void CLuaBaseEntity::extendCharm(uint16 minSeconds, uint16 maxSeconds)
{
    auto* PBattle = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (!PBattle)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return;
    }

    petutils::ExtendCharm(PBattle, minSeconds, maxSeconds);
}

/************************************************************************
 *  Function: addPetMod()
 *  Purpose : Adds a specified mod and power to a pet
 *  Example : target:addPetMod(xi.mod.HP, 20)
 *  Notes   : Adds on top of existing values?
 ************************************************************************/

void CLuaBaseEntity::addPetMod(uint16 modID, int16 amount)
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return;
    }

    static_cast<CBattleEntity*>(m_PBaseEntity)->addPetModifier(static_cast<xi::Mod>(modID), PetModType::All, amount);
}

/************************************************************************
 *  Function: setPetMod()
 *  Purpose : Sets a specified mod and power for a pet
 *  Example : target:setPetMod(xi.mod.HP, 20)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::setPetMod(uint16 modID, int16 amount)
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return;
    }

    static_cast<CBattleEntity*>(m_PBaseEntity)->setPetModifier(static_cast<xi::Mod>(modID), PetModType::All, amount);
}

/************************************************************************
 *  Function: delPetMod()
 *  Purpose : Removes a specified mod and power from a pet
 *  Example : target:delPetMod(xi.mod.HP, 20)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::delPetMod(uint16 modID, int16 amount)
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return;
    }

    static_cast<CBattleEntity*>(m_PBaseEntity)->delPetModifier(static_cast<xi::Mod>(modID), PetModType::All, amount);
}

/************************************************************************
 *  Function: hasAttachment()
 *  Purpose : Returns true if PC has attachment
 *  Example : if player:hasAttachment() then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::hasAttachment(const uint16 itemID) const -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    const CItem* PItem = xi::items::lookup(itemID);
    if (PItem)
    {
        return puppetutils::HasAttachment(static_cast<CCharEntity*>(m_PBaseEntity), PItem);
    }

    return false;
}

/************************************************************************
 *  Function: hasAttachmentSet()
 *  Purpose : Returns true if automaton has attachment set (in current use)
 *  Example : if player:hasAttachmentSet() then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::hasAttachmentSet(const uint16 itemID) const -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PET)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    if (static_cast<CPetEntity*>(m_PBaseEntity)->getPetType() == PET_TYPE::AUTOMATON)
    {
        return static_cast<CAutomatonEntity*>(m_PBaseEntity)->hasAttachment(itemID - 0x2100);
    }

    return false;
}

/************************************************************************
 *  Function: getAutomatonName()
 *  Purpose : Returns the string name of the player's automaton
 *  Example : local name = player:getAutomatonName()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getAutomatonName() const -> std::string
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return {};
    }

    const auto rset = db::preparedStmt("SELECT name FROM "
                                       "char_pet LEFT JOIN pet_name ON automatonid = id "
                                       "WHERE charid = ? LIMIT 1",
                                       m_PBaseEntity->id);

    if (rset && rset->rowsCount() && rset->next())
    {
        return rset->get<std::string>("name");
    }

    return "";
}

/************************************************************************
 *  Function: getAutomatonFrame()
 *  Purpose : Returns the integer value of frame being used for automation
 *  Example : local frame = player:getAutomatonFrame()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getAutomatonFrame() const -> Maybe<xi::AutomatonFrame>
{
    if (m_PBaseEntity->objtype == TYPE_PC)
    {
        auto frame = static_cast<CCharEntity*>(m_PBaseEntity)->getAutomatonFrame();
        if (frame >= xi::AutomatonFrame::Harlequin && frame <= xi::AutomatonFrame::Stormwaker)
        {
            return frame;
        }

        return std::nullopt;
    }

    if (m_PBaseEntity->objtype == TYPE_PET && static_cast<CPetEntity*>(m_PBaseEntity)->getPetType() == PET_TYPE::AUTOMATON)
    {
        return static_cast<CAutomatonEntity*>(m_PBaseEntity)->frame();
    }

    ShowWarning("CLuaBaseEntity::getAutomatonFrame() - Entity is not a PC or an Automaton.");
    return std::nullopt;
}

/************************************************************************
 *  Function: setAutomatonFrame(frameItemID)
 *  Purpose : Sets the provided frame on the automaton
 *  Example : player:setAutomatonFrame(xi.automaton.frame.VALOREDGE)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::setAutomatonFrame(const xi::AutomatonFrame frame) const
{
    auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity);

    if (PChar == nullptr)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    puppetutils::setFrame(PChar, frame);
    charutils::SendExtendedJobPackets(PChar);
    puppetutils::SaveAutomaton(PChar);
}

/************************************************************************
 *  Function: getAutomatonHead()
 *  Purpose : Returns the integer value of the (active?) automation head
 *  Example : local head = player:getAutomatonHead()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getAutomatonHead() const -> Maybe<xi::AutomatonHead>
{
    if (m_PBaseEntity->objtype == TYPE_PC)
    {
        auto head = static_cast<CCharEntity*>(m_PBaseEntity)->getAutomatonHead();
        if (head >= xi::AutomatonHead::Harlequin && head <= xi::AutomatonHead::Spiritreaver)
        {
            return head;
        }

        return std::nullopt;
    }

    if (m_PBaseEntity->objtype == TYPE_PET && static_cast<CPetEntity*>(m_PBaseEntity)->getPetType() == PET_TYPE::AUTOMATON)
    {
        return static_cast<CAutomatonEntity*>(m_PBaseEntity)->head();
    }

    ShowWarning("CLuaBaseEntity::getAutomatonHead() - Entity is not a PC or an Automaton.");
    return std::nullopt;
}

/************************************************************************
 *  Function: setAutomatonHead(head)
 *  Purpose : Sets the automaton head to the specified item
 *  Example : player:setAutomatonHead(xi.automaton.head.VALOREDGE)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::setAutomatonHead(const xi::AutomatonHead head) const
{
    auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity);

    if (PChar == nullptr)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    puppetutils::setHead(PChar, head);
    charutils::SendExtendedJobPackets(PChar);
    puppetutils::SaveAutomaton(PChar);
}

/************************************************************************
 *  Function: unlockAttachment()
 *  Purpose : Makes new attachment frames available to the Puppetmaster
 *  Example : player:unlockAttachment(8224) -- Harlequin Frame
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::unlockAttachment(const uint16 itemID) const -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    const CItem* PItem = xi::items::lookup(itemID);
    return puppetutils::UnlockAttachment(static_cast<CCharEntity*>(m_PBaseEntity), PItem);
}

/************************************************************************
 *  Function: getActiveManeuverCount()
 *  Purpose : Get the amount of active maneuvers for an automation
 *  Example : if target:getActiveManeuverCount() == 3 then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getActiveManeuverCount() const -> uint8
{
    auto* PEntity = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (!PEntity)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    return PEntity->StatusEffectContainer->GetActiveManeuverCount();
}

/************************************************************************
 *  Function: removeOldestManeuver()
 *  Purpose : Removes the oldest maneuver in an automation set (FIFO)
 *  Example : target:removeOldestManeuver()
 *  Notes   : Often used if (target:getActiveManeuverCount() == 3)
 ************************************************************************/

void CLuaBaseEntity::removeOldestManeuver() const
{
    auto* PEntity = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (!PEntity)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return;
    }

    PEntity->StatusEffectContainer->RemoveOldestManeuver();
}

/************************************************************************
 *  Function: removeAllManeuvers()
 *  Purpose : Removes all maneuvers from an automation
 *  Example : target:removeAllManeuvers()
 *  Notes   : Often used if (overload ~= 0)
 ************************************************************************/

void CLuaBaseEntity::removeAllManeuvers() const
{
    auto* PEntity = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (!PEntity)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return;
    }

    PEntity->StatusEffectContainer->RemoveAllManeuvers();
}

/************************************************************************
 *  Function: setAttachment(attachmentItemID, slotID)
 *  Purpose : Sets the attachment of an automaton in the slot specified
 *  Example : player:setAttachment(8465, 0)
 ************************************************************************/

void CLuaBaseEntity::setAttachment(const uint8 attachmentItemID, const uint8 slotID) const
{
    auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity);

    if (PChar == nullptr)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    puppetutils::setAttachment(PChar, slotID, attachmentItemID - 0x2100);
    charutils::SendExtendedJobPackets(PChar);
    puppetutils::SaveAutomaton(PChar);
}

/************************************************************************
 *  Function: getAttachments()
 *  Purpose : Returns a table of attachment items equipped by an Automaton
 *  Example : pet:getAttachments()
 ************************************************************************/

auto CLuaBaseEntity::getAttachments() const -> sol::table
{
    auto* PAutomaton = dynamic_cast<CAutomatonEntity*>(m_PBaseEntity);

    if (PAutomaton == nullptr)
    {
        ShowWarning("Invalid Entity accessing function.");
        return sol::lua_nil;
    }

    auto attachmentTable = lua.create_table();
    for (uint8 attachmentSlot = 0; attachmentSlot < 12; ++attachmentSlot)
    {
        uint8 attachmentItemId = PAutomaton->attachment(attachmentSlot);

        if (attachmentItemId != 0)
        {
            const auto PAttachment = xi::items::lookup<CItemPuppet>(0x2100 + attachmentItemId);

            if (PAttachment)
            {
                attachmentTable[attachmentSlot] = PAttachment->getName();
            }
            else
            {
                attachmentTable[attachmentSlot] = "";
            }
        }
        else
        {
            attachmentTable[attachmentSlot] = "";
        }
    }

    return attachmentTable;
}

/************************************************************************
 *  Function: updateAttachments()
 *  Purpose : Updates all of the attachments
 *  Example : master:updateAttachments()
 *  Notes   : Called when Optic Fiber has changed.
 ************************************************************************/

void CLuaBaseEntity::updateAttachments() const
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PEntity = static_cast<CCharEntity*>(m_PBaseEntity);
    puppetutils::UpdateAttachments(PEntity);
}

/************************************************************************
 *  Function: reduceBurden()
 *  Purpose : Reduces individual burden values based on percentage decrease
 *  Example : master:reduceBurden(50)
 *  Notes   : Used by Cooldown ability, optional arg is static decrease
 *            after percentage is applied.
 ************************************************************************/

void CLuaBaseEntity::reduceBurden(const float percentReduction, const sol::object& intReductionObj) const
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return;
    }

    auto* PEntity    = static_cast<CCharEntity*>(m_PBaseEntity);
    auto* PAutomaton = dynamic_cast<CAutomatonEntity*>(PEntity->PPet);

    if (!PAutomaton)
    {
        return;
    }

    std::array<uint8, 8> burden = PAutomaton->burden();
    for (int i = 0; i < 8; i++)
    {
        uint8 intReduction = (intReductionObj != sol::lua_nil) ? intReductionObj.as<uint8>() : 0;

        burden[i] = (uint8)std::max(0.0f, burden[i] * (1 - ((percentReduction / 100) - PEntity->PJobPoints->GetJobPointValue(xi::JobPoint::CooldownEffect))) - intReduction);
    }

    PAutomaton->setBurdenArray(burden);
}

/************************************************************************
 *  Function: isExceedingElementalCapacity()
 *  Purpose : Checks if the automaton elemental capacity is being exceeded.
 *  Example : if master:isExceedingElementalCapacity() then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::isExceedingElementalCapacity() const -> bool
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return false;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    for (uint8 i = 0; i < 8; ++i)
    {
        if (PChar->getAutomatonElementCapacity(i) > PChar->getAutomatonElementMax(i))
        {
            return true;
        }
    }

    return false;
}

/************************************************************************
 *  Function: getAllRuneEffects()
 *  Purpose : Returns a sol::table with all rune effects
 *  Example : local runeEffects = player:getAllRuneEffects()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getAllRuneEffects() -> sol::table
{
    auto* PEntity = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (!PEntity)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return sol::lua_nil;
    }

    std::vector<xi::StatusEffect> runeEffectList = PEntity->StatusEffectContainer->GetAllRuneEffects();
    auto                          table          = lua.create_table();
    for (const auto& runeEffect : runeEffectList)
    {
        table.add(runeEffect);
    }

    return table;
}

/************************************************************************
 *  Function: getActiveRunes()
 *  Purpose : Returns the number of active runes
 *  Example : local num = player:getActiveRunes()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getActiveRuneCount() -> uint8
{
    auto* PEntity = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (!PEntity)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    return PEntity->StatusEffectContainer->GetActiveRuneCount();
}

/************************************************************************
 *  Function: getHighestRuneEffect()
 *  Purpose : Returns the effect ID of the strongest Rune Effect
 *  Example : local highestEffect = player:getHighestRuneEffect()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getHighestRuneEffect() -> uint16
{
    auto* PEntity = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (!PEntity)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    return static_cast<uint16>(PEntity->StatusEffectContainer->GetHighestRuneEffect());
}

/************************************************************************
 *  Function: getNewestRuneEffect()
 *  Purpose : Returns the effect ID of the most recent Rune Effect
 *  Example : local newestEffect = player:getNewestRuneEffect()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getNewestRuneEffect() -> uint16
{
    auto* PEntity = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (!PEntity)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    return static_cast<uint16>(PEntity->StatusEffectContainer->GetNewestRuneEffect());
}

/************************************************************************
 *  Function: removeOldestRune()
 *  Purpose : Removes the oldest rune (if available)
 *  Example : player:removeOldestRune()
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::removeOldestRune()
{
    auto* PEntity = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (!PEntity)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return;
    }

    PEntity->StatusEffectContainer->RemoveOldestRune();
}

/************************************************************************
 *  Function: removeNewestRune()
 *  Purpose : Removes the newest rune (if available)
 *  Example : player:removeNewestRune()
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::removeNewestRune()
{
    auto* PEntity = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (!PEntity)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return;
    }

    PEntity->StatusEffectContainer->RemoveNewestRune();
}

/************************************************************************
 *  Function: removeAllRunes()
 *  Purpose : Removes all runes (if available)
 *  Example : player:removeAllRunes()
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::removeAllRunes()
{
    auto* PEntity = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (!PEntity)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return;
    }

    PEntity->StatusEffectContainer->RemoveAllRunes();
}

/************************************************************************
 *  Function: setMobLevel()
 *  Purpose : Updates the monsters level and recalculates stats
 *  Example : mob:setMobLevel(125) or mob:setMobLevel(125, false) to not reset HP/MP
 *  Notes   : By default, CalculateStats will refill mobs hp/mp unless recover is false
 ************************************************************************/

void CLuaBaseEntity::setMobLevel(uint8 level, sol::optional<bool> recover)
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Attempting to set mob level for invalid entity type (%s, %d).", m_PBaseEntity->getName(), level);
        return;
    }

    if (auto* PMob = static_cast<CMobEntity*>(m_PBaseEntity))
    {
        PMob->SetMLevel(level);
        PMob->SetSLevel(level);

        // Remove traits, because they were calculated in the previous CalculateMobStats and are NOT saved, so they must be recalculated.
        PMob->TraitList.clear();

        mobutils::CalculateMobStats(PMob, recover.value_or(true));
        mobutils::GetAvailableSpells(PMob);
    }
}

/************************************************************************
 *  Function: getStatRank()
 *  Purpose : Returns a Mob's rank value for a base stat
 *  Example : local strRank = mob:getStatRank(xi.stat.STR)
 *  Notes   : Primary stats (STR-CHR) use ranks A-G (1-7).
 *            ATT/DEF/ACC use ranks A-E (1-5).
 ************************************************************************/

auto CLuaBaseEntity::getStatRank(uint8 statType) -> uint8
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("getStatRank: invalid entity type (%s).", m_PBaseEntity->getName());
        return 0;
    }

    auto* PMob = static_cast<CMobEntity*>(m_PBaseEntity);

    switch (statType)
    {
        case 1:
            return PMob->strRank; // STR
        case 2:
            return PMob->dexRank; // DEX
        case 3:
            return PMob->vitRank; // VIT
        case 4:
            return PMob->agiRank; // AGI
        case 5:
            return PMob->intRank; // INT
        case 6:
            return PMob->mndRank; // MND
        case 7:
            return PMob->chrRank; // CHR
        case 8:
            return PMob->attRank; // ATT
        case 9:
            return PMob->defRank; // DEF
        case 10:
            return PMob->accRank; // ACC
        default:
            ShowWarning("getStatRank: unsupported stat type (%d) for mob (%s).", statType, m_PBaseEntity->getName());
            return 0;
    }
}

/************************************************************************
 *  Function: setStatRank()
 *  Purpose : Updates a Mob's rank value for a base stat
 *  Example : mob:setStatRank(xi.stat.STR, xi.rank.A)
 *  Notes   : Must be called in onMobInitialize, before CalculateMobStats runs on spawn.
 *            If you call this onMobSpawn or while the mob is alive the changes will take effect on the NEXT spawn.
 *            Primary stats go to Rank G (7)
 *            ATT/DEF/ACC only go to Rank E (5)
 ************************************************************************/

void CLuaBaseEntity::setStatRank(uint8 statType, uint8 rank)
{
    // Only allow stat ranks to be set on mobs for now
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("setStatRank: invalid entity type (%s).", m_PBaseEntity->getName());
        return;
    }

    // Only allow stat ranks to be changed while the mob is not actively spawned (dead or unspawned).
    // CalculateMobStats runs on each Spawn(), so changes made while isDead() take effect on the next spawn.
    auto* PMob = static_cast<CMobEntity*>(m_PBaseEntity);
    if (!PMob->isDead())
    {
        ShowWarning("setStatRank: called on a live mob (id: %d, name: %s). Stat changes will take effect on the next spawn.", m_PBaseEntity->id, m_PBaseEntity->getName());
    }

    // Allow us to set ATT/DEF/ACC as well.
    // Primary stats go to Rank G (7)
    // ATT/DEF/ACC only go to Rank E (5)
    uint8 maxRank = 0;

    switch (statType)
    {
        case 1: // STR
        case 2: // DEX
        case 3: // VIT
        case 4: // AGI
        case 5: // INT
        case 6: // MND
        case 7: // CHR
            maxRank = 7;
            break;
        case 8:  // ATT
        case 9:  // DEF
        case 10: // ACC
            maxRank = 5;
            break;
        default:
            ShowWarning(
                "setStatRank: unsupported stat type (%d) for mob (%s).", statType, m_PBaseEntity->getName());
            return;
    }

    if (rank == 0 || rank > maxRank)
    {
        ShowWarning("setStatRank: invalid rank (%d) for stat type (%d) on mob (%s). Valid range is 1-%d.", rank, statType, m_PBaseEntity->getName(), maxRank);
        return;
    }

    switch (statType)
    {
        case 1:
            PMob->strRank = rank; // STR
            break;
        case 2:
            PMob->dexRank = rank; // DEX
            break;
        case 3:
            PMob->vitRank = rank; // VIT
            break;
        case 4:
            PMob->agiRank = rank; // AGI
            break;
        case 5:
            PMob->intRank = rank; // INT
            break;
        case 6:
            PMob->mndRank = rank; // MND
            break;
        case 7:
            PMob->chrRank = rank; // CHR
            break;
        case 8:
            PMob->attRank = rank; // ATT
            break;
        case 9:
            PMob->defRank = rank; // DEF
            break;
        case 10:
            PMob->accRank = rank; // ACC
            break;
    }
}

/************************************************************************
 *  Function: getEcosystem()
 *  Purpose : Returns integer value of system associated with an Entity
 *  Example : if pet:getEcosystem() ~= xi.ecosystem.ELEMENTAL then -- Not an elemental
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getEcosystem() -> uint8
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    auto* PBattle = static_cast<CBattleEntity*>(m_PBaseEntity);
    return static_cast<uint8>(PBattle->m_EcoSystem);
}

/************************************************************************
 *  Function: getFamily()
 *  Purpose : Returns the integer value of the associated Mob Family
 *  Example : if mob:getFamily() == 123 then
 *  Notes   : To Do: Enumerate Mob Families in global script
 ************************************************************************/

auto CLuaBaseEntity::getFamily() -> uint16
{
    auto* entity = dynamic_cast<CMobEntity*>(m_PBaseEntity);

    if (!entity)
    {
        ShowWarning("CLuaBaseEntity::getFamily() -  m_pBaseEntity is not a Mob.");
        return 0;
    }

    return entity->m_Family;
}

/************************************************************************
 *  Function: getSpecies()
 *  Purpose : Returns the integer value of the associated Mob Species
 *  Example : if mob:getSpecies() == 123 then
 *  Notes   : To Do: Enumerate Mob Species in global script
 ************************************************************************/

auto CLuaBaseEntity::getSpecies() -> uint16
{
    auto* entity = dynamic_cast<CMobEntity*>(m_PBaseEntity);

    if (!entity)
    {
        ShowWarning("CLuaBaseEntity::getSpecies() -  m_pBaseEntity is not a Mob.");
        return 0;
    }

    return entity->m_Species;
}

/************************************************************************
 *  Function: isMobType()
 *  Purpose : Returns true if a Mob is of a specified type (if !Mob->false)
 *  Example : if mob:isMobType(xi.mobType.NOTORIOUS) then
 *  Notes   : Oddly, this is only being used to check if Mob is NM...?
 *  Notes   : To Do: This isn't the intended function for NM checks...
 ************************************************************************/

auto CLuaBaseEntity::isMobType(const xi::MobType mobType) const -> bool
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        return false;
    }

    const auto* PMob = static_cast<CMobEntity*>(m_PBaseEntity);

    // Special case for isMobType(xi.mobType.NORMAL), else 0 & 0 returns false.
    if (mobType == xi::MobType::Normal)
    {
        return PMob->m_Type == xi::MobType::Normal;
    }

    return (PMob->m_Type & mobType) != xi::MobType::Normal;
}

/************************************************************************
 *  Function: isUndead()
 *  Purpose : Returns true if Entity is Undead
 *  Example : if target:isUndead() then
 ************************************************************************/

auto CLuaBaseEntity::isUndead() -> bool
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return false;
    }

    return static_cast<CBattleEntity*>(m_PBaseEntity)->m_EcoSystem == xi::Ecosystem::Undead;
}

/************************************************************************
 *  Function: isNM()
 *  Purpose : Returns true if Mob is a Notorious Monster
 *  Example : if mob:isNM() then
 ************************************************************************/

auto CLuaBaseEntity::isNM() -> bool
{
    if (m_PBaseEntity->objtype == TYPE_MOB && (static_cast<CMobEntity*>(m_PBaseEntity)->m_Type & xi::MobType::Notorious) != xi::MobType::Normal)
    {
        return true;
    }

    return false;
}

/************************************************************************
 *  Function: getModelSize()
 *  Purpose : Returns the Model Size of the entity
 *  Example : local size = mob:getModelSize()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getModelSize() -> uint8
{
    auto* PEntity = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (!PEntity)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    return PEntity->modelSize;
}

/************************************************************************
 *  Function: setModelSize()
 *  Purpose : sets the Model Size (visual) of the entity
 *  Example : mob:setModelSize(2)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::setModelSize(uint8 newSize)
{
    auto* PEntity = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (!PEntity)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return;
    }

    PEntity->modelSize = std::clamp<uint8>(newSize, 0, 3);
}

/************************************************************************
 *  Function: getHitboxSize()
 *  Purpose : Returns the hitbox size of the entity
 *  Example : local size = mob:getHitboxSize()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getHitboxSize() -> float
{
    auto* PEntity = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (!PEntity)
    {
        return 0;
    }

    return PEntity->modelHitboxSize;
}

/************************************************************************
 *  Function: setHitboxSize()
 *  Purpose : sets the hitbox size of the entity
 *  Example : mob:setHitboxSize(1.1)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::setHitboxSize(const float newSize)
{
    auto* PEntity = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (!PEntity)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return;
    }

    PEntity->modelHitboxSize = newSize;
}

/************************************************************************
 *  Function: getMeleeRange()
 *  Purpose : Returns the melee range of the entity
 *  Example : distance(player, mob) > mob:getMeleeRange()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getMeleeRange(CLuaBaseEntity* target) -> float
{
    auto* PEntity = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (!PEntity)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    auto* PTarget = dynamic_cast<CBattleEntity*>(target->m_PBaseEntity);
    if (!PTarget)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    return PEntity->GetMeleeRange(PTarget);
}

/************************************************************************
 *  Function: setMobFlags()
 *  Purpose : Manually set Mob flags
 *  Example : player:setMobFlags(flags, targ:getID())
 *  Example : mob:setMobFlags(flags)
 *  Notes   : Used for changing Ul'xzomit babies' size and through !setmobflags command
 ************************************************************************/

void CLuaBaseEntity::setMobFlags(xi::EntityFlags flags, const sol::object& mobId)
{
    if (m_PBaseEntity->objtype != TYPE_MOB && m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Attempt to set Mob Flags for invalid entity (%s)", m_PBaseEntity->getName());
        return;
    }

    if (mobId != sol::lua_nil)
    {
        auto* PMob = static_cast<CMobEntity*>(zoneutils::GetEntity(mobId.as<uint32>(), TYPE_MOB));
        if (PMob == nullptr)
        {
            ShowError("Could not find a monster with id %u to use for setMobFlags.", mobId.as<uint32>());
            return;
        }
        PMob->setEntityFlags(flags);
        PMob->updatemask |= UPDATE_HP;
    }
    else if (m_PBaseEntity->objtype == TYPE_MOB)
    {
        auto* PMob = static_cast<CMobEntity*>(m_PBaseEntity);
        PMob->setEntityFlags(flags);
        PMob->updatemask |= UPDATE_HP;
    }
    else
    {
        auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
        auto* PMob  = static_cast<CMobEntity*>(PChar->GetEntity(PChar->m_TargID, TYPE_MOB));

        if (PMob == nullptr)
        {
            ShowError("Must target a monster to use for setMobFlags ");
            return;
        }

        PMob->setEntityFlags(flags);
        PMob->updatemask |= UPDATE_HP;
    }
}

/************************************************************************
 *  Function: getMobFlags()
 *  Purpose : Get Mob flags
 *  Example : Not in use in scripts
 *  Notes   : Currently only used through !getMobFlags command
 ************************************************************************/
auto CLuaBaseEntity::getMobFlags() -> xi::EntityFlags
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Attempting to get mob flags for invalid entity type (%s).", m_PBaseEntity->getName());
        return xi::EntityFlags::None;
    }

    if (auto* PMob = static_cast<CMobEntity*>(m_PBaseEntity))
    {
        return PMob->getEntityFlags();
    }

    return xi::EntityFlags::None;
}

/************************************************************************
 *  Function: setNpcFlags()
 *  Purpose : Manually set NPC Entity Flags
 *  Example : npc:setNpcFlags(1)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::setNpcFlags(xi::EntityFlags flags)
{
    if (m_PBaseEntity->objtype != TYPE_NPC)
    {
        return;
    }

    auto* PNpc = static_cast<CNpcEntity*>(m_PBaseEntity);

    if (PNpc != nullptr)
    {
        PNpc->setEntityFlags(flags);
        PNpc->updatemask |= UPDATE_HP;
    }
}

/************************************************************************
 *  Function: setNpcAlwaysRelevant()
 *  Purpose : Set NPC such that it is always relevant to players regardless of distance
 *  Example : npc:setNpcAlwaysRelevant(true)
 *  Notes   :
 ************************************************************************/
void CLuaBaseEntity::setNpcAlwaysRelevant(bool alwaysRelevant)
{
    if (m_PBaseEntity->objtype != TYPE_NPC)
    {
        return;
    }

    auto* PNpc = dynamic_cast<CNpcEntity*>(m_PBaseEntity);

    if (PNpc != nullptr)
    {
        PNpc->setAlwaysRelevant(alwaysRelevant);
    }
}

/************************************************************************
 *  Function: spawn()
 *  Purpose : Forces a mob to spawn with optional Despawn/Respawn values
 *  Example : mob:spawn(60,3600); mob:spawn()
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::spawn(const sol::object& despawnSec, const sol::object& respawnSec)
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Attempting to spawn invalid entity type (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PMob = static_cast<CMobEntity*>(m_PBaseEntity);

    if (despawnSec != sol::lua_nil)
    {
        PMob->SetDespawnTime(std::chrono::seconds(despawnSec.as<uint32>()));
    }

    if (respawnSec != sol::lua_nil)
    {
        PMob->m_RespawnTime  = std::chrono::seconds(respawnSec.as<uint32>());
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

/************************************************************************
 *  Function: isSpawned()
 *  Purpose : Returns true if a Mob or NPC is spawned or visible
 *  Example : if mob:isSpawned() then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::isSpawned() -> bool
{
    CMobEntity* PMobEntity = dynamic_cast<CMobEntity*>(m_PBaseEntity);

    if (PMobEntity)
    {
        return static_cast<CMobEntity*>(m_PBaseEntity)->PAI->IsSpawned();
    }
    else if (CNpcEntity* PNpcEntity = dynamic_cast<CNpcEntity*>(m_PBaseEntity))
    {
        return PNpcEntity->status != xi::Status::Disappear;
    }
    else
    {
        ShowError("CLuaBaseEntity::isSpawned() called on entity that is not a CMobEntity or CNpcEntity.");
    }
    return false;
}

/************************************************************************
 *  Function: getSpawnPos()
 *  Purpose : Returns the spawn position for a Mob in a Lua table
 *  Example : local spawn = mob:getSpawnPos()
 *  Notes   : x = spawn.x; y = spawn.y, etc
 ************************************************************************/

auto CLuaBaseEntity::getSpawnPos() -> sol::table
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Calling entity is not a Mob (%s).", m_PBaseEntity->getName());
        return {};
    }

    auto* PMob = static_cast<CMobEntity*>(m_PBaseEntity);
    auto  pos  = lua.create_table();

    pos["x"]   = PMob->m_SpawnPoint.x;
    pos["y"]   = PMob->m_SpawnPoint.y;
    pos["z"]   = PMob->m_SpawnPoint.z;
    pos["rot"] = PMob->m_SpawnPoint.rotation;

    return pos;
}

/************************************************************************
 *  Function: setSpawn()
 *  Purpose : Manually set the next spawn position for a Mob
 *  Example : mob:setSpawn(-100,243,0,123)
 *  Notes   : Removed table support.  Unpack!
 ************************************************************************/

void CLuaBaseEntity::setSpawn(float x, float y, float z, const sol::object& rot)
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Attempting to set spawn for invalid entity type (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PMob = static_cast<CMobEntity*>(m_PBaseEntity);

    PMob->m_SpawnPoint.x        = x;
    PMob->m_SpawnPoint.y        = y;
    PMob->m_SpawnPoint.z        = z;
    PMob->m_SpawnPoint.rotation = (rot != sol::lua_nil) ? rot.as<uint8>() : 0;
}

/************************************************************************
 *  Function: getRespawnTime()
 *  Purpose : Returns the remaining respawn time for a Mob
 *  Example : if nm:getRespawnTime() == 0 then
 *  Notes   : Used in mobs.lua...and directly in Charybdis
 ************************************************************************/

auto CLuaBaseEntity::getRespawnTime() const -> uint32
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Attempting to get respawn time for invalid entity type (%s).", m_PBaseEntity->getName());
        return 0;
    }

    if (auto* PMob = static_cast<CMobEntity*>(m_PBaseEntity); PMob->loc.zone)
    {
        if (const auto remaining = PMob->loc.zone->spawnHandler().getRemainingRespawnTime(PMob))
        {
            return static_cast<uint32>(timer::count_seconds(*remaining));
        }
    }

    return 0;
}

/************************************************************************
 *  Function: setRespawnTime()
 *  Purpose : Setting the respawn time for a Mob
 *  Example : mob:setRespawnTime(math.randomInt(3600, 7200))
 *  Notes   : 0 disables respawn.
 ************************************************************************/

void CLuaBaseEntity::setRespawnTime(const uint32 seconds) const
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Attempting to set respawn time for invalid entity type (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PMob = static_cast<CMobEntity*>(m_PBaseEntity);
    if (seconds == 0)
    {
        PMob->m_RespawnTime  = 0s;
        PMob->m_AllowRespawn = false;

        if (PMob->loc.zone != nullptr)
        {
            PMob->loc.zone->spawnHandler().unregister(PMob);
        }

        return;
    }

    PMob->m_RespawnTime  = std::chrono::seconds(seconds);
    PMob->m_AllowRespawn = true;

    // If mob is not currently spawned, update its pending respawn time in SpawnHandler
    if (!PMob->PAI->IsSpawned() && PMob->loc.zone != nullptr)
    {
        PMob->loc.zone->spawnHandler().registerForRespawn(PMob, std::chrono::seconds(seconds));
    }
}

/************************************************************************
 *  Function: getSpawnSlotMobs()
 *  Purpose : Returns a table of all the mobs that share a slot. Used for NM lottery mobs
 *  Example : mob:getSpawnSlotMobs()
 *  Notes   : Returns an empty table if the mob is not in a spawn slot
 ************************************************************************/

auto CLuaBaseEntity::getSpawnSlotMobs() -> sol::table
{
    sol::table table = lua.create_table();

    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Attempting to get spawn slot members for invalid entity type (%s).", m_PBaseEntity->getName());
        return table;
    }

    if (SpawnSlot* slot = static_cast<CMobEntity*>(m_PBaseEntity)->GetSpawnSlot())
    {
        for (const auto& entry : slot->GetEntries())
        {
            if (entry.mob)
            {
                table.add(entry.mob->id);
            }
        }
    }

    return table;
}

/************************************************************************
 *  Function: instantiateMob()
 *  Purpose : Used for spawning a new mob - is this for Monstrosity prep?
 *  Example : None available
 *  Notes   : Not currently implemented
 ************************************************************************/

void CLuaBaseEntity::instantiateMob(uint32 groupID)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    CMobEntity* newMob = mobutils::InstantiateAlly(groupID, m_PBaseEntity->getZone());

    newMob->loc.p        = m_PBaseEntity->loc.p;
    newMob->m_SpawnPoint = newMob->loc.p;
    newMob->Spawn();
}

/************************************************************************
 *  Function: hasTrait()
 *  Purpose : Returns true if a battle entity has an active trait
 *  Example : if target:hasTrait(xi.trait.DOUBLE_ATTACK) then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::hasTrait(const xi::Trait trait) -> bool
{
    CBattleEntity* PBattleEntity = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (PBattleEntity)
    {
        return PBattleEntity->hasTrait(trait);
    }

    return false;
}

/************************************************************************
 *  Function: hasImmunity()
 *  Purpose : Returns true if a Mob is immune to a specified type of spell
 *  Example : if target:hasImmunity(64) then
 *  Notes   : Arguments are dec to bin, so powers of 2 (max 256) -- Listed in mobentity.h
 ************************************************************************/

auto CLuaBaseEntity::hasImmunity(xi::Immunity immunityID) -> bool
{
    auto* PEntity = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (!PEntity)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return false;
    }

    return PEntity->hasImmunity(immunityID);
}

/************************************************************************
 *  Function: addImmunity()
 *  Purpose : Adds any immunity
 *  Example : mob:addImmunity(xi.immunity.SILENCE)
 ************************************************************************/

void CLuaBaseEntity::addImmunity(xi::Immunity immunityID)
{
    auto PEntity = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (PEntity)
    {
        PEntity->m_Immunity |= immunityID;
    }
}

/************************************************************************
 *  Function: delImmunity()
 *  Purpose : Delete any immunity
 *  Example : mob:delImmunity(xi.immunity.SILENCE)
 ************************************************************************/

void CLuaBaseEntity::delImmunity(xi::Immunity immunityID)
{
    auto PEntity = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
    if (PEntity)
    {
        PEntity->m_Immunity &= ~immunityID;
    }
}

/************************************************************************
 *  Function: setAggressive()
 *  Purpose : Toggle a Mob to an aggressive or passive state
 *  Example : mob:setAggressive(true)
 ************************************************************************/

void CLuaBaseEntity::setAggressive(bool aggressive)
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Attempting to set aggressive for invalid entity type (%s).", m_PBaseEntity->getName());
        return;
    }

    static_cast<CMobEntity*>(m_PBaseEntity)->m_Aggro = aggressive;
}

/************************************************************************
 *  Function: setTrueDetection()
 *  Purpose : Toggle True Detection on or off for a Mob
 *  Example : mob:setTrueDetection(true)
 ************************************************************************/

void CLuaBaseEntity::setTrueDetection(bool truedetection)
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Attempting to set true detection for invalid entity type (%s).", m_PBaseEntity->getName());
        return;
    }

    static_cast<CMobEntity*>(m_PBaseEntity)->m_TrueDetection = truedetection;
}

/************************************************************************
 *  Function: setUnkillable()
 *  Purpose : Set a Mob to unkillable or not
 *  Example : mob:setUnkillable(true)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::setUnkillable(bool unkillable)
{
    if (auto* PBattle = dynamic_cast<CBattleEntity*>(m_PBaseEntity))
    {
        PBattle->m_unkillable = unkillable;
    }
}

/************************************************************************
 *  Function: getUnkillable()
 *  Purpose : Gets a Mob to unkillable var
 *  Example : mob:getUnkillable()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getUnkillable() -> bool
{
    if (auto* PBattle = dynamic_cast<CBattleEntity*>(m_PBaseEntity))
    {
        return PBattle->m_unkillable;
    }

    return false;
}

/************************************************************************
 *  Function: setUntargetable()
 *  Purpose : Sets a target's untargetable flag.
 *  Example : target:setUntargetable(true)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::setUntargetable(bool untargetable)
{
    if (m_PBaseEntity->objtype != TYPE_MOB && m_PBaseEntity->objtype != TYPE_NPC)
    {
        ShowWarning("Attempt to set untargetable for invalid entity (%s)", m_PBaseEntity->getName());
        return;
    }

    if (m_PBaseEntity->objtype == TYPE_MOB)
    {
        static_cast<CMobEntity*>(m_PBaseEntity)->SetUntargetable(untargetable);
    }
    else if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        static_cast<CNpcEntity*>(m_PBaseEntity)->setUntargetable(untargetable);
    }

    m_PBaseEntity->updatemask |= UPDATE_HP;
}

/************************************************************************
 *  Function: setPriorityRender()
 *  Purpose : Forces clients to always render this entity (CliPriorityFlag)
 *  Example : mob:setPriorityRender(true)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::setPriorityRender(const bool enabled) const
{
    m_PBaseEntity->priorityRender = enabled;
    m_PBaseEntity->updatemask |= UPDATE_HP;
}

/************************************************************************
 *  Function: getUntargetable()
 *  Purpose : Returns true if a Mob or NPC is setUntargetable (Not True)
 *  Example : if target:setUntargetable() then
 *  Notes   : This does not return a value, but instead sets state!
 ************************************************************************/

auto CLuaBaseEntity::getUntargetable() -> bool
{
    if (m_PBaseEntity->objtype != TYPE_MOB && m_PBaseEntity->objtype != TYPE_NPC)
    {
        ShowWarning("Attempt to get untargetable for invalid entity (%s)", m_PBaseEntity->getName());
        return false;
    }

    if (m_PBaseEntity->objtype == TYPE_MOB)
    {
        return static_cast<CMobEntity*>(m_PBaseEntity)->GetUntargetable();
    }
    else if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        return static_cast<CNpcEntity*>(m_PBaseEntity)->GetUntargetable();
    }

    return false;
}

/************************************************************************
 *  Function: setIsAggroable()
 *  Purpose : Sets is a mob can be aggroed by other mobs. Requires it to be in the player allegiance.
 *  Example : target:isAggroable(true)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::setIsAggroable(bool isAggroable)
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Attempting to set is Aggroable for invalid entity type (%s).", m_PBaseEntity->getName());
        return;
    }

    static_cast<CMobEntity*>(m_PBaseEntity)->m_isAggroable = isAggroable;
}

/************************************************************************
 *  Function: IsAggroable()
 *  Purpose : Returns true if a Mob can be aggroed
 *  Example : if target:isAggroable() then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::isAggroable() -> bool
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Attempting to get is aggroable for invalid entity type (%s).", m_PBaseEntity->getName());
        return false;
    }

    return static_cast<CMobEntity*>(m_PBaseEntity)->m_isAggroable;
}

/************************************************************************
 *  Function: setDelay()
 *  Purpose : Override default delay settings for a Mob
 *  Example : mob:setDelay(240) -- 240 raw game delay units
 ************************************************************************/

void CLuaBaseEntity::setDelay(uint16 delay)
{
    if (!(m_PBaseEntity->objtype & TYPE_MOB))
    {
        ShowError("function call on invalid entity! (name: %s type: %d)", m_PBaseEntity->name, m_PBaseEntity->objtype);
        return;
    }

    auto* PMobEntity = static_cast<CMobEntity*>(m_PBaseEntity);
    if (auto* PItemWeapon = dynamic_cast<CItemWeapon*>(PMobEntity->m_Weapons[SLOT_MAIN]))
    {
        PItemWeapon->setDelay(delay);
    }
}

/************************************************************************
 *  Function: setDamage()
 *  Purpose : Override default damage settings for a Mob
 *  Example : mob:setDamage(40, xi.slot.MAIN)
 ************************************************************************/

auto CLuaBaseEntity::setDamage(uint16 damage, uint8 slot) -> void
{
    if (!(m_PBaseEntity->objtype & (TYPE_MOB | TYPE_PET)))
    {
        ShowError("function call on invalid entity! (name: %s type: %d)", m_PBaseEntity->name, m_PBaseEntity->objtype);
        return;
    }

    if (slot < SLOT_MAIN || slot > SLOT_RANGED)
    {
        ShowError("attempted to setDamage for an invalid slot! (name: %s type: %d)", m_PBaseEntity->name, m_PBaseEntity->objtype);
        return;
    }

    auto* PBattleEntity = static_cast<CBattleEntity*>(m_PBaseEntity);

    if (auto* PItemWeapon = dynamic_cast<CItemWeapon*>(PBattleEntity->m_Weapons[slot]))
    {
        PItemWeapon->setDamage(damage);
    }
}

/************************************************************************
 *  Function: getSpellListId()
 *  Purpose : Returns ID of the spell list a Mob is using
 *  Example : local spellListId = mob:getSpellListId()
 ************************************************************************/

auto CLuaBaseEntity::getSpellListId() const -> uint16
{
    if (const auto* PMob = dynamic_cast<CMobEntity*>(m_PBaseEntity))
    {
        if (PMob->m_SpellListContainer)
        {
            const auto listId = PMob->m_SpellListContainer->getId();
            if (!listId)
            {
                ShowErrorFmt("CLuaBaseEntity::getSpellListId: {} names its own spells and has no list id", PMob->getName());
                return 0;
            }

            return *listId;
        }
    }

    ShowError("function call on invalid entity! (name: %s type: %d)", m_PBaseEntity->name, m_PBaseEntity->objtype);
    return 0;
}

/************************************************************************
 *  Function: hasSpellList()
 *  Purpose : Returns true if a Mob has spells to cast
 *  Example : if mob:hasSpellList() then
 ************************************************************************/

auto CLuaBaseEntity::hasSpellList() const -> bool
{
    if (const auto* PMob = dynamic_cast<CMobEntity*>(m_PBaseEntity))
    {
        return PMob->SpellContainer->HasSpells();
    }

    ShowError("function call on invalid entity! (name: %s type: %d)", m_PBaseEntity->name, m_PBaseEntity->objtype);
    return false;
}

/************************************************************************
 *  Function: setSpellList()
 *  Purpose : Specify a spell list for a Mob to use
 *  Example : mob:setSpellList(118 + DayOfTheWeek)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::setSpellList(const uint16 spellListId) const
{
    if (auto* PMob = dynamic_cast<CMobEntity*>(m_PBaseEntity))
    {
        mobutils::SetSpellList(PMob, spellListId);
        return;
    }

    ShowError("function call on invalid entity! (name: %s type: %d)", m_PBaseEntity->name, m_PBaseEntity->objtype);
}

/************************************************************************
 *  Function: setAutoAttackEnabled()
 *  Purpose : Enables/disabled auto-attack for a Mob
 *  Example : mob:setAutoAttackEnabled(false)
 *  Notes   : See scripts/zones/Throne_Room/mobs/Shadow_Lord.lua
 ************************************************************************/

void CLuaBaseEntity::setAutoAttackEnabled(bool state)
{
    if (m_PBaseEntity->objtype & TYPE_NPC || m_PBaseEntity->objtype & TYPE_PC)
    {
        ShowError("function call on invalid entity! (name: %s type: %d)", m_PBaseEntity->name, m_PBaseEntity->objtype);
        return;
    }

    m_PBaseEntity->PAI->GetController()->SetAutoAttackEnabled(state);
}

/************************************************************************
 *  Function: setRangedAttackEnabled()
 *  Purpose : Enables/disables ranged auto-attacks for a Mob
 *  Example : mob:setRangedAttackEnabled(true)
 *  Notes   : Used for mobs that should fire ranged attacks instead of ranged special skills
 ************************************************************************/

void CLuaBaseEntity::setRangedAttackEnabled(bool state)
{
    if (m_PBaseEntity->objtype & TYPE_NPC || m_PBaseEntity->objtype & TYPE_PC)
    {
        ShowError("function call on invalid entity! (name: %s type: %d)", m_PBaseEntity->name, m_PBaseEntity->objtype);
        return;
    }

    m_PBaseEntity->PAI->GetController()->SetRangedAttackEnabled(state);
}

/************************************************************************
 *  Function: isRangedAttackEnabled()
 *  Purpose : Returns whether ranged auto-attacks are enabled for a Mob
 *  Example : mob:isRangedAttackEnabled()
 ************************************************************************/

auto CLuaBaseEntity::isRangedAttackEnabled() -> bool
{
    if (m_PBaseEntity->objtype & TYPE_NPC || m_PBaseEntity->objtype & TYPE_PC)
    {
        ShowError("function call on invalid entity! (name: %s type: %d)", m_PBaseEntity->name, m_PBaseEntity->objtype);
        return false;
    }

    return m_PBaseEntity->PAI->GetController()->IsRangedAttackEnabled();
}

/************************************************************************
 *  Function: setMagicCastingEnabled()
 *  Purpose : Used to enable/disable the casting of spells for a Mob
 *  Example : mob:setMagicCastingEnabled(false)
 *  Notes   : Used primarily for Mob behavior and battle control
 ************************************************************************/

void CLuaBaseEntity::setMagicCastingEnabled(bool state)
{
    if (m_PBaseEntity->objtype & TYPE_NPC || m_PBaseEntity->objtype & TYPE_PC)
    {
        ShowError("function call on invalid entity! (name: %s type: %d)", m_PBaseEntity->name, m_PBaseEntity->objtype);
        return;
    }

    m_PBaseEntity->PAI->GetController()->SetMagicCastingEnabled(state);
}

/************************************************************************
 *  Function: setMobAbilityEnabled()
 *  Purpose : Used primarily to clear queue for special ability to be used
 *  Example : mob:setMobAbilityEnabled(false)
 *  Notes   : See Bahamut.lua
 ************************************************************************/

void CLuaBaseEntity::setMobAbilityEnabled(bool state)
{
    if (m_PBaseEntity->objtype & TYPE_NPC || m_PBaseEntity->objtype & TYPE_PC)
    {
        ShowError("function call on invalid entity! (name: %s type: %d)", m_PBaseEntity->name, m_PBaseEntity->objtype);
        return;
    }

    m_PBaseEntity->PAI->GetController()->SetWeaponSkillEnabled(state);
}

/************************************************************************
 *  Function: setMobSkillAttack()
 *  Purpose : Used mainly so Mobs don't respawn in flight?
 *  Example : mob:setMobSkillAttack(0)
 *  Notes   : Used in Ouryu, Jormungand, Tiamat, etc
 ************************************************************************/

void CLuaBaseEntity::setMobSkillAttack(int16 listId)
{
    if (m_PBaseEntity->objtype & TYPE_NPC || m_PBaseEntity->objtype & TYPE_PC)
    {
        ShowError("function call on invalid entity! (name: %s type: %d)", m_PBaseEntity->name, m_PBaseEntity->objtype);
        return;
    }

    static_cast<CMobEntity*>(m_PBaseEntity)->setMobMod(xi::MobMod::AttackSkillList, listId);
}

/************************************************************************
 *  Function: getMobMod()
 *  Purpose : Returns the power value of a Mob Mod in effect
 *  Example : mob:getMobMod(xi.mobMod.MUG_GIL)
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getMobMod(xi::MobMod mobModID) -> int16
{
    if (m_PBaseEntity->objtype & TYPE_NPC || m_PBaseEntity->objtype & TYPE_PC)
    {
        ShowError("function call on invalid entity! (name: %s type: %d)", m_PBaseEntity->name, m_PBaseEntity->objtype);
        return 0;
    }

    return static_cast<CMobEntity*>(m_PBaseEntity)->getMobMod(mobModID);
}

/************************************************************************
 *  Function: addMobMod()
 *  Purpose : Applies a Mob Mod with a specified amount
 *  Example : mob:addMobMod(xi.mobMod.MUG_GIL, 100)
 *  Notes   : Currently not being used in any script
 ************************************************************************/

void CLuaBaseEntity::addMobMod(xi::MobMod mobModID, int16 value)
{
    if (m_PBaseEntity->objtype & TYPE_NPC || m_PBaseEntity->objtype & TYPE_PC)
    {
        ShowError("function call on invalid entity! (name: %s type: %d)", m_PBaseEntity->name, m_PBaseEntity->objtype);
        return;
    }

    static_cast<CMobEntity*>(m_PBaseEntity)->addMobMod(mobModID, value);
}

/************************************************************************
 *  Function: setMobMod()
 *  Purpose : Applies a Mob Mod of a specified magnitude
 *  Example : mob:setMobMod(xi.mobMod.MUG_GIL, 100)
 *  Notes   : Interesting note - this is being used for superlinking too
 ************************************************************************/

void CLuaBaseEntity::setMobMod(xi::MobMod mobModID, int16 value)
{
    if (m_PBaseEntity->objtype & TYPE_NPC || m_PBaseEntity->objtype & TYPE_PC)
    {
        ShowError("function call on invalid entity! (name: %s type: %d)", m_PBaseEntity->name, m_PBaseEntity->objtype);
        return;
    }

    static_cast<CMobEntity*>(m_PBaseEntity)->setMobMod(mobModID, value);
}

/************************************************************************
 *  Function: delMobMod()
 *  Purpose : Removes a Mob Mod
 *  Example : mob:delMobMod(xi.mobMod.MUG_GIL, 100)
 *  Notes   : Currently not being used in any script
 ************************************************************************/

void CLuaBaseEntity::delMobMod(xi::MobMod mobModID, int16 value)
{
    if (m_PBaseEntity->objtype & TYPE_NPC || m_PBaseEntity->objtype & TYPE_PC)
    {
        ShowError("function call on invalid entity! (name: %s type: %d)", m_PBaseEntity->name, m_PBaseEntity->objtype);
        return;
    }

    static_cast<CMobEntity*>(m_PBaseEntity)->addMobMod(mobModID, -value);
}

/************************************************************************
 *  Function: getfTPModifierOverride()
 *  Purpose : Returns the fTP modifier override table set for a mob skill, or nil if none is set
 *  Example : mob:getfTPModifierOverride(xi.mobSkill.FLYING_HIP_PRESS)
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getfTPModifierOverride(uint16 skillId) -> sol::object
{
    if (m_PBaseEntity->objtype & TYPE_NPC || m_PBaseEntity->objtype & TYPE_PC)
    {
        ShowError("function call on invalid entity! (name: %s type: %d)", m_PBaseEntity->name, m_PBaseEntity->objtype);
        return sol::lua_nil;
    }

    if (const auto fTPModifierOverride = static_cast<CMobEntity*>(m_PBaseEntity)->getfTPModifierOverride(skillId))
    {
        auto table = lua.create_table();
        table.add((*fTPModifierOverride)[0]);
        table.add((*fTPModifierOverride)[1]);
        table.add((*fTPModifierOverride)[2]);

        return table;
    }

    return sol::lua_nil;
}

/************************************************************************
 *  Function: setfTPModifierOverride()
 *  Purpose : Sets an fTP modifier override table for a mob skill, replacing the skill's default fTP scaling
 *  Example : mob:setfTPModifierOverride(xi.mobSkill.FLYING_HIP_PRESS, 7.0, 9.0, 11.0)
 *  Notes   : Needs to be added to the mob skill to be consumed. params.fTP = mob:getfTPModifierOverride(skill:getID()) or params.fTP
 ************************************************************************/

void CLuaBaseEntity::setfTPModifierOverride(uint16 skillId, float ftp1, float ftp2, float ftp3)
{
    if (m_PBaseEntity->objtype & TYPE_NPC || m_PBaseEntity->objtype & TYPE_PC)
    {
        ShowError("function call on invalid entity! (name: %s type: %d)", m_PBaseEntity->name, m_PBaseEntity->objtype);
        return;
    }

    static_cast<CMobEntity*>(m_PBaseEntity)->setfTPModifierOverride(skillId, ftp1, ftp2, ftp3);
}

/************************************************************************
 *  Function: getBattleTime()
 *  Purpose : Returns the time the Mob has been engaged in seconds
 *  Example : if mob:getBattleTime() == 3600 then -- 1 Hour
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getBattleTime() -> uint32
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return 0;
    }

    auto seconds = timer::count_seconds(static_cast<CBattleEntity*>(m_PBaseEntity)->GetBattleTime());
    return static_cast<uint32>(seconds);
}

/************************************************************************
 *  Function: getCrystalElement()
 *  Purpose : Returns a mob crystal element
 *  Example : mob:getCrystalElement()
 *  Notes   :
 ************************************************************************/
auto CLuaBaseEntity::getCrystalElement() const -> xi::Element
{
    const auto* PMob = dynamic_cast<CMobEntity*>(m_PBaseEntity);

    if (!PMob)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return xi::Element::None;
    }

    return static_cast<xi::Element>(PMob->m_Element);
}

/************************************************************************
 *  Function: setCrystalElement()
 *  Purpose : Sets a mob crystal element
 *  Example : mob:getCrystalElement(xi.element.FIRE)
 *  Notes   :
 ************************************************************************/
void CLuaBaseEntity::setCrystalElement(xi::Element crystalElement)
{
    auto* PMob = dynamic_cast<CMobEntity*>(m_PBaseEntity);

    if (!PMob)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return;
    }

    PMob->m_Element = std::to_underlying(crystalElement);
}

/************************************************************************
 *  Function: getBehavior()
 *  Purpose : Returns the current Mob behavior
 *  Example : mob:getBehavior()
 *  Notes   : Currently used in bitwise calculations for high-tier NM's
 ************************************************************************/

auto CLuaBaseEntity::getBehavior() -> xi::Behavior
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Attempting to get behavior for invalid entity type (%s).", m_PBaseEntity->getName());
        return xi::Behavior::None;
    }

    return static_cast<CMobEntity*>(m_PBaseEntity)->m_Behavior;
}

/************************************************************************
 *  Function: setBehavior()
 *  Purpose : Sets a particular behavior for a Mob
 *  Example : mob:setBehavior(bit.bor(mob:getBehavior(), xi.behavior.NO_TURN))
 *  Notes   : Currently used in bitwise calculations for high-tier NM's
 ************************************************************************/

void CLuaBaseEntity::setBehavior(xi::Behavior behavior)
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Attempting to set behavior for invalid entity type (%s).", m_PBaseEntity->getName());
        return;
    }

    static_cast<CMobEntity*>(m_PBaseEntity)->m_Behavior = behavior;
}

/************************************************************************
 *  Function: getLink()
 *  Purpose : Returns if the current Mob can link or not
 *  Example : mob:getLink()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getLink() -> uint8
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Attempting to get link for invalid entity type (%s).", m_PBaseEntity->getName());
        return 0;
    }

    return static_cast<CMobEntity*>(m_PBaseEntity)->m_Link;
}

/************************************************************************
 *  Function: setLink()
 *  Purpose : Sets whether the mob can link or not
 *  Example : mob:setLink(1)
 *  Notes   :
 ************************************************************************/

void CLuaBaseEntity::setLink(uint8 link)
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Attempting to set link for invalid entity type (%s).", m_PBaseEntity->getName());
        return;
    }

    static_cast<CMobEntity*>(m_PBaseEntity)->m_Link = link;
}

/************************************************************************
 *  Function: getRoamFlags()
 *  Purpose : Returns the current mob roam flags
 *  Example : mob:getRoamFlags()
 ************************************************************************/

auto CLuaBaseEntity::getRoamFlags() -> xi::RoamFlag
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Attempting to get roam flags for invalid entity type (%s).", m_PBaseEntity->getName());
        return xi::RoamFlag::None;
    }

    return static_cast<CMobEntity*>(m_PBaseEntity)->m_roamFlags;
}

/************************************************************************
 *  Function: setRoamFlags()
 *  Purpose : Sets roam flags for a mob
 *  Example : mob:setRoamFlags(bit.bor(mob:getRoamFlags(), xi.roamFlag.STEALTH))
 ************************************************************************/

void CLuaBaseEntity::setRoamFlags(xi::RoamFlag newRoamFlags)
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Attempting to set roam flags for invalid entity type (%s).", m_PBaseEntity->getName());
        return;
    }

    static_cast<CMobEntity*>(m_PBaseEntity)->m_roamFlags = newRoamFlags;
}

/************************************************************************
 *  Function: getTarget()
 *  Purpose : Return Battle Target entity
 *  Example : mob:getTarget(); pet:getTarget(); if not v:getTarget() then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getTarget() -> CBaseEntity*
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return nullptr;
    }

    auto* PBattleTarget{ static_cast<CBattleEntity*>(m_PBaseEntity)->battleTarget().resolve() };

    if (PBattleTarget)
    {
        return PBattleTarget;
    }

    return nullptr;
}

/************************************************************************
 *  Function: updateTarget()
 *  Purpose : Direct's Mob's attention to the PC with highest Enmity
 *  Example : mob:updateTarget()
 *  Notes   : Not in scripts, but can be called to force an Enmity check?
 ************************************************************************/

void CLuaBaseEntity::updateTarget()
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Attempting to update target for invalid entity type (%s).", m_PBaseEntity->getName());
        return;
    }

    auto*          PMobEntity = static_cast<CMobEntity*>(m_PBaseEntity);
    CBattleEntity* PTarget    = PMobEntity->PEnmityContainer->GetHighestEnmity();

    if (PTarget)
    {
        PMobEntity->PAI->ChangeTarget(PTarget->entityId());
    }
}

/************************************************************************
 *  Function: getEnmityList()
 *  Purpose : Returns a Lua table list of PC's with active enmity
 *  Example : local targets = mob:getEnmityList()
 *  Notes   : Used in Tame and special Mob abilities
 ************************************************************************/

auto CLuaBaseEntity::getEnmityList() -> sol::table
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Attempting to get enmity list for invalid entity type (%s).", m_PBaseEntity->getName());
        return sol::lua_nil;
    }

    EnmityList_t* enmityList = static_cast<CMobEntity*>(m_PBaseEntity)->PEnmityContainer->GetEnmityList();

    if (enmityList)
    {
        auto table = lua.create_table();
        for (const auto& member : *enmityList)
        {
            if (member.second.PEnmityOwner)
            {
                auto subTable = lua.create_table();

                subTable["entity"]   = CLuaBaseEntity(member.second.PEnmityOwner);
                subTable["ce"]       = member.second.CE;
                subTable["ve"]       = member.second.VE;
                subTable["active"]   = member.second.active;
                subTable["tameable"] = static_cast<CMobEntity*>(m_PBaseEntity)->PEnmityContainer->IsTameable();

                table.add(subTable);
            }
        }

        return table;
    }

    return {};
}

/************************************************************************
 *  Function: getTrickAttackChar()
 *  Purpose : Returns the character who is eligible for Trick Attack to be applied against
 *  Example : local taChar = player:getTrickAttackChar(target)
 *  Notes   : For some reason, only used in Jump/High-Jump?
 ************************************************************************/

auto CLuaBaseEntity::getTrickAttackChar(CLuaBaseEntity* PLuaBaseEntity) -> CBaseEntity*
{
    if (CBattleEntity* PMob = dynamic_cast<CBattleEntity*>(PLuaBaseEntity->GetBaseEntity()))
    {
        CBattleEntity* taTarget = battleutils::getAvailableTrickAttackChar(static_cast<CBattleEntity*>(m_PBaseEntity), PMob);
        if (taTarget)
        {
            return taTarget;
        }
    }

    return nullptr;
}

/************************************************************************
 *  Function: actionQueueEmpty()
 *  Purpose : Returns true if a Mob's action queue is empty
 *  Example : if mob:actionQueueEmpty() then
 *  Notes   : See: scripts/zones/Temenos/mobs/Proto-Ultima.lua
 ************************************************************************/

auto CLuaBaseEntity::actionQueueEmpty() -> bool
{
    return m_PBaseEntity->PAI->QueueEmpty();
}

/************************************************************************
 *  Function: castSpell()
 *  Purpose : Prompts an NPC or Mob entity to cast a specified spell
 *  Example : mob:castSpell(spell)
 *  Notes   : Currently only used by a few select mobs
 ************************************************************************/

void CLuaBaseEntity::castSpell(const sol::object& spell, const sol::object& entity)
{
    if (spell != sol::lua_nil)
    {
        xi::Spell spellid = spell.as<xi::Spell>();
        uint16    targid  = 0;

        if (entity != sol::lua_nil)
        {
            CLuaBaseEntity* PLuaBaseEntity = entity.as<CLuaBaseEntity*>();
            if (PLuaBaseEntity->m_PBaseEntity)
            {
                targid = PLuaBaseEntity->m_PBaseEntity->targid;
            }
        }

        // clang-format off
        m_PBaseEntity->PAI->QueueAction(queueAction_t(0ms, true,
        [targid, spellid](auto PEntity)
        {
            CMobEntity* PMobEntity = dynamic_cast<CMobEntity*>(PEntity);

            // Always delete recast of spell if mob
            if (PMobEntity)
            {
                PMobEntity->PRecastContainer->Del(xi::RecastType::Magic, static_cast<xi::Recast>(spellid));
            }

            if (targid)
            {
                PEntity->PAI->Cast(EntityId(PEntity->GetEntity(targid)), spellid);
            }
            else if (PMobEntity)
            {
                PEntity->PAI->Cast(PMobEntity->battleTarget(), spellid);
            }
        }));
        // clang-format on
    }
    else
    {
        // clang-format off
        m_PBaseEntity->PAI->QueueAction(queueAction_t(0ms, true,
        [](auto PEntity)
        {
            if (dynamic_cast<CMobEntity*>(PEntity))
            {
                static_cast<CMobController*>(PEntity->PAI->GetController())->TryCastSpell();
            }
        }));
        // clang-format on
    }
}

/************************************************************************
 *  Function: useJobAbility()
 *  Purpose : Instruct a Mob to use a specified Job Ability
 *  Example : wyvern:useJobAbility(xi.jobAbility.SUPER_CLIMB, wyvern) -- Specifying pet to use
 *  Notes   : Inserts directly into queue stack with 0ms delay,
 *  and checks queue for immediate use.
 ************************************************************************/

void CLuaBaseEntity::useJobAbility(uint16 skillID, const sol::object& pet)
{
    EntityId targetId{};

    if ((pet != sol::lua_nil) && pet.is<CLuaBaseEntity*>())
    {
        CLuaBaseEntity* PLuaBaseEntity = pet.as<CLuaBaseEntity*>();
        targetId                       = EntityId(PLuaBaseEntity->m_PBaseEntity);
    }

    // clang-format off
    m_PBaseEntity->PAI->QueueAction(queueAction_t(0ms, true, [targetId, skillID](auto PEntity)
    {
        if (targetId.resolve<CBattleEntity>())
        {
            PEntity->PAI->Ability(targetId, skillID);
        }
        else if (dynamic_cast<CMobEntity*>(PEntity))
        {
            PEntity->PAI->Ability(static_cast<CMobEntity*>(PEntity)->battleTarget(), skillID);
        }
    }));
    // clang-format on

    // Check queue immediately in case of 0 ms delay abilities
    m_PBaseEntity->PAI->checkQueueImmediately();
}

/************************************************************************
 *  Function: useMobAbility()
 *  Purpose : Uses a specified Mob Ability or the next one ready in the que
 *  Example : automation:useMobAbility(2132, automation) --Specifying pet
 *  Notes   : Use single variable (Ability ID only) for base entity only
 ************************************************************************/

void CLuaBaseEntity::useMobAbility(sol::variadic_args va)
{
    if (m_PBaseEntity->objtype != TYPE_TRUST && m_PBaseEntity->objtype != TYPE_MOB && m_PBaseEntity->objtype != TYPE_PET)
    {
        ShowWarning("Entity is not a Trust, Mob, or Pet (%s).", m_PBaseEntity->getName());
        return;
    }

    if (va.size() == 0)
    {
        // clang-format off
        m_PBaseEntity->PAI->QueueAction(queueAction_t(0ms, true, [](auto PEntity)
        {
            if (dynamic_cast<CMobEntity*>(PEntity))
            {
                static_cast<CMobController*>(PEntity->PAI->GetController())->MobSkill();
            }
        }));
        // clang-format on
        return;
    }

    auto     skillid{ va.get<xi::MobSkill>(0) };
    EntityId targetId{};
    auto*    PMobSkill{ battleutils::GetMobSkill(skillid) };

    if (!PMobSkill)
    {
        return;
    }

    if (va.size() >= 2)
    {
        CLuaBaseEntity* PLuaBaseEntity = va.get<CLuaBaseEntity*>(1);
        targetId                       = PLuaBaseEntity ? EntityId(PLuaBaseEntity->m_PBaseEntity) : EntityId{};
    }

    Maybe<timer::duration> castTimeOverride = std::nullopt;
    if (va.size() >= 3)
    {
        if (va.get_type(2) == sol::type::number)
        {
            castTimeOverride.emplace(std::chrono::milliseconds(va.get<uint32_t>(2)));
        }
    }

    bool ignoreDistance = false;
    if (va.size() >= 4)
    {
        if (va.get_type(3) == sol::type::boolean)
        {
            ignoreDistance = va.get<bool>(3);
        }
    }

    // clang-format off
    m_PBaseEntity->PAI->QueueAction(queueAction_t(0ms, true, [targetId, skillid, PMobSkill, castTimeOverride, ignoreDistance](auto PEntity)
    {
        auto  mobObj  = dynamic_cast<CMobEntity*>(PEntity);
        auto* PTarget = targetId.resolve<CBattleEntity>();

        // has both a valid target (specified by user and mob)
        if (PTarget && mobObj)
        {
            float currentDistance = distance(mobObj->loc.p, PTarget->loc.p);
            if (ignoreDistance || currentDistance <= PMobSkill->getDistance())
            {
                PEntity->PAI->MobSkill(targetId, skillid, castTimeOverride);
            }
        }
        // does not have a specified target so default to current battle target
        else if (mobObj)
        {
            // Self-centered AoE uses self as target
            // NOLINTBEGIN(bugprone-branch-clone): self-target branches are ordered by priority.
            if (PMobSkill->getAoe() == static_cast<uint8>(AOE_RADIUS::ATTACKER))
            {
                PEntity->PAI->MobSkill(PEntity->entityId(), skillid, castTimeOverride);
            }
            else if ((PMobSkill->getValidTargets() & xi::TargetType::Enemy) != xi::TargetType::None)
            {
                auto defaultTarget = mobObj->GetBattleTarget();
                if (defaultTarget)
                {
                    // check distance from player or mob will use TP move and 'lock' itself
                    float currentDistance = distance(mobObj->loc.p, defaultTarget->loc.p);
                    if (ignoreDistance || currentDistance <= PMobSkill->getDistance())
                    {
                        PEntity->PAI->MobSkill(defaultTarget->entityId(), skillid, castTimeOverride);
                    }
                }
            }
            else if ((PMobSkill->getValidTargets() & xi::TargetType::Self) != xi::TargetType::None)
            {
                PEntity->PAI->MobSkill(PEntity->entityId(), skillid, castTimeOverride);
            }
            // NOLINTEND(bugprone-branch-clone)
        }
    }));
    // clang-format on
}

/************************************************************************
 *  Function: usePetAbility()
 *  Purpose : Instruct a Pet to use a specified Job Ability
 *  Example : pet:usePetAbility(xi.ability.PERFECT_DEFENSE, pet)
 *  Notes   : Inserts directly into queue stack with 0ms delay,
 *  and checks queue for immediate use.
 ************************************************************************/

void CLuaBaseEntity::usePetAbility(uint16 skillId, const sol::object& target) const
{
    EntityId targetId{};

    // Don't queue an ability if we're not in auto attack state or no state
    if (!m_PBaseEntity->PAI->IsCurrentState<CAttackState>() && !m_PBaseEntity->PAI->IsStateStackEmpty())
    {
        return;
    }

    // Don't queue an ability if we are unable to act
    if (auto PBattleEntity = dynamic_cast<CBattleEntity*>(m_PBaseEntity); PBattleEntity && PBattleEntity->StatusEffectContainer->HasPreventActionEffect())
    {
        return;
    }

    if (!battleutils::GetPetSkill(skillId))
    {
        return;
    }

    if ((target != sol::lua_nil) && target.is<CLuaBaseEntity*>())
    {
        const auto* PLuaBaseEntity = target.as<CLuaBaseEntity*>();
        targetId                   = EntityId(PLuaBaseEntity->m_PBaseEntity);
    }

    // clang-format off
    m_PBaseEntity->PAI->QueueAction(queueAction_t(0ms, true, [targetId, skillId](auto PEntity)
    {
        // TODO: Is the resolution here relevant?
        if (targetId.resolve<CBattleEntity>())
        {
            PEntity->PAI->PetSkill(targetId, skillId);
        }
        else if (dynamic_cast<CMobEntity*>(PEntity))
        {
            PEntity->PAI->PetSkill(static_cast<CMobEntity*>(PEntity)->battleTarget(), skillId);
        }
    }));
    // clang-format on

    // Check queue immediately in case of 0 ms delay abilities
    m_PBaseEntity->PAI->checkQueueImmediately();
}

/************************************************************************
 *  Function: getAbilityDistance()
 *  Purpose : Returns the distance for a specified ability from data/mob_skills.yaml
 *  Example : mob:getAbilityDistance(xi.mobSkill.KICK_OUT)
 *  Notes   : Uses Ability ID Only
 ************************************************************************/
auto CLuaBaseEntity::getAbilityDistance(const xi::MobSkill skillID) -> float
{
    auto* PMobSkill = battleutils::GetMobSkill(skillID);

    if (PMobSkill == nullptr)
    {
        ShowWarning("Invalid SkillID (%d) returned null, returning 0 for distance.", std::to_underlying(skillID));
        return 0.0f;
    }

    return PMobSkill->getDistance();
}

/************************************************************************
 *  Function: hasTPMoves()
 *  Purpose : Returns true if a Mob has TP moves in its skill list
 *  Example : if mob:hasTPMoves() then
 ************************************************************************/

auto CLuaBaseEntity::hasTPMoves() -> bool
{
    if ((m_PBaseEntity->objtype == TYPE_NPC) || (m_PBaseEntity->objtype == TYPE_PC))
    {
        ShowWarning("Non-Mob passed into function.");
        return false;
    }

    auto* PMob = dynamic_cast<CMobEntity*>(m_PBaseEntity);
    if (!PMob)
    {
        return false;
    }

    uint16 skillListID = static_cast<uint16>(PMob->getMobMod(xi::MobMod::SkillList));
    if (skillListID == 0)
    {
        skillListID = PMob->m_MobSkillList;
    }

    const auto& MobSkills = battleutils::GetMobSkillList(skillListID);
    return !MobSkills.empty();
}

/************************************************************************
 *  Function: drawIn()
 *  Purpose : Draws in the target, or current target if not specified
 *  Example : mob:drawIn()     mob:drawIn(player, 0, 0, {x=100, y=0, z=200, rot=64})
 *  Notes   : Draws in a player even if within the draw-in leash
 *            Optional 4th parameter: custom position table to draw to (instead of mob position)
 *  TODO    : Cleanup and centralize all draw-in functions
 ************************************************************************/
void CLuaBaseEntity::drawIn(const sol::variadic_args& va) const
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowError("Attempting to draw-in from non-mob entity: %s", m_PBaseEntity->getName());
        return;
    }

    const auto mobObj = static_cast<CMobEntity*>(m_PBaseEntity);

    if (va.size() == 0)
    {
        const auto defaultTarget = mobObj->GetBattleTarget();

        if (defaultTarget == nullptr || !defaultTarget->loc.zone)
        {
            return;
        }

        battleutils::DrawIn(defaultTarget, mobObj->loc.p, 0, 0);
        return;
    }

    const CLuaBaseEntity* PLuaBaseEntity = va.get<CLuaBaseEntity*>(0);
    const float           offset         = va.get<float>(1);
    const float           degrees        = va.get<float>(2);
    const sol::object     customPosObj   = va.get<sol::object>(3);

    if (!PLuaBaseEntity)
    {
        ShowError("Attempt to draw-in non-valid target.");
        return;
    }

    CBaseEntity*   PBaseEntity = PLuaBaseEntity->m_PBaseEntity;
    CBattleEntity* PTarget     = nullptr;

    if (PBaseEntity && PBaseEntity->loc.zone && PBaseEntity->getZone() == m_PBaseEntity->getZone())
    {
        PTarget = dynamic_cast<CBattleEntity*>(PBaseEntity);
    }

    if (PTarget)
    {
        position_t drawInPos = mobObj->loc.p;

        // If a custom position table is provided, use it instead of mob's position
        if (customPosObj.valid() && customPosObj.is<sol::table>())
        {
            sol::table posTable = customPosObj.as<sol::table>();
            drawInPos.x         = posTable.get_or("x", mobObj->loc.p.x);
            drawInPos.y         = posTable.get_or("y", mobObj->loc.p.y);
            drawInPos.z         = posTable.get_or("z", mobObj->loc.p.z);
            drawInPos.rotation  = posTable.get_or("rot", mobObj->loc.p.rotation);
        }

        battleutils::DrawIn(PTarget, drawInPos, offset, degrees);
    }
}

/************************************************************************
 *  Function: weaknessTrigger()
 *  Purpose : Triggers the weakness of a mob to an active state
 *  Example : mob:weaknessTrigger(1)
 *  Notes   : Used in scripts/mixins/abyssea_nm.lua
 ************************************************************************/

void CLuaBaseEntity::weaknessTrigger(uint8 level)
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Attempting to trigger weakness for invalid entity type (%s).", m_PBaseEntity->getName());
        return;
    }

    mobutils::WeaknessTrigger(m_PBaseEntity, static_cast<WeaknessType>(level));
}

/************************************************************************
 *  Function: restoreFromChest()
 *  Purpose : adding effects for restore chests in abyssea
 *  Example : player:restoreFromChest(npc,0)
 *  1 = restore HP effect, 2 = restore MP effect
 ************************************************************************/

void CLuaBaseEntity::restoreFromChest(CLuaBaseEntity* PLuaBaseEntity, uint32 restoreType)
{
    CCharEntity* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    if (PLuaBaseEntity != nullptr)
    {
        CBaseEntity* PTarget = PLuaBaseEntity->GetBaseEntity();

        ActionAnimation animationID  = ActionAnimation::None;
        int             messageParam = 0;
        xi::MsgBasic    messageID    = xi::MsgBasic::None;
        int             addedHP      = 0;
        int             addedMP      = 0;

        if (PChar->animation != xi::Animation::Death)
        {
            addedHP = PChar->GetMaxHP() - PChar->health.hp;
            addedMP = PChar->GetMaxMP() - PChar->health.mp;

            switch (restoreType)
            {
                case 1:
                    messageParam = addedHP;
                    messageID    = xi::MsgBasic::TargetRegainsHp;
                    animationID  = ActionAnimation::RegainHP;
                    break;
                case 2:
                    messageParam = addedMP;
                    messageID    = xi::MsgBasic::TargetRegainsMp;
                    animationID  = ActionAnimation::RegainMP;
                    break;
            }

            auto Action = action_t{
                .actorId    = PTarget->id,
                .actiontype = ActionCategory::MobSkillFinish,
                .targets    = {
                    {
                        .actorId = PChar->id,
                        .results = {
                            {
                                .animation = animationID,
                                .param     = messageParam,
                                .messageID = messageID,
                            },
                        },
                    },
                },
            };

            if (PTarget->loc.zone)
            {
                PTarget->loc.zone->PushPacket(PTarget, CHAR_INRANGE, std::make_unique<GP_SERV_COMMAND_BATTLE2>(Action));
            }
        }
    }
}

/************************************************************************
 *  Function: hasPreventActionEffect()
 *  Purpose : Returns true if a non-NPC entity has a preventative status effect
 *  Example : if not pet:hasPreventActionEffect() then
 *  Notes   : Used in scripts/actions/abilities/stay.lua
 ************************************************************************/

auto CLuaBaseEntity::hasPreventActionEffect() -> bool
{
    if (m_PBaseEntity->objtype == TYPE_NPC)
    {
        ShowWarning("Invalid Entity (NPC: %s) calling function.", m_PBaseEntity->getName());
        return false;
    }

    return static_cast<CBattleEntity*>(m_PBaseEntity)->StatusEffectContainer->HasPreventActionEffect();
}

/************************************************************************
 *  Function: stun()
 *  Purpose : Stuns an entity for a specified amount of time (in ms)
 *  Example : mob:stun(5000) -- Stun for 5 seconds
 *  Notes   : To Do: Change to seconds for standardization?
 ************************************************************************/

void CLuaBaseEntity::stun(uint32 milliseconds)
{
    m_PBaseEntity->PAI->Inactive(std::chrono::milliseconds(milliseconds), false);
}

/************************************************************************
 *  Function: untargetableAndUnactionable()
 *  Purpose : Puts an entity into a stun state
 *            Also disallows them from being targed as part of a check in PAI->TargetFind
 *  Example : mob:stun(5000) -- Stun for 5 seconds
 *  Notes   : To Do: Change to seconds for standardization?
 ************************************************************************/

void CLuaBaseEntity::untargetableAndUnactionable(uint32 milliseconds)
{
    m_PBaseEntity->PAI->Untargetable(std::chrono::milliseconds(milliseconds), false);
}

void CLuaBaseEntity::tryHitInterrupt(CLuaBaseEntity* attacker)
{
    if (attacker)
    {
        auto* defenderBattle = dynamic_cast<CBattleEntity*>(m_PBaseEntity);
        auto* attackerBattle = dynamic_cast<CBattleEntity*>(attacker->GetBaseEntity());

        if (defenderBattle && attackerBattle)
        {
            defenderBattle->TryHitInterrupt(attackerBattle);
        }
    }
}

/************************************************************************
 *  Function: getPool()
 *  Purpose : Returns a Mob's Pool ID integer
 *  Example : if mob:getPool() = 4006 then
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getPool() -> uint32
{
    if (m_PBaseEntity->objtype == TYPE_MOB || m_PBaseEntity->objtype == TYPE_TRUST)
    {
        CMobEntity* PMob = static_cast<CMobEntity*>(m_PBaseEntity);
        return PMob->m_Pool;
    }

    return 0;
}

/************************************************************************
 *  Function: getDropID()
 *  Purpose : Returns the integer Drop ID assigned to a Mob
 *  Example : local DropID = mob:getDropID()
 ************************************************************************/

auto CLuaBaseEntity::getDropID() -> uint32
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Attempting to get drop id for invalid entity type (%s).", m_PBaseEntity->getName());
        return 0;
    }

    return static_cast<CMobEntity*>(m_PBaseEntity)->m_DropID;
}

/************************************************************************
 *  DEPRECATED: Use target:addListener("ITEM_DROPS", ...) instead.
 *  Function: setDropID()
 *  Purpose : Permanently changes the Drop ID assigned to a Mob
 *  Example : target:setDropID(2408)
 *  Notes   : Useful for situations where drops only occur from conditions
 ************************************************************************/

void CLuaBaseEntity::setDropID(uint32 dropID)
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Attempting to set drop id for invalid entity type (%s).", m_PBaseEntity->getName());
        return;
    }

    auto* PMob = static_cast<CMobEntity*>(m_PBaseEntity);

    // A numbered list replaces whatever the mob's own data gave it.
    PMob->m_DropID   = dropID;
    PMob->m_DropList = nullptr;
}

/************************************************************************
 *  Function: addTreasure()
 *  Purpose : Manually adds treasure to a party's treasure pool
 *  Example : targ:addTreasure(itemId, dropper)
 ************************************************************************/

void CLuaBaseEntity::addTreasure(uint16 itemID, const sol::object& arg1, const sol::object& arg2)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("Invalid entity type calling function (%s).", m_PBaseEntity->getName());
        return;
    }

    CCharEntity* PChar = static_cast<CCharEntity*>(m_PBaseEntity);

    if (itemID == 0)
    {
        return;
    }

    if (PChar->PTreasurePool != nullptr)
    {
        if ((arg1 != sol::lua_nil) && arg1.is<CLuaBaseEntity*>())
        {
            uint16 droprate = (arg2 != sol::lua_nil) ? arg2.as<uint16>() : 1000;

            // The specified PEntity can be a Mob or NPC
            CLuaBaseEntity* PLuaBaseEntity = arg1.as<CLuaBaseEntity*>();
            CBaseEntity*    PEntity        = PLuaBaseEntity->GetBaseEntity();

            charutils::DistributeItem(PChar, PEntity, itemID, droprate);
        }
        else // Entity can be nullptr - this is intentional
        {
            uint16 droprate = (arg1 != sol::lua_nil) ? arg1.as<uint16>() : 1000;

            charutils::DistributeItem(PChar, nullptr, itemID, droprate);
        }
    }
}

/************************************************************************
 *  Function: getTreasurePool()
 *  Purpose : Returns PC treasure pool
 *  Example : player:getTreasurePool()
 *  Notes   :
 ************************************************************************/

auto CLuaBaseEntity::getTreasurePool() -> CTreasurePool*
{
    if (const auto PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        return PChar->PTreasurePool;
    }

    return nullptr;
}

/************************************************************************
 *  Function: getStealItem()
 *  Purpose : Used to return the Item ID of a mob's item which can be stolen
 *  Example : local steamItem = target:getStealItem()
 *  Notes   : Used only in Thief quest and Maat
 ************************************************************************/

auto CLuaBaseEntity::getStealItem() -> uint16
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Attempting to get steal item for invalid entity type (%s).", m_PBaseEntity->getName());
        return 0;
    }

    auto* PMob = static_cast<CMobEntity*>(m_PBaseEntity);

    if (PMob)
    {
        const DropList_t* PDropList = PMob->dropList();

        if (PDropList && !PMob->m_ItemStolen)
        {
            // Steal item randomly selected from steal drop table
            std::vector<uint16> items;

            for (const DropItem_t& drop : PDropList->Items)
            {
                if (drop.DropType == DROP_STEAL)
                {
                    items.emplace_back(drop.ItemID);
                }
            }

            if (!items.empty())
            {
                return xirand::GetRandomElement(items);
            }
        }
    }

    return 0;
}

/************************************************************************
 *  Function: getDespoilItem()
 *  Purpose : Return the ID of one random despoilable item.
 *  Example : local despoilItem = target:getDespoilItem()
 *  Notes   : Defaults to getStealItem() if no despoil item exists
 ************************************************************************/

auto CLuaBaseEntity::getDespoilItem() -> uint16
{
    const auto* PMob = dynamic_cast<CMobEntity*>(m_PBaseEntity);
    if (!PMob)
    {
        ShowWarning("Attempting to get despoil item for invalid entity type (%s).", m_PBaseEntity->getName());
        return 0;
    }

    const DropList_t* PDropList = PMob->dropList();

    if (PDropList && !PMob->m_ItemDespoiled)
    {
        std::vector<DropItem_t> despoilableItems;

        for (const DropItem_t& drop : PDropList->Items)
        {
            if (drop.DropType == DROP_DESPOIL)
            {
                despoilableItems.emplace_back(drop);
            }
        }

        if (!despoilableItems.empty())
        {
            return xirand::GetRandomElement(despoilableItems).ItemID;
        }
    }

    return this->getStealItem();
}

/************************************************************************
 *  Function: getDespoilDebuff()
 *  Purpose : Used to get a status effect id to apply to a mob on successful despoil
 *  Example : local effect = player:getDespoilDebuff()
 *  Notes   : Check what happens if 0 is returned instead of nil
 ************************************************************************/

auto CLuaBaseEntity::getDespoilDebuff(uint16 itemID) -> uint16
{
    return luautils::GetDespoilDebuff(itemID);
}

/************************************************************************
 *  Function: itemStolen()
 *  Purpose : Flags a mob's item as stolen or not
 *  Example : target:itemStolen(true)
 *  Notes   : Used in scripts/globals/job_utils/thief.lua and QM NM popping code
 ************************************************************************/

void CLuaBaseEntity::itemStolen(bool stolen)
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Attempting to flag stolen item for invalid entity type (%s).", m_PBaseEntity->getName());
        return;
    }

    static_cast<CMobEntity*>(m_PBaseEntity)->m_ItemStolen = stolen;
    return;
}

/************************************************************************
 *  Function: itemDespoiled()
 *  Purpose : Flags a mob's item as despoiled or not
 *  Example : target:itemDespoiled()
 *  Notes   : Used in scripts/globals/job_utils/thief.lua and and QM NM popping code
 ************************************************************************/

void CLuaBaseEntity::itemDespoiled(bool despoiled)
{
    if (m_PBaseEntity->objtype != TYPE_MOB)
    {
        ShowWarning("Attempting to flag despoiled item for invalid entity type (%s).", m_PBaseEntity->getName());
        return;
    }

    static_cast<CMobEntity*>(m_PBaseEntity)->m_ItemDespoiled = despoiled;
}

/************************************************************************
 *  Function: getTHlevel()
 *  Purpose : Return mob's current Treasure Hunter tier
 *  Example : local TH = target:getTHlevel()
 ************************************************************************/

auto CLuaBaseEntity::getTHlevel() -> int16
{
    if (m_PBaseEntity->objtype == TYPE_MOB)
    {
        CMobEntity* PMob = static_cast<CMobEntity*>(m_PBaseEntity);
        return PMob->m_THLvl;
    }
    return 0;
}

/************************************************************************
 *  Function: setTHlevel()
 *  Purpose : set mob's Treasure Hunter tier
 *  Example : target:setTHlevel(5)
 ************************************************************************/

void CLuaBaseEntity::setTHlevel(int16 newLevel)
{
    if (m_PBaseEntity->objtype == TYPE_MOB)
    {
        CMobEntity* PMob = static_cast<CMobEntity*>(m_PBaseEntity);
        PMob->m_THLvl    = newLevel;
    }
}

/************************************************************************
 *  Function: getAvailableTraverserStones()
 *  Purpose : Returns the number of Traverser Stones available for claim
 *  Note: Does not yet account for KI reduction
 ************************************************************************/

auto CLuaBaseEntity::getAvailableTraverserStones() -> uint32
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        return 0;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    return charutils::getAvailableTraverserStones(PChar);
}

/************************************************************************
 *  Function: getTraverserEpoch()
 *  Purpose : Returns the number of Traverser Stones claimed by the player
 ************************************************************************/

auto CLuaBaseEntity::getTraverserEpoch() -> uint32
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        return 0;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    return earth_time::timestamp(charutils::getTraverserEpoch(PChar));
}

/************************************************************************
 *  Function: setTraverserEpoch()
 *  Purpose : Returns the number of Traverser Stones claimed by the player
 ************************************************************************/

void CLuaBaseEntity::setTraverserEpoch()
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    charutils::setTraverserEpoch(PChar);
}

/************************************************************************
 *  Function: getClaimedTraverserStones()
 *  Purpose : Returns the number of Traverser Stones claimed by the player
 ************************************************************************/

auto CLuaBaseEntity::getClaimedTraverserStones() -> uint32
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        return 0;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    return charutils::getClaimedTraverserStones(PChar);
}

/************************************************************************
 *  Function: addClaimedTraverserStones()
 *  Purpose : Increments number of Traverser Stones claimed by the player
 ************************************************************************/

void CLuaBaseEntity::addClaimedTraverserStones(uint16 numStones)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    charutils::addClaimedTraverserStones(PChar, numStones);
}

/************************************************************************
 *  Function: setClaimedTraverserStones()
 *  Purpose : Sets number of Traverser Stones claimed by the player.
 ************************************************************************/

void CLuaBaseEntity::setClaimedTraverserStones(uint16 totalStones)
{
    if (m_PBaseEntity->objtype != TYPE_PC)
    {
        return;
    }

    auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
    charutils::setClaimedTraverserStones(PChar, totalStones);
}

/************************************************************************
 *  Function: getHistory()
 *  Purpose : Gets a single entry of character history statistics
 *  Example : player:getHistory(xi.history.enemiesDefeated) -- Returns the relevant stat
 *  Notes   : This will return whatever is cached at runtime, not the contents of the db!
 ************************************************************************/

auto CLuaBaseEntity::getHistory(uint8 index) -> uint32
{
    uint32 outStat = 0;
    if (m_PBaseEntity->objtype == TYPE_PC)
    {
        auto* PChar = static_cast<CCharEntity*>(m_PBaseEntity);
        switch (index)
        {
            case ENEMIES_DEFEATED:
                outStat = PChar->m_charHistory.enemiesDefeated;
                break;
            case TIMES_KNOCKED_OUT:
                outStat = PChar->m_charHistory.timesKnockedOut;
                break;
            case MH_ENTRANCES:
                outStat = PChar->m_charHistory.mhEntrances;
                break;
            case JOINED_PARTIES:
                outStat = PChar->m_charHistory.joinedParties;
                break;
            case JOINED_ALLIANCES:
                outStat = PChar->m_charHistory.joinedAlliances;
                break;
            case SPELLS_CAST:
                outStat = PChar->m_charHistory.spellsCast;
                break;
            case ABILITIES_USED:
                outStat = PChar->m_charHistory.abilitiesUsed;
                break;
            case WS_USED:
                outStat = PChar->m_charHistory.wsUsed;
                break;
            case ITEMS_USED:
                outStat = PChar->m_charHistory.itemsUsed;
                break;
            case CHATS_SENT:
                outStat = PChar->m_charHistory.chatsSent;
                break;
            case NPC_INTERACTIONS:
                outStat = PChar->m_charHistory.npcInteractions;
                break;
            case BATTLES_FOUGHT:
                outStat = PChar->m_charHistory.battlesFought;
                break;
            case GM_CALLS:
                outStat = PChar->m_charHistory.gmCalls;
                break;
            case DISTANCE_TRAVELLED:
                outStat = PChar->m_charHistory.distanceTravelled;
                break;
            default:
                break;
        }
    }
    return outStat;
}

auto CLuaBaseEntity::getChocoboRaisingInfo() -> sol::table
{
    if (m_PBaseEntity == nullptr || m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("CLuaBaseEntity::getChocoboRaisingInfo() - Entity is null, or not PC.");
        return sol::lua_nil;
    }

    ShowDebugFmt("Getting Raising Chocobo Info ({})", m_PBaseEntity->getName());

    // Check to see if the user already has a chocobo
    {
        constexpr auto query = db::Query(
            "SELECT "
            "charid, "
            "first_name, "
            "last_name, "
            "sex, "
            "UNIX_TIMESTAMP(`created`), "
            "last_update_age, "
            "stage, "
            "location, "
            "color, "
            "allele1, "
            "allele2, "
            "allele3, "
            "strength, "
            "endurance, "
            "discernment, "
            "receptivity, "
            "affection, "
            "energy, "
            "satisfaction, "
            "conditions, "
            "ability1, "
            "ability2, "
            "personality, "
            "weather_preference, "
            "hunger, "
            "care_plan, "
            "held_item, "
            "locked_plan, "
            "appearance, "
            "walk_progress "
            "FROM char_chocobos WHERE charid = ? LIMIT 1");

        const auto rset = db::preparedStmt(query, m_PBaseEntity->id);
        if (!rset)
        {
            ShowDebug("SELECT Query failed");
            return sol::lua_nil;
        }

        if (rset->rowsCount() == 0)
        {
            ShowDebug("No Raised Chocobo information found");
            return sol::lua_nil;
        }

        if (rset->next())
        {
            auto table = lua.create_table();

            table["charid"]          = rset->get<uint32>("charid");
            table["first_name"]      = rset->get<std::string>("first_name");
            table["last_name"]       = rset->get<std::string>("last_name");
            table["sex"]             = rset->get<uint32>("sex");
            table["created"]         = rset->get<uint32>("UNIX_TIMESTAMP(`created`)");
            table["last_update_age"] = rset->get<uint32>("last_update_age");
            table["stage"]           = rset->get<uint32>("stage");
            table["location"]        = rset->get<uint32>("location");
            table["color"]           = rset->get<uint32>("color");

            table["allele1"] = rset->get<uint32>("allele1");
            table["allele2"] = rset->get<uint32>("allele2");
            table["allele3"] = rset->get<uint32>("allele3");

            table["strength"]    = rset->get<uint32>("strength");
            table["endurance"]   = rset->get<uint32>("endurance");
            table["discernment"] = rset->get<uint32>("discernment");
            table["receptivity"] = rset->get<uint32>("receptivity");

            table["affection"]          = rset->get<uint32>("affection");
            table["energy"]             = rset->get<uint32>("energy");
            table["satisfaction"]       = rset->get<uint32>("satisfaction");
            table["conditions"]         = rset->get<uint32>("conditions");
            table["ability1"]           = rset->get<uint32>("ability1");
            table["ability2"]           = rset->get<uint32>("ability2");
            table["personality"]        = rset->get<uint32>("personality");
            table["weather_preference"] = rset->get<uint32>("weather_preference");
            table["hunger"]             = rset->get<uint32>("hunger");

            table["care_plan"] = rset->get<uint32>("care_plan");
            table["held_item"] = rset->get<uint32>("held_item");

            table["locked_plan"]   = rset->get<uint32>("locked_plan");
            table["appearance"]    = rset->get<uint32>("appearance");
            table["walk_progress"] = rset->get<uint32>("walk_progress");

            return table;
        }
    }

    return sol::lua_nil;
}

auto CLuaBaseEntity::setChocoboRaisingInfo(const sol::table& table) -> bool
{
    if (m_PBaseEntity == nullptr || m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("CLuaBaseEntity::setChocoboRaisingInfo() - Entity is null, or not PC.");
        return false;
    }

    ShowDebugFmt("Setting Raising Chocobo Info ({})", m_PBaseEntity->getName());

    constexpr auto query = db::Query(
        "INSERT INTO char_chocobos SET "
        "charid = ?, "
        "first_name = ?, "
        "last_name = ?, "
        "sex = ?, "
        "created = FROM_UNIXTIME(?), "
        "last_update_age = ?, "
        "stage = ?, "
        "location = ?, "
        "color = ?, "
        "allele1 = ?, "
        "allele2 = ?, "
        "allele3 = ?, "
        "strength = ?, "
        "endurance = ?, "
        "discernment = ?, "
        "receptivity = ?, "
        "affection = ?, "
        "energy = ?, "
        "satisfaction = ?, "
        "conditions = ?, "
        "ability1 = ?, "
        "ability2 = ?, "
        "personality = ?, "
        "weather_preference = ?, "
        "hunger = ?, "
        "care_plan = ?, "
        "held_item = ?, "
        "locked_plan = ?, "
        "appearance = ?, "
        "walk_progress = ? "
        "ON DUPLICATE KEY UPDATE "
        "first_name = VALUES(first_name), "
        "last_name = VALUES(last_name), "
        "sex = VALUES(sex), "
        "created = VALUES(created), "
        "last_update_age = VALUES(last_update_age), "
        "stage = VALUES(stage), "
        "location = VALUES(location), "
        "color = VALUES(color), "
        "allele1 = VALUES(allele1), "
        "allele2 = VALUES(allele2), "
        "allele3 = VALUES(allele3), "
        "strength = VALUES(strength), "
        "endurance = VALUES(endurance), "
        "discernment = VALUES(discernment), "
        "receptivity = VALUES(receptivity), "
        "affection = VALUES(affection), "
        "energy = VALUES(energy), "
        "satisfaction = VALUES(satisfaction), "
        "conditions = VALUES(conditions), "
        "ability1 = VALUES(ability1), "
        "ability2 = VALUES(ability2), "
        "personality = VALUES(personality), "
        "weather_preference = VALUES(weather_preference), "
        "hunger = VALUES(hunger), "
        "care_plan = VALUES(care_plan), "
        "held_item = VALUES(held_item), "
        "locked_plan = VALUES(locked_plan), "
        "appearance = VALUES(appearance), "
        "walk_progress = VALUES(walk_progress)");

    const auto rset = db::preparedStmt(
        query,
        m_PBaseEntity->id,
        table.get_or<std::string>("first_name", "Chocobo"),
        table.get_or<std::string>("last_name", "Chocobo"),
        table.get_or<uint32>("sex", 0),
        table.get_or<uint32>("created", 0),
        table.get_or<uint32>("last_update_age", 0),
        table.get_or<uint32>("stage", 1),
        table.get_or<uint32>("location", 0),
        table.get_or<uint32>("color", 0),
        table.get_or<uint32>("allele1", 0),
        table.get_or<uint32>("allele2", 0),
        table.get_or<uint32>("allele3", 0),
        table.get_or<uint32>("strength", 0),
        table.get_or<uint32>("endurance", 0),
        table.get_or<uint32>("discernment", 0),
        table.get_or<uint32>("receptivity", 0),
        table.get_or<uint32>("affection", 0),
        table.get_or<uint32>("energy", 0),
        table.get_or<uint32>("satisfaction", 0),
        table.get_or<uint32>("conditions", 0),
        table.get_or<uint32>("ability1", 0),
        table.get_or<uint32>("ability2", 0),
        table.get_or<uint32>("personality", 0),
        table.get_or<uint32>("weather_preference", 0),
        table.get_or<uint32>("hunger", 0),
        table.get_or<uint32>("care_plan", 0),
        table.get_or<uint32>("held_item", 0),
        table.get_or<uint32>("locked_plan", 0),
        table.get_or<uint32>("appearance", 0),
        table.get_or<uint32>("walk_progress", 0));

    if (!rset)
    {
        ShowDebug("UPSERT Query failed");
        return false;
    }

    return true;
}

auto CLuaBaseEntity::deleteRaisedChocobo() -> bool
{
    if (m_PBaseEntity == nullptr || m_PBaseEntity->objtype != TYPE_PC)
    {
        ShowWarning("CLuaBaseEntity::deleteRaisedChocobo() - Entity is null, or not PC.");
        return false;
    }

    ShowDebugFmt("Deleting Raising Chocobo ({})", m_PBaseEntity->getName());

    const auto rset = db::preparedStmt("DELETE FROM char_chocobos WHERE charid = ? LIMIT 1", m_PBaseEntity->id);
    if (!rset)
    {
        ShowDebug("DELETE Query failed");
        return false;
    }

    return true;
}

void CLuaBaseEntity::clearActionQueue()
{
    if (m_PBaseEntity->PAI)
    {
        m_PBaseEntity->PAI->ClearActionQueue();
    }
}

void CLuaBaseEntity::clearTimerQueue()
{
    if (m_PBaseEntity->PAI)
    {
        m_PBaseEntity->PAI->ClearTimerQueue();
    }
}

void CLuaBaseEntity::setMannequinPose(uint16 itemID, uint8 race, uint8 pose)
{
    TracyZoneScoped;

    // Find the item in the player inventory and update the extra values
    if (auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        for (uint8 i = 0; i < MAX_CONTAINER_ID; ++i)
        {
            if (auto slot = PChar->getStorage(static_cast<xi::Container>(i))->SearchItem(itemID); slot != ERROR_SLOTID)
            {
                auto* item = PChar->getStorage(static_cast<xi::Container>(i))->GetItem(slot);
                if (item && item->getID() == itemID && item->isMannequin())
                {
                    if (auto* PMannequin = dynamic_cast<CItemFurnishing*>(item))
                    {
                        PMannequin->setMannequinRace(race);
                        PMannequin->setMannequinPose(pose);

                        constexpr auto query = db::Query(
                            "UPDATE char_inventory "
                            "SET extra = ? "
                            "WHERE charid = ? AND itemId = ? "
                            "LIMIT 1");

                        if (!db::preparedStmt(query, PMannequin->m_extra, PChar->id, PMannequin->getID()))
                        {
                            ShowError("lua_baseentity::setMannequinPose: Cannot insert item to database");
                        }
                    }
                    return; // We can exit here, since we found a matching mannequin and they can have only one of each
                }
            }
        }
    }
}

auto CLuaBaseEntity::getMannequinPose(uint16 itemID) -> uint8
{
    TracyZoneScoped;

    if (auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        for (uint8 i = 0; i < MAX_CONTAINER_ID; ++i)
        {
            if (auto slot = PChar->getStorage(static_cast<xi::Container>(i))->SearchItem(itemID); slot != ERROR_SLOTID)
            {
                auto* item = PChar->getStorage(static_cast<xi::Container>(i))->GetItem(slot);
                if (item && item->getID() == itemID && item->isMannequin())
                {
                    if (auto* PMannequin = dynamic_cast<CItemFurnishing*>(item))
                    {
                        return PMannequin->getMannequinPose();
                    }
                }
            }
        }
    }

    return 0;
}

// Fishing Contest Utilities

void CLuaBaseEntity::submitContestFish(uint32 score)
{
    if (auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        fishingcontest::SubmitFish(PChar, score);
    }
}

void CLuaBaseEntity::withdrawContestFish()
{
    if (auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        fishingcontest::WithdrawFish(PChar);
    }
}

auto CLuaBaseEntity::getContestScore() -> uint32
{
    if (auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        FishingContestEntry* PEntry = fishingcontest::GetPlayerEntry(PChar);
        if (PEntry != nullptr)
        {
            return PEntry->score;
        }
    }

    return 0;
}

auto CLuaBaseEntity::getContestRank() -> uint8
{
    if (auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        FishingContestEntry* PEntry = fishingcontest::GetPlayerEntry(PChar);
        if (PEntry != nullptr)
        {
            return PEntry->contestRank;
        }
    }

    return 0;
}

auto CLuaBaseEntity::getContestRewardStatus() -> sol::table
{
    auto reward = lua.create_table();

    // Default values for lua script
    reward["rank"]  = 0;
    reward["share"] = 0;

    if (auto PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        constexpr auto query = db::Query(
            "SELECT contestrank, share "
            "FROM   fishing_contest_entries "
            "WHERE  charid = ? "
            "AND    claimed != 1");

        const auto ret = db::preparedStmt(query, PChar->id);
        if (ret && ret->rowsCount() > 0 && ret->next())
        {
            reward["rank"]  = ret->get<uint8>("contestrank");
            reward["share"] = ret->get<uint8>("share");
        }
    }

    return reward;
}

auto CLuaBaseEntity::getContestRankHistory() -> sol::table
{
    auto table = lua.create_table();

    // Default values
    table["rank1"]     = 0;
    table["rank2"]     = 0;
    table["rank3"]     = 0;
    table["rank4to10"] = 0;

    if (auto PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        FishingContestHistory history = fishingcontest::GetFishingContestHistory(PChar);
        table["rank1"]                = history.rank1;
        table["rank2"]                = history.rank2;
        table["rank3"]                = history.rank3;
        table["rank4to10"]            = history.rank4;
    }

    return table;
}

void CLuaBaseEntity::claimContestReward()
{
    if (auto* PChar = dynamic_cast<CCharEntity*>(m_PBaseEntity))
    {
        fishingcontest::ClaimContestReward(PChar);
    }
}

//==========================================================//

void CLuaBaseEntity::Register()
{
    SOL_USERTYPE("CBaseEntity", CLuaBaseEntity);

    // Messaging System
    SOL_REGISTER("showText", CLuaBaseEntity::showText);
    SOL_REGISTER("messageText", CLuaBaseEntity::messageText);
    SOL_REGISTER("printToPlayer", CLuaBaseEntity::printToPlayer);
    SOL_REGISTER("printToArea", CLuaBaseEntity::printToArea);
    SOL_REGISTER("messageBasic", CLuaBaseEntity::messageBasic);
    SOL_REGISTER("messageName", CLuaBaseEntity::messageName);
    SOL_REGISTER("messagePublic", CLuaBaseEntity::messagePublic);
    SOL_REGISTER("messageSpecial", CLuaBaseEntity::messageSpecial);
    SOL_REGISTER("messageSystem", CLuaBaseEntity::messageSystem);
    SOL_REGISTER("messageCombat", CLuaBaseEntity::messageCombat);
    SOL_REGISTER("messageStandard", CLuaBaseEntity::messageStandard);
    SOL_REGISTER("customMenu", CLuaBaseEntity::customMenu);

    // Variables
    SOL_REGISTER("getCharVar", CLuaBaseEntity::getCharVar);
    SOL_REGISTER("getCharVarsWithPrefix", CLuaBaseEntity::getCharVarsWithPrefix);
    SOL_REGISTER("getCharVarsWithSuffix", CLuaBaseEntity::getCharVarsWithSuffix);
    SOL_REGISTER("setCharVar", CLuaBaseEntity::setCharVar);
    SOL_REGISTER("setCharVarExpiration", CLuaBaseEntity::setCharVarExpiration);
    SOL_REGISTER("getVar", CLuaBaseEntity::getCharVar); // Compatibility binding
    SOL_REGISTER("setVar", CLuaBaseEntity::setCharVar); // Compatibility binding
    SOL_REGISTER("incrementCharVar", CLuaBaseEntity::incrementCharVar);
    SOL_REGISTER("setVolatileCharVar", CLuaBaseEntity::setVolatileCharVar);
    SOL_REGISTER("getLocalVars", CLuaBaseEntity::getLocalVars);
    SOL_REGISTER("getLocalVar", CLuaBaseEntity::getLocalVar);
    SOL_REGISTER("setLocalVar", CLuaBaseEntity::setLocalVar);
    SOL_REGISTER("clearLocalVarsWithPrefix", CLuaBaseEntity::clearLocalVarsWithPrefix);
    SOL_REGISTER("resetLocalVars", CLuaBaseEntity::resetLocalVars);
    SOL_REGISTER("getData", CLuaBaseEntity::getData);
    SOL_REGISTER("resetData", CLuaBaseEntity::resetData);
    SOL_REGISTER("clearVarsWithPrefix", CLuaBaseEntity::clearVarsWithPrefix);
    SOL_REGISTER("getLastOnline", CLuaBaseEntity::getLastOnline);

    // Packets, Events, and Flags
    SOL_REGISTER("injectPacket", CLuaBaseEntity::injectPacket);
    SOL_REGISTER("injectActionPacket", CLuaBaseEntity::injectActionPacket);
    SOL_REGISTER("entityVisualPacket", CLuaBaseEntity::entityVisualPacket);
    SOL_REGISTER("entityAnimationPacket", CLuaBaseEntity::entityAnimationPacket);
    SOL_REGISTER("sendDebugPacket", CLuaBaseEntity::sendDebugPacket);
    SOL_REGISTER("sendLinkshellConcierge", CLuaBaseEntity::sendLinkshellConcierge);
    SOL_REGISTER("sendChocoboRace", CLuaBaseEntity::sendChocoboRace);

    SOL_REGISTER("startEvent", CLuaBaseEntity::startEvent);
    SOL_REGISTER("startCutscene", CLuaBaseEntity::startCutscene);
    SOL_REGISTER("startOptionalCutscene", CLuaBaseEntity::startOptionalCutscene);
    SOL_REGISTER("startEventString", CLuaBaseEntity::startEventString);
    SOL_REGISTER("updateEvent", CLuaBaseEntity::updateEvent);
    SOL_REGISTER("updateEventString", CLuaBaseEntity::updateEventString);
    SOL_REGISTER("getEventTarget", CLuaBaseEntity::getEventTarget);
    SOL_REGISTER("isInEvent", CLuaBaseEntity::isInEvent);
    SOL_REGISTER("release", CLuaBaseEntity::release);
    SOL_REGISTER("startSequence", CLuaBaseEntity::startSequence);
    SOL_REGISTER("didGetMessage", CLuaBaseEntity::didGetMessage);
    SOL_REGISTER("resetGotMessage", CLuaBaseEntity::resetGotMessage);

    SOL_REGISTER("getMoghouseFlag", CLuaBaseEntity::getMoghouseFlag);
    SOL_REGISTER("setMoghouseFlag", CLuaBaseEntity::setMoghouseFlag);
    SOL_REGISTER("needToZone", CLuaBaseEntity::needToZone);

    // Object Identification
    SOL_REGISTER("getID", CLuaBaseEntity::getID);
    SOL_REGISTER("getTargID", CLuaBaseEntity::getTargID);
    SOL_REGISTER("getCursorTarget", CLuaBaseEntity::getCursorTarget);

    SOL_REGISTER("getObjType", CLuaBaseEntity::getObjType);
    SOL_REGISTER("isPC", CLuaBaseEntity::isPC);
    SOL_REGISTER("isNPC", CLuaBaseEntity::isNPC);
    SOL_REGISTER("isMob", CLuaBaseEntity::isMob);
    SOL_REGISTER("isPet", CLuaBaseEntity::isPet);
    SOL_REGISTER("isTrust", CLuaBaseEntity::isTrust);
    SOL_REGISTER("isFellow", CLuaBaseEntity::isFellow);
    SOL_REGISTER("isAlly", CLuaBaseEntity::isAlly);

    // AI and Control
    SOL_REGISTER("initNpcAi", CLuaBaseEntity::initNpcAi);
    SOL_REGISTER("resetAI", CLuaBaseEntity::resetAI);
    SOL_REGISTER("getStatus", CLuaBaseEntity::getStatus);
    SOL_REGISTER("setStatus", CLuaBaseEntity::setStatus);
    SOL_REGISTER("getCurrentAction", CLuaBaseEntity::getCurrentAction);
    SOL_REGISTER("canUseAbilities", CLuaBaseEntity::canUseAbilities);

    SOL_REGISTER("lookAt", CLuaBaseEntity::lookAt);
    SOL_REGISTER("facePlayer", CLuaBaseEntity::facePlayer);
    SOL_REGISTER("clearTargID", CLuaBaseEntity::clearTargID);

    SOL_REGISTER("atPoint", CLuaBaseEntity::atPoint);
    SOL_REGISTER("pathTo", CLuaBaseEntity::pathTo);
    SOL_REGISTER("pathThrough", CLuaBaseEntity::pathThrough);
    SOL_REGISTER("isFollowingPath", CLuaBaseEntity::isFollowingPath);
    SOL_REGISTER("clearPath", CLuaBaseEntity::clearPath);
    SOL_REGISTER("continuePath", CLuaBaseEntity::continuePath);
    SOL_REGISTER("checkDistance", CLuaBaseEntity::checkDistance);
    SOL_REGISTER("wait", CLuaBaseEntity::wait);
    SOL_REGISTER("follow", CLuaBaseEntity::follow);
    SOL_REGISTER("hasFollowTarget", CLuaBaseEntity::hasFollowTarget);
    SOL_REGISTER("unfollow", CLuaBaseEntity::unfollow);
    SOL_REGISTER("canSee", CLuaBaseEntity::canSee);
    SOL_REGISTER("inWater", CLuaBaseEntity::inWater);

    SOL_REGISTER("openDoor", CLuaBaseEntity::openDoor);
    SOL_REGISTER("closeDoor", CLuaBaseEntity::closeDoor);

    SOL_REGISTER("addPeriodicTrigger", CLuaBaseEntity::addPeriodicTrigger);
    SOL_REGISTER("showNPC", CLuaBaseEntity::showNPC);
    SOL_REGISTER("hideNPC", CLuaBaseEntity::hideNPC);
    SOL_REGISTER("updateNPCHideTime", CLuaBaseEntity::updateNPCHideTime);

    SOL_REGISTER("getWeather", CLuaBaseEntity::getWeather);
    SOL_REGISTER("setWeather", CLuaBaseEntity::setWeather);

    // PC Instructions
    SOL_REGISTER("changeMusic", CLuaBaseEntity::changeMusic);
    SOL_REGISTER("sendMenu", CLuaBaseEntity::sendMenu);
    SOL_REGISTER("openGuildShop", CLuaBaseEntity::openGuildShop);
    SOL_REGISTER("clearGuildShop", CLuaBaseEntity::clearGuildShop);
    SOL_REGISTER("sendGuildClose", CLuaBaseEntity::sendGuildClose);
    SOL_REGISTER("openSendBox", CLuaBaseEntity::openSendBox);
    SOL_REGISTER("leaveGame", CLuaBaseEntity::leaveGame);
    SOL_REGISTER("sendEmote", CLuaBaseEntity::sendEmote);

    // Location and Positioning
    SOL_REGISTER("getWorldAngle", CLuaBaseEntity::getWorldAngle);
    SOL_REGISTER("getFacingAngle", CLuaBaseEntity::getFacingAngle);
    SOL_REGISTER("isFacing", CLuaBaseEntity::isFacing);
    SOL_REGISTER("isInfront", CLuaBaseEntity::isInfront);
    SOL_REGISTER("isBehind", CLuaBaseEntity::isBehind);
    SOL_REGISTER("isBeside", CLuaBaseEntity::isBeside);
    SOL_REGISTER("isToEntitysLeft", CLuaBaseEntity::isToEntitysLeft);
    SOL_REGISTER("isToEntitysRight", CLuaBaseEntity::isToEntitysRight);

    SOL_REGISTER("getZone", CLuaBaseEntity::getZone);
    SOL_REGISTER("getZoneID", CLuaBaseEntity::getZoneID);
    SOL_REGISTER("getZoneName", CLuaBaseEntity::getZoneName);
    SOL_REGISTER("hasVisitedZone", CLuaBaseEntity::hasVisitedZone);
    SOL_REGISTER("getPreviousZone", CLuaBaseEntity::getPreviousZone);
    SOL_REGISTER("getPreviousZoneLineID", CLuaBaseEntity::getPreviousZoneLineID);
    SOL_REGISTER("getCurrentRegion", CLuaBaseEntity::getCurrentRegion);
    SOL_REGISTER("getContinentID", CLuaBaseEntity::getContinentID);
    SOL_REGISTER("inMogHouse", CLuaBaseEntity::inMogHouse);
    SOL_REGISTER("visitMogHouse", CLuaBaseEntity::visitMogHouse);
    SOL_REGISTER("getMogHouseOwner", CLuaBaseEntity::getMogHouseOwner);
    SOL_REGISTER("getMogHouseVisitors", CLuaBaseEntity::getMogHouseVisitors);

    SOL_REGISTER("getPos", CLuaBaseEntity::getPos);
    SOL_REGISTER("showPosition", CLuaBaseEntity::showPosition);
    SOL_REGISTER("getXPos", CLuaBaseEntity::getXPos);
    SOL_REGISTER("getYPos", CLuaBaseEntity::getYPos);
    SOL_REGISTER("getZPos", CLuaBaseEntity::getZPos);
    SOL_REGISTER("getRotPos", CLuaBaseEntity::getRotPos);
    SOL_REGISTER("setPos", CLuaBaseEntity::setPos);
    SOL_REGISTER("setRotation", CLuaBaseEntity::setRotation);

    SOL_REGISTER("warp", CLuaBaseEntity::warp);
    SOL_REGISTER("teleport", CLuaBaseEntity::teleport);
    SOL_REGISTER("positionSpecial", CLuaBaseEntity::positionSpecial);
    SOL_REGISTER("addTeleport", CLuaBaseEntity::addTeleport);
    SOL_REGISTER("getTeleport", CLuaBaseEntity::getTeleport);
    SOL_REGISTER("getTeleportTable", CLuaBaseEntity::getTeleportTable);
    SOL_REGISTER("hasTeleport", CLuaBaseEntity::hasTeleport);
    SOL_REGISTER("setTeleportMenu", CLuaBaseEntity::setTeleportMenu);
    SOL_REGISTER("getTeleportMenu", CLuaBaseEntity::getTeleportMenu);
    SOL_REGISTER("setHomePoint", CLuaBaseEntity::setHomePoint);
    SOL_REGISTER("learnMazeVoucher", CLuaBaseEntity::learnMazeVoucher);
    SOL_REGISTER("hasMazeVoucher", CLuaBaseEntity::hasMazeVoucher);
    SOL_REGISTER("learnMazeRune", CLuaBaseEntity::learnMazeRune);
    SOL_REGISTER("hasMazeRune", CLuaBaseEntity::hasMazeRune);
    SOL_REGISTER("resetPlayer", CLuaBaseEntity::resetPlayer);

    SOL_REGISTER("gotoEntity", CLuaBaseEntity::gotoEntity);
    SOL_REGISTER("gotoPlayer", CLuaBaseEntity::gotoPlayer);
    SOL_REGISTER("bringPlayer", CLuaBaseEntity::bringPlayer);

    // Items
    SOL_REGISTER("getEquipID", CLuaBaseEntity::getEquipID);
    SOL_REGISTER("getEquippedItem", CLuaBaseEntity::getEquippedItem);
    SOL_REGISTER("hasEquipped", CLuaBaseEntity::hasEquipped);
    SOL_REGISTER("hasItem", CLuaBaseEntity::hasItem);
    SOL_REGISTER("getItemCount", CLuaBaseEntity::getItemCount);
    SOL_REGISTER("addItem", CLuaBaseEntity::addItem);
    SOL_REGISTER("purchaseItems", CLuaBaseEntity::purchaseItems);
    SOL_REGISTER("issueWeddingCertificate", CLuaBaseEntity::issueWeddingCertificate);
    SOL_REGISTER("delItem", CLuaBaseEntity::delItem);
    SOL_REGISTER("delItemAt", CLuaBaseEntity::delItemAt);
    SOL_REGISTER("delContainerItems", CLuaBaseEntity::delContainerItems);
    SOL_REGISTER("addUsedItem", CLuaBaseEntity::addUsedItem);
    SOL_REGISTER("addTempItem", CLuaBaseEntity::addTempItem);
    SOL_REGISTER("getWornUses", CLuaBaseEntity::getWornUses);
    SOL_REGISTER("incrementItemWear", CLuaBaseEntity::incrementItemWear);
    SOL_REGISTER("findItem", CLuaBaseEntity::findItem);
    SOL_REGISTER("findItems", CLuaBaseEntity::findItems);
    SOL_REGISTER("getItems", CLuaBaseEntity::getItems);

    SOL_REGISTER("createShop", CLuaBaseEntity::createShop);
    SOL_REGISTER("addShopItem", CLuaBaseEntity::addShopItem);
    SOL_REGISTER("getCurrentGPItem", CLuaBaseEntity::getCurrentGPItem);
    SOL_REGISTER("breakLinkshell", CLuaBaseEntity::breakLinkshell);
    SOL_REGISTER("addLinkpearl", CLuaBaseEntity::addLinkpearl);

    // Trading
    SOL_REGISTER("getContainerSize", CLuaBaseEntity::getContainerSize);
    SOL_REGISTER("changeContainerSize", CLuaBaseEntity::changeContainerSize);
    SOL_REGISTER("getFreeSlotsCount", CLuaBaseEntity::getFreeSlotsCount);
    SOL_REGISTER("confirmTrade", CLuaBaseEntity::confirmTrade);
    SOL_REGISTER("tradeComplete", CLuaBaseEntity::tradeComplete);
    SOL_REGISTER("getTrade", CLuaBaseEntity::getTrade);

    // Equipping
    SOL_REGISTER("canEquipItem", CLuaBaseEntity::canEquipItem);
    SOL_REGISTER("equipItem", CLuaBaseEntity::equipItem);
    SOL_REGISTER("unequipItem", CLuaBaseEntity::unequipItem);

    SOL_REGISTER("setEquipBlock", CLuaBaseEntity::setEquipBlock);
    SOL_REGISTER("lockEquipSlot", CLuaBaseEntity::lockEquipSlot);
    SOL_REGISTER("unlockEquipSlot", CLuaBaseEntity::unlockEquipSlot);
    SOL_REGISTER("hasSlotEquipped", CLuaBaseEntity::hasSlotEquipped);

    SOL_REGISTER("getShieldSize", CLuaBaseEntity::getShieldSize);
    SOL_REGISTER("getShieldDefense", CLuaBaseEntity::getShieldDefense);

    SOL_REGISTER("addGearSetMod", CLuaBaseEntity::addGearSetMod);
    SOL_REGISTER("clearGearSetMods", CLuaBaseEntity::clearGearSetMods);

    // Storing
    SOL_REGISTER("getStorageItem", CLuaBaseEntity::getStorageItem);
    SOL_REGISTER("storeWithPorterMoogle", CLuaBaseEntity::storeWithPorterMoogle);
    SOL_REGISTER("getRetrievableItemsForSlip", CLuaBaseEntity::getRetrievableItemsForSlip);
    SOL_REGISTER("retrieveItemFromSlip", CLuaBaseEntity::retrieveItemFromSlip);

    // Player Appearance
    SOL_REGISTER("getRace", CLuaBaseEntity::getRace);
    SOL_REGISTER("getFace", CLuaBaseEntity::getFace);
    SOL_REGISTER("getGender", CLuaBaseEntity::getGender);
    SOL_REGISTER("getSize", CLuaBaseEntity::getSize);
    SOL_REGISTER("raceChange", CLuaBaseEntity::raceChange);
    SOL_REGISTER("getName", CLuaBaseEntity::getName);
    SOL_REGISTER("getPacketName", CLuaBaseEntity::getPacketName);
    SOL_REGISTER("renameEntity", CLuaBaseEntity::renameEntity);
    SOL_REGISTER("hideName", CLuaBaseEntity::hideName);
    SOL_REGISTER("getModelId", CLuaBaseEntity::getModelId);
    SOL_REGISTER("setModelId", CLuaBaseEntity::setModelId);
    SOL_REGISTER("setLook", CLuaBaseEntity::setLook);
    SOL_REGISTER("getEquipmentModelIds", CLuaBaseEntity::getEquipmentModelIds);
    SOL_REGISTER("getCostume", CLuaBaseEntity::getCostume);
    SOL_REGISTER("setCostume", CLuaBaseEntity::setCostume);
    SOL_REGISTER("getCostume2", CLuaBaseEntity::getCostume2);
    SOL_REGISTER("setCostume2", CLuaBaseEntity::setCostume2);
    SOL_REGISTER("getAnimation", CLuaBaseEntity::getAnimation);
    SOL_REGISTER("setAnimation", CLuaBaseEntity::setAnimation);
    SOL_REGISTER("getAnimationSub", CLuaBaseEntity::getAnimationSub);
    SOL_REGISTER("setAnimationSub", CLuaBaseEntity::setAnimationSub);
    SOL_REGISTER("setSpawnAnimation", CLuaBaseEntity::setSpawnAnimation);
    SOL_REGISTER("getCallForHelpFlag", CLuaBaseEntity::getCallForHelpFlag);
    SOL_REGISTER("setCallForHelpFlag", CLuaBaseEntity::setCallForHelpFlag);
    SOL_REGISTER("getCallForHelpBlocked", CLuaBaseEntity::getCallForHelpBlocked);
    SOL_REGISTER("setCallForHelpBlocked", CLuaBaseEntity::setCallForHelpBlocked);

    // Player Status
    SOL_REGISTER("getNation", CLuaBaseEntity::getNation);
    SOL_REGISTER("setNation", CLuaBaseEntity::setNation);
    SOL_REGISTER("getAllegiance", CLuaBaseEntity::getAllegiance);
    SOL_REGISTER("setAllegiance", CLuaBaseEntity::setAllegiance);
    SOL_REGISTER("getCampaignAllegiance", CLuaBaseEntity::getCampaignAllegiance);
    SOL_REGISTER("setCampaignAllegiance", CLuaBaseEntity::setCampaignAllegiance);

    SOL_REGISTER("isSeekingParty", CLuaBaseEntity::isSeekingParty);
    SOL_REGISTER("getNewPlayer", CLuaBaseEntity::getNewPlayer);
    SOL_REGISTER("setNewPlayer", CLuaBaseEntity::setNewPlayer);
    SOL_REGISTER("getMentor", CLuaBaseEntity::getMentor);
    SOL_REGISTER("setMentor", CLuaBaseEntity::setMentor);

    SOL_REGISTER("getGMLevel", CLuaBaseEntity::getGMLevel);
    SOL_REGISTER("setGMLevel", CLuaBaseEntity::setGMLevel);
    SOL_REGISTER("setVisibleGMLevel", CLuaBaseEntity::setVisibleGMLevel);
    SOL_REGISTER("getVisibleGMLevel", CLuaBaseEntity::getVisibleGMLevel);
    SOL_REGISTER("getGMHidden", CLuaBaseEntity::getGMHidden);
    SOL_REGISTER("setGMHidden", CLuaBaseEntity::setGMHidden);
    SOL_REGISTER("getWallhack", CLuaBaseEntity::getWallhack);
    SOL_REGISTER("setWallhack", CLuaBaseEntity::setWallhack);
    SOL_REGISTER("setFreezeFlag", CLuaBaseEntity::setFreezeFlag);

    SOL_REGISTER("isJailed", CLuaBaseEntity::isJailed);
    SOL_REGISTER("jail", CLuaBaseEntity::jail);

    SOL_REGISTER("canUseMisc", CLuaBaseEntity::canUseMisc);

    SOL_REGISTER("getSpeed", CLuaBaseEntity::getSpeed);
    SOL_REGISTER("getBaseSpeed", CLuaBaseEntity::getBaseSpeed);
    SOL_REGISTER("setBaseSpeed", CLuaBaseEntity::setBaseSpeed);
    SOL_REGISTER("setAnimationSpeed", CLuaBaseEntity::setAnimationSpeed);

    SOL_REGISTER("getPlaytime", CLuaBaseEntity::getPlaytime);
    SOL_REGISTER("getTimeCreated", CLuaBaseEntity::getTimeCreated);

    // Player Jobs and Levels
    SOL_REGISTER("getMainJob", CLuaBaseEntity::getMainJob);
    SOL_REGISTER("getSubJob", CLuaBaseEntity::getSubJob);
    SOL_REGISTER("changeJob", CLuaBaseEntity::changeJob);
    SOL_REGISTER("changesJob", CLuaBaseEntity::changesJob);
    SOL_REGISTER("unlockJob", CLuaBaseEntity::unlockJob);
    SOL_REGISTER("hasJob", CLuaBaseEntity::hasJob);

    SOL_REGISTER("getMainLvl", CLuaBaseEntity::getMainLvl);
    SOL_REGISTER("getSubLvl", CLuaBaseEntity::getSubLvl);
    SOL_REGISTER("getJobLevel", CLuaBaseEntity::getJobLevel);
    SOL_REGISTER("setLevel", CLuaBaseEntity::setLevel);
    SOL_REGISTER("setsLevel", CLuaBaseEntity::setsLevel);
    SOL_REGISTER("getLevelCap", CLuaBaseEntity::getLevelCap);
    SOL_REGISTER("setLevelCap", CLuaBaseEntity::setLevelCap);
    SOL_REGISTER("levelRestriction", CLuaBaseEntity::levelRestriction);
    SOL_REGISTER("addWyvernJobTraits", CLuaBaseEntity::addWyvernJobTraits);

    // Monstrosity
    SOL_REGISTER("getMonstrosityData", CLuaBaseEntity::getMonstrosityData);
    SOL_REGISTER("setMonstrosityData", CLuaBaseEntity::setMonstrosityData);
    SOL_REGISTER("getBelligerencyFlag", CLuaBaseEntity::getBelligerencyFlag);
    SOL_REGISTER("setBelligerencyFlag", CLuaBaseEntity::setBelligerencyFlag);
    SOL_REGISTER("changeMonstrositySpecies", CLuaBaseEntity::changeMonstrositySpecies);
    SOL_REGISTER("getMonstrositySize", CLuaBaseEntity::getMonstrositySize);
    SOL_REGISTER("setMonstrosityEntryData", CLuaBaseEntity::setMonstrosityEntryData);
    SOL_REGISTER("getMonstrosityShop", CLuaBaseEntity::getMonstrosityShop);
    SOL_REGISTER("getMonstrosityExits", CLuaBaseEntity::getMonstrosityExits);
    SOL_REGISTER("isMonstrosityPassageZone", CLuaBaseEntity::isMonstrosityPassageZone);

    // Player Titles and Fame
    SOL_REGISTER("getTitle", CLuaBaseEntity::getTitle);
    SOL_REGISTER("hasTitle", CLuaBaseEntity::hasTitle);
    SOL_REGISTER("addTitle", CLuaBaseEntity::addTitle);
    SOL_REGISTER("setTitle", CLuaBaseEntity::setTitle);
    SOL_REGISTER("delTitle", CLuaBaseEntity::delTitle);

    SOL_REGISTER("getFame", CLuaBaseEntity::getFame);
    SOL_REGISTER("addFame", CLuaBaseEntity::addFame);
    SOL_REGISTER("setFame", CLuaBaseEntity::setFame);
    SOL_REGISTER("getFameLevel", CLuaBaseEntity::getFameLevel);

    SOL_REGISTER("getRank", CLuaBaseEntity::getRank);
    SOL_REGISTER("setRank", CLuaBaseEntity::setRank);
    SOL_REGISTER("getRankPoints", CLuaBaseEntity::getRankPoints);
    SOL_REGISTER("addRankPoints", CLuaBaseEntity::addRankPoints);
    SOL_REGISTER("setRankPoints", CLuaBaseEntity::setRankPoints);

    SOL_REGISTER("addQuest", CLuaBaseEntity::addQuest);
    SOL_REGISTER("delCurrentQuest", CLuaBaseEntity::delCurrentQuest);
    SOL_REGISTER("delQuest", CLuaBaseEntity::delQuest);
    SOL_REGISTER("getQuestStatus", CLuaBaseEntity::getQuestStatus);
    SOL_REGISTER("hasCompletedQuest", CLuaBaseEntity::hasCompletedQuest);
    SOL_REGISTER("completeQuest", CLuaBaseEntity::completeQuest);

    SOL_REGISTER("addMission", CLuaBaseEntity::addMission);
    SOL_REGISTER("delMission", CLuaBaseEntity::delMission);
    SOL_REGISTER("getCurrentMission", CLuaBaseEntity::getCurrentMission);
    SOL_REGISTER("hasCompletedMission", CLuaBaseEntity::hasCompletedMission);
    SOL_REGISTER("completeMission", CLuaBaseEntity::completeMission);
    SOL_REGISTER("setMissionStatus", CLuaBaseEntity::setMissionStatus);
    SOL_REGISTER("getMissionStatus", CLuaBaseEntity::getMissionStatus);
    SOL_REGISTER("sendPartialMissionLog", CLuaBaseEntity::sendPartialMissionLog);
    SOL_REGISTER("getEminenceCompleted", CLuaBaseEntity::getEminenceCompleted);
    SOL_REGISTER("getNumEminenceCompleted", CLuaBaseEntity::getNumEminenceCompleted);
    SOL_REGISTER("setEminenceCompleted", CLuaBaseEntity::setEminenceCompleted);
    SOL_REGISTER("getEminenceProgress", CLuaBaseEntity::getEminenceProgress);
    SOL_REGISTER("setEminenceProgress", CLuaBaseEntity::setEminenceProgress);
    SOL_REGISTER("hasEminenceRecord", CLuaBaseEntity::hasEminenceRecord);
    SOL_REGISTER("triggerRoeEvent", CLuaBaseEntity::triggerRoeEvent);
    SOL_REGISTER("setUnityLeader", CLuaBaseEntity::setUnityLeader);
    SOL_REGISTER("getUnityLeader", CLuaBaseEntity::getUnityLeader);
    SOL_REGISTER("getUnityRank", CLuaBaseEntity::getUnityRank);
    SOL_REGISTER("getClaimedDeedMask", CLuaBaseEntity::getClaimedDeedMask);
    SOL_REGISTER("toggleReceivedDeedRewards", CLuaBaseEntity::toggleReceivedDeedRewards);
    SOL_REGISTER("setClaimedDeed", CLuaBaseEntity::setClaimedDeed);
    SOL_REGISTER("resetClaimedDeeds", CLuaBaseEntity::resetClaimedDeeds);

    SOL_REGISTER("setUniqueEvent", CLuaBaseEntity::setUniqueEvent);
    SOL_REGISTER("delUniqueEvent", CLuaBaseEntity::delUniqueEvent);
    SOL_REGISTER("hasCompletedUniqueEvent", CLuaBaseEntity::hasCompletedUniqueEvent);

    SOL_REGISTER("addAssault", CLuaBaseEntity::addAssault);
    SOL_REGISTER("delAssault", CLuaBaseEntity::delAssault);
    SOL_REGISTER("getCurrentAssault", CLuaBaseEntity::getCurrentAssault);
    SOL_REGISTER("hasCompletedAssault", CLuaBaseEntity::hasCompletedAssault);
    SOL_REGISTER("completeAssault", CLuaBaseEntity::completeAssault);

    SOL_REGISTER("addKeyItem", CLuaBaseEntity::addKeyItem);
    SOL_REGISTER("delKeyItem", CLuaBaseEntity::delKeyItem);
    SOL_REGISTER("hasKeyItem", CLuaBaseEntity::hasKeyItem);
    SOL_REGISTER("seenKeyItem", CLuaBaseEntity::seenKeyItem);
    SOL_REGISTER("unseenKeyItem", CLuaBaseEntity::unseenKeyItem);

    // Player Points
    SOL_REGISTER("addExp", CLuaBaseEntity::addExp);
    SOL_REGISTER("delExp", CLuaBaseEntity::delExp);
    SOL_REGISTER("getMerit", CLuaBaseEntity::getMerit);
    SOL_REGISTER("getMeritCount", CLuaBaseEntity::getMeritCount);
    SOL_REGISTER("setMerits", CLuaBaseEntity::setMerits);

    SOL_REGISTER("getSpentJobPoints", CLuaBaseEntity::getSpentJobPoints);
    SOL_REGISTER("getJobPointLevel", CLuaBaseEntity::getJobPointLevel);
    SOL_REGISTER("addCapacityPoints", CLuaBaseEntity::addCapacityPoints);
    SOL_REGISTER("setCapacityPoints", CLuaBaseEntity::setCapacityPoints);
    SOL_REGISTER("setJobPoints", CLuaBaseEntity::setJobPoints);
    SOL_REGISTER("addJobPoints", CLuaBaseEntity::addJobPoints);
    SOL_REGISTER("delJobPoints", CLuaBaseEntity::delJobPoints);
    SOL_REGISTER("getJobPoints", CLuaBaseEntity::getJobPoints);
    SOL_REGISTER("masterJob", CLuaBaseEntity::masterJob);

    SOL_REGISTER("getGil", CLuaBaseEntity::getGil);
    SOL_REGISTER("addGil", CLuaBaseEntity::addGil);
    SOL_REGISTER("setGil", CLuaBaseEntity::setGil);
    SOL_REGISTER("delGil", CLuaBaseEntity::delGil);

    SOL_REGISTER("getCP", CLuaBaseEntity::getCP);
    SOL_REGISTER("addCP", CLuaBaseEntity::addCP);
    SOL_REGISTER("delCP", CLuaBaseEntity::delCP);
    SOL_REGISTER("gainConquestInfluence", CLuaBaseEntity::gainConquestInfluence);
    SOL_REGISTER("addConquestMobKills", CLuaBaseEntity::addConquestMobKills);

    SOL_REGISTER("getSeals", CLuaBaseEntity::getSeals);
    SOL_REGISTER("addSeals", CLuaBaseEntity::addSeals);
    SOL_REGISTER("delSeals", CLuaBaseEntity::delSeals);

    SOL_REGISTER("getCurrency", CLuaBaseEntity::getCurrency);
    SOL_REGISTER("addCurrency", CLuaBaseEntity::addCurrency);
    SOL_REGISTER("setCurrency", CLuaBaseEntity::setCurrency);
    SOL_REGISTER("delCurrency", CLuaBaseEntity::delCurrency);

    SOL_REGISTER("getAssaultPoint", CLuaBaseEntity::getAssaultPoint);
    SOL_REGISTER("addAssaultPoint", CLuaBaseEntity::addAssaultPoint);
    SOL_REGISTER("delAssaultPoint", CLuaBaseEntity::delAssaultPoint);

    SOL_REGISTER("addGuildPoints", CLuaBaseEntity::addGuildPoints);

    // Health and Status
    SOL_REGISTER("getHP", CLuaBaseEntity::getHP);
    SOL_REGISTER("getHPP", CLuaBaseEntity::getHPP);
    SOL_REGISTER("getMaxHP", CLuaBaseEntity::getMaxHP);
    SOL_REGISTER("getBaseHP", CLuaBaseEntity::getBaseHP);
    SOL_REGISTER("addHP", CLuaBaseEntity::addHP);
    SOL_REGISTER("addHPLeaveSleeping", CLuaBaseEntity::addHPLeaveSleeping);

    SOL_REGISTER("setHP", CLuaBaseEntity::setHP);
    SOL_REGISTER("die", CLuaBaseEntity::die);
    SOL_REGISTER("setMaxHP", CLuaBaseEntity::setMaxHP);
    SOL_REGISTER("restoreHP", CLuaBaseEntity::restoreHP);
    SOL_REGISTER("delHP", CLuaBaseEntity::delHP);
    SOL_REGISTER("takeDamage", CLuaBaseEntity::takeDamage);
    SOL_REGISTER("hideHP", CLuaBaseEntity::hideHP);
    SOL_REGISTER("getDeathType", CLuaBaseEntity::getDeathType);
    SOL_REGISTER("setDeathType", CLuaBaseEntity::setDeathType);

    SOL_REGISTER("getMP", CLuaBaseEntity::getMP);
    SOL_REGISTER("getMPP", CLuaBaseEntity::getMPP);
    SOL_REGISTER("getMaxMP", CLuaBaseEntity::getMaxMP);
    SOL_REGISTER("getBaseMP", CLuaBaseEntity::getBaseMP);
    SOL_REGISTER("addMP", CLuaBaseEntity::addMP);
    SOL_REGISTER("setMP", CLuaBaseEntity::setMP);
    SOL_REGISTER("setMaxMP", CLuaBaseEntity::setMaxMP);
    SOL_REGISTER("restoreMP", CLuaBaseEntity::restoreMP);
    SOL_REGISTER("delMP", CLuaBaseEntity::delMP);

    SOL_REGISTER("getTP", CLuaBaseEntity::getTP);
    SOL_REGISTER("addTP", CLuaBaseEntity::addTP);
    SOL_REGISTER("setTP", CLuaBaseEntity::setTP);
    SOL_REGISTER("delTP", CLuaBaseEntity::delTP);

    SOL_REGISTER("updateHealth", CLuaBaseEntity::updateHealth);
    SOL_REGISTER("getAverageItemLevel", CLuaBaseEntity::getAverageItemLevel);

    // Skills and Abilities
    SOL_REGISTER("capSkill", CLuaBaseEntity::capSkill);
    SOL_REGISTER("capAllSkills", CLuaBaseEntity::capAllSkills);
    SOL_REGISTER("getSkillLevel", CLuaBaseEntity::getSkillLevel);
    SOL_REGISTER("setSkillLevel", CLuaBaseEntity::setSkillLevel);
    SOL_REGISTER("getMaxSkillLevel", CLuaBaseEntity::getMaxSkillLevel);
    SOL_REGISTER("getSkillRank", CLuaBaseEntity::getSkillRank);
    SOL_REGISTER("setSkillRank", CLuaBaseEntity::setSkillRank);
    SOL_REGISTER("getCharSkillLevel", CLuaBaseEntity::getCharSkillLevel);

    SOL_REGISTER("addLearnedWeaponskill", CLuaBaseEntity::addLearnedWeaponskill);
    SOL_REGISTER("hasLearnedWeaponskill", CLuaBaseEntity::hasLearnedWeaponskill);
    SOL_REGISTER("delLearnedWeaponskill", CLuaBaseEntity::delLearnedWeaponskill);
    SOL_REGISTER("trySkillUp", CLuaBaseEntity::trySkillUp);

    SOL_REGISTER("addWeaponSkillPoints", CLuaBaseEntity::addWeaponSkillPoints);

    SOL_REGISTER("addLearnedAbility", CLuaBaseEntity::addLearnedAbility);
    SOL_REGISTER("hasLearnedAbility", CLuaBaseEntity::hasLearnedAbility);
    SOL_REGISTER("canLearnAbility", CLuaBaseEntity::canLearnAbility);
    SOL_REGISTER("delLearnedAbility", CLuaBaseEntity::delLearnedAbility);

    SOL_REGISTER("addSpell", CLuaBaseEntity::addSpell);
    SOL_REGISTER("hasSpell", CLuaBaseEntity::hasSpell);
    SOL_REGISTER("canLearnSpell", CLuaBaseEntity::canLearnSpell);
    SOL_REGISTER("delSpell", CLuaBaseEntity::delSpell);
    SOL_REGISTER("getSetBlueSpells", CLuaBaseEntity::getSetBlueSpells);

    SOL_REGISTER("recalculateSkillsTable", CLuaBaseEntity::recalculateSkillsTable);
    SOL_REGISTER("recalculateAbilitiesTable", CLuaBaseEntity::recalculateAbilitiesTable);
    SOL_REGISTER("getEntitiesInRange", CLuaBaseEntity::getEntitiesInRange);

    // Parties and Alliances
    SOL_REGISTER("getParty", CLuaBaseEntity::getParty);
    SOL_REGISTER("getPartyWithTrusts", CLuaBaseEntity::getPartyWithTrusts);
    SOL_REGISTER("getPartySize", CLuaBaseEntity::getPartySize);
    SOL_REGISTER("isPartyOfTwoWith", CLuaBaseEntity::isPartyOfTwoWith);
    SOL_REGISTER("hasPartyJob", CLuaBaseEntity::hasPartyJob);
    SOL_REGISTER("getPartyMember", CLuaBaseEntity::getPartyMember);
    SOL_REGISTER("getPartyLeader", CLuaBaseEntity::getPartyLeader);
    SOL_REGISTER("getLeaderID", CLuaBaseEntity::getLeaderID);
    SOL_REGISTER("getPartyLastMemberJoinedTime", CLuaBaseEntity::getPartyLastMemberJoinedTime);
    SOL_REGISTER("forMembersInRange", CLuaBaseEntity::forMembersInRange);

    SOL_REGISTER("addPartyEffect", CLuaBaseEntity::addPartyEffect);
    SOL_REGISTER("hasPartyEffect", CLuaBaseEntity::hasPartyEffect);
    SOL_REGISTER("removePartyEffect", CLuaBaseEntity::removePartyEffect);

    SOL_REGISTER("getAlliance", CLuaBaseEntity::getAlliance);
    SOL_REGISTER("getAllianceSize", CLuaBaseEntity::getAllianceSize);

    SOL_REGISTER("reloadParty", CLuaBaseEntity::reloadParty);
    SOL_REGISTER("disableLevelSync", CLuaBaseEntity::disableLevelSync);

    SOL_REGISTER("checkSoloPartyAlliance", CLuaBaseEntity::checkSoloPartyAlliance);

    SOL_REGISTER("checkKillCredit", CLuaBaseEntity::checkKillCredit);

    SOL_REGISTER("checkDifficulty", CLuaBaseEntity::checkDifficulty);

    // Instances
    SOL_REGISTER("getInstance", CLuaBaseEntity::getInstance);
    SOL_REGISTER("setInstance", CLuaBaseEntity::setInstance);
    SOL_REGISTER("createInstance", CLuaBaseEntity::createInstance);
    SOL_REGISTER("instanceEntry", CLuaBaseEntity::instanceEntry);

    SOL_REGISTER("getConfrontationEffect", CLuaBaseEntity::getConfrontationEffect);
    SOL_REGISTER("copyConfrontationEffect", CLuaBaseEntity::copyConfrontationEffect);

    // Battlefields
    SOL_REGISTER("getBattlefield", CLuaBaseEntity::getBattlefield);
    SOL_REGISTER("getRegisteredBattlefield", CLuaBaseEntity::getRegisteredBattlefield);
    SOL_REGISTER("getBattlefieldID", CLuaBaseEntity::getBattlefieldID);
    SOL_REGISTER("registerBattlefield", CLuaBaseEntity::registerBattlefield);
    SOL_REGISTER("battlefieldAtCapacity", CLuaBaseEntity::battlefieldAtCapacity);
    SOL_REGISTER("enterBattlefield", CLuaBaseEntity::enterBattlefield);
    SOL_REGISTER("leaveBattlefield", CLuaBaseEntity::leaveBattlefield);
    SOL_REGISTER("isInDynamis", CLuaBaseEntity::isInDynamis);
    SOL_REGISTER("setEnteredBattlefield", CLuaBaseEntity::setEnteredBattlefield);
    SOL_REGISTER("hasEnteredBattlefield", CLuaBaseEntity::hasEnteredBattlefield);

    // Battle Utilities
    SOL_REGISTER("isAlive", CLuaBaseEntity::isAlive);
    SOL_REGISTER("isDead", CLuaBaseEntity::isDead);
    SOL_REGISTER("hasRaiseTractorMenu", CLuaBaseEntity::hasRaiseTractorMenu);

    SOL_REGISTER("sendRaise", CLuaBaseEntity::sendRaise);
    SOL_REGISTER("sendReraise", CLuaBaseEntity::sendReraise);
    SOL_REGISTER("sendTractor", CLuaBaseEntity::sendTractor);
    SOL_REGISTER("allowSendRaisePrompt", CLuaBaseEntity::allowSendRaisePrompt);

    SOL_REGISTER("countdown", CLuaBaseEntity::countdown);
    SOL_REGISTER("objectiveUtility", CLuaBaseEntity::objectiveUtility);
    SOL_REGISTER("enableEntities", CLuaBaseEntity::enableEntities);
    SOL_REGISTER("independentAnimation", CLuaBaseEntity::independentAnimation);

    SOL_REGISTER("engage", CLuaBaseEntity::engage);
    SOL_REGISTER("isEngaged", CLuaBaseEntity::isEngaged);
    SOL_REGISTER("disengage", CLuaBaseEntity::disengage);
    SOL_REGISTER("timer", CLuaBaseEntity::timer);
    SOL_REGISTER("queue", CLuaBaseEntity::queue);
    SOL_REGISTER("addRecast", CLuaBaseEntity::addRecast);
    SOL_REGISTER("hasRecast", CLuaBaseEntity::hasRecast);
    SOL_REGISTER("resetRecast", CLuaBaseEntity::resetRecast);
    SOL_REGISTER("resetRecasts", CLuaBaseEntity::resetRecasts);

    SOL_REGISTER("addListener", CLuaBaseEntity::addListener);
    SOL_REGISTER("removeListener", CLuaBaseEntity::removeListener);
    SOL_REGISTER("triggerListener", CLuaBaseEntity::triggerListener);
    SOL_REGISTER("hasListener", CLuaBaseEntity::hasListener);

    SOL_REGISTER("getEntity", CLuaBaseEntity::getEntity);
    SOL_REGISTER("canChangeState", CLuaBaseEntity::canChangeState);

    SOL_REGISTER("wakeUp", CLuaBaseEntity::wakeUp);

    SOL_REGISTER("setBattleID", CLuaBaseEntity::setBattleID);
    SOL_REGISTER("getBattleID", CLuaBaseEntity::getBattleID);

    SOL_REGISTER("recalculateStats", CLuaBaseEntity::recalculateStats);
    SOL_REGISTER("checkImbuedItems", CLuaBaseEntity::checkImbuedItems);

    SOL_REGISTER("isDualWielding", CLuaBaseEntity::isDualWielding);
    SOL_REGISTER("isUsingH2H", CLuaBaseEntity::isUsingH2H);
    SOL_REGISTER("getBaseWeaponDelay", CLuaBaseEntity::getBaseWeaponDelay);
    SOL_REGISTER("getBaseDelay", CLuaBaseEntity::getBaseDelay);
    SOL_REGISTER("getBaseRangedDelay", CLuaBaseEntity::getBaseRangedDelay);

    SOL_REGISTER("checkLiementAbsorb", CLuaBaseEntity::checkLiementAbsorb);

    // Enmity
    SOL_REGISTER("getCE", CLuaBaseEntity::getCE);
    SOL_REGISTER("getVE", CLuaBaseEntity::getVE);
    SOL_REGISTER("setCE", CLuaBaseEntity::setCE);
    SOL_REGISTER("setVE", CLuaBaseEntity::setVE);
    SOL_REGISTER("addBaseEnmity", CLuaBaseEntity::addBaseEnmity);
    SOL_REGISTER("addEnmity", CLuaBaseEntity::addEnmity);
    SOL_REGISTER("lowerEnmity", CLuaBaseEntity::lowerEnmity);
    SOL_REGISTER("updateEnmity", CLuaBaseEntity::updateEnmity);
    SOL_REGISTER("transferEnmity", CLuaBaseEntity::transferEnmity);
    SOL_REGISTER("updateEnmityFromDamage", CLuaBaseEntity::updateEnmityFromDamage);
    SOL_REGISTER("updateEnmityFromCure", CLuaBaseEntity::updateEnmityFromCure);
    SOL_REGISTER("resetEnmity", CLuaBaseEntity::resetEnmity);
    SOL_REGISTER("setEnmityActive", CLuaBaseEntity::setEnmityActive);
    SOL_REGISTER("updateClaim", CLuaBaseEntity::updateClaim);
    SOL_REGISTER("hasClaim", CLuaBaseEntity::hasClaim);
    SOL_REGISTER("hasEnmity", CLuaBaseEntity::hasEnmity);
    SOL_REGISTER("getNotorietyList", CLuaBaseEntity::getNotorietyList);
    SOL_REGISTER("getMasterThreatMob", CLuaBaseEntity::getMasterThreatMob);
    SOL_REGISTER("clearEnmityForEntity", CLuaBaseEntity::clearEnmityForEntity);

    // Status Effects
    SOL_REGISTER("addStatusEffect", CLuaBaseEntity::addStatusEffect);
    SOL_REGISTER("copyStatusEffect", CLuaBaseEntity::copyStatusEffect);
    SOL_REGISTER("getStatusEffect", CLuaBaseEntity::getStatusEffect);
    SOL_REGISTER("getStatusEffectBySource", CLuaBaseEntity::getStatusEffectBySource);
    SOL_REGISTER("getStatusEffects", CLuaBaseEntity::getStatusEffects);
    SOL_REGISTER("getStatusEffectElement", CLuaBaseEntity::getStatusEffectElement);
    SOL_REGISTER("canGainStatusEffect", CLuaBaseEntity::canGainStatusEffect);
    SOL_REGISTER("hasStatusEffect", CLuaBaseEntity::hasStatusEffect);
    SOL_REGISTER("hasStatusEffectByFlag", CLuaBaseEntity::hasStatusEffectByFlag);
    SOL_REGISTER("countEffect", CLuaBaseEntity::countEffect);
    SOL_REGISTER("countEffectWithFlag", CLuaBaseEntity::countEffectWithFlag);

    SOL_REGISTER("delStatusEffect", CLuaBaseEntity::delStatusEffect);
    SOL_REGISTER("delStatusEffectsByFlag", CLuaBaseEntity::delStatusEffectsByFlag);
    SOL_REGISTER("delStatusEffectsByType", CLuaBaseEntity::delStatusEffectsByType);
    SOL_REGISTER("delStatusEffectSilent", CLuaBaseEntity::delStatusEffectSilent);
    SOL_REGISTER("eraseStatusEffect", CLuaBaseEntity::eraseStatusEffect);
    SOL_REGISTER("eraseAllStatusEffect", CLuaBaseEntity::eraseAllStatusEffect);
    SOL_REGISTER("dispelStatusEffect", CLuaBaseEntity::dispelStatusEffect);
    SOL_REGISTER("dispelAllStatusEffect", CLuaBaseEntity::dispelAllStatusEffect);
    SOL_REGISTER("stealStatusEffect", CLuaBaseEntity::stealStatusEffect);

    SOL_REGISTER("addMod", CLuaBaseEntity::addMod);
    SOL_REGISTER("getMod", CLuaBaseEntity::getMod);
    SOL_REGISTER("setMod", CLuaBaseEntity::setMod);
    SOL_REGISTER("delMod", CLuaBaseEntity::delMod);
    SOL_REGISTER("printAllMods", CLuaBaseEntity::printAllMods);
    SOL_REGISTER("getMaxGearMod", CLuaBaseEntity::getMaxGearMod);
    SOL_REGISTER("getGearModFromSlot", CLuaBaseEntity::getGearModFromSlot);

    SOL_REGISTER("addLatent", CLuaBaseEntity::addLatent);
    SOL_REGISTER("delLatent", CLuaBaseEntity::delLatent);
    SOL_REGISTER("hasAllLatentsActive", CLuaBaseEntity::hasAllLatentsActive);

    SOL_REGISTER("doWildCard", CLuaBaseEntity::doWildCard);
    SOL_REGISTER("doRandomDeal", CLuaBaseEntity::doRandomDeal);
    SOL_REGISTER("hasBustEffect", CLuaBaseEntity::hasBustEffect);
    SOL_REGISTER("numBustEffects", CLuaBaseEntity::numBustEffects);
    SOL_REGISTER("healingWaltz", CLuaBaseEntity::healingWaltz);
    SOL_REGISTER("addBardSong", CLuaBaseEntity::addBardSong);

    // BST
    SOL_REGISTER("charm", CLuaBaseEntity::charm);
    SOL_REGISTER("uncharm", CLuaBaseEntity::uncharm);
    SOL_REGISTER("isCharmed", CLuaBaseEntity::isCharmed);
    SOL_REGISTER("isTandemActive", CLuaBaseEntity::isTandemActive);

    // PUP
    SOL_REGISTER("addBurden", CLuaBaseEntity::addBurden);
    SOL_REGISTER("getOverloadChance", CLuaBaseEntity::getOverloadChance);
    SOL_REGISTER("setStatDebilitation", CLuaBaseEntity::setStatDebilitation);
    SOL_REGISTER("isExceedingElementalCapacity", CLuaBaseEntity::isExceedingElementalCapacity);

    // Damage Calculation
    SOL_REGISTER("getStat", CLuaBaseEntity::getStat);
    SOL_REGISTER("getACC", CLuaBaseEntity::getACC);
    SOL_REGISTER("getEVA", CLuaBaseEntity::getEVA);
    SOL_REGISTER("getRACC", CLuaBaseEntity::getRACC);
    SOL_REGISTER("getRATT", CLuaBaseEntity::getRATT);
    SOL_REGISTER("getILvlMacc", CLuaBaseEntity::getILvlMacc);
    SOL_REGISTER("getILvlSkill", CLuaBaseEntity::getILvlSkill);
    SOL_REGISTER("getILvlParry", CLuaBaseEntity::getILvlParry);

    SOL_REGISTER("physicalDmgTaken", CLuaBaseEntity::physicalDmgTaken);
    SOL_REGISTER("rangedDmgTaken", CLuaBaseEntity::rangedDmgTaken);
    SOL_REGISTER("handleAfflatusMiseryDamage", CLuaBaseEntity::handleAfflatusMiseryDamage);

    SOL_REGISTER("isWeaponTwoHanded", CLuaBaseEntity::isWeaponTwoHanded);
    SOL_REGISTER("getWeaponDmg", CLuaBaseEntity::getWeaponDmg);
    SOL_REGISTER("getWeaponDmgRank", CLuaBaseEntity::getWeaponDmgRank);
    SOL_REGISTER("getOffhandDmg", CLuaBaseEntity::getOffhandDmg);
    SOL_REGISTER("getOffhandDmgRank", CLuaBaseEntity::getOffhandDmgRank);
    SOL_REGISTER("getRangedDmg", CLuaBaseEntity::getRangedDmg);
    SOL_REGISTER("getRangedDmgRank", CLuaBaseEntity::getRangedDmgRank);
    SOL_REGISTER("getAmmoDmg", CLuaBaseEntity::getAmmoDmg);
    SOL_REGISTER("getWeaponHitCount", CLuaBaseEntity::getWeaponHitCount);
    SOL_REGISTER("addDamageFromMultipliers", CLuaBaseEntity::addDamageFromMultipliers);

    SOL_REGISTER("removeAmmo", CLuaBaseEntity::removeAmmo);

    SOL_REGISTER("getWeaponSkillLevel", CLuaBaseEntity::getWeaponSkillLevel);
    SOL_REGISTER("getWeaponDamageType", CLuaBaseEntity::getWeaponDamageType);
    SOL_REGISTER("getWeaponSkillType", CLuaBaseEntity::getWeaponSkillType);
    SOL_REGISTER("getWeaponSubSkillType", CLuaBaseEntity::getWeaponSubSkillType);
    SOL_REGISTER("getWSSkillchainProp", CLuaBaseEntity::getWSSkillchainProp);

    SOL_REGISTER("takeWeaponskillDamage", CLuaBaseEntity::takeWeaponskillDamage);
    SOL_REGISTER("takeSpellDamage", CLuaBaseEntity::takeSpellDamage);
    SOL_REGISTER("takeSwipeLungeDamage", CLuaBaseEntity::takeSwipeLungeDamage);
    SOL_REGISTER("checkDamageCap", CLuaBaseEntity::checkDamageCap);
    SOL_REGISTER("handleSevereDamage", CLuaBaseEntity::handleSevereDamage);

    // Pets and Automations
    SOL_REGISTER("spawnPet", CLuaBaseEntity::spawnPet);
    SOL_REGISTER("despawnPet", CLuaBaseEntity::despawnPet);
    SOL_REGISTER("setJugRemainingTime", CLuaBaseEntity::setJugRemainingTime);

    SOL_REGISTER("hasPet", CLuaBaseEntity::hasPet);
    SOL_REGISTER("hasJugPet", CLuaBaseEntity::hasJugPet);
    SOL_REGISTER("getPet", CLuaBaseEntity::getPet);
    SOL_REGISTER("getPetID", CLuaBaseEntity::getPetID);
    SOL_REGISTER("isAutomaton", CLuaBaseEntity::isAutomaton);
    SOL_REGISTER("isAvatar", CLuaBaseEntity::isAvatar);
    SOL_REGISTER("isJugPet", CLuaBaseEntity::isJugPet);
    SOL_REGISTER("getPetElement", CLuaBaseEntity::getPetElement);
    SOL_REGISTER("setPet", CLuaBaseEntity::setPet);
    SOL_REGISTER("setPetStats", CLuaBaseEntity::setPetStats);
    SOL_REGISTER("getMinimumPetLevel", CLuaBaseEntity::getMinimumPetLevel);
    SOL_REGISTER("getMaster", CLuaBaseEntity::getMaster);

    SOL_REGISTER("getPetName", CLuaBaseEntity::getPetName);
    SOL_REGISTER("setPetName", CLuaBaseEntity::setPetName);
    SOL_REGISTER("registerChocobo", CLuaBaseEntity::registerChocobo);
    SOL_REGISTER("getFieldChocobo", CLuaBaseEntity::getFieldChocobo);
    SOL_REGISTER("getChocoboUserData", CLuaBaseEntity::getChocoboUserData);
    SOL_REGISTER("setChocoboUserData", CLuaBaseEntity::setChocoboUserData);

    SOL_REGISTER("petAttack", CLuaBaseEntity::petAttack);
    SOL_REGISTER("petAbility", CLuaBaseEntity::petAbility);
    SOL_REGISTER("petRetreat", CLuaBaseEntity::petRetreat);
    SOL_REGISTER("extendCharm", CLuaBaseEntity::extendCharm);

    SOL_REGISTER("addPetMod", CLuaBaseEntity::addPetMod);
    SOL_REGISTER("setPetMod", CLuaBaseEntity::setPetMod);
    SOL_REGISTER("delPetMod", CLuaBaseEntity::delPetMod);

    SOL_REGISTER("hasAttachment", CLuaBaseEntity::hasAttachment);
    SOL_REGISTER("hasAttachmentSet", CLuaBaseEntity::hasAttachmentSet);
    SOL_REGISTER("getAutomatonName", CLuaBaseEntity::getAutomatonName);
    SOL_REGISTER("getAutomatonFrame", CLuaBaseEntity::getAutomatonFrame);
    SOL_REGISTER("setAutomatonFrame", CLuaBaseEntity::setAutomatonFrame);
    SOL_REGISTER("getAutomatonHead", CLuaBaseEntity::getAutomatonHead);
    SOL_REGISTER("setAutomatonHead", CLuaBaseEntity::setAutomatonHead);
    SOL_REGISTER("unlockAttachment", CLuaBaseEntity::unlockAttachment);

    SOL_REGISTER("getActiveManeuverCount", CLuaBaseEntity::getActiveManeuverCount);
    SOL_REGISTER("removeOldestManeuver", CLuaBaseEntity::removeOldestManeuver);
    SOL_REGISTER("removeAllManeuvers", CLuaBaseEntity::removeAllManeuvers);
    SOL_REGISTER("setAttachment", CLuaBaseEntity::setAttachment);
    SOL_REGISTER("getAttachments", CLuaBaseEntity::getAttachments);
    SOL_REGISTER("updateAttachments", CLuaBaseEntity::updateAttachments);
    SOL_REGISTER("reduceBurden", CLuaBaseEntity::reduceBurden);

    SOL_REGISTER("getAllRuneEffects", CLuaBaseEntity::getAllRuneEffects);
    SOL_REGISTER("getActiveRuneCount", CLuaBaseEntity::getActiveRuneCount);
    SOL_REGISTER("getHighestRuneEffect", CLuaBaseEntity::getHighestRuneEffect);
    SOL_REGISTER("getNewestRuneEffect", CLuaBaseEntity::getNewestRuneEffect);
    SOL_REGISTER("removeOldestRune", CLuaBaseEntity::removeOldestRune);
    SOL_REGISTER("removeNewestRune", CLuaBaseEntity::removeNewestRune);
    SOL_REGISTER("removeAllRunes", CLuaBaseEntity::removeAllRunes);

    // Trust related
    SOL_REGISTER("spawnTrust", CLuaBaseEntity::spawnTrust);
    SOL_REGISTER("clearTrusts", CLuaBaseEntity::clearTrusts);
    SOL_REGISTER("getTrustID", CLuaBaseEntity::getTrustID);
    SOL_REGISTER("trustPartyMessage", CLuaBaseEntity::trustPartyMessage);
    SOL_REGISTER("addGambit", CLuaBaseEntity::addGambit);
    SOL_REGISTER("removeGambit", CLuaBaseEntity::removeGambit);
    SOL_REGISTER("removeAllGambits", CLuaBaseEntity::removeAllGambits);
    SOL_REGISTER("setTrustTPSkillSettings", CLuaBaseEntity::setTrustTPSkillSettings);

    // Mob Entity-Specific
    SOL_REGISTER("setMobLevel", CLuaBaseEntity::setMobLevel);
    SOL_REGISTER("getStatRank", CLuaBaseEntity::getStatRank);
    SOL_REGISTER("setStatRank", CLuaBaseEntity::setStatRank);
    SOL_REGISTER("getEcosystem", CLuaBaseEntity::getEcosystem);
    SOL_REGISTER("getFamily", CLuaBaseEntity::getFamily);
    SOL_REGISTER("getSpecies", CLuaBaseEntity::getSpecies);
    SOL_REGISTER("isMobType", CLuaBaseEntity::isMobType);
    SOL_REGISTER("isUndead", CLuaBaseEntity::isUndead);
    SOL_REGISTER("isNM", CLuaBaseEntity::isNM);

    SOL_REGISTER("getModelSize", CLuaBaseEntity::getModelSize);
    SOL_REGISTER("setModelSize", CLuaBaseEntity::setModelSize);
    SOL_REGISTER("getHitboxSize", CLuaBaseEntity::getHitboxSize);
    SOL_REGISTER("setHitboxSize", CLuaBaseEntity::setHitboxSize);
    SOL_REGISTER("getMeleeRange", CLuaBaseEntity::getMeleeRange);
    SOL_REGISTER("setMobFlags", CLuaBaseEntity::setMobFlags);
    SOL_REGISTER("getMobFlags", CLuaBaseEntity::getMobFlags);
    SOL_REGISTER("setNpcFlags", CLuaBaseEntity::setNpcFlags);
    SOL_REGISTER("setNpcAlwaysRelevant", CLuaBaseEntity::setNpcAlwaysRelevant);

    SOL_REGISTER("spawn", CLuaBaseEntity::spawn);
    SOL_REGISTER("isSpawned", CLuaBaseEntity::isSpawned);
    SOL_REGISTER("getSpawnPos", CLuaBaseEntity::getSpawnPos);
    SOL_REGISTER("setSpawn", CLuaBaseEntity::setSpawn);
    SOL_REGISTER("getRespawnTime", CLuaBaseEntity::getRespawnTime);
    SOL_REGISTER("setRespawnTime", CLuaBaseEntity::setRespawnTime);
    SOL_REGISTER("getSpawnSlotMobs", CLuaBaseEntity::getSpawnSlotMobs);

    SOL_REGISTER("instantiateMob", CLuaBaseEntity::instantiateMob);

    SOL_REGISTER("hasTrait", CLuaBaseEntity::hasTrait);
    SOL_REGISTER("hasImmunity", CLuaBaseEntity::hasImmunity);
    SOL_REGISTER("addImmunity", CLuaBaseEntity::addImmunity);
    SOL_REGISTER("delImmunity", CLuaBaseEntity::delImmunity);

    SOL_REGISTER("setAggressive", CLuaBaseEntity::setAggressive);
    SOL_REGISTER("setTrueDetection", CLuaBaseEntity::setTrueDetection);
    SOL_REGISTER("setUnkillable", CLuaBaseEntity::setUnkillable);
    SOL_REGISTER("getUnkillable", CLuaBaseEntity::getUnkillable);
    SOL_REGISTER("setUntargetable", CLuaBaseEntity::setUntargetable);
    SOL_REGISTER("getUntargetable", CLuaBaseEntity::getUntargetable);
    SOL_REGISTER("setPriorityRender", CLuaBaseEntity::setPriorityRender);
    SOL_REGISTER("setIsAggroable", CLuaBaseEntity::setIsAggroable);
    SOL_REGISTER("isAggroable", CLuaBaseEntity::isAggroable);

    SOL_REGISTER("setDelay", CLuaBaseEntity::setDelay);
    SOL_REGISTER("setDamage", CLuaBaseEntity::setDamage);
    SOL_REGISTER("getSpellListId", CLuaBaseEntity::getSpellListId);
    SOL_REGISTER("hasSpellList", CLuaBaseEntity::hasSpellList);
    SOL_REGISTER("setSpellList", CLuaBaseEntity::setSpellList);
    SOL_REGISTER("setAutoAttackEnabled", CLuaBaseEntity::setAutoAttackEnabled);
    SOL_REGISTER("setRangedAttackEnabled", CLuaBaseEntity::setRangedAttackEnabled);
    SOL_REGISTER("isRangedAttackEnabled", CLuaBaseEntity::isRangedAttackEnabled);
    SOL_REGISTER("setMagicCastingEnabled", CLuaBaseEntity::setMagicCastingEnabled);
    SOL_REGISTER("setMobAbilityEnabled", CLuaBaseEntity::setMobAbilityEnabled);
    SOL_REGISTER("setMobSkillAttack", CLuaBaseEntity::setMobSkillAttack);

    SOL_REGISTER("getMobMod", CLuaBaseEntity::getMobMod);
    SOL_REGISTER("setMobMod", CLuaBaseEntity::setMobMod);
    SOL_REGISTER("addMobMod", CLuaBaseEntity::addMobMod);
    SOL_REGISTER("delMobMod", CLuaBaseEntity::delMobMod);

    SOL_REGISTER("getfTPModifierOverride", CLuaBaseEntity::getfTPModifierOverride);
    SOL_REGISTER("setfTPModifierOverride", CLuaBaseEntity::setfTPModifierOverride);

    SOL_REGISTER("getBattleTime", CLuaBaseEntity::getBattleTime);
    SOL_REGISTER("getCrystalElement", CLuaBaseEntity::getCrystalElement);
    SOL_REGISTER("setCrystalElement", CLuaBaseEntity::setCrystalElement);

    SOL_REGISTER("getBehavior", CLuaBaseEntity::getBehavior);
    SOL_REGISTER("setBehavior", CLuaBaseEntity::setBehavior);
    SOL_REGISTER("getLink", CLuaBaseEntity::getLink);
    SOL_REGISTER("setLink", CLuaBaseEntity::setLink);
    SOL_REGISTER("getRoamFlags", CLuaBaseEntity::getRoamFlags);
    SOL_REGISTER("setRoamFlags", CLuaBaseEntity::setRoamFlags);

    SOL_REGISTER("getTarget", CLuaBaseEntity::getTarget);
    SOL_REGISTER("updateTarget", CLuaBaseEntity::updateTarget);
    SOL_REGISTER("getEnmityList", CLuaBaseEntity::getEnmityList);
    SOL_REGISTER("getTrickAttackChar", CLuaBaseEntity::getTrickAttackChar);

    SOL_REGISTER("actionQueueEmpty", CLuaBaseEntity::actionQueueEmpty);

    SOL_REGISTER("castSpell", CLuaBaseEntity::castSpell);
    SOL_REGISTER("useJobAbility", CLuaBaseEntity::useJobAbility);
    SOL_REGISTER("useMobAbility", CLuaBaseEntity::useMobAbility);
    SOL_REGISTER("usePetAbility", CLuaBaseEntity::usePetAbility);
    SOL_REGISTER("getAbilityDistance", CLuaBaseEntity::getAbilityDistance);
    SOL_REGISTER("hasTPMoves", CLuaBaseEntity::hasTPMoves);
    SOL_REGISTER("drawIn", CLuaBaseEntity::drawIn);

    SOL_REGISTER("weaknessTrigger", CLuaBaseEntity::weaknessTrigger);
    SOL_REGISTER("restoreFromChest", CLuaBaseEntity::restoreFromChest);
    SOL_REGISTER("hasPreventActionEffect", CLuaBaseEntity::hasPreventActionEffect);
    SOL_REGISTER("stun", CLuaBaseEntity::stun);
    SOL_REGISTER("untargetableAndUnactionable", CLuaBaseEntity::untargetableAndUnactionable);
    SOL_REGISTER("tryHitInterrupt", CLuaBaseEntity::tryHitInterrupt);

    SOL_REGISTER("getPool", CLuaBaseEntity::getPool);
    SOL_REGISTER("getDropID", CLuaBaseEntity::getDropID);
    SOL_REGISTER("setDropID", CLuaBaseEntity::setDropID);
    SOL_REGISTER("addTreasure", CLuaBaseEntity::addTreasure);
    SOL_REGISTER("getTreasurePool", CLuaBaseEntity::getTreasurePool);
    SOL_REGISTER("getStealItem", CLuaBaseEntity::getStealItem);
    SOL_REGISTER("getDespoilItem", CLuaBaseEntity::getDespoilItem);
    SOL_REGISTER("getDespoilDebuff", CLuaBaseEntity::getDespoilDebuff);
    SOL_REGISTER("itemStolen", CLuaBaseEntity::itemStolen);
    SOL_REGISTER("itemDespoiled", CLuaBaseEntity::itemDespoiled);
    SOL_REGISTER("getTHlevel", CLuaBaseEntity::getTHlevel);
    SOL_REGISTER("setTHlevel", CLuaBaseEntity::setTHlevel);

    // TriggerArea management
    SOL_REGISTER("isPlayerInTriggerArea", CLuaBaseEntity::isPlayerInTriggerArea);
    SOL_REGISTER("onPlayerTriggerAreaEnter", CLuaBaseEntity::onPlayerTriggerAreaEnter);
    SOL_REGISTER("onPlayerTriggerAreaLeave", CLuaBaseEntity::onPlayerTriggerAreaLeave);
    SOL_REGISTER("clearPlayerTriggerAreas", CLuaBaseEntity::clearPlayerTriggerAreas);

    SOL_REGISTER("updateToEntireZone", CLuaBaseEntity::updateToEntireZone);
    SOL_REGISTER("sendEntityUpdateToPlayer", CLuaBaseEntity::sendEntityUpdateToPlayer);
    SOL_REGISTER("sendEmptyEntityUpdateToPlayer", CLuaBaseEntity::sendEmptyEntityUpdateToPlayer);
    SOL_REGISTER("forceRezone", CLuaBaseEntity::forceRezone);

    // Abyssea
    SOL_REGISTER("getAvailableTraverserStones", CLuaBaseEntity::getAvailableTraverserStones);
    SOL_REGISTER("getTraverserEpoch", CLuaBaseEntity::getTraverserEpoch);
    SOL_REGISTER("setTraverserEpoch", CLuaBaseEntity::setTraverserEpoch);
    SOL_REGISTER("getClaimedTraverserStones", CLuaBaseEntity::getClaimedTraverserStones);
    SOL_REGISTER("addClaimedTraverserStones", CLuaBaseEntity::addClaimedTraverserStones);
    SOL_REGISTER("setClaimedTraverserStones", CLuaBaseEntity::setClaimedTraverserStones);

    SOL_REGISTER("getHistory", CLuaBaseEntity::getHistory);

    SOL_REGISTER("clearActionQueue", CLuaBaseEntity::clearActionQueue);
    SOL_REGISTER("clearTimerQueue", CLuaBaseEntity::clearTimerQueue);

    SOL_REGISTER("getChocoboRaisingInfo", CLuaBaseEntity::getChocoboRaisingInfo);
    SOL_REGISTER("setChocoboRaisingInfo", CLuaBaseEntity::setChocoboRaisingInfo);
    SOL_REGISTER("deleteRaisedChocobo", CLuaBaseEntity::deleteRaisedChocobo);

    SOL_REGISTER("setMannequinPose", CLuaBaseEntity::setMannequinPose);
    SOL_REGISTER("getMannequinPose", CLuaBaseEntity::getMannequinPose);

    // Fish Ranking Contest
    SOL_REGISTER("submitContestFish", CLuaBaseEntity::submitContestFish);
    SOL_REGISTER("withdrawContestFish", CLuaBaseEntity::withdrawContestFish);
    SOL_REGISTER("getContestScore", CLuaBaseEntity::getContestScore);
    SOL_REGISTER("getContestRank", CLuaBaseEntity::getContestRank);
    SOL_REGISTER("getContestRewardStatus", CLuaBaseEntity::getContestRewardStatus);
    SOL_REGISTER("getContestRankHistory", CLuaBaseEntity::getContestRankHistory);
    SOL_REGISTER("claimContestReward", CLuaBaseEntity::claimContestReward);
}

auto operator<<(std::ostream& os, const CLuaBaseEntity& entity) -> std::ostream&
{
    if (entity.m_PBaseEntity != nullptr)
    {
        std::string id         = std::to_string(entity.m_PBaseEntity->id);
        std::string name       = entity.m_PBaseEntity->name;
        std::string packetName = entity.m_PBaseEntity->packetName;
        std::string type       = "";
        switch (entity.m_PBaseEntity->objtype)
        {
            case TYPE_NONE:
            {
                type = "TYPE_NONE";
                break;
            }
            case TYPE_PC:
            {
                type = "TYPE_PC";
                break;
            }
            case TYPE_NPC:
            {
                type = "TYPE_NPC";
                break;
            }
            case TYPE_MOB:
            {
                type = "TYPE_MOB";
                break;
            }
            case TYPE_PET:
            {
                type = "TYPE_PET";
                break;
            }
            case TYPE_SHIP:
            {
                type = "TYPE_SHIP";
                break;
            }
            case TYPE_TRUST:
            {
                type = "TYPE_TRUST";
                break;
            }
            case TYPE_FELLOW:
            {
                type = "TYPE_FELLOW";
                break;
            }
            default:
            {
                type = "UNKNOWN";
                break;
            }
        }

        std::string ending = (packetName.empty()) ? ")" : " | " + packetName + ")";
        return os << "CLuaBaseEntity(" << type << " | " << id << " | " << name << ending;
    }

    return os << "CLuaBaseEntity(nullptr)";
}

//==========================================================//
