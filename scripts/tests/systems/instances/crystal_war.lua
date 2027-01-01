-----------------------------------
-- The battles of Wings of the Goddess: from the entrance to the next step of their mission or quest.
-----------------------------------
local instances = require('scripts.tests.helpers.instances')

local wotg       = xi.mission.log_id.WOTG
local crystalWar = xi.questLog.CRYSTAL_WAR

describe('Wings of the Goddess battles', function()
    ---@type CClientEntityPair
    local player

    local battles =
    {
        ['A Manifest Problem'] =
        {
            from = xi.zone.FORT_KARUGO_NARUGO_S, npc = 'Colorful_Door', event = 235, zone = xi.zone.GHOYUS_REVERIE, exit = xi.zone.WEST_SARUTABARUTA_S,
            keyItem = xi.keyItem.FORT_KEY,
        },

        ['Fire in the Hole'] =
        {
            from = xi.zone.NORTH_GUSTABERG_S, npc = 'Stonehoused_Adit', event = 203, zone = xi.zone.RUHOTZ_SILVERMINES, exit = xi.zone.NORTH_GUSTABERG_S,
            keyItem = xi.keyItem.SILVERMINE_KEY, quest = xi.quest.id.crystalWar.FIRE_IN_THE_HOLE, before = 1,
        },

        ['Prelude to a Storm'] =
        {
            from = xi.zone.XARCABARD_S, npc = 'Spell-worked_Snow', event = 27, zone = xi.zone.GHOYUS_REVERIE, exit = xi.zone.XARCABARD_S,
            keyItem = xi.keyItem.MAGELIGHT_SIGNAL_FLARE, mission = xi.mission.id.wotg.PRELUDE_TO_A_STORM, before = 1,
        },
    }

    local function getProgress(battle)
        if battle.quest then
            return xi.quest.getVar(player, crystalWar, battle.quest, 'Prog')
        end

        return xi.mission.getVar(player, wotg, battle.mission, 'Status')
    end

    local function enter(name)
        local battle = battles[name]
        player = xi.test.world:spawnPlayer({ zone = battle.from, job = xi.job.WAR, level = 99 })
        player:setUnkillable(true)
        player:addKeyItem(battle.keyItem)

        if battle.quest then
            player:addQuest(crystalWar, battle.quest)
            xi.quest.setVar(player, crystalWar, battle.quest, 'Prog', battle.before)
        elseif battle.mission then
            player:addMission(wotg, battle.mission)
            xi.mission.setVar(player, wotg, battle.mission, 'Status', battle.before)
        end

        player.entities:gotoAndTrigger(battle.npc)
        player.events:update(battle.event, 1)
        xi.test.world:tick(xi.tick.TIME)
        player.events:finish(battle.event, 4)

        local instance = assert(instances.arrive(player, battle.zone))
        assert(not player:hasKeyItem(battle.keyItem), 'Still has the key item')

        return instance
    end

    local function expectWon(name, instance, progress)
        assert(instance:completed(), 'Not won')
        player.events:expect({ eventId = 10000 })
        player.assert:inZone(battles[name].exit)

        if progress then
            assert(getProgress(battles[name]) == progress, string.format('Progress is %d', getProgress(battles[name])))
        end
    end

    -- Kills everyone with this name, and returns how many that were.
    local function killAll(instance, name)
        local fallen = 0
        for _, mob in pairs(instance:getMobs()) do
            if mob:isAlive() and string.find(mob:getName(), name) then
                mob:setHP(0)
                fallen = fallen + 1
            end
        end

        return fallen
    end

    local function countAlive(instance, name)
        local count = 0
        for _, mob in pairs(instance:getMobs()) do
            if mob:isAlive() and string.find(mob:getName(), name) then
                count = count + 1
            end
        end

        return count
    end

    it('need the key item, and the right step of the story', function()
        local battle = battles['Fire in the Hole']
        player = xi.test.world:spawnPlayer({ zone = battle.from, level = 99 })
        player:addQuest(crystalWar, battle.quest)
        xi.quest.setVar(player, crystalWar, battle.quest, 'Prog', 1)
        player.entities:gotoAndTrigger(battle.npc)
        player.events:expectNotInEvent()

        player:addKeyItem(battle.keyItem)
        xi.quest.setVar(player, crystalWar, battle.quest, 'Prog', 2)
        player.entities:gotoAndTrigger(battle.npc)
        player.events:expectNotInEvent()
    end)

    it('take a party member with the key item, or who finished the story before', function()
        local battle  = battles['Fire in the Hole']
        local friends = {}
        for index = 1, 2 do
            friends[index] = xi.test.world:spawnPlayer({ zone = battle.from, level = 99 })
        end

        local leader, friend = friends[1], friends[2]
        leader.actions:inviteToParty(friend)
        friend.actions:acceptPartyInvite()
        friend.entities:moveTo(battle.npc)
        leader:addQuest(crystalWar, battle.quest)
        xi.quest.setVar(leader, crystalWar, battle.quest, 'Prog', battle.before)
        leader:addKeyItem(battle.keyItem)

        leader.entities:gotoAndTrigger(battle.npc)
        leader.events:update(battle.event, 1)
        xi.test.world:tick(xi.tick.TIME)
        assert(not leader:getInstance(), 'Went with someone who has neither')

        friend:addQuest(crystalWar, battle.quest)
        friend:completeQuest(crystalWar, battle.quest)
        leader.events:update(battle.event, 1)
        xi.test.world:tick(xi.tick.TIME)
        leader.events:finish(battle.event, 4)
        instances.arrive(leader, battle.zone)
        friend.assert:inZone(battle.zone)
        leader.assert.no:hasKI(battle.keyItem)
    end)

    it('A Manifest Problem: yagudo respawn until Laa Yaku dies', function()
        local instance = enter('A Manifest Problem')
        assert(killAll(instance, 'Yagudo_Votary') == 3, 'Not three votaries')
        instances.wait(45)
        xi.test.world:tick(xi.tick.SPAWN)
        assert(countAlive(instance, 'Yagudo_Votary') == 3, string.format('%d came back', countAlive(instance, 'Yagudo_Votary')))
        assert(countAlive(instance, 'Laa_Yaku') == 0, 'He is early')

        instances.wait(260)
        assert(killAll(instance, 'Laa_Yaku') == 1, 'He did not come')
        instances.wait(2)
        assert(not instance:completed(), 'The others are alive')

        assert(killAll(instance, 'Yagudo_Votary') == 3, 'Not three votaries')
        instances.wait(45)
        xi.test.world:tick(xi.tick.SPAWN)
        assert(countAlive(instance, 'Yagudo_Votary') == 0, 'They still come back')

        killAll(instance, 'Yagudo')
        assert(countAlive(instance, '') == 3 and countAlive(instance, 'Onyx_Mine') == 3, 'Not only the mines are left')
        instances.wait(2)
        expectWon('A Manifest Problem', instance)
    end)

    it('Prelude to a Storm: a briefing, three rooms and a report', function()
        local instance = enter('Prelude to a Storm')
        assert(countAlive(instance, '') == 0, 'It began already')
        player.entities:gotoAndTrigger('Pesoso')
        player.events:finish(7, 0)
        instances.wait(2)

        for room, least in ipairs({ 20, 40, 50 }) do
            local kills = 0
            while instance:getStage() == room + 1 do
                kills = kills + killAll(instance, '')
                instances.wait(10)
                xi.test.world:tick(xi.tick.SPAWN)
                assert(kills < 200, string.format('Room %d does not end', room))
            end

            assert(kills >= least, string.format('Room %d ended after %d', room, kills))
        end

        player.entities:gotoAndTrigger('Pesoso')
        player.events:finish(9, 0)
        expectWon('Prelude to a Storm', instance, 2)
        assert(xi.mission.getVar(player, wotg, xi.mission.id.wotg.PRELUDE_TO_A_STORM, 'Option') > 0, 'No reward')
    end)

    it('Fire in the Hole: Adelheid walks on when the quadav are dead', function()
        local instance = enter('Fire in the Hole')
        local adelheid = assert(GetMobByID(zones[xi.zone.RUHOTZ_SILVERMINES].mob.ADELHEID, instance))
        adelheid:setUnkillable(true)
        assert(countAlive(instance, 'Quadav$') == 0, 'They are there already')
        player.entities:gotoAndTrigger(adelheid)

        -- A walker takes one step per tick, however long the tick is.
        local waves = {}
        for _ = 1, 4000 do
            if instance:completed() then
                break
            end

            xi.test.world:tick()

            local fallen = killAll(instance, 'Quadav$')
            if fallen > 0 then
                table.insert(waves, fallen)
            end
        end

        assert(table.concat(waves, ' ') == '5 3 7 4 4 3 4 5', string.format('Waves of %s', table.concat(waves, ' ')))
        expectWon('Fire in the Hole', instance, 3)
    end)

    it('Fire in the Hole: a player who leaves early can get a new key', function()
        enter('Fire in the Hole')
        player:setPos(0, 0, 0, 0, xi.zone.NORTH_GUSTABERG_S)
        xi.test.world:tick()
        assert(getProgress(battles['Fire in the Hole']) == 2, 'Nobody has a key for them')
    end)

    it('Fire in the Hole: does not move another story of the same zone on', function()
        local instance = enter('Fire in the Hole')
        player:addMission(wotg, xi.mission.id.wotg.DISTORTER_OF_TIME)
        instance:fail()
        player.events:expect({ eventId = 10000 })
        player.assert:inZone(xi.zone.NORTH_GUSTABERG_S)
        assert(xi.mission.getVar(player, wotg, xi.mission.id.wotg.DISTORTER_OF_TIME, 'Status') == 0, 'It was won without a battle')
    end)

    it('Fire in the Hole: quadav who died a moment ago come back at the next place', function()
        local instance = enter('Fire in the Hole')
        local content  = GetCachedInstanceScript(xi.zone.RUHOTZ_SILVERMINES, 'fire_in_the_hole')
        content:goToStep(instance, 'place_1')
        for _, mobId in ipairs(content.groups.five) do
            assert(GetMobByID(mobId, instance)):setHP(0)
        end

        content:goToStep(instance, 'place_2')
        instances.wait(30)
        for _, mobId in ipairs(content.groups.three) do
            local mob = assert(GetMobByID(mobId, instance))
            assert(mob:isAlive(), 'It did not come back')
            assert(mob:isEngaged() and mob:getTarget():getName() == 'Adelheid', 'It does not attack her')
        end
    end)

    it('Fire in the Hole: has the siege turret', function()
        local instance = enter('Fire in the Hole')
        assert(countAlive(instance, 'Quadav_Turret') == 1, 'It is not there')
    end)

    it('Fire in the Hole: is lost when Adelheid dies', function()
        local instance = enter('Fire in the Hole')
        killAll(instance, 'Adelheid')
        instances.wait(2)
        assert(instance:failed(), 'Not lost')
        assert(getProgress(battles['Fire in the Hole']) == 2, 'No new key for them')
    end)
end)
