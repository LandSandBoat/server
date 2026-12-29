local instances = require('scripts.tests.helpers.instances')

describe('Legion', function()
    local ID = zones[xi.zone.MAQUETTE_ABDHALJS_LEGION_A]

    ---@type CClientEntityPair[]
    local party

    local leaderEvent = 8009
    local memberEvent = 8003

    before_each(function()
        party = {}
        for index = 1, 2 do
            party[index] = xi.test.world:spawnPlayer({ zone = xi.zone.ROLANBERRY_FIELDS, job = xi.job.WAR, level = 99 })
            party[index].entities:moveTo('Legion_Tome')
            party[index]:setUnkillable(true)
        end

        party[1].actions:inviteToParty(party[2])
        party[2].actions:acceptPartyInvite()
        party[1]:addItem(xi.item.LEGION_PASS)
    end)

    local function enter()
        party[1].actions:tradeNpc('Legion_Tome', { xi.item.LEGION_PASS })
        xi.test.world:tick(xi.tick.TIME)
        party[1].events:finish(leaderEvent, 0)
        party[2].events:finish(memberEvent, 0)

        local instance = assert(instances.arrive(party[1], xi.zone.MAQUETTE_ABDHALJS_LEGION_A))
        party[2].assert:inZone(xi.zone.MAQUETTE_ABDHALJS_LEGION_A)
        party[1].assert.no:hasItem(xi.item.LEGION_PASS)

        return instance
    end

    local function enterHall(instance)
        for _, player in ipairs(party) do
            player.entities:gotoAndTrigger(assert(GetNPCByID(ID.npc.ANTECHAMBER_PORTAL, instance)))
            player.events:finish(10002, 1)
            player.events:updateWithPosition(10010, 0, { x = 1, y = 2, z = 3, rot = 0 })
            player.events:finish(10010, 1000)
            instances.wait(1)
        end
    end

    local function killAll(instance)
        for _, mob in pairs(instance:getMobs()) do
            if mob:isAlive() then
                mob:setHP(0)
            end
        end

        instances.wait(2)
    end

    it('begins when someone goes through the portal, with a minute between waves', function()
        local instance = enter()
        assert(instances.countAlive(instance) == 0, 'It began already')

        enterHall(instance)
        assert(math.abs(party[2]:getZPos() - 265) < 1, 'Not in the hall')
        assert(instances.countAlive(instance) == 3, string.format('%d of the first wave', instances.countAlive(instance)))

        killAll(instance)
        assert(party[2]:getCurrency('legion_point') == 60, 'No points')
        instances.wait(50)
        assert(instances.countAlive(instance) == 0, 'The next wave is early')
        instances.wait(15)
        assert(instances.countAlive(instance) == 3, 'No second wave')

        killAll(instance)
        instances.wait(65)
        killAll(instance)
        assert(party[1]:getCurrency('legion_point') == 780, 'Not the points of all waves')
        assert(not instance:completed(), 'They can stay')
    end)

    it('takes everyone back to the antechamber when its time is up', function()
        local instance = enter()
        enterHall(instance)
        instances.wait(5)
        xi.test.world:skipTime(30 * 60)
        instances.wait(3)
        assert(instances.countAlive(instance) == 0 and not instance:failed(), 'It goes on')
        assert(party[1]:getCurrency('legion_point') == 0, 'Points for a wave nobody beat')

        party[1].events:updateWithPosition(10015, 0, { x = 1, y = 2, z = 3, rot = 0 })
        party[1].events:finish(10015, 1008)
        assert(math.abs(party[1]:getZPos() - 350) < 1, 'Not back')

        party[1].entities:gotoAndTrigger(assert(GetNPCByID(ID.npc.ANTECHAMBER_PORTAL, instance)))
        party[1].events:expectNotInEvent()

        party[1].entities:gotoAndTrigger(assert(GetNPCByID(ID.npc.LEGION_TOME, instance)))
        party[1].events:finish(10003, 1)
        party[1].events:expect({ eventId = 10001 })
        party[1].assert:inZone(xi.zone.ROLANBERRY_FIELDS)
    end)

    it('takes an alliance in once when two of its parties trade at the same moment', function()
        local other = {}
        for index = 1, 2 do
            other[index] = xi.test.world:spawnPlayer({ zone = xi.zone.ROLANBERRY_FIELDS, job = xi.job.WAR, level = 99 })
            other[index].entities:moveTo('Legion_Tome')
        end

        -- This one is somewhere else, and may not enter.
        local stranger = xi.test.world:spawnPlayer({ zone = xi.zone.NASHMAU, level = 1 })
        other[1].actions:inviteToParty(other[2])
        other[2].actions:acceptPartyInvite()
        other[1].actions:inviteToParty(stranger)
        stranger.actions:acceptPartyInvite()
        party[1].actions:formAlliance(other[1])
        other[1].actions:acceptPartyInvite()
        other[1]:addItem(xi.item.LEGION_PASS)

        party[1].actions:tradeNpc('Legion_Tome', { xi.item.LEGION_PASS })
        other[1].actions:tradeNpc('Legion_Tome', { xi.item.LEGION_PASS })
        xi.test.world:tick(xi.tick.TIME)
        xi.test.world:tick(xi.tick.TIME)
        other[1].assert:hasItem(xi.item.LEGION_PASS)
        stranger.assert:inZone(xi.zone.NASHMAU)

        party[1].events:finish(leaderEvent, 0)
        for _, member in ipairs({ party[2], other[1], other[2] }) do
            member.events:finish(memberEvent, 0)
        end

        local instance = assert(instances.arrive(party[1], xi.zone.MAQUETTE_ABDHALJS_LEGION_A))
        assert(not instance:failed() and #instance:getChars() == 4, string.format('%d in the run', #instance:getChars()))
    end)

    it('opens for nothing but a pass', function()
        party[1].entities:gotoAndTrigger('Legion_Tome')
        party[1].events:expectNotInEvent()
    end)
end)
