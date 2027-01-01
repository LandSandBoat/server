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

#include "lua/helpers/lua_client_entity_pair_actions.h"

#include "ai/ai_container.h"
#include "common/timer.h"
#include "common/utils.h"
#include "enums/packet_s2c.h"
#include "lua/helpers/lua_client_entity_pair_entities.h"
#include "lua/helpers/lua_client_entity_pair_events.h"
#include "lua/helpers/lua_client_entity_pair_packets.h"
#include "lua/lua_client_entity_pair.h"
#include "lua/lua_simulation.h"
#include "lua/luautils.h"
#include "map/ability.h"
#include "map/ai/controllers/player_controller.h"
#include "map/entities/char_entity.h"
#include "map/enums/party_kind.h"
#include "map/item_container.h"
#include "map/items.h"
#include "map/items/item.h"
#include "map/items/transactions/player_trade.h"
#include "map/lua/lua_base_entity.h"
#include "map/packets/c2s/0x017_charreq2.h"
#include "map/packets/c2s/0x01a_action.h"
#include "map/packets/c2s/0x028_item_dump.h"
#include "map/packets/c2s/0x029_item_move.h"
#include "map/packets/c2s/0x032_trade_req.h"
#include "map/packets/c2s/0x033_trade_res.h"
#include "map/packets/c2s/0x034_trade_list.h"
#include "map/packets/c2s/0x036_item_transfer.h"
#include "map/packets/c2s/0x037_item_use.h"
#include "map/packets/c2s/0x03a_item_stack.h"
#include "map/packets/c2s/0x03d_black_edit.h"
#include "map/packets/c2s/0x04d_pbx.h"
#include "map/packets/c2s/0x04e_auc.h"
#include "map/packets/c2s/0x051_equipset_set.h"
#include "map/packets/c2s/0x053_lockstyle.h"
#include "map/packets/c2s/0x058_recipe.h"
#include "map/packets/c2s/0x06e_group_solicit_req.h"
#include "map/packets/c2s/0x06f_group_leave.h"
#include "map/packets/c2s/0x074_group_solicit_res.h"
#include "map/packets/c2s/0x077_group_change2.h"
#include "map/packets/c2s/0x083_shop_buy.h"
#include "map/packets/c2s/0x096_combine_ask.h"
#include "map/packets/c2s/0x0aa_guild_buy.h"
#include "map/packets/c2s/0x0ab_guild_buylist.h"
#include "map/packets/c2s/0x0ac_guild_sell.h"
#include "map/packets/c2s/0x0ad_guild_selllist.h"
#include "map/packets/c2s/0x0c4_group_comlink_active.h"
#include "map/packets/c2s/0x0dc_config.h"
#include "map/packets/c2s/0x0e0_set_usermsg.h"
#include "map/packets/c2s/0x0fa_myroom_layout.h"
#include "map/packets/c2s/0x0fc_myroom_plant_add.h"
#include "map/packets/c2s/0x0fd_myroom_plant_check.h"
#include "map/packets/c2s/0x0fe_myroom_plant_crop.h"
#include "map/packets/c2s/0x0ff_myroom_plant_stop.h"
#include "map/packets/c2s/0x100_myroom_job.h"
#include "map/packets/c2s/0x102_extended_job.h"
#include "map/packets/c2s/0x105_bazaar_list.h"
#include "map/packets/c2s/0x106_bazaar_buy.h"
#include "map/packets/c2s/0x109_bazaar_open.h"
#include "map/packets/c2s/0x10a_bazaar_itemset.h"
#include "map/packets/c2s/0x10b_bazaar_close.h"
#include "map/packets/c2s/0x11c_party_request.h"
#include "map/status_effect_container.h"
#include "packets/c2s/0x015_pos.h"
#include "test_char.h"
#include "test_common.h"

namespace
{

// The server ignores a talk or trade aimed at a hidden NPC, which would otherwise surface as a missing event.
auto canInteract(const CBaseEntity* PTarget, const CCharEntity* PChar) -> bool
{
    const auto isShown = PTarget->PAI->IsSpawned() && PTarget->status == xi::Status::Normal;
    return isShown || PChar->inMogHouse(xi::MogHouse::Own);
}

} // namespace

CLuaClientEntityPairActions::CLuaClientEntityPairActions(CLuaClientEntityPair* parent)
: parent_(parent)
{
}

/************************************************************************
 *  Function: move()
 *  Purpose : Emits packet to move the character.
 *  Example : player.actions:move(10, 10, 10)
 *  Notes   :
 ************************************************************************/

