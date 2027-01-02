local mobMoves = require('scripts.tests.helpers.mob_moves')

describe('Jailer of Hope', function()
    ---@type CClientEntityPair
    local player
    local hope
    local moves

    local function waitTicks(count)
        for _ = 1, count do
            xi.test.world:tick()
        end
    end

    local function pop()
        SpawnMob(hope:getID())
        player.entities:moveTo(hope)
        waitTicks(10)
        hope:updateEnmity(player)
        waitTicks(6)
        hope:setTP(0)
        moves = {}
    end

    -- Moves used in this many ticks, with enough TP all the time.
    local function countMoves(ticks)
        moves = {}
        for _ = 1, ticks do
            hope:setTP(3000)
            waitTicks(1)
        end

        return #moves
    end

    before_each(function()
        player = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 75 })
        player:gotoZone(xi.zone.ALTAIEU)
        player:setUnkillable(true)

        -- Makes skipTime() move it too.
        local clockOffset = GetSystemTime() - xi.test.world:getSteadyTime()
        stub('GetSystemTime', function()
            return math.floor(clockOffset + xi.test.world:getSteadyTime())
        end)

        hope = player.entities:get(zones[xi.zone.ALTAIEU].mob.JAILER_OF_HOPE)
        hope:addListener('WEAPONSKILL_USE', 'TEST_HOPE_MOVES', function(_, target, skill)
            -- Runs for every target hit.
            local targets = skill:getTargets()
            if
                skill:getID() ~= xi.mobSkill.MIGHTY_STRIKES_1 and
                target:getID() == targets[1]:getID()
            then
                table.insert(moves, { id = skill:getID(), usedAt = xi.test.world:getSteadyTime(), targets = #targets })
            end
        end)

        pop()
    end)

    after_each(function()
        hope:removeListener('TEST_HOPE_MOVES')
        hope:removeListener('TEST_HOPE_EFFECTS')
        hope:setMobAbilityEnabled(true)
        DespawnMob(hope:getID())
        waitTicks(15)
    end)

    local repeatedMoves =
    {
        { name = 'Aerial Collision', move = xi.mobSkill.AERIAL_COLLISION, seconds = 4.8, targets = 2 },
        { name = 'Spine Lash',       move = xi.mobSkill.SPINE_LASH,       seconds = 6.0, targets = 1 },
    }

    for _, row in ipairs(repeatedMoves) do
        it(string.format('uses %s twice in a row, %.1f seconds apart, however many it hits', row.name, row.seconds), function()
            local other = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 75 })
            other:gotoZone(xi.zone.ALTAIEU, player:getPos())
            other:setUnkillable(true)
            player.actions:inviteToParty(other)
            other.actions:acceptPartyInvite()

            for _ = 1, 3 do
                -- Both stand in front of it again, since it knocks them back.
                player.actions:move(hope:getXPos() + 2, hope:getYPos(), hope:getZPos())
                other.actions:move(hope:getXPos() + 4, hope:getYPos(), hope:getZPos())
                waitTicks(3)
                moves = {}
                hope:useMobAbility(row.move)
                -- It always has the TP for another move, which has to wait its turn.
                for _ = 1, 45 do
                    hope:setTP(#moves < 2 and 3000 or 0)
                    waitTicks(1)
                end

                assert(#moves == 2, string.format('used %d moves', #moves))
                assert(moves[1].id == row.move, string.format('used move %d first', moves[1].id))
                assert(moves[1].targets == row.targets, string.format('precondition: it hit %d', moves[1].targets))
                assert(moves[2].id == row.move, string.format('used move %d second', moves[2].id))
                local gap = moves[2].usedAt - moves[1].usedAt
                assert(math.abs(gap - row.seconds) < 0.35, string.format('waited %.1f seconds', gap))
            end
        end)
    end

    it('uses Mighty Strikes once, below half of its HP', function()
        local uses = 0
        hope:setMobAbilityEnabled(false)
        hope:addListener('EFFECT_GAIN', 'TEST_HOPE_EFFECTS', function(_, effect)
            if effect:getEffectType() == xi.effect.MIGHTY_STRIKES then
                uses = uses + 1
            end
        end)

        for _, row in ipairs({ { 51, 0 }, { 25, 1 }, { 25, 1 }, { 5, 1 } }) do
            xi.test.world:skipTime(100)
            hope:setHP(math.ceil(hope:getMaxHP() * row[1] / 100))
            waitTicks(10)
            assert(uses == row[2], string.format('used it %d times at %d percent', uses, row[1]))
        end
    end)

    it('uses no moves during Mighty Strikes, and forgets one it was about to repeat', function()
        hope:setLocalVar('repeatMove', xi.mobSkill.AERIAL_COLLISION)
        hope:useMobAbility(xi.mobSkill.AERIAL_COLLISION, nil, 0)
        hope:addStatusEffect(xi.effect.MIGHTY_STRIKES, { power = 1, duration = 45, origin = hope })
        local used = countMoves(60)
        assert(used == 0, string.format('used %d moves', used))

        xi.test.world:skipTime(45)
        waitTicks(3)
        hope.assert.no:hasEffect(xi.effect.MIGHTY_STRIKES)
        assert(countMoves(60) > 0, 'used no moves after it')
    end)

    it('still uses the second one when its target was out of reach for it', function()
        hope:setMobMod(xi.mobMod.NO_MOVE, 1)
        hope:useMobAbility(xi.mobSkill.AERIAL_COLLISION)
        for _ = 1, 30 do
            if #moves == 1 then
                break
            end

            hope:setTP(0)
            waitTicks(1)
        end

        local x = hope:getXPos()
        player.actions:move(x + 20, hope:getYPos(), hope:getZPos())
        for _ = 1, 20 do
            hope:setTP(0)
            waitTicks(1)
        end

        assert(#moves == 1, string.format('used %d moves on a distant target', #moves))
        player.actions:move(x + 2, hope:getYPos(), hope:getZPos())
        for _ = 1, 20 do
            hope:setTP(0)
            waitTicks(1)
        end

        hope:setMobMod(xi.mobMod.NO_MOVE, 0)
        assert(#moves == 2, string.format('used %d moves once it came back', #moves))
    end)

    it('forgets one it was about to repeat when a new fight starts', function()
        hope:setLocalVar('repeatMove', xi.mobSkill.AERIAL_COLLISION)
        hope:disengage()
        waitTicks(3)
        hope:updateEnmity(player)
        moves = {}
        for _ = 1, 30 do
            hope:setTP(0)
            waitTicks(1)
        end

        assert(#moves == 0, string.format('used %d moves without TP', #moves))
        assert(countMoves(60) > 0, 'used no moves with TP')
    end)

    it('uses moves again after an earlier one vanished during Mighty Strikes', function()
        hope:addStatusEffect(xi.effect.MIGHTY_STRIKES, { power = 1, duration = 45, origin = hope })
        waitTicks(2)
        DespawnMob(hope:getID())
        waitTicks(15)
        hope.assert.no:isSpawned()

        pop()
        assert(countMoves(60) > 0, 'used no moves')
    end)

    it('readies Aerial Collision for two seconds', function()
        local seconds = mobMoves.getReadySeconds(hope, xi.mobSkill.AERIAL_COLLISION)
        assert(seconds >= 2 and seconds < 2.6, string.format('readied it for %.1f seconds', seconds))
    end)
end)
