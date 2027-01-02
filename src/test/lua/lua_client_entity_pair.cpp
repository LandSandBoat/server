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

#include "lua_client_entity_pair.h"
#include "common/database/database.h"
#include "enums/tick_type.h"
#include "map/entities/base_entity.h"
#include "map/entities/char_entity.h"
#include "map/item_container.h"
#include "map/items/item.h"
#include "map/items/transactions/item_claim.h"
#include "map/linkshell.h"
#include "map/lua/lua_base_entity.h"
#include "map/lua/sol_bindings.h"
#include "map/utils/charutils.h"
#include "map/utils/itemutils.h"
#include "map/zone.h"
#include "map_engine.h"
#include "map_networking.h"
#include "mock_socket.h"
#include "test/lua/lua_simulation.h"
#include "test_char.h"
#include "test_common.h"
#include "test_network_client.h"

#include <cmath>
#include <limits>
#include <stdexcept>

// A test player that combines client and player entity functionality
// Common test patterns are exposed as properties
CLuaClientEntityPair::CLuaClientEntityPair(std::unique_ptr<TestChar> testChar, CLuaSimulation* simulation, MapEngine* mapServer)
: CLuaTestEntity(mapServer->scheduler(), testChar->entity())
, testChar_(std::move(testChar))
, simulation_(simulation)
, engine_(mapServer)
{
}

CLuaClientEntityPair::~CLuaClientEntityPair()
{
    // A networked client can end its test between zones, after the server freed the char
    if (testChar_->entity() != nullptr)
    {
        testChar_->clearPackets();

        if (testChar_->entity()->isInEvent())
        {
            ShowErrorFmt("Player was in event {} while logging out in {}",
                         testChar_->entity()->currentEvent->eventId,
                         testChar_->entity()->loc.zone->getName());
        }
    }

    // A networked logout already freed the session
    if (testChar_->session() != nullptr)
    {
        testChar_->session()->blowfish.status = BLOWFISH_PENDING_ZONE;
        engine_->networking().sessions().destroySession(testChar_->session());
    }
}

/************************************************************************
 *  Function: tick()
 *  Purpose : Process incoming packets and update session timestamp
 *  Example : player:tick()
 *  Notes   : Should be called regularly to process network events
 ************************************************************************/

void CLuaClientEntityPair::tick()
{
    TracyZoneScoped;

    // A networked client only moves when the test exchanges datagrams
    if (networkClient_)
    {
        return;
    }

    testChar_->session()->tapLastUpdate();
    packets().parseIncoming();
}

/************************************************************************
 *  Function: gotoZone()
 *  Purpose : Zone the player to a different zone with optional position
 *  Example : player:gotoZone(xi.zone.BASTOK_MINES)
 *            player:gotoZone(xi.zone.BASTOK_MINES, {x=100, y=0, z=-50, rot=64})
 *  Notes   : Will error if player is in an event during zoning
 ************************************************************************/

void CLuaClientEntityPair::gotoZone(xi::ZoneId zoneId, sol::optional<sol::table> pos)
{
    doGotoZone(zoneId, std::move(pos), false);
}

/************************************************************************
 *  Function: gotoMogHouse()
 *  Purpose : Zone the player into their own Mog House in the given zone.
 *  Example : player:gotoMogHouse(xi.zone.WINDURST_WOODS)
 *  Notes   : Errors if the player is in an event.
 ************************************************************************/

void CLuaClientEntityPair::gotoMogHouse(xi::ZoneId zoneId)
{
    doGotoZone(zoneId, sol::nullopt, true);
}

