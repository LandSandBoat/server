-----------------------------------
-- Conflict (Ballista): the ban on a player's own items.
--
-- The Pashhow match bars a player's own items, which is why it hands out fifteen temporary slots
-- instead of ten. String 7258 offers three match styles and none of them is a restricted Best of
-- Three, and the 2005/02/24 update names Pashhow alone for the increase.
--
-- This drives the real 0x037 packet rather than the useItem binding, because the binding goes
-- straight to the AI container and never passes the handler that enforces this.
-----------------------------------

---@diagnostic disable: inject-field, param-type-mismatch
local ffi = require('ffi')

ffi.cdef [[
    typedef struct {
        uint16_t id : 9;
        uint16_t size : 7;
        uint16_t sync;
    } GP_CLI_HEADER_ITEM_USE;

    // 0x037 - Item use
    typedef struct {
        GP_CLI_HEADER_ITEM_USE header;
        uint32_t UniqueNo;
        uint32_t ItemNum;
        uint16_t ActIndex;
        uint8_t  PropertyItemIndex;
        uint8_t  padding00;
        uint32_t Category;
    } GP_CLI_COMMAND_ITEM_USE_TEST;
]]

describe('Conflict (Ballista) item restriction', function()
    ---@type CClientEntityPair
    local player

    -- An Antidote can be used without being poisoned, so a use that goes through consumes one.
    local antidote = xi.item.ANTIDOTE

    -- Walks the match forward to targetState, or to ACTIVE when none is given.
    local function startMatch(restrictItems, targetState)
        local zone = player:getZone()
        assert(zone, 'setup: the player should be in a zone')

        zone:initializeConflict({
            team1        = xi.allegiance.SAN_DORIA,
            team2        = xi.allegiance.BASTOK,
            restrictItems = restrictItems,
            length       = xi.conflict.vanaTime.MINUTES_PER_DAY,
        })

        local conflict = zone:getConflict()
        assert(conflict, 'setup: the zone should be running a match')

        conflict:addPlayer(player, 0)

        for _, state in ipairs({ xi.conflictState.PREPARING, xi.conflictState.ACTIVE, xi.conflictState.POST_GAME }) do
            if state > (targetState or xi.conflictState.ACTIVE) then
                break
            end

            conflict:setState(state)
        end

        return conflict
    end

    local function tryUsingAntidote()
        local item = player:findItem(antidote, xi.inv.INVENTORY)
        assert(item, 'setup: the antidote was not in inventory')

        local slot = item:getSlotID()
        assert(slot, 'setup: the antidote should be in a slot')

        local p = ffi.new('GP_CLI_COMMAND_ITEM_USE_TEST')

        p.UniqueNo          = player:getID()
        p.ItemNum           = 0
        p.ActIndex          = player:getTargID()
        p.PropertyItemIndex = slot
        p.Category          = xi.inv.INVENTORY

        player.packets:send(0x037, p, ffi.sizeof(p))
    end

    -- The refusal is a battle message, so that is the only thing that separates a use that was
    -- turned away from one that was passed on. MessageNum sits at 0x18 of the 0x029 packet.
    local function wasRefused()
        for _, packet in ipairs(player.packets:getIncoming()) do
            if packet.type == 0x029 then
                local messageId = packet.data[0x18] + packet.data[0x19] * 256
                if messageId == xi.msg.basic.CANNOT_USE_ITEMS then
                    return true
                end
            end
        end

        return false
    end

    before_each(function()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.JUGNER_FOREST, job = xi.job.WAR, level = 75 })
        player:addItem(antidote, 4)
    end)

    after_each(function()
        local zone = GetZone(xi.zone.JUGNER_FOREST)
        assert(zone, 'teardown: Jugner Forest should be loaded')

        -- Test characters reuse ids, and a later spawn would rejoin this case's match on zone-in.
        zone:initializeConflict({ length = xi.conflict.vanaTime.MINUTES_PER_DAY })
    end)

    it('refuses a normal item during a restricted match', function()
        startMatch(true)

        player.packets:clear()
        tryUsingAntidote()

        xi.test.world:tickEntity(player)
        xi.test.world:skipTime(5)

        assert(wasRefused(), 'a restricted match should have turned the antidote away')

        local stack = player:findItem(antidote, xi.inv.INVENTORY)
        assert(stack and stack:getQuantity() == 4, 'the antidote should not have been consumed')
    end)

    it('allows a normal item when the match does not restrict them', function()
        startMatch(false)

        player.packets:clear()
        tryUsingAntidote()

        xi.test.world:tickEntity(player)
        xi.test.world:skipTime(5)

        assert(not wasRefused(), 'an unrestricted match should not turn the antidote away')

        local stack = player:findItem(antidote, xi.inv.INVENTORY)
        assert(stack and stack:getQuantity() == 3, 'the antidote should have been used')
    end)

    -- The walk back to the Herald is free.
    it('allows a normal item once a restricted match is over', function()
        startMatch(true, xi.conflictState.POST_GAME)

        player.packets:clear()
        tryUsingAntidote()

        xi.test.world:tickEntity(player)
        xi.test.world:skipTime(5)

        assert(not wasRefused(), 'the ban should end with the match')

        local stack = player:findItem(antidote, xi.inv.INVENTORY)
        assert(stack and stack:getQuantity() == 3, 'the antidote should have been used')
    end)

    it('allows a temporary item even in a restricted match', function()
        startMatch(true)

        player:addTempItem(antidote)

        local item = player:findItem(antidote, xi.inv.TEMP_ITEMS)
        assert(item, 'setup: the temporary antidote was not stored')

        local slot = item:getSlotID()
        assert(slot, 'setup: the temporary antidote should be in a slot')

        local p = ffi.new('GP_CLI_COMMAND_ITEM_USE_TEST')

        p.UniqueNo          = player:getID()
        p.ActIndex          = player:getTargID()
        p.PropertyItemIndex = slot
        p.Category          = xi.inv.TEMP_ITEMS

        player.packets:clear()
        player.packets:send(0x037, p, ffi.sizeof(p))

        xi.test.world:tickEntity(player)
        xi.test.world:skipTime(5)

        assert(not wasRefused(), 'the restriction is on a player\'s own items, not the match\'s')
        assert(not player:hasItem(antidote, xi.inv.TEMP_ITEMS), 'the temporary antidote should have been used')
    end)

    it('gives fifteen temporary slots to a match that bars normal items', function()
        startMatch(true)

        assert(player:getFreeSlotsCount(xi.inv.TEMP_ITEMS) == 15, 'a restricted match carries fifteen temporary slots')
    end)

    it('applies its allowance to a player arriving with temporary items', function()
        -- Distinct ids, because temporary storage holds only one of each type.
        local carried =
        {
            xi.item.HI_POTION, xi.item.X_POTION, xi.item.MAX_POTION, xi.item.HI_ETHER,
            xi.item.SUPER_ETHER, xi.item.PRO_ETHER, xi.item.HI_ELIXIR, xi.item.ELIXIR,
            xi.item.REMEDY, xi.item.PETRA_EATER, xi.item.BOTTLE_OF_CATHOLICON, xi.item.MEGALIXIR,
        }

        for _, itemId in ipairs(carried) do
            player:addTempItem(itemId)
        end

        local before = 50 - player:getFreeSlotsCount(xi.inv.TEMP_ITEMS)
        assert(before > 10, string.format('setup: the player should be carrying more than the match allows, got %d', before))

        startMatch(false)

        -- The allowance cannot apply while the container still holds more than it, so the match
        -- empties it first. Ten free slots means both happened.
        assert(player:getFreeSlotsCount(xi.inv.TEMP_ITEMS) == 10, 'the match allowance should have taken effect')
    end)

    it('gives ten temporary slots to a match that allows them', function()
        startMatch(false)

        assert(player:getFreeSlotsCount(xi.inv.TEMP_ITEMS) == 10, 'an unrestricted match carries ten temporary slots')
    end)
end)
