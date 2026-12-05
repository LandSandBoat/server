-----------------------------------
-- Conflict (Ballista): the combat rules that only apply inside a match.
--
-- Damage and melee reach pass through unchanged. Retail does not soften PvP damage.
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

        conflict:addPlayer(p1, 0)
        conflict:addPlayer(p2, 1)

        return conflict
    end

    before_each(function()
        p1 = xi.test.world:spawnPlayer(playerConfig)
        p2 = xi.test.world:spawnPlayer(playerConfig)

        p2:setPos(p1:getXPos(), p1:getYPos(), p1:getZPos())
    end)

    -- Damage between participants is passed through untouched.
    it('does not scale damage taken inside a match', function()
        local conflict = startMatch()

        p2:setMaxHP(5000)

        local maxHp = p2:getMaxHP()

        p2:setHP(maxHp)
        p2:takeDamage(1000, p1)
        local outsideLoss = maxHp - p2:getHP()

        conflict:setCombatEnabled(true)
        assert(p2:isInConflict(), 'setup: the target should be in the match')

        p2:setHP(maxHp)
        p2:takeDamage(1000, p1)
        local insideLoss = maxHp - p2:getHP()

        assert(insideLoss == outsideLoss,
            string.format('a match should not change damage taken: %d inside vs %d outside', insideLoss, outsideLoss))
    end)

    -- A weaponskill-sized hit, which any softening curve would have cut down.
    it('lands a weaponskill-sized hit in full', function()
        local conflict = startMatch()

        conflict:setCombatEnabled(true)

        p2:setMaxHP(5000)
        p2:setHP(5000)
        p2:takeDamage(1833, p1)

        assert(5000 - p2:getHP() == 1833, string.format('expected the full 1833 to land, took %d', 5000 - p2:getHP()))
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

            -- A second request straight after the first is not acted on.
            p1:delStatusEffect(holding.effect)
            xi.test.world:skipTime(1)

            p1.actions:useAbility(p1, xi.jobAbility.BERSERK)
            xi.test.world:tickEntity(p1)

            assert(p1:hasStatusEffect(xi.effect.BERSERK), 'setup: Berserk should go off once the hold lifts')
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

    it('leaves damage alone outside a match', function()
        startMatch()

        local maxHp = p2:getMaxHP()

        -- Combat was never enabled, so nobody is fighting for a nation yet.
        assert(not p2:isInConflict(), 'setup: the target should not be in the match')

        p2:setHP(maxHp)
        p2:takeDamage(500, p1)

        assert(maxHp - p2:getHP() == 500, 'damage outside a match should be untouched')
    end)
end)
