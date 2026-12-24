local instances = require('scripts.tests.helpers.instances')

describe('The Black Coffin', function()
    ---@type CClientEntityPair
    local leader
    ---@type CClientEntityPair
    local member

    local function prepare(player)
        player:setMissionStatus(xi.mission.log_id.TOAU, 1)
        player:addKeyItem(xi.keyItem.EPHRAMADIAN_GOLD_COIN)
    end

    local function spawn()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.ARRAPAGO_REEF, level = 75 })
        player:addMission(xi.mission.log_id.TOAU, xi.mission.id.toau.THE_BLACK_COFFIN)
        player.entities:moveTo('Cutter')

        return player
    end

    before_each(function()
        leader = spawn()
        member = spawn()
        leader.actions:inviteToParty(member)
        member.actions:acceptPartyInvite()
        prepare(leader)
    end)

    local function enter()
        leader.entities:gotoAndTrigger('Cutter')
        leader.events:update(221, 0)
        instances.awaitCreation(leader, xi.zone.THE_ASHU_TALIF, 'the_black_coffin')
        leader.events:finish(221, 4)

        return instances.arrive(leader, xi.zone.THE_ASHU_TALIF)
    end

    it('turns away a player without the coin', function()
        leader:delKeyItem(xi.keyItem.EPHRAMADIAN_GOLD_COIN)
        leader.entities:gotoAndTrigger('Cutter')
        leader.events:expectNotInEvent()
    end)

    it('turns away a party with a member who lacks the coin', function()
        leader.entities:gotoAndTrigger('Cutter')
        leader.events:update(221, 0)
        xi.test.world:tick(xi.tick.TIME)
        assert(not leader:getInstance(), 'The instance was created')
    end)

    it('takes the party in and removes their coins', function()
        prepare(member)

        local instance = enter()
        member.assert:inZone(xi.zone.THE_ASHU_TALIF)

        assert(member:getInstance():getName() == instance:getName())
        assert(#instance:getChars() == 2, 'The party is not in one instance')
        leader.assert.no:hasKI(xi.keyItem.EPHRAMADIAN_GOLD_COIN)
        member.assert.no:hasKI(xi.keyItem.EPHRAMADIAN_GOLD_COIN)
    end)

    it('spawns the captain after the first wave and sends players back when they win', function()
        prepare(member)

        local ID       = zones[xi.zone.THE_ASHU_TALIF]
        local instance = enter()
        assert(instances.countAlive(instance) == 6, string.format('%d mobs are alive at the start', instances.countAlive(instance)))

        instance:setProgress(5)
        assert(GetMobByID(ID.mob.ASHU_CAPTAIN_OFFSET, instance):isSpawned(), 'The captain did not spawn')

        instance:complete()
        leader.events:expect({ eventId = 102 })
        leader.assert:inZone(xi.zone.ARRAPAGO_REEF)
        assert(leader:getMissionStatus(xi.mission.log_id.TOAU) == 2)
    end)
end)
