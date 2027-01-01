local instances = require('scripts.tests.helpers.instances')
local zoning    = require('scripts.tests.helpers.zoning')

local wait = instances.wait

describe('A step', function()
    ---@type CClientEntityPair
    local player
    ---@type CInstance
    local instance
    ---@type TInstance
    local content
    ---@type { groups: table<string, integer[]>, steps: TInstanceStep[]? }
    local before

    -- Three groups of two, out of the quadav.
    before_each(function()
        player, instance, content = instances.enterLight()
        before                    = { groups = content.groups, steps = content.steps }

        -- The run is at no step while these leave.
        instance:getData().step = nil
        content:despawnGroups(instance)
        wait(5)

        local ids = content.groups.quadav
        content.groups =
        {
            first  = { ids[1], ids[2] },
            second = { ids[3], ids[4] },
            third  = { ids[5], ids[6] },
        }
    end)

    after_each(function()
        content.groups        = before.groups
        content.steps         = before.steps
        content.warps         = {}
        content.hooks.onStep  = nil
        content.pickSteps     = nil
    end)

    local function begin(steps)
        local data = instance:getData()
        content.steps = steps
        data.steps    = nil
        content:beginStep(instance, 1)
    end

    local function countUp(group)
        return utils.sum(content.groups[group], function(_, mobId)
            return content:isAnyAlive(instance, { mobId }) and 1 or 0
        end)
    end

    local function kill(group, amount)
        for index = 1, amount do
            player:claimAndKillMob(assert(GetMobByID(content.groups[group][index], instance)))
        end

        wait(1)
    end

    local function expectStep(name)
        assert(content:getStep(instance).name == name, string.format('At %s', content:getStep(instance).name))
    end

    it('is done when enough of its mobs are dead, and despawns the others', function()
        begin({ { name = 'first', count = 1 }, { name = 'second' } })
        expectStep('first')
        kill('first', 1)
        expectStep('second')
        assert(countUp('first') == 0 and countUp('second') == 2, 'Wrong mobs')
        assert(instance:getStage() == 2, 'Wrong stage')
    end)

    it('can keep the mobs of the step before', function()
        begin({ { name = 'first', count = 1 }, { name = 'second', keep = true } })
        kill('first', 1)
        assert(countUp('first') == 1 and countUp('second') == 2, 'Wrong mobs')

        kill('second', 2)
        assert(not instance:completed(), 'One of the first is alive')
        player:claimAndKillMob(assert(GetMobByID(content.groups.first[2], instance)))
        wait(1)
        assert(instance:completed(), 'All are dead')
    end)

    it('waits for the bodies of mobs that spawn again', function()
        begin({ { name = 'first' }, { name = 'second', groups = { 'first' } } })
        kill('first', 2)
        wait(3)
        expectStep('second')
        assert(not instance:completed(), 'The bodies counted')

        wait(25)
        kill('first', 2)
        wait(3)
        assert(instance:completed(), 'Nobody spawned')
    end)

    it('spawns living mobs of the step before again', function()
        begin({ { name = 'first', count = 1 }, { name = 'second', groups = { 'first', 'second' } } })
        kill('first', 1)
        wait(30)
        expectStep('second')
        for _, mobId in ipairs(content.groups.first) do
            assert(assert(GetMobByID(mobId, instance)):isAlive(), 'One is missing')
        end
    end)

    it('stops the respawn of mobs that all died before', function()
        local mob = assert(GetMobByID(content.groups.first[1], instance))
        begin({ { name = 'first', count = 2 }, { name = 'second' } })
        mob:setRespawnTime(40)
        kill('first', 2)
        wait(60)
        xi.test.world:tick(xi.tick.SPAWN)
        expectStep('second')
        assert(countUp('first') == 0, 'One came back')
    end)

    it('is done when its time is up', function()
        begin({ { name = 'first', timeLimit = 10 }, { name = 'wait', groups = {}, timeLimit = 20 }, { name = 'second' } })
        wait(5)
        expectStep('first')
        wait(6)
        expectStep('wait')
        wait(5)
        expectStep('wait')
        wait(20)
        expectStep('second')
    end)

    it('can begin later', function()
        begin({ { name = 'first' }, { name = 'second', delay = 10 } })
        kill('first', 2)
        wait(4)
        expectStep('first')
        assert(countUp('second') == 0, 'Too early')
        wait(8)
        expectStep('second')
    end)

    it('can move everyone', function()
        content.warps = { hall = { -40, 1.6, 60, 64 } }
        begin({ { name = 'first', warp = 'hall' } })
        assert(player:getXPos() == -40 and player:getZPos() == 60, 'Not moved')
        assert(instance:getEntryPos().x == -40, 'Players still come back to the start')
    end)

    it('takes a player who was away along', function()
        content.warps = { hall = { -40, 1.6, 60, 64 } }
        player.network:drain()
        zoning.zoneOut(player, instances.light.zone, { -22, 1.6, 40, 0 })
        begin({ { name = 'first', warp = 'hall' } })
        player.network:zoneIn()
        xi.test.world:tick()
        player.assert:inZone(instances.light.zone)
        assert(player:getXPos() == -40, string.format('Left behind at %f', player:getXPos()))
    end)

    it('waits for the script to take an exit', function()
        begin({ { name = 'first', exits = { left = 'second', right = 'third' } }, { name = 'second' }, { name = 'third' } })
        kill('first', 2)
        wait(5)
        expectStep('first')
        assert(not content:takeExit(instance, 'up'), 'No such exit')
        assert(content:takeExit(instance, 'right'), 'Not taken')
        expectStep('third')
    end)

    it('counts a mob in two of its groups once', function()
        content.groups.second = { content.groups.first[2], content.groups.second[1] }
        begin({ { name = 'both', groups = { 'first', 'second' }, count = 2 }, { name = 'third' } })
        assert(#instance:getData().stepMobs == 3, 'Counted twice')
        player:claimAndKillMob(assert(GetMobByID(content.groups.first[2], instance)))
        wait(1)
        expectStep('both')
    end)

    it('is not done by itself without mobs', function()
        local isDone = false
        function content:onStepDone(run, step)
            isDone = true
        end

        begin({ { name = 'wait', groups = {}, waits = true } })
        wait(3)
        content.hooks.onStepDone = nil
        assert(not isDone, 'Nothing was finished')
    end)

    it('can have another goal', function()
        local isOpen = false
        function content:onStep(run, step)
            if step.name == 'first' then
                self:setGoal(run, function()
                    return isOpen
                end)
            end
        end

        begin({ { name = 'first' }, { name = 'second' } })
        kill('first', 2)
        wait(2)
        expectStep('first')
        isOpen = true
        wait(2)
        expectStep('second')
    end)

    it('can differ from run to run', function()
        function content:pickSteps(run)
            return { { name = 'third' } }
        end

        begin({ { name = 'first' } })
        expectStep('third')
    end)
end)