void CLuaClientEntityPair::doGotoZone(xi::ZoneId zoneId, sol::optional<sol::table> pos, bool mogHouse)
{
    // Check if player is in an event
    if (testChar_->entity()->isInEvent())
    {
        TestError("Player is in event {} while zoning to {}",
                  testChar_->entity()->currentEvent->eventId,
                  zoneId);
        return;
    }

    ShowInfoFmt("Player {} zoning to zone ID: {}", testChar_->entity()->getName(), zoneId);

    // SendToZone _only_ prepares the character for zoning.
    // It saves the Mog House id, so the reloaded entity runs the Mog House zone-in.
    testChar_->entity()->loc.destination = zoneId;
    testChar_->entity()->status          = xi::Status::Disappear;
    testChar_->entity()->m_moghouseID    = [&]() -> uint32
    {
        if (mogHouse)
        {
            return testChar_->entity()->id;
        }

        return 0;
    }();
    charutils::SendToZone(testChar_->entity(), zoneId);
    charutils::removeCharFromZone(testChar_->entity());
    packets().sendZonePackets(); // Send zone in packets, reload PChar

    // If position provided, set it
    if (pos.has_value())
    {
        auto*      entity   = GetBaseEntity();
        sol::table posTable = pos.value();

        // Set the position directly using the table
        const float x   = posTable["x"].get_or<float>(entity->loc.p.x);
        const float y   = posTable["y"].get_or<float>(entity->loc.p.y);
        const float z   = posTable["z"].get_or<float>(entity->loc.p.z);
        const uint8 rot = posTable["rot"].get_or(posTable["rotation"].get_or<uint8>(entity->loc.p.rotation));

        entity->loc.p.x        = x;
        entity->loc.p.y        = y;
        entity->loc.p.z        = z;
        entity->loc.p.rotation = rot;
    }

    // After zone-in we MUST perform these ticks in sequence, or events won't be
    // set and the Mog House state won't settle.
    if (pos.has_value() || mogHouse)
    {
        simulation_->tick(TickType::ZoneTick);
        simulation_->tick(TickType::TriggerAreas);
    }
}

/************************************************************************
 *  Function: isPendingZone()
 *  Purpose : Check if the player has a pending zone change request
 *  Example : if player:isPendingZone() then ... end
 *  Notes   : Returns true if zone change has been requested but not completed
 ************************************************************************/

auto CLuaClientEntityPair::isPendingZone() const -> bool
{
    return testChar_->entity()->requestedZoneChange;
}

/************************************************************************
 *  Function: getSearchMessage()
 *  Purpose : Returns the search comment the server currently holds for the player
 *  Example : assert(player:getSearchMessage() == 'LFP')
 ************************************************************************/

auto CLuaClientEntityPair::getSearchMessage() const -> std::string
{
    return testChar_->entity()->search.message;
}

/************************************************************************
 *  Function: getLinkshellId()
 *  Purpose : Returns the linkshell id in slot 1 or 2, 0 if none
 *  Example : assert(player:getLinkshellId(1) ~= 0)
 ************************************************************************/

auto CLuaClientEntityPair::getLinkshellId(const uint8 lsNum) const -> uint32
{
    const auto* PChar      = testChar_->entity();
    const auto* PLinkshell = lsNum == 2 ? PChar->PLinkshell2 : PChar->PLinkshell1;
    return PLinkshell ? PLinkshell->getID() : 0;
}

/************************************************************************
 *  Function: getItemInvSlot()
 *  Purpose : Searches slot matching item ID and quantity
 *  Example : player:getItemInvSlot(xi.item.RIDILL, 1)
 *  Notes   : Only for xi::Container::Inventory, player-specific
 ************************************************************************/

auto CLuaClientEntityPair::getItemInvSlot(const uint16 itemId, const uint8 quantity) const -> Maybe<uint16>
{
    uint8       slotId = 0;
    const auto* PChar  = testChar_->entity();

    const auto itemFn = [&](const CItem* item)
    {
        if (item->getID() == itemId && item->getQuantity() >= quantity)
        {
            slotId = item->getSlotID();
        }
    };

    PChar->getStorage(xi::Container::Inventory)->ForEachItem(itemFn);

    if (slotId != 0)
    {
        return std::make_optional(slotId);
    }

    return std::nullopt;
}

