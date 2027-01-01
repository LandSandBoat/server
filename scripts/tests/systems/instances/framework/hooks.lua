local instances    = require('scripts.tests.helpers.instances')
local packetReader = require('scripts.tests.helpers.packet_reader')
local zoning       = require('scripts.tests.helpers.zoning')

local wait = instances.wait

describe('Instance classes', function()
    local order
    local class
    local content

    before_each(function()
        order   = {}
        class   = Instance:extend()
        content = class:new()

        function class:onEventUpdate(instance, player, csid, option, npc)
            table.insert(order, 'class')
        end

        function content:onEventUpdate(instance, player, csid, option, npc)
            table.insert(order, 'script')
            return 5
        end
    end)

    it('run the hook of the class, then the one of the script', function()
        assert(content:run('onEventUpdate') == 5, 'Wrong result')
        assert(table.concat(order, ' ') == 'class script', 'Wrong order')
    end)

    it('do not let a script run the hook of its class again', function()
        content = class:new()

        function content:onEventUpdate(instance, player, csid, option, npc, data)
            class.onEventUpdate(self, instance, player, csid, option, npc, data)
        end

        assert(not pcall(content.run, content, 'onEventUpdate'), 'It ran')
        assert(table.concat(order, ' ') == 'class', 'It ran twice')
    end)

    it('need every level to say yes', function()
        function class:canJoin(player)
            return player == 'member'
        end

        function content:canJoin(player)
            return true
        end

        assert(content:allows('canJoin', 'member'), 'Both say yes')
        assert(not content:allows('canJoin', 'stranger'), 'The script let in who the class did not')
    end)

    it('report what is wrong with a script', function()
        local function loads(canJoin, steps, fields)
            local tested = Instance:new()
            tested.zone     = xi.zone.RUHOTZ_SILVERMINES
            tested.canJoin  = canJoin
            tested.groups   = { bats = {}, bees = {} }
            tested.doors    = {}
            tested.warps    = {}
            tested.steps    = steps

            for name, value in pairs(fields or {}) do
                tested[name] = value
            end

            return (pcall(tested.run, tested, 'onLoad'))
        end

        local function canJoin()
            return true
        end

        assert(loads(canJoin), 'No steps')
        assert(loads(canJoin, { { name = 'bats' }, { name = 'last', groups = { 'bats', 'bees' } } }), 'Right steps')
        assert(not loads(nil), 'Nothing says who may enter')
        assert(loads(nil, nil, { needs = { level = 75 } }), 'Its needs say who may enter')

        local needs = { keyItem = xi.keyItem.MAIDEN_PHANTOM_GEM, leaderOnly = false }
        assert(loads(nil, nil, { needs = needs }), 'Its needs say who may enter')
        assert(not loads(nil, nil, { needs = needs, zone = xi.zone.PASHHOW_MARSHLANDS_S }), 'No message for the key item')
        assert(not loads(canJoin, { { groups = { 'bats' } } }), 'No name')
        assert(not loads(canJoin, { { name = 'wasps' } }), 'No such group')
        assert(not loads(canJoin, { { name = 'bats', groups = { 'wasps' } } }), 'No such group in groups')
        assert(not loads(canJoin, { { name = 'bats' }, { name = 'bats' } }), 'The same name twice')
        assert(not loads(canJoin, { { name = 'bats', groups = {} } }), 'Nothing to wait for')
        assert(not loads(canJoin, { { name = 'bats', opens = { '_1a0' } } }), 'No such door')
        assert(not loads(canJoin, { { name = 'bats', warp = 'hall' } }), 'No such warp')
        assert(not loads(canJoin, { { name = 'bats', exits = { 'wasps' } } }), 'No such step')
        assert(not loads(canJoin, { { name = 'bats', exits = {} } }), 'No exits')
        assert(loads(canJoin, { { name = 'wait', groups = {}, timeLimit = 5 } }), 'Waits for the time')
        assert(loads(canJoin, { { name = 'wait', groups = {}, waits = true } }), 'Waits for the script')

        assert(not loads(canJoin, nil, { onMobDeath = canJoin }), 'No such hook')
        assert(not loads(canJoin, nil, { progress = 5 }), 'Replaces a function')
        assert(not loads(nil, nil, { needs = { keyitem = xi.keyItem.MAIDEN_PHANTOM_GEM } }), 'Its needs are misspelled')
    end)

    it('report what is wrong with an entrance', function()
        local types  = xi.instance.entranceType
        local plain  = { name = 'plain', menuOption = 0, clientId = 0, parent = Instance }
        local traded = { name = 'traded', menuOption = 0, clientId = 0, parent = Instance, readTrade = print }
        local second = { name = 'second', menuOption = 2, clientId = 0, parent = Instance }
        local battle = { name = 'battle', menuOption = 0, clientId = 0, parent = InstanceCrystalWar }

        local function checks(contents, fields)
            local entrance = { zone = xi.zone.CAEDARVA_MIRE, npc = '_273', events = { leader = 1, others = 2 }, instances = contents }
            for name, value in pairs(fields or {}) do
                entrance[name] = value
            end

            return (pcall(xi.instance.entrance.check, entrance))
        end

        assert(checks({ plain, traded, traded }), 'Trades need no option')
        assert(checks({ traded, second }), 'Trades mix with a menu')
        assert(checks({ traded }, { type = types.INSTANT }), 'A trade opens it')
        assert(not checks({ plain, plain }), 'Which one is it')
        assert(not checks({ battle, battle }), 'Which one is it, in one class')
        assert(not checks({ plain, second }), 'It would be picked for every option')
        assert(not checks({ second, second }), 'The same option twice')
        assert(not checks({ plain }, { type = types.INSTANT }), 'Nothing opens it')
        assert(not checks({ plain }, { events = { leader = 1 } }), 'No event for the others')
    end)

    it('share an entrance when they name the same NPC', function()
        local assault = GetCachedInstanceScript(xi.zone.PERIQIA, 'requiem')
        local mission = GetCachedInstanceScript(xi.zone.PERIQIA, 'shades_of_vengeance')
        local player  = xi.test.world:spawnPlayer({ zone = xi.zone.CAEDARVA_MIRE })
        local found   = assert(xi.instance.entrance.find(player.entities:get('_273')))
        assert(utils.contains(assault, found.instances) and utils.contains(mission, found.instances), 'One is missing')

        for _, events in ipairs({ { leader = 3, others = 4 }, { leader = 143, others = 147, turn = 5 }, { leader = 143 } }) do
            local other = Instance:new({ entrance = { zone = xi.zone.CAEDARVA_MIRE, npc = '_273', events = events, enterOption = 9, readyParam = 9 } })
            assert(not pcall(xi.instance.entrance.add, other), 'They have different events')
            assert(not utils.contains(other, found.instances) and not found.readyParam, 'It is there all the same')
        end
    end)
end)

