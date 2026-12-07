-----------------------------------
-- Conflict (Ballista): quarrying for petras and temporary items.
--
-- The award is a weighted random roll, so these stub the roll or walk the weight tables rather
-- than count what a seed happens to turn up.
-----------------------------------

---@diagnostic disable: inject-field, param-type-mismatch
local ffi          = require('ffi')
local packetReader = require('scripts.tests.helpers.packet_reader')

ffi.cdef [[
    typedef struct {
        uint16_t id : 9;
        uint16_t size : 7;
        uint16_t sync;
    } GP_CLI_HEADER_ACTION;

    // 0x01A - Action
    typedef struct {
        GP_CLI_HEADER_ACTION header;
        uint32_t UniqueNo;
        uint16_t ActIndex;
        uint16_t ActionID;
        uint32_t ActionBuf[4];
    } GP_CLI_COMMAND_ACTION_TEST;
]]

describe('Conflict (Ballista) quarry', function()
    ---@type CClientEntityPair
    local player

    local function startMatch(levelCap, tempItemSize)
        local zone = player:getZone()
        assert(zone, 'setup: the player should be in a zone')

        zone:initializeConflict({
            team1        = xi.allegiance.SAN_DORIA,
            team2        = xi.allegiance.BASTOK,
            length       = xi.conflict.vanaTime.MINUTES_PER_DAY,
            levelCap     = levelCap,
            tempItemSize = tempItemSize,
        })

        return zone:getConflict()
    end

    -- A seated player in a running match with combat on.
    local function startRunningMatch(tempItemSize)
        local conflict = startMatch(0, tempItemSize)
        conflict:addPlayer(player, 0)
        conflict:setState(xi.conflictState.PREPARING)
        conflict:setState(xi.conflictState.ACTIVE)
        conflict:setCombatEnabled(true)

        local entry = player:getConflictEntry()
        assert(entry, 'setup: the player should hold an entry')

        return conflict, entry
    end

    -- Every item the weighted pick can return at a level cap, found by walking each roll in turn.
    local function quarryableItems(levelCap)
        local roll = 1
        local totalWeight
        stub('math.randomInt', function(_, high)
            totalWeight = high
            return roll
        end)

        local found = { [xi.conflict.determineQuarryItem(levelCap)] = true }
        for nextRoll = 2, totalWeight do
            roll = nextRoll
            found[xi.conflict.determineQuarryItem(levelCap)] = true
        end

        return found
    end

    -- Mode 3 of the 0x0E6 packet, which sits in the top ten bits of the word at 0x04.
    local function countScoutReplies()
        local replies = 0
        for _, packet in ipairs(player.packets:getIncoming()) do
            if
                packet.type == 0x0E6 and
                bit.rshift(packetReader.readU16(packet.data, 0x04), 6) == 3
            then
                replies = replies + 1
            end
        end

        return replies
    end

    local function sawMessage(messageId)
        for _, packet in ipairs(player.packets:getIncoming()) do
            if
                packet.type == 0x02A and
                bit.band(packetReader.readU16(packet.data, 0x1A), 0x7FFF) == messageId
            then
                return true
            end
        end

        return false
    end

    -- Sends Quarry and Sprint from the client and checks neither went through.
    local function expectQuarryAndSprintRefused(who)
        local quarrySpy = spy('xi.conflict.onConflictQuarry')

        player.actions:quarry()
        player.actions:sprint()
        xi.test.world:tickEntity(player)

        quarrySpy:called(0)
        assert(not player:hasStatusEffect(xi.effect.SPRINT), string.format('%s could sprint', who))
    end

    before_each(function()
        player = xi.test.world:spawnPlayer({
            zone  = xi.zone.JUGNER_FOREST,
            job   = xi.job.WAR,
            level = 75,
        })
    end)

    after_each(function()
        local zone = GetZone(xi.zone.JUGNER_FOREST)
        assert(zone, 'teardown: Jugner Forest should be loaded')

        -- Test characters reuse ids, and a later spawn would rejoin this case's match on zone-in.
        zone:initializeConflict({ length = xi.conflict.vanaTime.MINUTES_PER_DAY })
    end)

    it('reports no rook distance before any rooks are placed', function()
        local conflict = startMatch()

        conflict:addPlayer(player, 0)

        local entry = player:getConflictEntry()
        assert(entry, 'player has no conflict entry')

        -- A match that has not been configured yet has no active rooks, so there is nothing to
        -- measure against. quarry.lua relies on this being nil rather than zero.
        assert(not entry:closestRookDistance(), 'an unconfigured match should report no rook distance')
    end)

    it('measures the distance to the nearest active rook', function()
        local conflict = startMatch()

        conflict:addPlayer(player, 0)
        conflict:configureGameSetup(6, 2)

        local entry = player:getConflictEntry()
        assert(entry, 'setup: the player should hold an entry')

        local rooks = xi.conflict.getRookEntities(player:getZone())
        assert(#rooks >= 3, 'setup: the zone should carry more rooks than the match uses')

        -- Standing on the first active rook.
        player:setPos(rooks[1]:getXPos(), rooks[1]:getYPos(), rooks[1]:getZPos())
        local distance = entry:closestRookDistance()
        assert(distance and distance < 1, string.format('standing on a rook measured %s', tostring(distance)))

        -- Standing on a rook the match does not use, which does not count.
        player:setPos(rooks[3]:getXPos(), rooks[3]:getYPos(), rooks[3]:getZPos())
        distance = entry:closestRookDistance()
        assert(distance and distance > 1, string.format('an unused rook was measured at %s', tostring(distance)))
    end)

    -- The client reads the index off one of two lists, picked by the match level cap.
    it('numbers a find by the client list for the level cap', function()
        local function expectIndex(levelCap, itemId, expected)
            local index = xi.conflict.getTempItemIndex(levelCap, itemId)
            assert(index == expected, string.format('item %d at cap %d has index %s, expected %s', itemId, levelCap, tostring(index), tostring(expected)))
        end

        expectIndex(30, xi.item.POTION, 0)
        expectIndex(30, xi.item.ANTIDOTE, 7)
        expectIndex(30, xi.item.FLASK_OF_HEALING_POWDER, 44)
        expectIndex(40, xi.item.BOTTLE_OF_APPLE_JUICE, 29)

        expectIndex(0, xi.item.HI_POTION, 0)
        expectIndex(60, xi.item.ELIXIR, 7)
        expectIndex(50, xi.item.FLASK_OF_HEALING_POWDER, 46)

        -- An item off the list for that cap cannot be numbered at all.
        expectIndex(30, xi.item.MAX_POTION, nil)
        expectIndex(0, xi.item.POTION, nil)
    end)

    it('keeps a quarried temporary item when the dialog accepts it', function()
        local conflict = startMatch()

        conflict:addPlayer(player, 0)
        conflict:configureGameSetup(6, 2)
        conflict:setCombatEnabled(true)

        local zoneInfo = xi.conflict.getZoneInfo(xi.zone.JUGNER_FOREST)
        assert(zoneInfo, 'setup: Jugner Forest should carry Conflict zone data')

        local entry = player:getConflictEntry()
        assert(entry, 'setup: the player should hold an entry')

        -- Stand in for the dig: the handler reads the item back off the local var.
        player:setLocalVar('[Conflict]QuarryItemId', xi.item.HI_POTION)
        player:prepareEventForZone()

        assert(entry:getHeldPetras() == 0, 'setup: the player should hold no petras')

        -- Option 0 keeps the item.
        xi.conflict.onEventFinish(player, zoneInfo.events.KEEP_TEMP_ITEM, 0, nil)

        assert(player:hasItem(xi.item.HI_POTION, xi.inv.TEMP_ITEMS), 'keeping the item did nothing')
    end)

    -- The client decides when the dialog closes, so it can outlast the match.
    it('throws the find away when the dialog closes after the match', function()
        local conflict = startMatch()

        conflict:addPlayer(player, 0)
        conflict:configureGameSetup(6, 2)
        conflict:setCombatEnabled(true)

        local zoneInfo = xi.conflict.getZoneInfo(xi.zone.JUGNER_FOREST)
        assert(zoneInfo, 'setup: Jugner Forest should carry Conflict zone data')

        player:setLocalVar('[Conflict]QuarryItemId', xi.item.HI_POTION)
        player:prepareEventForZone()
        conflict:setCombatEnabled(false)

        xi.conflict.onEventFinish(player, zoneInfo.events.KEEP_TEMP_ITEM, 0, nil)

        assert(not player:hasItem(xi.item.HI_POTION, xi.inv.TEMP_ITEMS), 'a find was kept after the match')
    end)

    it('takes the first petra when the dialog accepts it', function()
        local conflict = startMatch()

        conflict:addPlayer(player, 0)
        conflict:setCombatEnabled(true)
        player:setLocalVar('[Conflict]PetraOffer', 1)

        local zoneInfo = xi.conflict.getZoneInfo(xi.zone.JUGNER_FOREST)
        assert(zoneInfo, 'setup: Jugner Forest should carry Conflict zone data')

        local entry = player:getConflictEntry()
        assert(entry, 'setup: the player should hold an entry')

        -- Option 1 keeps the petra, per the event 28 bytecode.
        xi.conflict.onEventFinish(player, zoneInfo.events.KEEP_FIRST_PETRA, 1, nil)

        assert(entry:getHeldPetras() == 1, 'accepting the first petra did not hand it over')
    end)

    -- The client decides when the prompt closes, so it can outlast the round that offered it.
    it('withdraws the first-petra offer when the round resets', function()
        local conflict = startMatch()

        conflict:addPlayer(player, 0)
        conflict:setCombatEnabled(true)

        local zoneInfo = xi.conflict.getZoneInfo(xi.zone.JUGNER_FOREST)
        local entry    = player:getConflictEntry()
        assert(zoneInfo and entry, 'setup: the player should hold an entry in a Ballista zone')

        player:setLocalVar('[Conflict]PetraOffer', 1)
        conflict:setPhase(conflict:getPhase() + 1)

        xi.conflict.onEventFinish(player, zoneInfo.events.KEEP_FIRST_PETRA, 1, nil)

        assert(entry:getHeldPetras() == 0, 'a petra offered last round was handed over')
    end)

    -- Retail never turned these up, so neither list hands them out.
    local neverDug =
    {
        xi.item.FLASK_OF_BLINDING_POTION,
        xi.item.FLASK_OF_SLEEPING_POTION,
        xi.item.POT_OF_SILENT_OIL,
        xi.item.VIAL_OF_DRACHENESSENCE,
        xi.item.FLASK_OF_PANACEA,
        xi.item.CHUNK_OF_SMELLING_SALTS,
    }

    it('digs up only low grades the client can number in a match capped at 40 or under', function()
        local found = quarryableItems(30)

        for itemId in pairs(found) do
            assert(xi.conflict.getTempItemIndex(30, itemId), string.format('item %d has no index at cap 30', itemId))
        end

        for _, itemId in ipairs(neverDug) do
            assert(not found[itemId], string.format('item %d can be dug up', itemId))
        end

        assert(found[xi.item.POTION], 'a Potion cannot be dug up')
        assert(found[xi.item.ANTIDOTE], 'an Antidote cannot be dug up')
        assert(found[xi.item.FLASK_OF_HEALING_POWDER], 'Healing Powder cannot be dug up')
        assert(not found[xi.item.PRO_ETHER], 'a Pro-Ether can be dug up at cap 30')
    end)

    it('digs up only high grades the client can number in an uncapped match', function()
        local found = quarryableItems(0)

        for itemId in pairs(found) do
            assert(xi.conflict.getTempItemIndex(0, itemId), string.format('item %d has no index uncapped', itemId))
        end

        for _, itemId in ipairs(neverDug) do
            assert(not found[itemId], string.format('item %d can be dug up', itemId))
        end

        assert(found[xi.item.PRO_ETHER], 'a Pro-Ether cannot be dug up')
        assert(found[xi.item.FLASK_OF_PEAR_AU_LAIT], 'Pear au Lait cannot be dug up')
        assert(not found[xi.item.POTION], 'a Potion can be dug up uncapped')
    end)

    -- Retail gave each entrant the same five, graded down when the match is level capped.
    local function receiveInitialItems(levelCap)
        local conflict = startMatch(levelCap)

        conflict:addPlayer(player, 0)

        assert(xi.conflict.distributeInitialItems(player), 'initial items were not distributed')

        -- The fifth item follows a second later.
        xi.test.world:skipTime(2)

        assert(player:hasItem(xi.item.REMEDY, xi.inv.TEMP_ITEMS), 'no Remedy in temp inventory')
        assert(player:hasItem(xi.item.BOTTLE_OF_CATHOLICON, xi.inv.TEMP_ITEMS), 'no Catholicon in temp inventory')
        assert(player:hasItem(xi.item.PETRA_EATER, xi.inv.TEMP_ITEMS), 'no Petra Eater in temp inventory')
    end

    it('hands out X grade items in an uncapped match', function()
        player:changeJob(xi.job.WHM)

        receiveInitialItems(0)

        assert(player:hasItem(xi.item.X_POTION, xi.inv.TEMP_ITEMS), 'no X-Potion in temp inventory')
        assert(player:hasItem(xi.item.SUPER_ETHER, xi.inv.TEMP_ITEMS), 'no Super Ether in temp inventory')
    end)

    it('hands out Hi grade items in a capped match', function()
        player:changeJob(xi.job.WHM)

        receiveInitialItems(30)

        assert(player:hasItem(xi.item.HI_POTION, xi.inv.TEMP_ITEMS), 'no Hi-Potion in temp inventory')
        assert(player:hasItem(xi.item.HI_ETHER, xi.inv.TEMP_ITEMS), 'no Hi-Ether in temp inventory')
        assert(not player:hasItem(xi.item.X_POTION, xi.inv.TEMP_ITEMS), 'a capped match handed out an X-Potion')
    end)

    it('hands a job without MP a Poison Potion in place of the ether', function()
        receiveInitialItems(0)

        assert(player:hasItem(xi.item.FLASK_OF_POISON_POTION, xi.inv.TEMP_ITEMS), 'no Poison Potion in temp inventory')
        assert(not player:hasItem(xi.item.SUPER_ETHER, xi.inv.TEMP_ITEMS), 'a Warrior was handed an ether')
    end)

    -- The Petra Eater exists so a petra holder can sprint again, which needs the bag empty.
    it('swallows every petra the user is carrying', function()
        local conflict = startMatch()
        conflict:addPlayer(player, 0)

        local entry = player:getConflictEntry()
        assert(entry, 'setup: the player should hold an entry')

        entry:addPetras(4)
        assert(entry:getHeldPetras() == 4, 'setup: the player should be holding petras')

        player:addTempItem(xi.item.PETRA_EATER)
        assert(player:useTempItem(xi.item.PETRA_EATER), 'setup: the item should have been picked up')

        -- Using an item runs through the action state machine rather than landing at once.
        for _ = 1, 20 do
            if entry:getHeldPetras() == 0 then
                break
            end

            xi.test.world:tick(xi.tick.ZONE)
        end

        assert(entry:getHeldPetras() == 0, 'the Petra Eater should leave nothing behind')
    end)

    -- Sprint is the reason the bag has to be empty, and it has to actually move the player.
    it('makes the sprinter faster, and only while they carry nothing', function()
        local conflict = startMatch()
        conflict:addPlayer(player, 0)
        conflict:setCombatEnabled(true)

        local entry = player:getConflictEntry()
        assert(entry, 'setup: the player should hold an entry')

        local baseSpeed = player:getSpeed()

        entry:addPetras(1)
        player.actions:sprint()
        assert(not player:hasStatusEffect(xi.effect.SPRINT), 'a petra holder should not sprint')

        entry:addPetras(-1)
        player.actions:sprint()

        assert(player:hasStatusEffect(xi.effect.SPRINT), 'an empty-handed player should sprint')
        assert(player:getMod(xi.mod.MOVE_SPEED_FLEE) > 0, 'sprint should run on the flee speed bonus')
        -- The speed the client is told is cached, and refreshed on the tick.
        xi.test.world:tick(xi.tick.ZONE)

        assert(player:getSpeed() > baseSpeed,
            string.format('sprinting should be faster than %d, got %d', baseSpeed, player:getSpeed()))
    end)

    it('answers a scout with the nearest rook at most once every five seconds', function()
        local conflict = startMatch()
        conflict:addPlayer(player, 0)
        conflict:setCombatEnabled(true)

        local entry = player:getConflictEntry()
        assert(entry, 'setup: the player should hold an entry')

        -- Scouting needs a petra in hand.
        entry:addPetras(1)

        local p = ffi.new('GP_CLI_COMMAND_ACTION_TEST')

        p.UniqueNo = player:getID()
        p.ActIndex = player:getTargID()
        p.ActionID = 0x17 -- Scout

        player.packets:clear()
        player.packets:send(0x01A, p, ffi.sizeof(p))
        xi.test.world:tickEntity(player)
        assert(countScoutReplies() == 1, string.format('the first scout got %d replies', countScoutReplies()))

        xi.test.world:skipTime(2)
        player.packets:clear()
        player.packets:send(0x01A, p, ffi.sizeof(p))
        xi.test.world:tickEntity(player)
        assert(countScoutReplies() == 0, 'a scout inside the cooldown should go unanswered')

        xi.test.world:skipTime(4)
        player.packets:clear()
        player.packets:send(0x01A, p, ffi.sizeof(p))
        xi.test.world:tickEntity(player)
        assert(countScoutReplies() == 1, 'a scout after the cooldown should be answered')
    end)

    it('refuses to sprint under Weight', function()
        local conflict = startMatch()
        conflict:addPlayer(player, 0)
        conflict:setCombatEnabled(true)

        local entry = player:getConflictEntry()
        assert(entry, 'setup: the player should hold an entry')

        player:addStatusEffect(xi.effect.WEIGHT, { power = 50, duration = 60, origin = player })
        assert(player:hasStatusEffect(xi.effect.WEIGHT), 'setup: the player should be weighed down')

        player.actions:sprint()

        assert(not player:hasStatusEffect(xi.effect.SPRINT), 'a weighed down player should not sprint')
    end)

    -- Digging is a sheathed-weapon action and it gives the digger away.
    it('refuses to quarry with the weapon drawn, and drops Invisible when it digs', function()
        local conflict = startMatch()
        conflict:addPlayer(player, 0)
        conflict:setCombatEnabled(true)

        local entry = player:getConflictEntry()
        assert(entry, 'setup: the player should hold an entry')

        player:setAnimation(xi.animation.ATTACK)
        player.actions:quarry()
        assert(player:getAnimation() ~= xi.conflict.quarryAnimation, 'a drawn weapon should stop the dig')

        player:setAnimation(xi.animation.NONE)
        player:addStatusEffect(xi.effect.INVISIBLE, { tick = 10, duration = 300, origin = player })
        assert(player:hasStatusEffect(xi.effect.INVISIBLE), 'setup: the player should be hidden')

        player.actions:quarry()

        assert(not player:hasStatusEffect(xi.effect.INVISIBLE), 'digging should give the digger away')
    end)

    -- Reachable from the action packet, so a player with no entry must not error or dig.
    it('does nothing when the player is not in a match', function()
        -- A fresh match, so an earlier case's match can't rejoin a reused test character.
        startMatch()
        assert(not player:getConflictEntry(), 'setup: the player should not hold an entry')

        xi.conflict.onConflictQuarry(player)

        assert(player:getAnimation() ~= xi.conflict.quarryAnimation, 'a player outside a match should not dig')
    end)

    -- An entry is held from the moment the fee is paid, so gating on the entry alone leaves the
    -- whole sign-up window open: a player could bank petras before the first whistle and carry
    -- them in.
    it('refuses to quarry before the match is running', function()
        local conflict = startMatch()
        conflict:addPlayer(player, 0)

        local entry = player:getConflictEntry()
        assert(entry, 'setup: the player should hold an entry during sign-up')

        player.actions:quarry()
        assert(player:getAnimation() ~= xi.conflict.quarryAnimation, 'quarrying during sign-up should not dig')

        conflict:setState(xi.conflictState.ACTIVE)
        conflict:setCombatEnabled(true)
        player.actions:quarry()

        assert(player:getAnimation() == xi.conflict.quarryAnimation, 'the dig should start once the match is running')
    end)

    -- Every roll at its highest skips the miss and the petra, so the dig turns up an item.
    it('offers the find once the dig is done', function()
        local conflict = startMatch()

        conflict:addPlayer(player, 0)
        conflict:setState(xi.conflictState.ACTIVE)
        conflict:setCombatEnabled(true)

        stub('math.randomInt', function(_, high)
            return high
        end)

        local zoneInfo = xi.conflict.getZoneInfo(xi.zone.JUGNER_FOREST)
        assert(zoneInfo, 'setup: Jugner Forest should carry Conflict zone data')

        player.actions:quarry()
        assert(player:getAnimation() == xi.conflict.quarryAnimation, 'setup: the dig should start')

        xi.test.world:skipTime(4)
        player.events:expect({ eventId = zoneInfo.events.KEEP_TEMP_ITEM, finishOption = 0 })

        assert(player:hasItem(xi.item.FLASK_OF_HEALING_POWDER, xi.inv.TEMP_ITEMS), 'the find was not kept')
    end)

    -- A roll of 100 clears the miss and lands in the petra band, with no rook out to shrink it.
    it('digs up a petra', function()
        local _, entry = startRunningMatch()

        stub('math.randomInt', function(_, high)
            return math.min(high, 100)
        end)

        player.actions:quarry()
        xi.test.world:skipTime(4)

        assert(entry:getHeldPetras() == 1, string.format('the dig left %d petras', entry:getHeldPetras()))
    end)

    describe('with the Petra Shovel', function()
        before_each(function()
            player:addKeyItem(xi.keyItem.PETRA_SHOVEL)
        end)

        it('drops the find when the bag is full', function()
            startRunningMatch(2)

            player:addTempItem(xi.item.HI_POTION)
            player:addTempItem(xi.item.REMEDY)
            assert(player:getFreeSlotsCount(xi.inv.TEMP_ITEMS) == 0, 'setup: the bag should be full')

            stub('math.randomInt', function(_, high)
                return high
            end)

            local zoneInfo = xi.conflict.getZoneInfo(xi.zone.JUGNER_FOREST)
            assert(zoneInfo, 'setup: Jugner Forest should carry Conflict zone data')

            player.packets:clear()
            player.actions:quarry()
            xi.test.world:skipTime(4)

            assert(sawMessage(zoneInfo.text.CANT_CARRY_MORE_TEMP_ITEMS), 'no full-bag message was sent')
            assert(not player:hasItem(xi.item.FLASK_OF_HEALING_POWDER, xi.inv.TEMP_ITEMS), 'the find went into a full bag')
        end)

        it('drops a find the player already carries', function()
            startRunningMatch(4)

            player:addTempItem(xi.item.FLASK_OF_HEALING_POWDER)

            stub('math.randomInt', function(_, high)
                return high
            end)

            local zoneInfo = xi.conflict.getZoneInfo(xi.zone.JUGNER_FOREST)
            assert(zoneInfo, 'setup: Jugner Forest should carry Conflict zone data')

            player.packets:clear()
            player.actions:quarry()
            xi.test.world:skipTime(4)

            assert(sawMessage(zoneInfo.text.CAN_ONLY_CARRY_ONE_TEMP_ITEM), 'no carry-one message was sent')
            assert(player:getFreeSlotsCount(xi.inv.TEMP_ITEMS) == 3, 'a second copy went into the bag')
        end)
    end)

    it('offers the first petra through the Ballista Band, and only with an empty pouch', function()
        local _, entry = startRunningMatch()
        player:addKeyItem(xi.keyItem.BALLISTA_BAND)

        stub('math.randomInt', function(_, high)
            return math.min(high, 100)
        end)

        local zoneInfo = xi.conflict.getZoneInfo(xi.zone.JUGNER_FOREST)
        assert(zoneInfo, 'setup: Jugner Forest should carry Conflict zone data')

        player.actions:quarry()
        xi.test.world:skipTime(4)
        player.events:expect({ eventId = zoneInfo.events.KEEP_FIRST_PETRA, finishOption = 1 })
        assert(entry:getHeldPetras() == 1, 'setup: the first petra should have been kept')

        -- Clear of the 13 second cooldown.
        xi.test.world:skipTime(14)
        player.actions:quarry()
        xi.test.world:skipTime(4)

        assert(not player:isInEvent(), 'a petra holder was offered the petra')
        assert(entry:getHeldPetras() == 2, 'the second petra should go straight into the pouch')
    end)

    -- TODO: Capture needed. Whether retail refuses these while mounted is unknown.
    it('refuses quarry, sprint and scout while mounted', function()
        local _, entry = startRunningMatch()

        player:setAnimation(xi.animation.CHOCOBO)

        expectQuarryAndSprintRefused('a mounted player')

        entry:addPetras(1)

        local p = ffi.new('GP_CLI_COMMAND_ACTION_TEST')
        p.UniqueNo = player:getID()
        p.ActIndex = player:getTargID()
        p.ActionID = 0x17 -- Scout

        player.packets:clear()
        player.packets:send(0x01A, p, ffi.sizeof(p))
        xi.test.world:tickEntity(player)

        assert(countScoutReplies() == 0, 'a mounted player could scout')
    end)

    it('refuses quarry and sprint from the client without an entry', function()
        startMatch()
        assert(not player:getConflictEntry(), 'setup: the player should not hold an entry')

        expectQuarryAndSprintRefused('a player outside the match')
    end)

    it('refuses quarry and sprint from a dead player', function()
        startRunningMatch()

        player:setHP(0)
        xi.test.world:tick(xi.tick.ZONE)
        assert(player:isDead(), 'setup: the player should be dead')

        expectQuarryAndSprintRefused('a dead player')
    end)

    it('refuses quarry and sprint during an event', function()
        startRunningMatch()

        local zoneInfo = xi.conflict.getZoneInfo(xi.zone.JUGNER_FOREST)
        assert(zoneInfo, 'setup: Jugner Forest should carry Conflict zone data')
        player:prepareEventForZone()
        player:startEvent(zoneInfo.events.KEEP_TEMP_ITEM)
        assert(player:isInEvent(), 'setup: the player should be in an event')

        expectQuarryAndSprintRefused('a player in an event')
    end)
end)
