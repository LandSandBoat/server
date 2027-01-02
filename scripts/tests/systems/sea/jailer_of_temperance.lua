describe('Jailer of Temperance', function()
    ---@type CClientEntityPair
    local player
    local temperance
    local moves
    local percentRoll
    local rollsLow

    local function waitTicks(count)
        for _ = 1, count do
            xi.test.world:tick()
        end
    end

    -- Runs until this many moves were used.
    local function waitForMoves(count)
        for _ = 1, 150 do
            if #moves >= count then
                break
            end

            waitTicks(1)
        end

        assert(#moves >= count, string.format('used %d moves, expected %d', #moves, count))
    end

    local function expectMove(index, moveId, secondsAfterLast)
        assert(moves[index].id == moveId, string.format('move %d was %d', index, moves[index].id))
        local gap = moves[index].usedAt - moves[index - 1].usedAt
        assert(math.abs(gap - secondsAfterLast) < 0.5, string.format('waited %.1f seconds before move %d', gap, index))
    end

    local function pop(form)
        SpawnMob(temperance:getID())
        temperance:setAnimationSub(form)
        temperance:updateEnmity(player)
        waitTicks(6)
        temperance:setTP(0)
        moves = {}
    end

    before_each(function()
        player = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 75 })
        player:gotoZone(xi.zone.GRAND_PALACE_OF_HUXZOI, { x = -262.373, y = -0.500, z = 49.059 })
        player:setUnkillable(true)

        -- Makes skipTime() move it too.
        local clockOffset = GetSystemTime() - xi.test.world:getSteadyTime()
        stub('GetSystemTime', function()
            return math.floor(clockOffset + xi.test.world:getSteadyTime())
        end)

        percentRoll = 1
        rollsLow    = false
        stub('math.randomInt', function(low, high)
            if high == 100 then
                return percentRoll
            end

            return rollsLow and low or high
        end)

        temperance = player.entities:get(zones[xi.zone.GRAND_PALACE_OF_HUXZOI].mob.JAILER_OF_TEMPERANCE)
        temperance:addListener('WEAPONSKILL_USE', 'TEST_TEMPERANCE_MOVES', function(_, _, skill)
            table.insert(moves, { id = skill:getID(), usedAt = xi.test.world:getSteadyTime() })
        end)
    end)

    after_each(function()
        temperance:removeListener('TEST_TEMPERANCE_MOVES')
        DespawnMob(temperance:getID())
        waitTicks(15)
    end)

    it('usually charges, and then fires Optic Induration twice', function()
        pop(1)
        percentRoll = 80
        temperance:setTP(3000)
        waitForMoves(3)
        assert(moves[1].id == xi.mobSkill.OPTIC_INDURATION_CHARGE, string.format('used move %d first', moves[1].id))
        expectMove(2, xi.mobSkill.OPTIC_INDURATION, 4.4)
        expectMove(3, xi.mobSkill.OPTIC_INDURATION, 3.2)

        waitTicks(20)
        assert(#moves == 3, string.format('used %d moves', #moves))

        percentRoll = 81
        temperance:setTP(3000)
        waitForMoves(4)
        assert(moves[4].id == xi.mobSkill.REACTOR_COOL, string.format('used move %d without a charge', moves[4].id))
    end)

    it('takes 3.2 seconds to change form, and does not charge meanwhile', function()
        pop(1)
        temperance:setTP(3000)
        temperance:setLocalVar('changeTime', 0)
        local startedAt = xi.test.world:getSteadyTime()
        for _ = 1, 20 do
            if temperance:getAnimationSub() == 3 then
                break
            end

            waitTicks(1)
        end

        local seconds = xi.test.world:getSteadyTime() - startedAt
        assert(seconds >= 3.2 and seconds < 4.3, string.format('changed form after %.1f seconds', seconds))
        waitForMoves(1)
        assert(moves[1].id == xi.mobSkill.REACTOR_COOL, string.format('used move %d first', moves[1].id))
    end)

    it('uses its first Meikyo Shisui from 55 to 65 percent HP', function()
        for _, row in ipairs({ { hpp = 65, rollsLow = false }, { hpp = 55, rollsLow = true } }) do
            rollsLow = row.rollsLow
            pop(2)
            xi.test.world:skipTime(5) -- It waits two seconds after the pull.

            temperance:setHP(math.ceil(temperance:getMaxHP() * (row.hpp + 1) / 100))
            waitTicks(10)
            temperance.assert.no:hasEffect(xi.effect.MEIKYO_SHISUI)
            temperance:setHP(math.ceil(temperance:getMaxHP() * row.hpp / 100))
            waitTicks(10)
            temperance.assert:hasEffect(xi.effect.MEIKYO_SHISUI)

            DespawnMob(temperance:getID())
            waitTicks(15)
        end
    end)

    local meikyoForms =
    {
        { name = 'plain', form = 1, move = xi.mobSkill.OPTIC_INDURATION, seconds = 3.3 },
        { name = 'pole',  form = 2, move = xi.mobSkill.DECAYED_FILAMENT, seconds = 7.7 },
        { name = 'ring',  form = 3, move = xi.mobSkill.REACTOR_OVERLOAD, seconds = 6.5 },
    }

    for _, row in ipairs(meikyoForms) do
        it(string.format('uses six moves %.1f seconds apart during Meikyo Shisui in its %s form', row.seconds, row.name), function()
            pop(row.form)
            temperance:useMobAbility(xi.mobSkill.MEIKYO_SHISUI_1)
            waitForMoves(7)
            expectMove(2, row.move, 0.8)
            for index = 3, 7 do
                expectMove(index, row.move, row.seconds)
            end

            -- It can change form again once the sixth move is over.
            waitTicks(25)
            temperance.assert.no:hasEffect(xi.effect.MEIKYO_SHISUI)
        end)
    end
end)