auto CLuaClientEntityPair::addItems(const sol::table& stacks) const -> bool
{
    const auto count = stacks.size();

    std::vector<std::unique_ptr<CItem>> items;
    items.reserve(count);
    for (size_t i = 1; i <= count; ++i)
    {
        const auto entry    = stacks.get<sol::object>(i);
        auto       id       = entry;
        auto       quantity = 1.0;
        if (entry.is<sol::table>())
        {
            const auto        stack      = entry.as<sol::table>();
            const sol::object countField = stack["quantity"];
            id                           = stack.get<sol::object>("id");
            if (countField.get_type() != sol::type::number)
            {
                return false;
            }
            quantity = countField.as<double>();
        }

        if (id.get_type() != sol::type::number)
        {
            return false;
        }

        const double itemId = id.as<double>();
        if (itemId != std::trunc(itemId) || itemId < 1 || itemId > std::numeric_limits<uint16>::max())
        {
            return false;
        }

        auto item = xi::items::spawn(static_cast<uint16>(itemId));
        if (!item || quantity != std::trunc(quantity) || quantity < 1 || quantity > item->getStackSize())
        {
            return false;
        }
        item->setQuantity(static_cast<uint32>(quantity));
        items.push_back(std::move(item));
    }

    if (items.empty())
    {
        return true;
    }

    auto claim = ItemClaimTransaction::start(testChar_->entity());
    if (!claim)
    {
        return false;
    }

    const auto persisted = db::transaction(
        [&]()
        {
            for (auto& item : items)
            {
                if (!claim->give(xi::Container::Inventory, std::move(item)))
                {
                    throw std::runtime_error("Could not add inventory stack to test player");
                }
            }
        });
    return persisted && claim->commit();
}

/************************************************************************
 *  Function: claimAndKillMob()
 *  Purpose : Claim and kill a mob, handling death and optional despawn
 *  Example : player:claimAndKillMob(mob)
 ************************************************************************/

void CLuaClientEntityPair::claimAndKillMob(const sol::object& mobQuery, sol::optional<sol::table> params)
{
    // Get the mob entity
    const auto maybeMob = entities().get(mobQuery);
    if (!maybeMob)
    {
        TestError("Mob not found");
        return;
    }

    auto mob = maybeMob.value();

    // Check if spawned
    if (!mob.isSpawned())
    {
        TestError("{} is not spawned", mob.getName());
        return;
    }

    // Parse parameters
    bool expectDeath    = true;
    bool waitForDespawn = false;

    if (params.has_value())
    {
        sol::table paramTable = params.value();
        expectDeath           = paramTable["expectDeath"].get_or(true);
        waitForDespawn        = paramTable["waitForDespawn"].get_or(false);
    }

    // Add enmity and claim using Lua wrapper methods
    mob.addEnmity(this, 10, 10);

    // Create sol::object for methods that need it
    const sol::object playerObj = sol::make_object(lua.lua_state(), this);
    mob.updateClaim(playerObj);

    // Deal massive damage
    mob.takeDamage(2000000000, playerObj, sol::lua_nil, sol::lua_nil, sol::lua_nil);

    // Check death if expected
    if (expectDeath)
    {
        if (mob.getHP() != 0)
        {
            TestError("{} did not die.", mob.getName());
        }
    }

    // Trigger death
    simulation_->tickEntity(mob); // Trigger death
    simulation_->skipTime(1);     // Wait for mob to die
    simulation_->tickEntity(mob); // Trigger post-death
    simulation_->tick();

    // Handle despawn if not in battlefield
    if (waitForDespawn || !mob.getBattlefield())
    {
        mob.despawn();

        if (mob.isSpawned())
        {
            TestError("{} did not despawn. Current state is: {}",
                      mob.getName(),
                      mob.getCurrentAction());
        }
    }
}

/************************************************************************
 *  Function: claimAndKillMobs()
 *  Purpose : Kill multiple mobs in sequence
 *  Example : player:claimAndKillMobs(mob1, mob2, mob3)
 ************************************************************************/

void CLuaClientEntityPair::claimAndKillMobs(sol::variadic_args mobQueries)
{
    for (const auto& mobQuery : mobQueries)
    {
        claimAndKillMob(mobQuery, sol::nullopt);
    }
}

/************************************************************************
 *  Property: actions
 *  Purpose : Retrieve the actions helper
 *  Example : player.actions:xxx()
 *  Notes   :
 ************************************************************************/

auto CLuaClientEntityPair::actions() -> CLuaClientEntityPairActions
{
    return CLuaClientEntityPairActions(this);
}

/************************************************************************
 *  Property: bcnm
 *  Purpose : Retrieve the bcnm helper
 *  Example : player.bcnm:xxx()
 *  Notes   :
 ************************************************************************/