void CLuaClientEntityPairActions::move(const float x, const float y, const float z, sol::optional<uint8_t> rot) const
{
    const auto packet    = parent_->packets().createPacket<GP_CLI_COMMAND_POS>();
    auto*      posPacket = packet->as<GP_CLI_COMMAND_POS>();
    posPacket->x         = x;
    posPacket->z         = y;
    posPacket->y         = z;
    posPacket->dir       = rot.value_or(0);

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: useSpell()
 *  Purpose : Emits packet to use a spell on a target.
 *  Example : player.actions:useSpell(mob, xi.magic.spell.STONE)
 *  Notes   : This only starts the cast, you must skip time forward and tick to complete it.
 ************************************************************************/

void CLuaClientEntityPairActions::useSpell(CLuaBaseEntity* target, const xi::Spell spellId) const
{
    if (!target)
    {
        TestError("useSpell: Invalid target");
        return;
    }

    const auto packet               = parent_->packets().createPacket<GP_CLI_COMMAND_ACTION>();
    auto*      actionPacket         = packet->as<GP_CLI_COMMAND_ACTION>();
    actionPacket->UniqueNo          = target->getID();
    actionPacket->ActIndex          = target->getTargID();
    actionPacket->ActionID          = GP_CLI_COMMAND_ACTION_ACTIONID::CastMagic;
    actionPacket->CastMagic.SpellId = static_cast<uint32_t>(spellId);

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: setBlueSpells()
 *  Purpose : Populates the player's BLU spell page from a list of spell IDs.
 *  Example : player.actions:setBlueSpells({ xi.magic.spell.HEAVY_STRIKE })
 ************************************************************************/

void CLuaClientEntityPairActions::setBlueSpells(const sol::table& spellIds) const
{
    uint8 slot = 0;

    for (auto& kv : spellIds)
    {
        if (slot >= 20)
        {
            break;
        }

        const auto spellId                   = kv.second.as<uint16>();
        const auto offsettedId               = static_cast<uint8>(spellId - 0x200);
        const auto packet                    = parent_->packets().createPacket<GP_CLI_COMMAND_EXTENDED_JOB>();
        auto*      bluPacket                 = packet->as<GP_CLI_COMMAND_EXTENDED_JOB>();
        bluPacket->Data.bluData.JobIndex     = static_cast<uint8_t>(xi::Job::BLU);
        bluPacket->Data.bluData.SpellId      = offsettedId;
        bluPacket->Data.bluData.Spells[slot] = offsettedId;

        parent_->packets().sendBasicPacket(*packet);
        ++slot;
    }
}

/************************************************************************
 *  Function: useWeaponskill()
 *  Purpose : Emits packet to use a weaponskill on a target.
 *  Example : player.actions:useWeaponskill(mob, xi.ws.TACHI_KOKI)
 *  Notes   :
 ************************************************************************/

void CLuaClientEntityPairActions::useWeaponskill(CLuaBaseEntity* target, const uint16 wsId) const
{
    if (!target)
    {
        TestError("useWeaponskill: Invalid target");
        return;
    }

    const auto packet                 = parent_->packets().createPacket<GP_CLI_COMMAND_ACTION>();
    auto*      actionPacket           = packet->as<GP_CLI_COMMAND_ACTION>();
    actionPacket->UniqueNo            = target->getID();
    actionPacket->ActIndex            = target->getTargID();
    actionPacket->ActionID            = GP_CLI_COMMAND_ACTION_ACTIONID::Weaponskill;
    actionPacket->Weaponskill.SkillId = wsId;

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: useAbility()
 *  Purpose : Emits packet to use an ability on a target.
 *  Example : player.actions:useAbility(player, xi.jobAbility.BERSERK)
 *  Notes   :
 ************************************************************************/

void CLuaClientEntityPairActions::useAbility(CLuaBaseEntity* target, const xi::JobAbility abilityId) const
{
    if (!target)
    {
        TestError("useAbility: Invalid target");
        return;
    }

    const auto packet                = parent_->packets().createPacket<GP_CLI_COMMAND_ACTION>();
    auto*      actionPacket          = packet->as<GP_CLI_COMMAND_ACTION>();
    actionPacket->UniqueNo           = target->getID();
    actionPacket->ActIndex           = target->getTargID();
    actionPacket->ActionID           = GP_CLI_COMMAND_ACTION_ACTIONID::JobAbility;
    actionPacket->JobAbility.SkillId = std::to_underlying(abilityId);

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: useMonsterSkill()
 *  Purpose : Emits packet to use a Monstrosity TP move on a target.
 *  Example : player.actions:useMonsterSkill(mob, 343) -- Fireball
 *  Notes   : Takes the client-facing DAT skill id, not a mob skill id.
 ************************************************************************/

void CLuaClientEntityPairActions::useMonsterSkill(CLuaBaseEntity* target, const uint16 datSkillId) const
{
    if (!target)
    {
        TestError("useMonsterSkill: Invalid target");
        return;
    }

    const auto packet                  = parent_->packets().createPacket<GP_CLI_COMMAND_ACTION>();
    auto*      actionPacket            = packet->as<GP_CLI_COMMAND_ACTION>();
    actionPacket->UniqueNo             = target->getID();
    actionPacket->ActIndex             = target->getTargID();
    actionPacket->ActionID             = GP_CLI_COMMAND_ACTION_ACTIONID::MonsterSkill;
    actionPacket->MonsterSkill.SkillId = datSkillId;

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: changeTarget()
 *  Purpose : Emits packet to change target.
 *  Example : player.actions:changeTarget(newMob)
 *  Notes   :
 ************************************************************************/

void CLuaClientEntityPairActions::changeTarget(CLuaBaseEntity* target) const
{
    if (!target)
    {
        TestError("changeTarget: Invalid target");
        return;
    }

    const auto packet       = parent_->packets().createPacket<GP_CLI_COMMAND_ACTION>();
    auto*      actionPacket = packet->as<GP_CLI_COMMAND_ACTION>();
    actionPacket->UniqueNo  = target->getID();
    actionPacket->ActIndex  = target->getTargID();
    actionPacket->ActionID  = GP_CLI_COMMAND_ACTION_ACTIONID::ChangeTarget;

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: requestEntity()
 *  Purpose : Emits packet to ask the server for an entity by its id.
 *  Example : player.actions:requestEntity(mob)
 *  Notes   :
 ************************************************************************/

void CLuaClientEntityPairActions::requestEntity(CLuaBaseEntity* target) const
{
    if (!target)
    {
        TestError("requestEntity: Invalid target");
        return;
    }

    const auto packet = parent_->packets().createPacket<GP_CLI_COMMAND_CHARREQ2>();

    packet->as<GP_CLI_COMMAND_CHARREQ2>()->UniqueNo2 = target->getID();

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: rangedAttack()
 *  Purpose : Emits packet to range attack.
 *  Example : player.actions:rangedAttack(mob)
 *  Notes   : This only starts the attack, you must skip time forward and tick to complete it.
 ************************************************************************/

void CLuaClientEntityPairActions::rangedAttack(CLuaBaseEntity* target) const
{
    if (!target)
    {
        TestError("rangedAttack: Invalid target");
        return;
    }

    const auto packet       = parent_->packets().createPacket<GP_CLI_COMMAND_ACTION>();
    auto*      actionPacket = packet->as<GP_CLI_COMMAND_ACTION>();
    actionPacket->UniqueNo  = target->getID();
    actionPacket->ActIndex  = target->getTargID();
    actionPacket->ActionID  = GP_CLI_COMMAND_ACTION_ACTIONID::Shoot;

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: useItem()
 *  Purpose : Emits packet to use an item.
 *  Example : player.actions:useItem(player, 5, xi.inv.INVENTORY) -- uses item in slot 5 of inventory on self
 *  Notes   : This only starts the item use, you must skip time forward and tick to complete it.
 ************************************************************************/

void CLuaClientEntityPairActions::useItem(CLuaBaseEntity* target, const uint8 slotId, const sol::optional<uint8> storageId) const
{
    if (!target)
    {
        TestError("useItem: Invalid target");
        return;
    }

    const auto packet             = parent_->packets().createPacket<GP_CLI_COMMAND_ITEM_USE>();
    auto*      itemPacket         = packet->as<GP_CLI_COMMAND_ITEM_USE>();
    itemPacket->UniqueNo          = target->getID();
    itemPacket->ItemNum           = 0;
    itemPacket->ActIndex          = target->getTargID();
    itemPacket->PropertyItemIndex = slotId;
    itemPacket->Category          = storageId.value_or(0);

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: trigger()
 *  Purpose : Emits packet to trigger a NPC.
 *  Example : player.actions:trigger(npc)
 *  Notes   : Can optionally expect a specific event to be triggered.
 ************************************************************************/

void CLuaClientEntityPairActions::trigger(CLuaBaseEntity* target, sol::optional<sol::table> expectedEvent) const
{
    if (!target)
    {
        TestError("trigger: Invalid target");
        return;
    }

    if (expectedEvent.has_value() && !canInteract(target->GetBaseEntity(), parent_->testChar()->entity()))
    {
        TestError("trigger: {} ({}) is hidden, so the server ignores the talk", target->getName(), target->getID());
        return;
    }

    const auto packet       = parent_->packets().createPacket<GP_CLI_COMMAND_ACTION>();
    auto*      actionPacket = packet->as<GP_CLI_COMMAND_ACTION>();
    actionPacket->UniqueNo  = target->getID();
    actionPacket->ActIndex  = target->getTargID();
    actionPacket->ActionID  = GP_CLI_COMMAND_ACTION_ACTIONID::Talk;

    parent_->packets().sendBasicPacket(*packet);
    if (expectedEvent.has_value())
    {
        parent_->events().expect(expectedEvent.value());
    }
}

/************************************************************************
 *  Function: guildBuy()
 *  Purpose : Emits packet to buy an item from a guild shop.
 *  Example : player.actions:guildBuy(xi.item.CHUNK_OF_TIN_ORE, 1)
 ************************************************************************/

void CLuaClientEntityPairActions::guildBuy(uint16 itemId, uint8 quantity) const
{
    const auto packet      = parent_->packets().createPacket<GP_CLI_COMMAND_GUILD_BUY>();
    auto*      buy         = packet->as<GP_CLI_COMMAND_GUILD_BUY>();
    buy->ItemNo            = itemId;
    buy->PropertyItemIndex = 0;
    buy->ItemNum           = quantity;

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: guildSell()
 *  Purpose : Emits packet to sell an item to a guild shop.
 *  Example : player.actions:guildSell(xi.item.CHUNK_OF_TIN_ORE, 1)
 ************************************************************************/

void CLuaClientEntityPairActions::guildSell(uint16 itemId, uint8 quantity) const
{
    const auto packet       = parent_->packets().createPacket<GP_CLI_COMMAND_GUILD_SELL>();
    auto*      sell         = packet->as<GP_CLI_COMMAND_GUILD_SELL>();
    sell->ItemNo            = itemId;
    sell->PropertyItemIndex = 0;
    sell->ItemNum           = quantity;

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: guildBuyList()
 *  Purpose : Requests a guild shop's buy list and returns it decoded
 *  Example : local list = player.actions:guildBuyList()
 ************************************************************************/

auto CLuaClientEntityPairActions::guildBuyList() const -> sol::table
{
    parent_->packets().clear();

    const auto packet = parent_->packets().createPacket<GP_CLI_COMMAND_GUILD_BUYLIST>();
    parent_->packets().sendBasicPacket(*packet);

    return parent_->packets().guildList(static_cast<uint16>(PacketS2C::GP_SERV_COMMAND_GUILD_BUYLIST));
}

/************************************************************************
 *  Function: guildSellList()
 *  Purpose : Requests a guild shop's sell list and returns it decoded
 *  Example : local list = player.actions:guildSellList()
 ************************************************************************/

auto CLuaClientEntityPairActions::guildSellList() const -> sol::table
{
    parent_->packets().clear();

    const auto packet = parent_->packets().createPacket<GP_CLI_COMMAND_GUILD_SELLLIST>();
    parent_->packets().sendBasicPacket(*packet);

    return parent_->packets().guildList(static_cast<uint16>(PacketS2C::GP_SERV_COMMAND_GUILD_SELLLIST));
}

/************************************************************************
 *  Function: recipeRandom()
 *  Purpose : Asks a guild for a random recipe near a level and returns it decoded
 *  Example : local recipe = player.actions:recipeRandom(1, 10)
 *  Notes   : craftId runs from 1 (Woodworking) to 8 (Cooking)
 ************************************************************************/

auto CLuaClientEntityPairActions::recipeRandom(const uint16 craftId, const uint16 level) const -> sol::table
{
    parent_->packets().clear();

    const auto packet  = parent_->packets().createPacket<GP_CLI_COMMAND_RECIPE>();
    auto*      request = packet->as<GP_CLI_COMMAND_RECIPE>();
    request->skill     = craftId;
    request->level     = level;
    request->Mode      = std::to_underlying(GP_CLI_COMMAND_RECIPE_MODE::RequestAvailableRankList);

    parent_->packets().sendBasicPacket(*packet);

    return parent_->packets().recipeDetails();
}

/************************************************************************
 *  Function: recipeList()
 *  Purpose : Requests a page of 16 recipes for the Amateur rank and returns it decoded
 *  Example : local page = player.actions:recipeList(1, 10, 16)
 *  Notes   : offset must be a multiple of 16
 ************************************************************************/

auto CLuaClientEntityPairActions::recipeList(const uint16 craftId, const uint16 level, const uint16 offset) const -> sol::table
{
    parent_->packets().clear();

    const auto packet  = parent_->packets().createPacket<GP_CLI_COMMAND_RECIPE>();
    auto*      request = packet->as<GP_CLI_COMMAND_RECIPE>();
    request->skill     = craftId;
    request->level     = level;
    request->Mode      = std::to_underlying(GP_CLI_COMMAND_RECIPE_MODE::RequestAvailableRecipeList);
    request->Param1    = offset;

    parent_->packets().sendBasicPacket(*packet);

    return parent_->packets().recipeList();
}

/************************************************************************
 *  Function: recipeDetails()
 *  Purpose : Requests one recipe of the Amateur rank by its place in the list and returns it decoded
 *  Example : local recipe = player.actions:recipeDetails(1, 10, 0)
 ************************************************************************/

auto CLuaClientEntityPairActions::recipeDetails(const uint16 craftId, const uint16 level, const uint16 index) const -> sol::table
{
    parent_->packets().clear();

    const auto packet  = parent_->packets().createPacket<GP_CLI_COMMAND_RECIPE>();
    auto*      request = packet->as<GP_CLI_COMMAND_RECIPE>();
    request->skill     = craftId;
    request->level     = level;
    request->Mode      = std::to_underlying(GP_CLI_COMMAND_RECIPE_MODE::RequestRecipeMaterials);
    request->Param3    = index;

    parent_->packets().sendBasicPacket(*packet);

    return parent_->packets().recipeDetails();
}

/************************************************************************
 *  Function: auctionSell()
 *  Purpose : Emits packet to list an inventory item on the auction house.
 *  Example : player.actions:auctionSell(1, 1000, true)
 ************************************************************************/

void CLuaClientEntityPairActions::auctionSell(const uint8 invSlot, const uint32 price, const bool stack) const
{
    const auto packet                  = parent_->packets().createPacket<GP_CLI_COMMAND_AUC>();
    auto*      listing                 = packet->as<GP_CLI_COMMAND_AUC>();
    listing->Command                   = GP_CLI_COMMAND_AUC_COMMAND::LotIn;
    listing->Param.LotIn.LimitPrice    = price;
    listing->Param.LotIn.ItemWorkIndex = invSlot;
    listing->Param.LotIn.ItemStacks    = static_cast<uint32>(!stack);

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: auctionBuy()
 *  Purpose : Emits packet to bid on an auction house item.
 *  Example : player.actions:auctionBuy(xi.item.FIRE_CRYSTAL, 1000, true)
 ************************************************************************/

void CLuaClientEntityPairActions::auctionBuy(const uint16 itemId, const uint32 price, const bool stack) const
{
    const auto packet         = parent_->packets().createPacket<GP_CLI_COMMAND_AUC>();
    auto*      bid            = packet->as<GP_CLI_COMMAND_AUC>();
    bid->Command              = GP_CLI_COMMAND_AUC_COMMAND::Bid;
    bid->Param.Bid.BidPrice   = price;
    bid->Param.Bid.ItemNo     = itemId;
    bid->Param.Bid.ItemStacks = static_cast<uint32>(!stack);

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: deliveryBoxOpen()
 *  Purpose : Emits packet to open the incoming delivery box.
 *  Example : player.actions:deliveryBoxOpen()
 ************************************************************************/

void CLuaClientEntityPairActions::deliveryBoxOpen() const
{
    const auto packet = parent_->packets().createPacket<GP_CLI_COMMAND_PBX>();
    auto*      open   = packet->as<GP_CLI_COMMAND_PBX>();
    open->Command     = std::to_underlying(GP_CLI_COMMAND_PBX_COMMAND::PostOpen);
    open->BoxNo       = std::to_underlying(GP_CLI_COMMAND_PBX_BOXNO::None);
    open->PostWorkNo  = -1;
    open->ItemWorkNo  = -1;
    open->ItemStacks  = -1;

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: deliveryBoxReceive()
 *  Purpose : Emits packet to pull the next delivery into a slot of the open incoming box.
 *  Example : player.actions:deliveryBoxReceive(0)
 *  Notes   : The server answers on the next tick, read it with player.packets:deliveries()
 ************************************************************************/

void CLuaClientEntityPairActions::deliveryBoxReceive(const uint8 boxSlot) const
{
    const auto packet   = parent_->packets().createPacket<GP_CLI_COMMAND_PBX>();
    auto*      receive  = packet->as<GP_CLI_COMMAND_PBX>();
    receive->Command    = std::to_underlying(GP_CLI_COMMAND_PBX_COMMAND::Recv);
    receive->BoxNo      = std::to_underlying(GP_CLI_COMMAND_PBX_BOXNO::Incoming);
    receive->PostWorkNo = static_cast<int8>(boxSlot);
    receive->ItemWorkNo = 1;
    receive->ItemStacks = -1;

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: shopBuy()
 *  Purpose : Emits packet 0x083 to buy from the currently open shop.
 *  Example : p1.actions:shopBuy(0, 1)
 ************************************************************************/

void CLuaClientEntityPairActions::shopBuy(uint16 shopSlot, uint32 quantity) const
{
    const auto packet      = parent_->packets().createPacket<GP_CLI_COMMAND_SHOP_BUY>();
    auto*      buy         = packet->as<GP_CLI_COMMAND_SHOP_BUY>();
    buy->ItemNum           = quantity;
    buy->ShopNo            = 0;
    buy->ShopItemIndex     = shopSlot;
    buy->PropertyItemIndex = 0;

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: inviteToParty()
 *  Purpose : Emits packet to invite a PC.
 *  Example : player.actions:inviteToParty(player2)
 *  Notes   :
 ************************************************************************/

void CLuaClientEntityPairActions::inviteToParty(CLuaBaseEntity* player) const
{
    if (!player)
    {
        TestError("inviteToParty: Invalid player");
        return;
    }

    const auto packet       = parent_->packets().createPacket<GP_CLI_COMMAND_GROUP_SOLICIT_REQ>();
    auto*      invitePacket = packet->as<GP_CLI_COMMAND_GROUP_SOLICIT_REQ>();
    invitePacket->UniqueNo  = player->getID();
    invitePacket->ActIndex  = player->getTargID();
    invitePacket->Kind      = PartyKind::Party;

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: formAlliance()
 *  Purpose : Emits packet to form an alliance.
 *  Example : player.actions:formAlliance(player2)
 *  Notes   :
 ************************************************************************/

void CLuaClientEntityPairActions::formAlliance(CLuaBaseEntity* player) const
{
    if (!player)
    {
        TestError("formAlliance: Invalid player");
        return;
    }

    const auto packet       = parent_->packets().createPacket<GP_CLI_COMMAND_GROUP_SOLICIT_REQ>();
    auto*      invitePacket = packet->as<GP_CLI_COMMAND_GROUP_SOLICIT_REQ>();
    invitePacket->UniqueNo  = player->getID();
    invitePacket->ActIndex  = player->getTargID();
    invitePacket->Kind      = PartyKind::Alliance;

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: acceptPartyInvite()
 *  Purpose : Emits packet to accept a party invite.
 *  Example : player.actions:acceptPartyInvite()
 *  Notes   :
 ************************************************************************/

void CLuaClientEntityPairActions::acceptPartyInvite() const
{
    const auto packet         = parent_->packets().createPacket<GP_CLI_COMMAND_GROUP_SOLICIT_RES>();
    auto*      responsePacket = packet->as<GP_CLI_COMMAND_GROUP_SOLICIT_RES>();
    responsePacket->Res       = static_cast<uint8>(GP_CLI_COMMAND_GROUP_SOLICIT_RES_RES::Accept);

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: leaveParty()
 *  Purpose : Emits packet to leave the current party.
 *  Example : player.actions:leaveParty()
 *  Notes   :
 ************************************************************************/

void CLuaClientEntityPairActions::leaveParty() const
{
    const auto packet      = parent_->packets().createPacket<GP_CLI_COMMAND_GROUP_LEAVE>();
    auto*      leavePacket = packet->as<GP_CLI_COMMAND_GROUP_LEAVE>();
    leavePacket->Kind      = PartyKind::Party;

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: requestParty()
 *  Purpose : Emits packet to request to join a PC's party.
 *  Example : player.actions:requestParty(player2)
 *  Notes   :
 ************************************************************************/

void CLuaClientEntityPairActions::requestParty(CLuaBaseEntity* player) const
{
    if (!player)
    {
        TestError("requestParty: Invalid player");
        return;
    }

    const auto packet        = parent_->packets().createPacket<GP_CLI_COMMAND_PARTY_REQUEST>();
    auto*      requestPacket = packet->as<GP_CLI_COMMAND_PARTY_REQUEST>();
    requestPacket->UniqueNo  = player->getID();
    requestPacket->ActIndex  = player->getTargID();
    requestPacket->Kind      = static_cast<uint8_t>(GP_CLI_COMMAND_PARTY_REQUEST_KIND::Add);

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: cancelPartyRequest()
 *  Purpose : Emits packet to withdraw a request to join a PC's party.
 *  Example : player.actions:cancelPartyRequest(player2)
 *  Notes   :
 ************************************************************************/

void CLuaClientEntityPairActions::cancelPartyRequest(CLuaBaseEntity* player) const
{
    if (!player)
    {
        TestError("cancelPartyRequest: Invalid player");
        return;
    }

    const auto packet        = parent_->packets().createPacket<GP_CLI_COMMAND_PARTY_REQUEST>();
    auto*      requestPacket = packet->as<GP_CLI_COMMAND_PARTY_REQUEST>();
    requestPacket->UniqueNo  = player->getID();
    requestPacket->ActIndex  = player->getTargID();
    requestPacket->Kind      = static_cast<uint8_t>(GP_CLI_COMMAND_PARTY_REQUEST_KIND::Remove);

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: setAcceptingRequests()
 *  Purpose : Emits packet to toggle the accepting party requests flag.
 *  Example : player.actions:setAcceptingRequests(true)
 *  Notes   :
 ************************************************************************/

void CLuaClientEntityPairActions::setAcceptingRequests(const bool enabled) const
{
    const auto packet        = parent_->packets().createPacket<GP_CLI_COMMAND_CONFIG>();
    auto*      configPacket  = packet->as<GP_CLI_COMMAND_CONFIG>();
    configPacket->RecruitFlg = 1;
    configPacket->SetFlg     = static_cast<uint8_t>(GP_CLI_COMMAND_CONFIG_SETFLG::Off);
    if (enabled)
    {
        configPacket->SetFlg = static_cast<uint8_t>(GP_CLI_COMMAND_CONFIG_SETFLG::On);
    }

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: setSeekingParty()
 *  Purpose : Emits packet to toggle the seeking party flag.
 *  Example : player.actions:setSeekingParty(true)
 *  Notes   :
 ************************************************************************/

void CLuaClientEntityPairActions::setSeekingParty(const bool enabled) const
{
    const auto packet       = parent_->packets().createPacket<GP_CLI_COMMAND_CONFIG>();
    auto*      configPacket = packet->as<GP_CLI_COMMAND_CONFIG>();
    configPacket->InviteFlg = 1;
    configPacket->SetFlg    = static_cast<uint8_t>(GP_CLI_COMMAND_CONFIG_SETFLG::Off);
    if (enabled)
    {
        configPacket->SetFlg = static_cast<uint8_t>(GP_CLI_COMMAND_CONFIG_SETFLG::On);
    }

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: blacklistAdd()
 *  Purpose : Emits packet to add a PC to the blacklist.
 *  Example : player.actions:blacklistAdd(player2)
 *  Notes   :
 ************************************************************************/

void CLuaClientEntityPairActions::blacklistAdd(CLuaBaseEntity* player) const
{
    if (!player)
    {
        TestError("blacklistAdd: Invalid player");
        return;
    }

    const auto packet          = parent_->packets().createPacket<GP_CLI_COMMAND_BLACK_EDIT>();
    auto*      blacklistPacket = packet->as<GP_CLI_COMMAND_BLACK_EDIT>();
    const auto name            = player->getName();
    blacklistPacket->Data.ID   = player->getID();
    blacklistPacket->Mode      = static_cast<int8_t>(GP_CLI_COMMAND_BLACK_EDIT_MODE::Add);

    std::memcpy(blacklistPacket->Data.Name, name.c_str(), std::min<size_t>(name.size(), sizeof(blacklistPacket->Data.Name) - 1));

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: setLevelSync()
 *  Purpose : Emits packet to level sync the party to a member.
 *  Example : player.actions:setLevelSync(player2)
 *  Notes   : Caller must be the party leader.
 ************************************************************************/

void CLuaClientEntityPairActions::setLevelSync(CLuaBaseEntity* player) const
{
    if (!player)
    {
        TestError("setLevelSync: Invalid player");
        return;
    }

    const auto packet      = parent_->packets().createPacket<GP_CLI_COMMAND_GROUP_CHANGE2>();
    auto*      syncPacket  = packet->as<GP_CLI_COMMAND_GROUP_CHANGE2>();
    syncPacket->Kind       = static_cast<uint8_t>(GP_CLI_COMMAND_GROUP_CHANGE2_KIND::Party);
    syncPacket->ChangeKind = static_cast<uint8_t>(GP_CLI_COMMAND_GROUP_CHANGE2_CHANGEKIND::SetLevelSync);

    const auto name = player->getName();
    std::memcpy(syncPacket->sName, name.c_str(), std::min(name.size(), sizeof(syncPacket->sName) - 1));

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: tradeNpc()
 *  Purpose : Emits packet to trade with a NPC.
 *  Example : player.actions:tradeNpc('Maat', { {itemId=1234, quantity=1}, 5678 }, { eventId=123 })
 *  Notes   : Can optionally expect a specific event to be triggered after trading.
 ************************************************************************/

void CLuaClientEntityPairActions::tradeNpc(const sol::object& npcQuery, const sol::table& items, sol::optional<sol::table> expectedEvent) const
{
    const auto entities = parent_->entities();
    auto       npc      = entities.moveTo(npcQuery);

    if (!npc.has_value())
    {
        TestError("Could not find or move to NPC for trading");
        return;
    }

    if (expectedEvent.has_value() && !canInteract(npc.value().GetBaseEntity(), parent_->testChar()->entity()))
    {
        TestError("tradeNpc: {} ({}) is hidden, so the server ignores the trade", npc.value().getName(), npc.value().getID());
        return;
    }

    size_t itemCount = items.size();
    if (itemCount == 0)
    {
        TestError("Number of items in trade is 0");
        return;
    }

    if (itemCount > 9)
    {
        TestError("Too many items in trade: {} (max 9)", itemCount);
        return;
    }

    const auto packet      = parent_->packets().createPacket<GP_CLI_COMMAND_ITEM_TRANSFER>();
    auto*      tradePacket = packet->as<GP_CLI_COMMAND_ITEM_TRANSFER>();

    tradePacket->UniqueNo = npc.value().getID();
    tradePacket->ActIndex = npc.value().getTargID();
    tradePacket->ItemNum  = static_cast<uint8_t>(itemCount);

    size_t idx = 0;
    for (const auto& pair : items)
    {
        if (idx >= 9)
        {
            break;
        }

        uint16 itemId   = 0;
        auto   quantity = uint32{ 1 };

        if (pair.second.is<uint16>())
        {
            itemId = pair.second.as<uint16>();
        }
        else if (pair.second.is<sol::table>())
        {
            auto itemInfo = pair.second.as<sol::table>();
            itemId        = itemInfo["itemId"].get_or<uint16>(0);
            quantity      = itemInfo["quantity"].get_or<uint32>(1);
        }

        const auto invSlot = [&]() -> Maybe<uint16>
        {
            if (itemId == ITEMID::GIL)
            {
                return PlayerTradeTransaction::GilSlot;
            }

            return parent_->getItemInvSlot(itemId, static_cast<uint8>(std::min<uint32>(quantity, 255)));
        }();

        if (!invSlot.has_value())
        {
            TestError("Could not find item with ID {} in inventory with needed quantity.", itemId);
        }

        tradePacket->PropertyItemIndexTbl[idx] = static_cast<uint8>(invSlot.value());
        tradePacket->ItemNumTbl[idx]           = quantity;

        idx++;
    }

    parent_->packets().sendBasicPacket(*packet);

    if (expectedEvent.has_value())
    {
        parent_->events().expect(expectedEvent.value());
    }
}

/************************************************************************
 *  Function: setSearchMessage()
 *  Purpose : Emits packet 0x0E0 to set the player's search comment.
 *  Example : player.actions:setSearchMessage('LFP')
 ************************************************************************/

void CLuaClientEntityPairActions::setSearchMessage(const std::string& message, sol::optional<uint32> msgType) const
{
    const auto packet = parent_->packets().createPacket<GP_CLI_COMMAND_SET_USERMSG>();
    auto*      data   = packet->as<GP_CLI_COMMAND_SET_USERMSG>();

    std::memcpy(data->sMessage, message.data(), std::min(message.size(), sizeof(data->sMessage)));
    data->msgType = msgType.value_or(0);

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: linkshellActive()
 *  Purpose : Emits packet 0x0C4 to equip, unequip or create a linkshell item.
 *  Example : player.actions:linkshellActive(invSlot, 1, true)
 *  Notes   : name is only used when creating
 ************************************************************************/

void CLuaClientEntityPairActions::linkshellActive(const uint8 invSlot, const uint8 lsNum, const bool active, sol::optional<std::string> name) const
{
    const auto packet = parent_->packets().createPacket<GP_CLI_COMMAND_GROUP_COMLINK_ACTIVE>();
    auto*      data   = packet->as<GP_CLI_COMMAND_GROUP_COMLINK_ACTIVE>();

    data->a           = 15;
    data->ItemIndex   = invSlot;
    data->Category    = static_cast<uint8_t>(xi::Container::Inventory);
    data->ActiveFlg   = active ? 1 : 0;
    data->LinkshellId = lsNum;

    if (name)
    {
        char encoded[LinkshellStringLength] = {};
        EncodeStringLinkshell(*name, encoded);
        std::memcpy(data->sComLinkName, encoded, sizeof(data->sComLinkName));
    }

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: bazaarPrice()
 *  Purpose : Prices an inventory slot for the player's bazaar the way the client does:
 *          : 0x10B to enter the price menu, 0x10A for the slot, 0x109 to leave the menu.
 *  Example : seller.actions:bazaarPrice(item:getSlotID(), 500)
 *  Notes   : A price of 0 takes the item back off display.
 ************************************************************************/

void CLuaClientEntityPairActions::bazaarPrice(const uint8 invSlot, const uint32 price) const
{
    const auto closePacket                                          = parent_->packets().createPacket<GP_CLI_COMMAND_BAZAAR_CLOSE>();
    closePacket->as<GP_CLI_COMMAND_BAZAAR_CLOSE>()->AllListClearFlg = 0;
    parent_->packets().sendBasicPacket(*closePacket);

    const auto packet = parent_->packets().createPacket<GP_CLI_COMMAND_BAZAAR_ITEMSET>();
    auto*      data   = packet->as<GP_CLI_COMMAND_BAZAAR_ITEMSET>();

    data->ItemIndex = invSlot;
    data->Price     = price;

    parent_->packets().sendBasicPacket(*packet);

    const auto openPacket = parent_->packets().createPacket<GP_CLI_COMMAND_BAZAAR_OPEN>();
    parent_->packets().sendBasicPacket(*openPacket);
}

/************************************************************************
 *  Function: bazaarOpen()
 *  Purpose : Emits packet 0x105 to look inside another player's bazaar.
 *  Example : buyer.actions:bazaarOpen(seller)
 ************************************************************************/

void CLuaClientEntityPairActions::bazaarOpen(CLuaBaseEntity* seller) const
{
    if (!seller)
    {
        TestError("bazaarOpen: Invalid seller");
        return;
    }

    const auto packet = parent_->packets().createPacket<GP_CLI_COMMAND_BAZAAR_LIST>();
    auto*      data   = packet->as<GP_CLI_COMMAND_BAZAAR_LIST>();

    data->UniqueNo = seller->getID();
    data->ActIndex = seller->getTargID();

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: bazaarBuy()
 *  Purpose : Emits packet 0x106 to buy from the open bazaar.
 *  Example : buyer.actions:bazaarBuy(item:getSlotID(), 1)
 ************************************************************************/

void CLuaClientEntityPairActions::bazaarBuy(const uint8 sellerInvSlot, const uint32 quantity) const
{
    const auto packet = parent_->packets().createPacket<GP_CLI_COMMAND_BAZAAR_BUY>();
    auto*      data   = packet->as<GP_CLI_COMMAND_BAZAAR_BUY>();

    data->BazaarItemIndex = sellerInvSlot;
    data->BuyNum          = quantity;

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: tradeRequest()
 *  Purpose : Request a trade with another player.
 *  Example : p1.actions:tradeRequest(p2)
 ************************************************************************/

void CLuaClientEntityPairActions::tradeRequest(CLuaBaseEntity* target) const
{
    if (!target)
    {
        TestError("tradeRequest: Invalid target");
        return;
    }

    const auto packet = parent_->packets().createPacket<GP_CLI_COMMAND_TRADE_REQ>();
    auto*      data   = packet->as<GP_CLI_COMMAND_TRADE_REQ>();
    data->UniqueNo    = target->getID();
    data->ActIndex    = target->getTargID();

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: tradeAccept()
 *  Purpose : Accept the incoming trade request.
 *  Example : p2.actions:tradeAccept()
 ************************************************************************/

void CLuaClientEntityPairActions::tradeAccept() const
{
    const auto packet = parent_->packets().createPacket<GP_CLI_COMMAND_TRADE_RES>();
    auto*      data   = packet->as<GP_CLI_COMMAND_TRADE_RES>();
    data->Kind        = static_cast<uint32_t>(GP_CLI_COMMAND_TRADE_RES_KIND::Start);

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: tradeOffer()
 *  Purpose : Place an item in a trade slot.
 *  Example : p1.actions:tradeOffer(0, invSlot, itemId, qty)
 ************************************************************************/

void CLuaClientEntityPairActions::tradeOffer(uint8 tradeIndex, uint8 invSlot, uint16 itemId, uint32 quantity) const
{
    const auto packet = parent_->packets().createPacket<GP_CLI_COMMAND_TRADE_LIST>();
    auto*      data   = packet->as<GP_CLI_COMMAND_TRADE_LIST>();
    data->TradeIndex  = tradeIndex;
    data->ItemIndex   = invSlot;
    data->ItemNo      = itemId;
    data->ItemNum     = quantity;

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: tradeClearSlot()
 *  Purpose : Clear a trade slot.
 *  Example : p1.actions:tradeClearSlot(0)
 ************************************************************************/

void CLuaClientEntityPairActions::tradeClearSlot(uint8 tradeIndex, uint8 invSlot, uint16 itemId) const
{
    const auto packet = parent_->packets().createPacket<GP_CLI_COMMAND_TRADE_LIST>();
    auto*      data   = packet->as<GP_CLI_COMMAND_TRADE_LIST>();
    data->TradeIndex  = tradeIndex;
    data->ItemIndex   = invSlot;
    data->ItemNo      = itemId;
    data->ItemNum     = 0;

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: tradeMake()
 *  Purpose : Lock in this side's offer. Trade goes through once both sides lock.
 ************************************************************************/

void CLuaClientEntityPairActions::tradeMake() const
{
    const auto packet = parent_->packets().createPacket<GP_CLI_COMMAND_TRADE_RES>();
    auto*      data   = packet->as<GP_CLI_COMMAND_TRADE_RES>();
    data->Kind        = static_cast<uint32_t>(GP_CLI_COMMAND_TRADE_RES_KIND::Make);

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: tradeCancel()
 *  Purpose : Cancel the trade.
 ************************************************************************/

void CLuaClientEntityPairActions::tradeCancel() const
{
    const auto packet = parent_->packets().createPacket<GP_CLI_COMMAND_TRADE_RES>();
    auto*      data   = packet->as<GP_CLI_COMMAND_TRADE_RES>();
    data->Kind        = static_cast<uint32_t>(GP_CLI_COMMAND_TRADE_RES_KIND::Cancell);

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: acceptRaise()
 *  Purpose : Emits packet to accept a pending raise prompt.
 *  Example : player.actions:acceptRaise()
 *  Notes   :
 ************************************************************************/

void CLuaClientEntityPairActions::acceptRaise() const
{
    const auto packet                      = parent_->packets().createPacket<GP_CLI_COMMAND_ACTION>();
    auto*      responsePacket              = packet->as<GP_CLI_COMMAND_ACTION>();
    responsePacket->ActionID               = GP_CLI_COMMAND_ACTION_ACTIONID::RaiseMenu;
    responsePacket->HomepointMenu.StatusId = GP_CLI_COMMAND_ACTION_HOMEPOINTMENU::Accept;

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: engage()
 *  Purpose : Moves char in range of mob and engages it.
 *  Example : player.actions:engage(mob)
 *  Notes   : Will make both entities face each other.
 ************************************************************************/

void CLuaClientEntityPairActions::engage(CLuaBaseEntity* mob) const
{
    auto* PChar = parent_->testChar()->entity();
    auto* PMob  = mob->GetBaseEntity();

    // 1. Move the player next to the mob
    this->move(PMob->loc.p.x - 1.0f, PMob->loc.p.y, PMob->loc.p.z, std::nullopt);

    // 2. Make the player and the mob face each other
    PChar->loc.p.rotation = worldAngle(PChar->loc.p, PMob->loc.p);
    PMob->loc.p.rotation  = worldAngle(PMob->loc.p, PChar->loc.p);

    // 3. Clear the engage lockout so we can engage immediately
    auto* controller = static_cast<CPlayerController*>(parent_->testChar()->entity()->PAI->GetController());
    controller->setEngageLockedUntil(timer::now());

    // 4. Send packet to engage
    const auto packet       = parent_->packets().createPacket<GP_CLI_COMMAND_ACTION>();
    auto*      attackPacket = packet->as<GP_CLI_COMMAND_ACTION>();
    attackPacket->UniqueNo  = mob->getID();
    attackPacket->ActIndex  = mob->getTargID();
    attackPacket->ActionID  = GP_CLI_COMMAND_ACTION_ACTIONID::Attack;

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: skillchain()
 *  Purpose : Executes a sequence of weaponskills to create a skillchain.
 *  Example : player.actions:skillchain(mob, xi.weaponskill.TACHI_FUDO, xi.weaponskill.TACHI_FUDO)
 *  Notes   : Auto-engages target, sets TP, and bypasses timing by manipulating effect state.
 *            Supports multistep skillchains with 2+ weaponskills.
 ************************************************************************/

void CLuaClientEntityPairActions::skillchain(CLuaBaseEntity* target, sol::variadic_args weaponskillIds) const
{
    if (!target)
    {
        TestError("CLuaClientEntityPairActions::skillchain: Invalid target");
        return;
    }

    std::vector<uint16> wsIds;
    for (const auto& arg : weaponskillIds)
    {
        if (arg.is<uint16>())
        {
            wsIds.push_back(arg.as<uint16>());
        }
    }

    if (wsIds.size() < 2)
    {
        TestError("CLuaClientEntityPairActions::skillchain: Need at least 2 weaponskills");
        return;
    }

    auto*       PChar = parent_->testChar()->entity();
    const auto* PMob  = static_cast<CBattleEntity*>(target->GetBaseEntity());

    this->engage(target);

    for (size_t i = 0; i < wsIds.size(); ++i)
    {
        PChar->health.tp = 3000;

        PChar->PAI->Internal_WeaponSkill(EntityId(PMob), wsIds[i]);
        parent_->simulation()->skipTime(2);

        if (i >= 1)
        {
            if (!PMob->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Skillchain, 0))
            {
                TestError("Skillchain effect not found after weaponskill #{}", i + 1);
            }
        }

        if (i < wsIds.size() - 1)
        {
            parent_->simulation()->skipTime(3);

            // Backdate skillchain effect to bypass 3s timing window for next WS
            if (auto* scEffect = PMob->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Skillchain, 0))
            {
                scEffect->SetStartTime(timer::now() - 5s);
            }
        }
    }
}

void CLuaClientEntityPairActions::moveItem(const uint8 srcContainer, const uint8 srcSlot, const uint8 dstContainer, const uint32 quantity, const sol::optional<uint8> dstSlot) const
{
    const auto packet = parent_->packets().createPacket<GP_CLI_COMMAND_ITEM_MOVE>();
    auto*      p      = packet->as<GP_CLI_COMMAND_ITEM_MOVE>();
    p->ItemNum        = quantity;
    p->Category1      = srcContainer;
    p->Category2      = dstContainer;
    p->ItemIndex1     = srcSlot;
    p->ItemIndex2     = dstSlot.value_or(0xFF);

    parent_->packets().sendBasicPacket(*packet);
}

void CLuaClientEntityPairActions::sortContainer(const uint8 container) const
{
    const auto packet = parent_->packets().createPacket<GP_CLI_COMMAND_ITEM_STACK>();
    auto*      p      = packet->as<GP_CLI_COMMAND_ITEM_STACK>();
    p->Category       = container;

    parent_->packets().sendBasicPacket(*packet);
}

void CLuaClientEntityPairActions::dropItem(const uint8 container, const uint8 slot, const uint32 quantity) const
{
    const auto packet = parent_->packets().createPacket<GP_CLI_COMMAND_ITEM_DUMP>();
    auto*      p      = packet->as<GP_CLI_COMMAND_ITEM_DUMP>();
    p->ItemNum        = quantity;
    p->Category       = container;
    p->ItemIndex      = slot;

    parent_->packets().sendBasicPacket(*packet);
}

void CLuaClientEntityPairActions::setLockstyle(const uint8 mode, sol::optional<sol::table> items) const
{
    const auto packet = parent_->packets().createPacket<GP_CLI_COMMAND_LOCKSTYLE>();
    auto*      p      = packet->as<GP_CLI_COMMAND_LOCKSTYLE>();
    p->Mode           = mode;
    p->Count          = 0;

    if (items.has_value())
    {
        uint8 idx = 0;
        for (const auto& [key, val] : items.value())
        {
            if (!val.is<sol::table>() || idx >= 16)
            {
                break;
            }

            auto entry              = val.as<sol::table>();
            p->Items[idx].ItemNo    = entry.get_or<uint16_t>("itemId", 0);
            p->Items[idx].EquipKind = entry.get_or<uint8_t>("slot", 0);
            p->Items[idx].ItemIndex = 0;
            p->Items[idx].Category  = 0;
            ++idx;
        }
        p->Count = idx;
    }

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: equipSet()
 *  Purpose : Emits the 0x51 equipset packet to equip a list of items.
 *  Example : player.actions:equipSet({ { index = 1, kind = xi.slot.MAIN, container = xi.inv.INVENTORY } })
 *  Notes   : Each entry: index (bag slot), kind (equip slot), container (bag id).
 *            Targets a specific item copy by slot, unlike equipItem by item id.
 ************************************************************************/

void CLuaClientEntityPairActions::equipSet(const sol::table& entries) const
{
    const auto packet = parent_->packets().createPacket<GP_CLI_COMMAND_EQUIPSET_SET>();
    auto*      p      = packet->as<GP_CLI_COMMAND_EQUIPSET_SET>();
    p->Count          = 0;

    uint8 idx = 0;
    for (const auto& [key, val] : entries)
    {
        if (!val.is<sol::table>() || idx >= 16)
        {
            break;
        }

        auto entry                  = val.as<sol::table>();
        p->Equipment[idx].ItemIndex = entry.get_or<uint8_t>("index", 0);
        p->Equipment[idx].EquipKind = entry.get_or<uint8_t>("kind", 0);
        p->Equipment[idx].Category  = entry.get_or<uint8_t>("container", 0); // 0 == xi::Container::Inventory
        ++idx;
    }

    p->Count = idx;

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: changeJob()
 *  Purpose : Emits the 0x100 packet to change main and/or support job.
 *  Example : player.actions:changeJob(xi.job.WHM)
 *  Notes   : Requires a mog house or a zone with the mog menu.
 ************************************************************************/

void CLuaClientEntityPairActions::changeJob(const uint8 mainJob, sol::optional<uint8> subJob) const
{
    const auto packet  = parent_->packets().createPacket<GP_CLI_COMMAND_MYROOM_JOB>();
    auto*      p       = packet->as<GP_CLI_COMMAND_MYROOM_JOB>();
    p->MainJobIndex    = mainJob;
    p->SupportJobIndex = subJob.value_or(0);

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: craft()
 *  Purpose : Emits packet to start a synthesis with the given crystal +
 *            ingredient item IDs (looked up in the player's inventory).
 *  Example : player.actions:craft(xi.item.FIRE_CRYSTAL, { xi.item.SAND, xi.item.SAND })
 *  Notes   : Tick time forward to complete the synth.
 ************************************************************************/

void CLuaClientEntityPairActions::craft(const uint16 crystalItemId, const sol::table& ingredients) const
{
    const auto crystalSlot = parent_->getItemInvSlot(crystalItemId, 1);
    if (!crystalSlot.has_value())
    {
        TestError("craft: crystal {} not in inventory", crystalItemId);
        return;
    }

    const size_t ingredientCount = ingredients.size();
    if (ingredientCount == 0 || ingredientCount > 8)
    {
        TestError("craft: ingredient count must be 1..8 (got {})", ingredientCount);
        return;
    }

    const auto packet = parent_->packets().createPacket<GP_CLI_COMMAND_COMBINE_ASK>();
    auto*      p      = packet->as<GP_CLI_COMMAND_COMBINE_ASK>();
    p->Crystal        = crystalItemId;
    p->CrystalIdx     = crystalSlot.value();
    p->Items          = static_cast<uint8>(ingredientCount);

    uint8 idx = 0;
    for (const auto& [_key, val] : ingredients)
    {
        if (idx >= 8 || !val.is<uint16>())
        {
            break;
        }

        const uint16 ingredientId = val.as<uint16>();
        const auto   invSlot      = parent_->getItemInvSlot(ingredientId, 1);
        if (!invSlot.has_value())
        {
            TestError("craft: ingredient {} not in inventory", ingredientId);
            return;
        }

        p->ItemNo[idx]  = ingredientId;
        p->TableNo[idx] = invSlot.value();
        ++idx;
    }

    parent_->packets().sendBasicPacket(*packet);
}

namespace
{

auto storageItemNo(CCharEntity* PChar, const uint8 container, const uint8 slot) -> uint16
{
    CItemContainer* PContainer = PChar->getStorage(static_cast<xi::Container>(container));
    CItem*          PItem      = PContainer ? PContainer->GetItem(slot) : nullptr;

    return PItem ? PItem->getID() : 0;
}

} // namespace

/************************************************************************
 *  Function: plantAdd()
 *  Purpose : Sow a seed or feed a crystal into a gardening pot.
 *  Notes   : Pot and add item must both be in a mog safe. addItemNo overrides the planted item id.
 ************************************************************************/

void CLuaClientEntityPairActions::plantAdd(const uint8 potContainer, const uint8 potSlot, const uint8 addContainer, const uint8 addSlot, sol::optional<uint16> addItemNo) const
{
    auto* PChar = parent_->testChar()->entity();

    const auto packet       = parent_->packets().createPacket<GP_CLI_COMMAND_MYROOM_PLANT_ADD>();
    auto*      p            = packet->as<GP_CLI_COMMAND_MYROOM_PLANT_ADD>();
    p->MyroomPlantItemNo    = storageItemNo(PChar, potContainer, potSlot);
    p->MyroomAddItemNo      = addItemNo.value_or(storageItemNo(PChar, addContainer, addSlot));
    p->MyroomPlantItemIndex = potSlot;
    p->MyroomAddItemIndex   = addSlot;
    p->MyroomPlantCategory  = potContainer;
    p->MyroomAddCategory    = addContainer;

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: plantCheck()
 *  Purpose : Examine a plant, resetting its wilt timer.
 ************************************************************************/

void CLuaClientEntityPairActions::plantCheck(const uint8 potContainer, const uint8 potSlot) const
{
    auto* PChar = parent_->testChar()->entity();

    const auto packet       = parent_->packets().createPacket<GP_CLI_COMMAND_MYROOM_PLANT_CHECK>();
    auto*      p            = packet->as<GP_CLI_COMMAND_MYROOM_PLANT_CHECK>();
    p->MyroomPlantItemNo    = storageItemNo(PChar, potContainer, potSlot);
    p->MyroomPlantItemIndex = potSlot;
    p->MyroomPlantCategory  = potContainer;

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: plantHarvest()
 *  Purpose : Harvest a mature plant; uproot clears the pot instead.
 ************************************************************************/

void CLuaClientEntityPairActions::plantHarvest(const uint8 potContainer, const uint8 potSlot, const sol::optional<bool> uproot) const
{
    auto* PChar = parent_->testChar()->entity();

    const auto packet       = parent_->packets().createPacket<GP_CLI_COMMAND_MYROOM_PLANT_CROP>();
    auto*      p            = packet->as<GP_CLI_COMMAND_MYROOM_PLANT_CROP>();
    p->MyroomPlantItemNo    = storageItemNo(PChar, potContainer, potSlot);
    p->MyroomPlantItemIndex = potSlot;
    p->MyroomPlantCategory  = potContainer;
    p->CancellFlg           = uproot.value_or(false) ? 1 : 0;

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: plantDry()
 *  Purpose : Dry a plant so it stops growing and won't wilt.
 ************************************************************************/

void CLuaClientEntityPairActions::plantDry(const uint8 potContainer, const uint8 potSlot) const
{
    auto* PChar = parent_->testChar()->entity();

    const auto packet       = parent_->packets().createPacket<GP_CLI_COMMAND_MYROOM_PLANT_STOP>();
    auto*      p            = packet->as<GP_CLI_COMMAND_MYROOM_PLANT_STOP>();
    p->MyroomPlantItemNo    = storageItemNo(PChar, potContainer, potSlot);
    p->MyroomPlantItemIndex = potSlot;
    p->MyroomPlantCategory  = potContainer;

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: placeFurniture()
 *  Purpose : Install a furnishing on the 1st floor at grid cell (x, z), optionally stacked at elevation y.
 *  Example : player.actions:placeFurniture(xi.inv.MOG_SAFE, slot, 0, 0)
 ************************************************************************/

void CLuaClientEntityPairActions::placeFurniture(const uint8 container, const uint8 slot, const uint8 x, const uint8 z, sol::optional<uint8> y) const
{
    auto* PChar = parent_->testChar()->entity();

    const auto packet  = parent_->packets().createPacket<GP_CLI_COMMAND_MYROOM_LAYOUT>();
    auto*      p       = packet->as<GP_CLI_COMMAND_MYROOM_LAYOUT>();
    p->MyroomItemNo    = storageItemNo(PChar, container, slot);
    p->MyroomItemIndex = slot;
    p->MyroomCategory  = container;
    p->MyroomFloorFlg  = 0;
    p->x               = x;
    p->z               = z;
    p->y               = y.value_or(0);
    p->v               = 0;

    parent_->packets().sendBasicPacket(*packet);
}

/************************************************************************
 *  Function: finishFurnishing()
 *  Purpose : Finish placing furniture; recomputes the active moghancement.
 *  Example : player.actions:finishFurnishing()
 ************************************************************************/

void CLuaClientEntityPairActions::finishFurnishing() const
{
    const auto packet = parent_->packets().createPacket<GP_CLI_COMMAND_MYROOM_LAYOUT>();
    auto*      p      = packet->as<GP_CLI_COMMAND_MYROOM_LAYOUT>();
    p->MyroomItemNo   = 0;

    parent_->packets().sendBasicPacket(*packet);
}

void CLuaClientEntityPairActions::Register()
{
    SOL_USERTYPE("CClientEntityPairActions", CLuaClientEntityPairActions);
    SOL_REGISTER("move", CLuaClientEntityPairActions::move);
    SOL_REGISTER("useSpell", CLuaClientEntityPairActions::useSpell);
    SOL_REGISTER("setBlueSpells", CLuaClientEntityPairActions::setBlueSpells);
    SOL_REGISTER("useWeaponskill", CLuaClientEntityPairActions::useWeaponskill);
    SOL_REGISTER("useAbility", CLuaClientEntityPairActions::useAbility);
    SOL_REGISTER("useMonsterSkill", CLuaClientEntityPairActions::useMonsterSkill);
    SOL_REGISTER("changeTarget", CLuaClientEntityPairActions::changeTarget);
    SOL_REGISTER("requestEntity", CLuaClientEntityPairActions::requestEntity);
    SOL_REGISTER("rangedAttack", CLuaClientEntityPairActions::rangedAttack);
    SOL_REGISTER("useItem", CLuaClientEntityPairActions::useItem);
    SOL_REGISTER("trigger", CLuaClientEntityPairActions::trigger);
    SOL_REGISTER("guildBuy", CLuaClientEntityPairActions::guildBuy);
    SOL_REGISTER("guildSell", CLuaClientEntityPairActions::guildSell);
    SOL_REGISTER("guildBuyList", CLuaClientEntityPairActions::guildBuyList);
    SOL_REGISTER("guildSellList", CLuaClientEntityPairActions::guildSellList);
    SOL_REGISTER("recipeRandom", CLuaClientEntityPairActions::recipeRandom);
    SOL_REGISTER("recipeList", CLuaClientEntityPairActions::recipeList);
    SOL_REGISTER("recipeDetails", CLuaClientEntityPairActions::recipeDetails);
    SOL_REGISTER("auctionSell", CLuaClientEntityPairActions::auctionSell);
    SOL_REGISTER("auctionBuy", CLuaClientEntityPairActions::auctionBuy);
    SOL_REGISTER("deliveryBoxOpen", CLuaClientEntityPairActions::deliveryBoxOpen);
    SOL_REGISTER("deliveryBoxReceive", CLuaClientEntityPairActions::deliveryBoxReceive);
    SOL_REGISTER("shopBuy", CLuaClientEntityPairActions::shopBuy);
    SOL_REGISTER("inviteToParty", CLuaClientEntityPairActions::inviteToParty);
    SOL_REGISTER("formAlliance", CLuaClientEntityPairActions::formAlliance);
    SOL_REGISTER("acceptPartyInvite", CLuaClientEntityPairActions::acceptPartyInvite);
    SOL_REGISTER("leaveParty", CLuaClientEntityPairActions::leaveParty);
    SOL_REGISTER("requestParty", CLuaClientEntityPairActions::requestParty);
    SOL_REGISTER("cancelPartyRequest", CLuaClientEntityPairActions::cancelPartyRequest);
    SOL_REGISTER("setAcceptingRequests", CLuaClientEntityPairActions::setAcceptingRequests);
    SOL_REGISTER("setSeekingParty", CLuaClientEntityPairActions::setSeekingParty);
    SOL_REGISTER("blacklistAdd", CLuaClientEntityPairActions::blacklistAdd);
    SOL_REGISTER("setLevelSync", CLuaClientEntityPairActions::setLevelSync);
    SOL_REGISTER("tradeNpc", CLuaClientEntityPairActions::tradeNpc);
    SOL_REGISTER("tradeRequest", CLuaClientEntityPairActions::tradeRequest);
    SOL_REGISTER("tradeAccept", CLuaClientEntityPairActions::tradeAccept);
    SOL_REGISTER("tradeOffer", CLuaClientEntityPairActions::tradeOffer);
    SOL_REGISTER("tradeClearSlot", CLuaClientEntityPairActions::tradeClearSlot);
    SOL_REGISTER("tradeMake", CLuaClientEntityPairActions::tradeMake);
    SOL_REGISTER("tradeCancel", CLuaClientEntityPairActions::tradeCancel);
    SOL_REGISTER("bazaarPrice", CLuaClientEntityPairActions::bazaarPrice);
    SOL_REGISTER("bazaarOpen", CLuaClientEntityPairActions::bazaarOpen);
    SOL_REGISTER("setSearchMessage", CLuaClientEntityPairActions::setSearchMessage);
    SOL_REGISTER("linkshellActive", CLuaClientEntityPairActions::linkshellActive);
    SOL_REGISTER("bazaarBuy", CLuaClientEntityPairActions::bazaarBuy);
    SOL_REGISTER("acceptRaise", CLuaClientEntityPairActions::acceptRaise);
    SOL_REGISTER("engage", CLuaClientEntityPairActions::engage);
    SOL_REGISTER("skillchain", CLuaClientEntityPairActions::skillchain);
    SOL_REGISTER("moveItem", CLuaClientEntityPairActions::moveItem);
    SOL_REGISTER("sortContainer", CLuaClientEntityPairActions::sortContainer);
    SOL_REGISTER("dropItem", CLuaClientEntityPairActions::dropItem);
    SOL_REGISTER("setLockstyle", CLuaClientEntityPairActions::setLockstyle);
    SOL_REGISTER("equipSet", CLuaClientEntityPairActions::equipSet);
    SOL_REGISTER("changeJob", CLuaClientEntityPairActions::changeJob);
    SOL_REGISTER("craft", CLuaClientEntityPairActions::craft);
    SOL_REGISTER("plantAdd", CLuaClientEntityPairActions::plantAdd);
    SOL_REGISTER("plantCheck", CLuaClientEntityPairActions::plantCheck);
    SOL_REGISTER("plantHarvest", CLuaClientEntityPairActions::plantHarvest);
    SOL_REGISTER("plantDry", CLuaClientEntityPairActions::plantDry);
    SOL_REGISTER("placeFurniture", CLuaClientEntityPairActions::placeFurniture);
    SOL_REGISTER("finishFurnishing", CLuaClientEntityPairActions::finishFurnishing);
}
