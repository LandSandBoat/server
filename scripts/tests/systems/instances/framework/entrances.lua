local instances = require('scripts.tests.helpers.instances')

local registrations = require('scripts/globals/instance/entrance/registrations')

local light = instances.light
local door  = light.entrance.npc
local types = xi.instance.entranceType

describe('A party', function()
    ---@type CClientEntityPair
    local leader
    ---@type CClientEntityPair
    local member

    before_each(function()
        leader = instances.spawnForLight()
        member = instances.spawnForLight()
        leader.actions:inviteToParty(member)
        member.actions:acceptPartyInvite()
    end)

    local function pick()
        leader.entities:gotoAndTrigger(door)
        leader.events:update(3, 0)
    end

    local function enter()
        pick()
        instances.awaitCreation(leader, light.zone, light.name)
        leader.events:finish(3, 4)

        return instances.arrive(leader, light.zone)
    end

    it('takes the party in and removes their keys', function()
        local instance = enter()
        member.assert:inZone(light.zone)
        assert(#instance:getChars() == 2, 'The party is not in one run')
        leader.assert.no:hasKI(light.keyItem)
        member.assert.no:hasKI(light.keyItem)
    end)

    it('turns away a party with a member who has no key', function()
        member:delKeyItem(light.keyItem)
        pick()
        xi.test.world:tick(xi.tick.TIME)
        assert(not leader:getInstance(), 'The instance was created')
    end)

    it('takes nobody in when the leader cancels before it is ready', function()
        pick()
        leader.events:finish(3, utils.EVENT_CANCELLED_OPTION)
        xi.test.world:tick(xi.tick.TIME)
        assert(not leader:getInstance() and not member:getInstance(), 'Someone still has a run')
        leader.assert:hasKI(light.keyItem)
    end)

    it('takes nobody in when the leader cancels once it is ready', function()
        pick()
        instances.awaitCreation(leader, light.zone, light.name)
        leader.events:finish(3, utils.EVENT_CANCELLED_OPTION)
        member.events:expectNotInEvent()
        xi.test.world:skipTime(40)
        assert(not leader:getInstance() and not member:getInstance(), 'Someone still has a run')
        leader.assert:inZone(light.entrance.zone)
        member.assert:inZone(light.entrance.zone)
    end)

    it('takes nobody in when the leader is gone', function()
        pick()
        instances.awaitCreation(leader, light.zone, light.name)
        leader:setPos(0, 0, 0, 0, xi.zone.NASHMAU)
        xi.test.world:tick()
        leader.assert:inZone(xi.zone.NASHMAU)
        xi.test.world:skipTime(40)
        assert(not member:getInstance(), 'The member has a run')
        member.assert:inZone(light.entrance.zone)
        member.events:expectNotInEvent()
    end)

    it('takes everyone in when the client of the leader never finishes the event', function()
        pick()
        instances.awaitCreation(leader, light.zone, light.name)
        xi.test.world:skipTime(40)
        instances.arrive(leader, light.zone)
        member.assert:inZone(light.zone)
    end)

    it('takes nobody in when the run is over before the leader confirms', function()
        pick()
        instances.awaitCreation(leader, light.zone, light.name):fail()
        xi.test.world:tick()
        leader.events:finish(3, 4)
        member.events:expectNotInEvent()
        xi.test.world:tick()
        leader.assert:inZone(light.entrance.zone)
        member.assert:inZone(light.entrance.zone)
        leader.assert:hasKI(light.keyItem)
    end)

    it('does not let a member start their own run on the way in', function()
        pick()
        instances.awaitCreation(leader, light.zone, light.name)
        member.events:finish(4, 0)
        member.entities:gotoAndTrigger(door)
        member.events:expectNotInEvent()
        leader.events:finish(3, 4)
        instances.arrive(leader, light.zone)
        member.assert:inZone(light.zone)
    end)

    it('goes on when a member uses an entrance of the old kind', function()
        pick()
        instances.awaitCreation(leader, light.zone, light.name)
        member.events:finish(4, 0)
        xi.instance.clearInstance(member)
        xi.test.world:tick()
        leader.events:finish(3, 4)
        instances.arrive(leader, light.zone)
        member.assert:inZone(light.zone)
    end)

    it('does not start over while the leader is in the event', function()
        pick()
        instances.awaitCreation(leader, light.zone, light.name)
        local registration = leader:getData().instanceRegistration
        xi.instance.entrance.getHandler('onTrigger', leader.entities:get(door))(leader, leader.entities:get(door))
        assert(registration and leader:getData().instanceRegistration == registration, 'The registration is gone')
        leader.events:finish(3, 4)
        instances.arrive(leader, light.zone)
    end)

    it('does not let a member move in the event', function()
        pick()
        instances.awaitCreation(leader, light.zone, light.name)
        assert(InteractionGlobal.onEventUpdate(member, 4, 0, nil) == 0, 'The client decides where they are')
        leader.events:finish(3, 4)
        instances.arrive(leader, light.zone)
    end)

    it('takes everyone in once when onConfirmed fails', function()
        local content = GetCachedInstanceScript(light.zone, light.name)
        local calls   = 0
        function content:onConfirmed()
            calls = calls + 1
            error('expected')
        end

        pick()
        instances.awaitCreation(leader, light.zone, light.name)

        local npc    = leader.entities:get(door)
        local finish = assert(xi.instance.entrance.getHandler('onEventFinish', npc))
        local isFine = pcall(finish, leader, 3, 4, npc)
        content.hooks.onConfirmed = nil
        assert(not isFine and calls == 1, string.format('It ran %d times', calls))
        instances.arrive(leader, light.zone)
        member.assert:inZone(light.zone)
    end)

    it('tells the leader when the script of the instance fails', function()
        local content   = GetCachedInstanceScript(light.zone, light.name)
        local onCreated = xi.instance.onCreated
        rawset(content, 'start', error)

        -- An error that reaches the server would fail the test.
        stub('xi.instance.onCreated', function(...)
            assert(not pcall(onCreated, ...), 'It did not fail')
        end)

        pick()
        xi.test.world:tick(xi.tick.TIME)
        rawset(content, 'start', nil)
        assert(leader:getData().instanceRegistration.state == registrations.state.ENTERING, 'Still waits')
        leader.events:finish(3, utils.EVENT_CANCELLED_OPTION)
        leader.entities:gotoAndTrigger(door)
        leader.events:expect({ eventId = 3 })
    end)
end)

-- These turn the Corroded Door into each type of entrance.
describe('An entrance', function()
    ---@type CClientEntityPair
    local leader
    ---@type CClientEntityPair
    local member

    local before = {}

    local entrance
    local event       = light.entrance.event
    local memberEvent = light.entrance.member
    local messages    = { 'AREA_FULL' }

    -- Changes a table until the test is over.
    local function set(target, fields)
        for name, value in pairs(fields) do
            table.insert(before, { target = target, name = name, value = rawget(target, name) })
            rawset(target, name, value)
        end
    end

    local function change(fields)
        set(GetCachedInstanceScript(light.zone, light.name), fields)
    end

    local function becomes(fields)
        set(entrance, fields)
    end

    before_each(function()
        leader = instances.spawnForLight()
        member = instances.spawnForLight()
        leader.actions:inviteToParty(member)
        member.actions:acceptPartyInvite()
        entrance = assert(xi.instance.entrance.find(leader.entities:get(door)))

        local text = zones[light.entrance.zone].text
        for _, name in ipairs(messages) do
            set(text, { [name] = text[name] or text.NOTHING_OUT_OF_ORDINARY })
        end

        change({ menuOption = 2 })
    end)

    after_each(function()
        for index = #before, 1, -1 do
            rawset(before[index].target, before[index].name, before[index].value)
        end

        before = {}
    end)

    local function expectInside()
        xi.test.world:tick()
        leader.assert:inZone(light.zone)
        member.assert:inZone(light.zone)

        local instance = assert(leader:getInstance())
        assert(#instance:getChars() == 2, 'The party is not in one run')

        return instance
    end

    -- Nothing is under way when the menu opens again.
    local function expectMenu()
        assert(not leader:getInstance() and not member:getInstance(), 'Someone has a run')
        leader.entities:gotoAndTrigger(door)
        leader.events:expect({ eventId = event })
    end

    it('has its own message when it leads nowhere', function()
        becomes({ closed = zones[light.entrance.zone].text.CANNOT_ENTER })
        leader:delKeyItem(light.keyItem)
        leader.packets:clear()
        leader.entities:gotoAndTrigger(door)
        leader.events:expectNotInEvent()

        local shown
        for _, packet in ipairs(leader.packets:getIncoming()) do
            if packet.type == 0x02A then
                shown = bit.band(packet.data[0x1A] + packet.data[0x1B] * 256, 0x7FFF)
            end
        end

        assert(shown == zones[light.entrance.zone].text.CANNOT_ENTER, string.format('Got %s', shown))
    end)

    describe('to an instance that asks for more', function()
        local gem = xi.keyItem.MAIDEN_PHANTOM_GEM

        local function enter()
            leader.entities:gotoAndTrigger(door)
            leader.events:update(event, bit.lshift(2, 18))
            xi.test.world:tick(xi.tick.TIME)
        end

        it('takes the key item of everyone', function()
            change({ needs = { keyItem = gem, leaderOnly = false } })
            leader:addKeyItem(gem)
            enter()
            assert(not leader:getInstance(), 'Went without the gem of the member')

            member:addKeyItem(gem)
            leader.events:update(event, bit.lshift(2, 18))
            xi.test.world:tick(xi.tick.TIME)
            leader.events:finish(event, 4)
            instances.arrive(leader, light.zone)
            leader.assert.no:hasKI(gem)
            member.assert.no:hasKI(gem)
        end)

        it('takes only the key item of the leader', function()
            change({ needs = { keyItem = gem, leaderOnly = true } })
            leader:addKeyItem(gem)
            enter()
            leader.assert:hasKI(gem)
            leader.events:finish(event, 4)
            leader.assert.no:hasKI(gem)

            -- They got one on the way.
            member:addKeyItem(gem)
            instances.arrive(leader, light.zone)
            leader.assert.no:hasKI(gem)
            member.assert:hasKI(gem)
        end)

        it('does not take a second key item from the leader', function()
            change({ needs = { keyItem = gem, leaderOnly = true } })
            leader:addKeyItem(gem)
            enter()
            leader.events:finish(event, 4)
            leader:addKeyItem(gem)
            instances.arrive(leader, light.zone)
            leader.assert:hasKI(gem)
        end)

        it('lets nobody in when nothing says who may', function()
            local canJoin = InstanceCrystalWar.canJoin
            InstanceCrystalWar.canJoin = nil
            leader.entities:gotoAndTrigger(door)
            InstanceCrystalWar.canJoin = canJoin
            leader.events:expectNotInEvent()
        end)

        it('lets nobody in when its script failed the checks', function()
            change({ isBroken = true })
            leader.entities:gotoAndTrigger(door)
            leader.events:expectNotInEvent()
        end)

        it('wants everyone at its level', function()
            change({ needs = { level = 80 } })
            leader:setLevel(80)
            enter()
            assert(not leader:getInstance(), 'Went with a member of level 75')
        end)

        it('wants enough players', function()
            change({ needs = { players = 3 } })
            enter()
            assert(not leader:getInstance(), 'Went with two')
        end)

        it('takes in the whole alliance', function()
            local other  = instances.spawnForLight()
            local friend = instances.spawnForLight()
            other.actions:inviteToParty(friend)
            friend.actions:acceptPartyInvite()
            leader.actions:formAlliance(other)
            other.actions:acceptPartyInvite()
            change({ alliance = true })
            enter()
            assert(leader:getInstance() and member:getInstance() and friend:getInstance(), 'Someone stays behind')
        end)
    end)

    describe('without a menu', function()
        it('leads to the only instance, with its parameters', function()
            change(
            {
                menuOption  = 0,
                eventParams = function()
                    return { 5, 9 }
                end,
            })

            leader.packets:clear()
            leader.entities:gotoAndTrigger(door)
            local first, second
            for _, packet in ipairs(leader.packets:getIncoming()) do
                if packet.type == 0x034 then
                    first, second = packet.data[0x08], packet.data[0x0C]
                end
            end

            assert(first == 5 and second == 9, string.format('Got %s and %s', first, second))

            leader.events:update(event, 1)
            xi.test.world:tick(xi.tick.TIME)
            leader.events:finish(event, 4)
            instances.arrive(leader, light.zone)
        end)

        it('goes by the id of the client', function()
            change({ menuOption = 0, clientId = 800 })
            leader.entities:gotoAndTrigger(door)
            leader.events:update(event, 801)
            xi.test.world:tick(xi.tick.TIME)
            assert(not leader:getInstance(), 'Another number')

            leader.events:update(event, bit.bor(800, bit.lshift(5, 16)))
            xi.test.world:tick(xi.tick.TIME)
            assert(leader:getInstance(), 'Not created')
        end)
    end)

    describe('to an instance that a trade opens', function()
        local ticket = xi.item.IMPERIAL_BRONZE_PIECE

        before_each(function()
            leader:addItem(ticket)
            change(
            {
                readTrade = function(content, player, trade)
                    if npcUtil.tradeHasExactly(trade, ticket) then
                        return { difficulty = 3 }, { 7 }
                    end
                end,
            })
        end)

        for name, entranceType in pairs({ menu = types.MENU, instant = types.INSTANT }) do
            it(string.format('lets them in and takes the item: %s', name), function()
                becomes({ type = entranceType })
                leader.actions:tradeNpc(door, { ticket })
                if entranceType == types.MENU then
                    leader.events:update(event, 0)
                end

                xi.test.world:tick(xi.tick.TIME)
                leader.events:finish(event, 4)
                if entranceType == types.INSTANT then
                    member.events:finish(memberEvent, 0)
                end

                assert(expectInside():getData().settings.difficulty == 3, 'Wrong settings')
                leader.assert.no:hasItem(ticket)
            end)
        end

        it('takes in a leader whose event ends before the run is created', function()
            becomes({ type = types.INSTANT })
            leader.actions:tradeNpc(door, { ticket })
            leader.events:finish(event, 4)
            xi.test.world:tick(xi.tick.TIME)
            leader.events:finish(memberEvent, 0)
            member.events:finish(memberEvent, 0)
            expectInside()
        end)

        it('does not start over while the run is being created', function()
            leader:addItem(ticket)
            becomes({ type = types.INSTANT })
            leader.actions:tradeNpc(door, { ticket })
            leader.events:finish(event, 4)
            leader.actions:tradeNpc(door, { ticket })
            leader.events:expectNotInEvent()
            leader.assert:hasItem(ticket)

            -- Without this, the leader of the next test has this run, as they have the same id.
            xi.test.world:tick(xi.tick.TIME)
            leader.events:finish(memberEvent, 0)
            member.events:finish(memberEvent, 0)
            expectInside()
        end)

        it('forgets a leader who changes zones before the run is created', function()
            becomes({ type = types.INSTANT })
            leader.actions:tradeNpc(door, { ticket })
            leader.events:finish(event, 4)
            leader:gotoZone(xi.zone.NASHMAU)
            xi.test.world:tick(xi.tick.TIME)
            assert(not leader:getInstance() and not member:getInstance(), 'Someone has a run')
        end)

        it('gives the item back when the leader cancels', function()
            leader.actions:tradeNpc(door, { ticket })
            leader.events:finish(event, utils.EVENT_CANCELLED_OPTION)
            leader.assert:hasItem(ticket)
        end)

        it('is not in the menu', function()
            leader.entities:gotoAndTrigger(door)
            leader.events:expectNotInEvent()
        end)
    end)

    describe('with a client that asks for the result', function()
        before_each(function()
            becomes({ readyParam = 8, enterOption = 8 })
            leader.entities:gotoAndTrigger(door)
        end)

        -- Returns the last parameter of the answer.
        local function ask(option)
            leader.packets:clear()
            leader.events:update(event, option)
            for _, packet in ipairs(leader.packets:getIncoming()) do
                if packet.type == 0x05C then
                    return packet.data[0x20]
                end
            end
        end

        it('says wait, then lets the party in', function()
            assert(ask(bit.lshift(2, 18)) == 1, 'Not accepted')
            assert(ask(0) == 11, 'Not told to wait')
            xi.test.world:tick(xi.tick.TIME)
            assert(ask(0) == 8, 'Not told to go in')

            leader.events:finish(event, 8)
            expectInside()
        end)

        it('says no to a choice the menu did not have', function()
            assert(ask(bit.lshift(3, 18)) == 3, 'Not refused')
            leader.events:finish(event, 8)
            expectMenu()
        end)
    end)
end)