auto CLuaClientEntityPair::bcnm() -> CLuaClientEntityPairBCNM
{
    return CLuaClientEntityPairBCNM(this);
}

/************************************************************************
 *  Property: events
 *  Purpose : Retrieve the events helper
 *  Example : player.events:xxx()
 *  Notes   :
 ************************************************************************/

auto CLuaClientEntityPair::events() -> CLuaClientEntityPairEvents
{
    return CLuaClientEntityPairEvents(this);
}

/************************************************************************
 *  Property: entities
 *  Purpose : Retrieve the entities helper
 *  Example : player.entities:xxx()
 *  Notes   :
 ************************************************************************/

auto CLuaClientEntityPair::entities() -> CLuaClientEntityPairEntities
{
    return CLuaClientEntityPairEntities(this);
}

/************************************************************************
 *  Property: packets
 *  Purpose : Retrieve the packets helper
 *  Example : player.packets:xxx()
 *  Notes   :
 ************************************************************************/

auto CLuaClientEntityPair::packets() -> CLuaClientEntityPairPackets
{
    return CLuaClientEntityPairPackets(this);
}

/************************************************************************
 *  Property: network
 *  Purpose : Retrieve the network helper
 *  Example : player.network:zoneIn()
 *  Notes   : Moves the player onto real datagrams for the rest of the test
 ************************************************************************/

auto CLuaClientEntityPair::network() -> CLuaClientEntityPairNetwork
{
    return CLuaClientEntityPairNetwork(this);
}

auto CLuaClientEntityPair::networkClient() -> TestNetworkClient&
{
    if (!networkClient_)
    {
        auto* session = testChar_->session();
        session->initBlowfish();

        auto& socket   = static_cast<MockSocket&>(engine_->networking().socket());
        networkClient_ = std::make_unique<TestNetworkClient>(engine_->networking(), socket, testChar_->ipp(), testChar_->charId(), session->blowfish);
    }

    return *networkClient_;
}

// The server frees the char at zone-out and loads a new one at zone-in, and a logout frees the session too
void CLuaClientEntityPair::refreshEntity()
{
    testChar_->setSession(engine_->networking().sessions().getSessionByCharId(testChar_->charId()));
    setEntity(testChar_->entity());
}

auto CLuaClientEntityPair::testChar() const -> TestChar*
{
    return testChar_.get();
}

auto CLuaClientEntityPair::simulation() const -> CLuaSimulation*
{
    return simulation_;
}

auto CLuaClientEntityPair::engine() -> MapEngine*
{
    return engine_;
}

void CLuaClientEntityPair::Register()
{
    SOL_USERTYPE_INHERIT("CClientEntityPair", CLuaClientEntityPair, CLuaTestEntity, CLuaBaseEntity);
    SOL_REGISTER("tick", CLuaClientEntityPair::tick);
    SOL_REGISTER("gotoZone", CLuaClientEntityPair::gotoZone);
    SOL_REGISTER("gotoMogHouse", CLuaClientEntityPair::gotoMogHouse);
    SOL_REGISTER("isPendingZone", CLuaClientEntityPair::isPendingZone);
    SOL_REGISTER("getSearchMessage", CLuaClientEntityPair::getSearchMessage);
    SOL_REGISTER("getLinkshellId", CLuaClientEntityPair::getLinkshellId);
    SOL_REGISTER("getItemInvSlot", CLuaClientEntityPair::getItemInvSlot);
    SOL_REGISTER("addItems", CLuaClientEntityPair::addItems);
    SOL_REGISTER("claimAndKillMob", CLuaClientEntityPair::claimAndKillMob);
    SOL_REGISTER("claimAndKillMobs", CLuaClientEntityPair::claimAndKillMobs);
    SOL_READONLY("actions", CLuaClientEntityPair::actions);
    SOL_READONLY("bcnm", CLuaClientEntityPair::bcnm);
    SOL_READONLY("events", CLuaClientEntityPair::events);
    SOL_READONLY("entities", CLuaClientEntityPair::entities);
    SOL_READONLY("packets", CLuaClientEntityPair::packets);
    SOL_READONLY("network", CLuaClientEntityPair::network);
}
