local packetReader = require('scripts.tests.helpers.packet_reader')

describe('Jailer of Love', function()
    local ID = zones[xi.zone.ALTAIEU]

    ---@type CClientEntityPair
    local player
    local love
    local poppedAt

    local function waitTicks(count)
        for _ = 1, count do
            xi.test.world:tick()
        end
    end

    -- Moves on to this many seconds after Jailer of Love appeared.
    local function skipTo(seconds)
        xi.test.world:skipTime(poppedAt + seconds - GetSystemTime())
        waitTicks(5)
    end

    -- It finishes a spell or move before it calls.
    local function waitForCall()
        local calls = love:getLocalVar('SPAWNS')
        love:setLocalVar('pop_pets', 0)
        for _ = 1, 100 do
            if love:getLocalVar('SPAWNS') > calls then
                break
            end

            waitTicks(1)
        end

        love.assert:hasLocalVar('SPAWNS', calls + 1)
    end

    -- Offsets of the minions that the next call brings.
    local function getCalled()
        local called = {}
        local wasUp  = {}
        for offset = 1, 27 do
            wasUp[offset] = player.entities:get(love:getID() + offset):isSpawned()
        end

        waitForCall()
        waitTicks(15)
        for offset = 1, 27 do
            if
                not wasUp[offset] and
                player.entities:get(love:getID() + offset):isSpawned()
            then
                table.insert(called, offset)
            end
        end

        return table.concat(called, ' ')
    end

    before_each(function()
        player = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 75 })
        player:gotoZone(xi.zone.ALTAIEU, { x = 437.760, y = -1.643, z = -598.571 })
        player:setUnkillable(true)

        -- Makes skipTime() move it too.
        local clockOffset = GetSystemTime() - xi.test.world:getSteadyTime()
        stub('GetSystemTime', function()
            return math.floor(clockOffset + xi.test.world:getSteadyTime())
        end)

        love     = player.entities:get(ID.mob.JAILER_OF_LOVE)
        poppedAt = GetSystemTime()
        SpawnMob(love:getID())
        -- Luminous Drape charms the player, and then it has nobody to fight.
        love:setMobMod(xi.mobMod.SKILL_LIST, 0)
        love:addEnmity(player, 100, 100)
        waitTicks(5)
    end)

    after_each(function()
        DespawnMob(love:getID())
        waitTicks(15)
    end)

    it('is gone two hours after it appears', function()
        skipTo(utils.hours(2) - 20)
        love.assert:isAlive()
        assert(love:isEngaged(), 'Jailer of Love is not fighting')

        skipTo(utils.hours(2))
        waitTicks(30)
        love.assert.no:isSpawned()
    end)

    it('says that it fades when its two hours are up', function()
        player.packets:clear()
        skipTo(utils.hours(2))
        -- The high bit hides the speaker's name.
        assert(packetReader.saidMessage(player, ID.text.VOIDWALKER_DESPAWN + 0x8000), 'no message')
    end)

    it('attacks and uses moves after an earlier one vanished while calling minions', function()
        waitForCall()
        DespawnMob(love:getID())
        waitTicks(15)
        love.assert.no:isSpawned()

        local swings = 0
        local moves  = 0
        SpawnMob(love:getID())
        love:addListener('ATTACK', 'TEST_LOVE_SWINGS', function()
            swings = swings + 1
        end)

        love:addListener('WEAPONSKILL_USE', 'TEST_LOVE_MOVES', function()
            moves = moves + 1
        end)

        love:addEnmity(player, 100, 100)
        waitTicks(40)
        love:setTP(3000)
        waitTicks(40)

        love:removeListener('TEST_LOVE_SWINGS')
        love:removeListener('TEST_LOVE_MOVES')
        assert(swings > 0, 'never attacked')
        assert(moves > 0, 'used no moves')
    end)

    it('waits two to three minutes before it calls minions or changes element, every time', function()
        local function expectWait(timer)
            local wait = love:getLocalVar(timer) - GetSystemTime()
            assert(wait > 120 and wait <= 185, string.format('%s: %d seconds', timer, wait))
        end

        expectWait('pop_pets')
        expectWait('elementAbsorb')
        for _, timer in ipairs({ 'pop_pets', 'elementAbsorb' }) do
            local lastAt = love:getLocalVar(timer)
            xi.test.world:skipTime(math.max(0, lastAt - GetSystemTime()) + 1)
            -- It finishes a spell or move first.
            for _ = 1, 60 do
                if love:getLocalVar(timer) ~= lastAt then
                    break
                end

                waitTicks(1)
            end

            expectWait(timer)
        end
    end)

    it('calls each kind of minion in turn, and later only the missing ones', function()
        -- Ru'phuabo are 1 to 9, Qn'xzomit 10 to 18, and Qn'hpemde 19 to 27.
        for n, expected in ipairs({ '1 2 3', '10 11 12', '19 20 21', '4 5 6', '13 14 15', '22 23 24', '7 8 9', '16 17 18', '25 26 27', '' }) do
            local called = getCalled()
            assert(called == expected, string.format('call %d brought %s, expected %s', n, called, expected))
        end

        for _, offset in ipairs({ 20, 5, 6, 7 }) do
            player.entities:get(love:getID() + offset):setHP(0)
        end

        waitTicks(5)
        xi.test.world:skipTime(20)
        waitTicks(10)
        for _, expected in ipairs({ '5 6', '7', '20', '' }) do
            local called = getCalled()
            assert(called == expected, string.format('a later call brought %s, expected %s', called, expected))
        end
    end)

    it('has its minions appear beside it five seconds after it calls them', function()
        waitForCall()
        local minion   = player.entities:get(love:getID() + 1)
        local calledAt = xi.test.world:getSteadyTime()
        for _ = 1, 20 do
            if minion:isSpawned() then
                break
            end

            waitTicks(1)
        end

        local wait = xi.test.world:getSteadyTime() - calledAt
        assert(wait >= 5 and wait < 6, string.format('they appeared after %.1f seconds', wait))

        local lovePos = love:getPos()
        for offset, spot in ipairs({ { x = 2, z = 2 }, { x = -2, z = 2 }, { x = 2, z = -2 } }) do
            local pos = player.entities:get(love:getID() + offset):getSpawnPos()
            local x   = pos.x - lovePos.x
            local z   = pos.z - lovePos.z
            assert(math.abs(x - spot.x) < 0.1 and math.abs(z - spot.z) < 0.1, string.format('minion %d appeared at %.1f, %.1f from it', offset, x, z))
        end
    end)

    it('takes its minions along when it walks off, after every pull', function()
        -- Someone has to stay in the area to keep it running.
        local bystander = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 75 })
        bystander:gotoZone(xi.zone.ALTAIEU, { x = 300, y = -1, z = -400 })

        for _ = 1, 3 do
            getCalled()
        end

        for pull, spot in ipairs({ { x = 462.6, z = -575.8 }, { x = 437.760, z = -598.571 } }) do
            player:gotoZone(xi.zone.GRAND_PALACE_OF_HUXZOI)
            waitTicks(5)
            assert(not love:isEngaged(), string.format('pull %d: Jailer of Love is still fighting', pull))

            love:pathTo(spot.x, -1.7, spot.z)
            waitTicks(70)
            assert(love:checkDistance(spot.x, love:getYPos(), spot.z) < 5, string.format('pull %d: Jailer of Love did not walk off', pull))
            for _, first in ipairs({ 1, 10, 19 }) do
                for offset = first, first + 2 do
                    local distance = player.entities:get(love:getID() + offset):checkDistance(love)
                    assert(distance < 10, string.format('pull %d: minion %d is %.1f yalms away', pull, offset, distance))
                end
            end

            -- Someone else pulls them next, since the one that left can have died on the way out.
            player = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 75 })
            player:gotoZone(xi.zone.ALTAIEU, { x = 300, y = -1, z = -400 })
            player:setUnkillable(true)
            player.entities:moveTo(love)
            love:updateEnmity(player)
            waitTicks(10)
            assert(love:isEngaged(), string.format('pull %d: Jailer of Love is not fighting again', pull))
            for _, first in ipairs({ 1, 10, 19 }) do
                assert(player.entities:get(love:getID() + first):isEngaged(), string.format('pull %d: minion %d is not fighting again', pull, first))
            end
        end
    end)

    it('uses Astral Flow for every 20 percent of its HP it loses, but only with a minion alive', function()
        local uses = 0
        love:addListener('WEAPONSKILL_USE', 'TEST_LOVE_FLOWS', function(_, _, skill)
            if skill:getID() == xi.mobSkill.ASTRAL_FLOW_1 then
                uses = uses + 1
            end
        end)

        local function expectUses(hpp, expected)
            -- It heals all the time, and waits ten seconds after the last one.
            for _ = 1, 30 do
                love:setHP(math.ceil(love:getMaxHP() * hpp / 100))
                waitTicks(1)
                if uses > expected then
                    break
                end
            end

            assert(uses == expected, string.format('used it %d times at %d percent, expected %d', uses, hpp, expected))
        end

        love:setMagicCastingEnabled(false)
        expectUses(70, 0)
        SpawnMob(love:getID() + 10)
        expectUses(81, 0)
        expectUses(80, 1)
        expectUses(61, 1)
        expectUses(60, 2)
        expectUses(20, 3)
        expectUses(1, 3)

        -- A new fight starts over.
        love:disengage()
        waitTicks(3)
        love:updateEnmity(player)
        expectUses(80, 4)
        love:removeListener('TEST_LOVE_FLOWS')
        assert(not player.entities:get(love:getID() + 2):isSpawned(), 'it called another minion')
    end)

    it('waits ten seconds before the next Astral Flow', function()
        local usedAt = {}
        love:addListener('WEAPONSKILL_USE', 'TEST_LOVE_FLOWS', function(_, _, skill)
            if skill:getID() == xi.mobSkill.ASTRAL_FLOW_1 then
                table.insert(usedAt, xi.test.world:getSteadyTime())
            end
        end)

        love:setMagicCastingEnabled(false)
        SpawnMob(love:getID() + 10)
        love:setHP(math.ceil(love:getMaxHP() * 0.7))
        for _ = 1, 60 do
            if #usedAt == 2 then
                break
            end

            waitTicks(1)
            if #usedAt == 1 then
                love:setHP(math.ceil(love:getMaxHP() * 0.4))
            end
        end

        love:removeListener('TEST_LOVE_FLOWS')
        love:setMagicCastingEnabled(true)
        assert(#usedAt == 2, string.format('used it %d times', #usedAt))
        local wait = usedAt[2] - usedAt[1]
        assert(wait > 9 and wait < 11.5, string.format('waited %.1f seconds', wait))
    end)

    it('has each minion use its own move right after Astral Flow', function()
        local flowAt
        local moves = {}
        love:addListener('WEAPONSKILL_USE', 'TEST_LOVE_FLOWS', function(_, _, skill)
            if skill:getID() == xi.mobSkill.ASTRAL_FLOW_1 then
                flowAt = xi.test.world:getSteadyTime()
            end
        end)

        for _, offset in ipairs({ 1, 10, 19 }) do
            local minion = player.entities:get(love:getID() + offset)
            SpawnMob(minion:getID())
            minion:setPos(player:getXPos() + 2, player:getYPos(), player:getZPos())
            minion:updateEnmity(player)
            minion:addListener('WEAPONSKILL_STATE_ENTER', 'TEST_MINION_READIES', function(_, skillId)
                moves[offset] = moves[offset] or { id = skillId, readiedAt = xi.test.world:getSteadyTime() }
            end)

            minion:addListener('WEAPONSKILL_USE', 'TEST_MINION_USES', function()
                moves[offset].usedAt = moves[offset].usedAt or xi.test.world:getSteadyTime()
            end)
        end

        waitTicks(5)
        love:setHP(math.ceil(love:getMaxHP() * 0.75))
        for _ = 1, 40 do
            if flowAt then
                break
            end

            waitTicks(1)
        end

        assert(flowAt, 'precondition: it never used Astral Flow')
        waitTicks(10)
        love:removeListener('TEST_LOVE_FLOWS')
        for offset, moveId in pairs({ [1] = xi.mobSkill.AERIAL_COLLISION, [10] = xi.mobSkill.MANTLE_PIERCE, [19] = xi.mobSkill.SINUATE_RUSH }) do
            local minion = player.entities:get(love:getID() + offset)
            minion:removeListener('TEST_MINION_READIES')
            minion:removeListener('TEST_MINION_USES')
            local move = moves[offset]
            assert(move and move.id == moveId, string.format('minion %d used move %d', offset, move and move.id or 0))
            assert(move.usedAt, string.format('minion %d never finished its move', offset))
            local wait = move.readiedAt - flowAt
            assert(wait > 1.1 and wait < 2.1, string.format('minion %d readied it after %.1f seconds', offset, wait))
            assert(move.usedAt - move.readiedAt < 0.7, string.format('minion %d readied it for %.1f seconds', offset, move.usedAt - move.readiedAt))
        end
    end)

    it('counts only the minions that were killed', function()
        for _, offset in ipairs({ 10, 11, 19, 20 }) do
            SpawnMob(love:getID() + offset)
        end

        player.entities:get(love:getID() + 10):setHP(0)
        player.entities:get(love:getID() + 19):setHP(0)
        DespawnMob(love:getID() + 11)
        DespawnMob(love:getID() + 20)
        waitTicks(5)
        xi.test.world:skipTime(20)
        waitTicks(10)
        love.assert:hasLocalVar('JoL_Qn_xzomit_Killed', 1)
        love.assert:hasLocalVar('JoL_Qn_hpemde_Killed', 1)
    end)
end)
