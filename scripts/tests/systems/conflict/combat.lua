-----------------------------------
-- Conflict (Ballista): the combat rules that only apply inside a match.
--
-- Opposing participants can fight each other, melee reach is unchanged, and changing gear mid-match
-- roots the player for a moment.
-----------------------------------

---@diagnostic disable: inject-field, param-type-mismatch
local ffi = require('ffi')

ffi.cdef [[
    typedef struct {
        uint16_t id : 9;
        uint16_t size : 7;
        uint16_t sync;
    } GP_CLI_HEADER_EQUIP_SET;

    // 0x050 - Equip one item
    typedef struct {
        GP_CLI_HEADER_EQUIP_SET header;
        uint8_t PropertyItemIndex;
        uint8_t EquipKind;
        uint8_t Category;
        uint8_t padding00;
    } GP_CLI_COMMAND_EQUIP_SET_TEST;
]]

describe('Conflict (Ballista) combat', function()
    ---@type CClientEntityPair
    local p1
    ---@type CClientEntityPair
    local p2

    local playerConfig =
    {
        zone  = xi.zone.JUGNER_FOREST,
        job   = xi.job.WAR,
        level = 75,
    }

    local function startMatch()
        local zone = p1:getZone()
        assert(zone, 'setup: the player should be in a zone')

        zone:initializeConflict({
            team1  = xi.allegiance.SAN_DORIA,
            team2  = xi.allegiance.BASTOK,
            length = xi.conflict.vanaTime.MINUTES_PER_DAY,
        })

        local conflict = zone:getConflict()
        assert(conflict, 'setup: the zone should be running a match')

        -- The second player is spawned here, not in before_each, so it only exists in cases that seat it.
        p2 = xi.test.world:spawnPlayer(playerConfig)
        p2:setPos(p1:getXPos(), p1:getYPos(), p1:getZPos())

        conflict:addPlayer(p1, 0)
        conflict:addPlayer(p2, 1)

        return conflict
    end

    -- Engages and lets the auto-attack run until a hit lands, or gives up after half a minute.
    local function meleeUntilHit(attacker, target)
        local startHp = target:getHP()

        attacker.actions:engage(target)

        for _ = 1, 30 do
            if target:getHP() < startHp then
                return
            end

            xi.test.world:skipTime(1)
        end
    end

    before_each(function()
        p1 = xi.test.world:spawnPlayer(playerConfig)
    end)

    after_each(function()
        local zone = GetZone(xi.zone.JUGNER_FOREST)
        assert(zone, 'teardown: Jugner Forest should be loaded')

        -- Test characters reuse ids, and a later spawn would rejoin this case's match on zone-in.
        zone:initializeConflict({ length = xi.conflict.vanaTime.MINUTES_PER_DAY })
    end)

    -- TODO: Capture needed. Retail softens PvP damage by an amount no source gives.
    it('lands melee damage on an opposing participant', function()
        local conflict = startMatch()

        conflict:setCombatEnabled(true)

        local startHp = p2:getHP()
        meleeUntilHit(p1, p2)

        assert(p1:isEngaged(), 'an opposing participant should be a valid target')
        assert(p2:getHP() < startHp, 'a melee round between opposing participants did no damage')
    end)

    it('leaves melee reach alone between two participants', function()
        local conflict = startMatch()

        local baseline = p1:getMeleeRange(p2)

        conflict:setCombatEnabled(true)

        assert(p1:isInConflict(), 'setup: the attacker should be in the match')
        assert(p2:isInConflict(), 'setup: the target should be in the match')

        assert(p1:getMeleeRange(p2) == baseline,
            string.format('a match should not change melee reach: %s inside vs %s outside', p1:getMeleeRange(p2), baseline))
    end)

    local function equipFromBag(player, itemId, slot)
        local item = player:findItem(itemId)
        assert(item, 'setup: the item should be in the bag')

        player.actions:equipSet({ { index = item:getSlotID(), kind = slot, container = xi.inv.INVENTORY } })
    end

    -- Swapping gear mid-match roots the player for a moment. Ammunition is the one exception,
    -- and taking it off is not covered by that.
    it('penalizes a gear change once the match is running', function()
        local conflict = startMatch()

        p1:addItem(xi.item.LEATHER_VEST)
        p1:addItem(xi.item.SHORTBOW)
        p1:equipItem(xi.item.SHORTBOW, nil, xi.slot.RANGED)
        p1:addItem(xi.item.BONE_ARROW)
        p1:addItem(xi.item.IRON_ARROW)
        p1:equipItem(xi.item.BONE_ARROW, nil, xi.slot.AMMO)

        conflict:setCombatEnabled(true)
        assert(p1:isInConflict(), 'setup: the player should be fighting for a nation')

        equipFromBag(p1, xi.item.LEATHER_VEST, xi.slot.BODY)
        assert(p1:hasStatusEffect(xi.effect.PENALTY), 'a body swap should be penalized')
        assert(p1:getMod(xi.mod.MOVE_SPEED_OVERRIDE) == -1, 'the penalty should root the player')

        p1:delStatusEffect(xi.effect.PENALTY)

        equipFromBag(p1, xi.item.IRON_ARROW, xi.slot.AMMO)
        assert(p1:getEquipID(xi.slot.AMMO) == xi.item.IRON_ARROW, 'setup: the arrows should have been swapped')
        assert(not p1:hasStatusEffect(xi.effect.PENALTY), 'swapping ammunition should be free')

        p1.actions:equipSet({ { index = 0, kind = xi.slot.AMMO, container = xi.inv.INVENTORY } })
        assert(p1:getEquipID(xi.slot.AMMO) == 0, 'setup: the arrows should have come off')
        assert(p1:hasStatusEffect(xi.effect.PENALTY), 'taking ammunition off should be penalized')
    end)

    -- Retail's penalty lasts ten seconds, and each further change starts it over.
    it('roots for ten seconds from the latest gear change', function()
        local conflict = startMatch()

        p1:addItem(xi.item.LEATHER_VEST)
        p1:addItem(xi.item.LEATHER_GLOVES)

        conflict:setCombatEnabled(true)

        equipFromBag(p1, xi.item.LEATHER_VEST, xi.slot.BODY)

        local penalty = p1:getStatusEffect(xi.effect.PENALTY)
        assert(penalty, 'a body swap should be penalized')
        assert(penalty:getDuration() == 10000, string.format('the penalty lasts %d ms', penalty:getDuration()))

        xi.test.world:skipTime(6)
        equipFromBag(p1, xi.item.LEATHER_GLOVES, xi.slot.HANDS)

        penalty = p1:getStatusEffect(xi.effect.PENALTY)
        assert(penalty, 'the second change should still be penalized')
        assert(penalty:getTimeRemaining() > 6000, string.format('the second change left %d ms', penalty:getTimeRemaining()))
    end)

    it('penalizes a gear swap the client sends', function()
        local conflict = startMatch()

        conflict:setCombatEnabled(true)
        p1:addItem(xi.item.BRONZE_SWORD)

        local slot = p1:findItem(xi.item.BRONZE_SWORD):getSlotID()
        p1.actions:equipSet({ { index = slot, kind = xi.slot.MAIN, container = xi.inv.INVENTORY } })

        assert(p1:getEquipID(xi.slot.MAIN) == xi.item.BRONZE_SWORD, 'setup: the sword should be equipped')
        assert(p1:hasStatusEffect(xi.effect.PENALTY), 'a swap from the client should be penalized')
    end)

    it('penalizes a single item the client equips', function()
        local conflict = startMatch()

        conflict:setCombatEnabled(true)
        p1:addItem(xi.item.BRONZE_SWORD)

        local p = ffi.new('GP_CLI_COMMAND_EQUIP_SET_TEST')

        p.PropertyItemIndex = p1:findItem(xi.item.BRONZE_SWORD):getSlotID()
        p.EquipKind         = xi.slot.MAIN
        p.Category          = xi.inv.INVENTORY

        p1.packets:send(0x050, p, ffi.sizeof(p))

        assert(p1:getEquipID(xi.slot.MAIN) == xi.item.BRONZE_SWORD, 'setup: the sword should be equipped')
        assert(p1:hasStatusEffect(xi.effect.PENALTY), 'a single equip from the client should be penalized')
    end)

    -- Both hold the player in place, so neither lets them act.
    local holdingEffects =
    {
        { effect = xi.effect.PENALTY,      name = 'Penalty'      },
        { effect = xi.effect.PREPARATIONS, name = 'Preparations' },
    }

    for _, holding in ipairs(holdingEffects) do
        it(string.format('refuses a job ability under %s', holding.name), function()
            local conflict = startMatch()

            conflict:setCombatEnabled(true)
            p1:addStatusEffect(holding.effect, { duration = 30, origin = p1 })

            p1.actions:useAbility(p1, xi.jobAbility.BERSERK)
            xi.test.world:tickEntity(p1)

            assert(not p1:hasStatusEffect(xi.effect.BERSERK), string.format('Berserk went off under %s', holding.name))

            -- Once the hold lifts, the same request goes through.
            p1:delStatusEffect(holding.effect)
            xi.test.world:skipTime(1)

            p1.actions:useAbility(p1, xi.jobAbility.BERSERK)
            xi.test.world:tickEntity(p1)

            assert(p1:hasStatusEffect(xi.effect.BERSERK), 'Berserk should go off once the hold lifts')
        end)
    end

    -- Only a slot that actually changes counts.
    it('leaves an equip request that changes nothing alone', function()
        local conflict = startMatch()

        p1:addItem(xi.item.BRONZE_SWORD)
        p1:equipItem(xi.item.BRONZE_SWORD, nil, xi.slot.MAIN)
        conflict:setCombatEnabled(true)

        local slot = p1:findItem(xi.item.BRONZE_SWORD):getSlotID()
        p1.actions:equipSet({ { index = slot, kind = xi.slot.MAIN, container = xi.inv.INVENTORY } })

        assert(p1:getEquipID(xi.slot.MAIN) == xi.item.BRONZE_SWORD, 'setup: the sword should still be equipped')
        assert(not p1:hasStatusEffect(xi.effect.PENALTY), 'resending the same gear should be free')
    end)

    -- Ammunition that doesn't fit the ranged weapon takes the weapon off with it.
    it('penalizes the ranged weapon a free ammunition swap drops', function()
        local conflict = startMatch()

        p1:addItem(xi.item.SHORTBOW)
        p1:equipItem(xi.item.SHORTBOW, nil, xi.slot.RANGED)
        p1:addItem(xi.item.BRONZE_BULLET)
        conflict:setCombatEnabled(true)

        assert(p1:getEquipID(xi.slot.RANGED) == xi.item.SHORTBOW, 'setup: the bow should be equipped')

        local slot = p1:findItem(xi.item.BRONZE_BULLET):getSlotID()
        p1.actions:equipSet({ { index = slot, kind = xi.slot.AMMO, container = xi.inv.INVENTORY } })

        assert(p1:getEquipID(xi.slot.RANGED) ~= xi.item.SHORTBOW, 'setup: the bullet should have dropped the bow')
        assert(p1:hasStatusEffect(xi.effect.PENALTY), 'dropping the bow through the ammo slot went unpenalized')
    end)

    it('leaves a gear change alone before the match starts', function()
        startMatch()

        assert(p1:getConflictEntry(), 'setup: the player should hold an entry')
        assert(not p1:isInConflict(), 'setup: combat should not be running yet')

        p1:addItem(xi.item.LEATHER_VEST)
        equipFromBag(p1, xi.item.LEATHER_VEST, xi.slot.BODY)
        assert(p1:getEquipID(xi.slot.BODY) == xi.item.LEATHER_VEST, 'setup: the vest should be on')

        assert(not p1:hasStatusEffect(xi.effect.PENALTY), 'a gear change before the match is free')
    end)

    it('refuses an attack on a player before combat is enabled', function()
        startMatch()

        -- Combat was never enabled, so nobody is fighting for a nation yet.
        assert(not p2:isInConflict(), 'setup: the target should not be in the match')

        local startHp = p2:getHP()
        meleeUntilHit(p1, p2)

        assert(not p1:isEngaged(), 'a player not fighting for a side should not be a valid target')
        assert(p2:getHP() == startHp, 'a player not fighting for a side took damage')
    end)
end)