describe('Hooks of a run', function()
    ---@type CClientEntityPair
    local player
    ---@type CInstance
    local instance
    ---@type TInstance
    local content

    before_each(function()
        player, instance, content = instances.enterLight()
    end)

    after_each(function()
        for _, hook in ipairs({ 'onGroupDefeated', 'onLeave', 'onTick' }) do
            content.hooks[hook] = nil
        end
    end)

    it('tell when all of a group is dead', function()
        -- Seven would be enough to win.
        content:setGoal(instance, function()
            return false
        end)

        local fallen = {}
        function content:onGroupDefeated(run, name)
            table.insert(fallen, name)
        end

        local quadav = content.groups.quadav
        for index, mobId in ipairs(quadav) do
            assert(#fallen == 0, string.format('It ran with %d alive', #quadav - index + 1))
            player:claimAndKillMob(assert(GetMobByID(mobId, instance)))
        end

        assert(#fallen == 1 and fallen[1] == 'quadav', string.format('It ran %d times', #fallen))
    end)

    describe('of an experimental instance', function()
        local function find(name)
            return assert(content:find(instance, name))
        end

        local function measure(mob)
            return { level = mob:getMainLvl(), hp = mob:getMaxHP(), attack = mob:getStat(xi.mod.ATT) }
        end

        local function respawn(mob)
            DespawnMob(mob:getID(), instance)
            wait(5)
            SpawnMob(mob:getID(), instance)
        end

        after_each(function()
            content.experimental = nil
        end)

        it('make its enemies much stronger, but only once', function()
            local mob    = find('Sapphire_Quadav')
            local before = measure(mob)

            content.experimental = true
            respawn(mob)
            local after = measure(mob)
            assert(after.level >= before.level * 2 - 4, string.format('Level %d, was %d', after.level, before.level))
            assert(after.hp > before.hp * 5 and mob:getHP() == after.hp, string.format('%d of %d HP, was %d', mob:getHP(), after.hp, before.hp))
            assert(after.attack > before.attack * 2.5, string.format('%d attack, was %d', after.attack, before.attack))

            respawn(mob)
            assert(mob:getMaxHP() < after.hp * 1.2, string.format('%d HP the second time', mob:getMaxHP()))
        end)

        it('leave the pets of players as they are', function()
            player:changeJob(xi.job.SMN)
            player:setLevel(75)
            player:spawnPet(xi.petId.CARBUNCLE)
            local before = assert(player:getPet()):getMaxHP()
            player:despawnPet()
            wait(5)

            content.experimental = true
            player:spawnPet(xi.petId.CARBUNCLE)
            assert(assert(player:getPet()):getMaxHP() == before, string.format('%d HP, was %d', player:getPet():getMaxHP(), before))
        end)

        it('leave its allies as they are', function()
            local mob    = find('Sapphire_Quadav')
            local before = measure(mob)

            content.experimental = true
            DespawnMob(mob:getID(), instance)
            wait(5)
            mob:setAllegiance(xi.allegiance.PLAYER)
            SpawnMob(mob:getID(), instance)
            assert(mob:getMaxHP() < before.hp * 1.2, string.format('%d HP, was %d', mob:getMaxHP(), before.hp))
        end)
    end)

    describe('when a player leaves', function()
        local gone

        before_each(function()
            gone = {}
            function content:onLeave(run, leaver, data)
                assert(data == run:getData() and data == instance:getData(), 'Another run')
                table.insert(gone, leaver:getID())
            end
        end)

        it('run once the exit event is over', function()
            instance:complete()
            assert(#gone == 0, 'They have not left yet')
            player.events:expect({ eventId = 10000 })
            xi.test.world:tick()
            assert(#gone == 1 and gone[1] == player:getID(), string.format('It ran %d times', #gone))
        end)

        it('run when they warp', function()
            player:setPos(0, 0, 0, 0, xi.zone.NASHMAU)
            xi.test.world:tick()
            player.assert:inZone(xi.zone.NASHMAU)
            assert(#gone == 1, string.format('It ran %d times', #gone))
        end)

        it('run when they go to their home point', function()
            player:setUnkillable(false)
            player:setHP(0)
            player:warp()
            xi.test.world:tick()
            assert(player:getZoneID() ~= instances.light.zone and #gone == 1, string.format('It ran %d times', #gone))
        end)

        it('do not run when they log out', function()
            player.network:drain()
            player:leaveGame()
            assert(zoning.awaitZoneOut(player) == 'loggedout', 'Still there')
            assert(#gone == 0, 'It ran')
        end)
    end)

    it('get the data of the run last', function()
        local seen
        function content:onEventUpdate(run, user, csid, option, npc, data)
            seen = { npc = npc, data = data }
        end

        content:run('onEventUpdate', instance, player, 5, 1)
        content.hooks.onEventUpdate = nil
        assert(seen.npc == nil and seen.data == instance:getData(), 'Not the last')
    end)

    it('run once for every second', function()
        local seen = {}
        function content:onTick(run, elapsed, data)
            if data == instance:getData() then
                table.insert(seen, elapsed)
            end
        end

        wait(12)
        assert(#seen >= 10, string.format('It ran %d times', #seen))
        for index = 2, #seen do
            assert(seen[index] == seen[index - 1] + 1, string.format('%d comes after %d', seen[index], seen[index - 1]))
        end
    end)

    it('do not run for the time before anyone arrived', function()
        local light  = instances.light
        local leader = instances.spawnForLight()
        leader.entities:gotoAndTrigger(light.entrance.npc)
        leader.events:update(light.entrance.event, 0)

        local run  = instances.awaitCreation(leader, light.zone, light.name)
        local seen = {}
        function content:onTick(_, elapsed, data)
            if data == run:getData() then
                table.insert(seen, elapsed)
            end
        end

        xi.test.world:skipTime(20)
        assert(#seen == 0, 'It ran')
        leader.events:finish(light.entrance.event, 4)
        instances.arrive(leader, light.zone)
        assert(#seen > 0 and seen[1] >= 20, string.format('It began at %s', seen[1]))
    end)

    it('no longer count deaths once players are on their way out', function()
        local deaths = 0
        function content:onMobDefeated()
            deaths = deaths + 1
        end

        player:claimAndKillMob(assert(GetMobByID(content.groups.quadav[1], instance)))
        assert(deaths == 1, 'It did not run')

        instance:complete()
        player:claimAndKillMob(assert(GetMobByID(content.groups.quadav[2], instance)))
        content.hooks.onMobDefeated = nil
        assert(deaths == 1, 'It still runs')
    end)

    it('let out a player whose exit event does not end', function()
        instance:complete()
        xi.test.world:skipTime(30)
        player.assert:inZone(instances.light.zone)

        xi.test.world:skipTime(10)
        xi.test.world:tick()
        player.assert:inZone(instances.light.entrance.zone)
    end)

    it('keep running after a win, as long as the players stay', function()
        local ticks = 0
        function content:onTick(run)
            -- Runs of earlier tests can still be there.
            if run:getData() == instance:getData() then
                ticks = ticks + 1
            end
        end

        content.staysAfterWin = true
        instance:complete()
        content.staysAfterWin = nil
        wait(3)
        assert(ticks > 0, 'It stopped')

        content:release(instance)
        ticks = 0
        wait(3)
        assert(ticks == 0, 'It still runs')
    end)

    it('tell when time runs out after a win, before the exit event', function()
        local timesUp = 0
        function content:onTimeUp()
            timesUp = timesUp + 1
            assert(not instance:getData().isReleased, 'The players are already on their way out')
        end

        content.staysAfterWin = true
        instance:complete()
        content.staysAfterWin = nil
        wait(1)
        assert(timesUp == 0, 'It ran at the win')

        content:setTimeLeft(instance, 1)
        wait(4)
        assert(timesUp == 1, string.format('It ran %d times', timesUp))
        assert(instance:getData().isReleased, 'The players stay')
    end)

    it('tell players when time runs short and when everyone is down', function()
        local text = zones[instances.light.zone].text

        local function isTold(messageId, seconds)
            player.packets:clear()
            xi.test.world:skipTime(seconds)

            return packetReader.saidMessage(player, messageId)
        end

        assert(not isTold(text.TIME_REMAINING_MINUTES, 19 * 60), 'Warned with more than ten minutes left')
        assert(isTold(text.TIME_REMAINING_MINUTES, 90), 'No warning at ten minutes')
        assert(not isTold(text.TIME_REMAINING_MINUTES, 60), 'Warned twice')

        player:setUnkillable(false)
        player:setHP(0)
        assert(isTold(text.PARTY_FALLEN, 2), 'Not told that everyone is down')
        assert(not isTold(text.PARTY_FALLEN, 2), 'Told twice that everyone is down')
    end)

    it('send out a player who logs back in once everyone is sent out', function()
        local other = xi.test.world:spawnPlayer({ zone = instances.light.entrance.zone, level = 75 })
        other:setInstance(instance)
        other:setPos(0, 0, 0, 0, instances.light.zone)
        instances.arrive(other, instances.light.zone)
        instance:fail()

        player.network:drain()
        zoning.zoneOut(player, instances.light.zone)
        player.network:zoneIn()
        xi.test.world:tick()
        player.assert:inZone(instances.light.entrance.zone)
    end)

    it('let players out even when one of them fails', function()
        function content:onFail()
            error('expected')
        end

        local isFine = pcall(content.lose, content, instance)
        content.hooks.onFail = nil
        assert(not isFine, 'The error was swallowed')
        xi.test.world:tick()
        player.assert:inZone(xi.zone.PASHHOW_MARSHLANDS_S)

        -- lose() alone does not end the run, and it would stay for the tests after this one.
        instance:fail()
    end)

    describe('on the way out', function()
        local exit

        before_each(function()
            exit = content.exitEvents
        end)

        after_each(function()
            content.exitEvents = exit
        end)

        it('play another event after a win than after a loss', function()
            content.exitEvents = { win = 103, fail = 102 }
            instance:complete()
            player.events:expect({ eventId = 103 })
            player.assert:inZone(xi.zone.PASHHOW_MARSHLANDS_S)
            assert(math.abs(player:getXPos() + 385.602) < 0.01, 'Not at the entrance')
        end)

        it('send players out at once without an event', function()
            local gone = 0
            function content:onLeave()
                gone = gone + 1
            end

            content.exitEvents = {}
            instance:fail()
            xi.test.world:tick()
            player.assert:inZone(xi.zone.PASHHOW_MARSHLANDS_S)
            assert(gone == 1, string.format('onLeave ran %d times', gone))
        end)
    end)
end)

describe('What a script can use', function()
    ---@type CClientEntityPair
    local player
    ---@type CInstance
    local instance
    ---@type TInstance
    local content

    before_each(function()
        player, instance, content = instances.enterLight()
    end)

    it('finds mobs and NPCs by name', function()
        assert(#content:findAll(instance, 'Volker') == 1, 'Not one Volker')
        assert(#content:findAll(instance, 'Nobody') == 0, 'Found nobody')
        assert(content:find(instance, 'Volker'):getName() == 'Volker', 'Another NPC')
        assert(not pcall(content.find, content, instance, 'Nobody'), 'Did not say that there is none')

        local quadav = content:findAll(instance, 'Sapphirine_Quadav')
        assert(#quadav > 1 and quadav[1]:getID() < quadav[2]:getID(), 'Not by id')
    end)

    -- This instance has no doors, so Volker stands in for one.
    it('opens a door', function()
        content:openDoor(instance, 'Volker')
        assert(content:find(instance, 'Volker'):getAnimation() == xi.animation.OPEN_DOOR, 'Still shut')
    end)

    it('keeps the doors in the YAML shut when a player uses them', function()
        content.doors = { Volker = false }
        local door   = content:find(instance, 'Volker')
        local answer = content:run('onTrigger', instance, player, door)
        content.doors = {}
        assert(answer == 0, 'It opens')
    end)

    it('moves each to a different place, and hides the others', function()
        local quadav = content:findAll(instance, 'Sapphirine_Quadav')
        content:scatter(instance, 'Sapphirine_Quadav', { { 10, 0, 0, 0 } })
        assert(quadav[1]:getXPos() == 10, 'Not at the place')
        assert(quadav[2]:getStatus() == xi.status.DISAPPEAR, 'Still there')
    end)

    it('changes how long the run still has, and warns players of the new time', function()
        local text = zones[instances.light.zone].text
        player.packets:clear()
        content:setTimeLeft(instance, 90)
        wait(2)
        assert(content:getTimeLeft(instance) <= 90, 'Not less')
        assert(not packetReader.saidMessage(player, text.TIME_REMAINING_MINUTES), 'Told of a time that was skipped')
        wait(30)
        assert(packetReader.saidMessage(player, text.TIME_REMAINING_MINUTES), 'Not told at one minute')

        content:setTimeLeft(instance, 1000)
        wait(2)
        assert(content:getTimeLeft(instance) > 990, 'Not more')
    end)

    it('makes someone follow a player until they are close', function()
        local volker = content:find(instance, 'Volker')
        volker:initNpcAi()
        volker:setPos(player:getXPos() + 10, player:getYPos(), player:getZPos())
        content:walkAfter(volker, player, 15)
        assert(not volker:isFollowingPath(), 'Already close enough')
        content:walkAfter(volker, player, 5)
        assert(volker:isFollowingPath(), 'Stays where it is')
    end)
end)
