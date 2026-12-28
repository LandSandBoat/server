-----------------------------------
-- An aggressive mob leaves a player alone when it is too far under their level.
-- The highest level its spawn can reach sets the gap, from 6 levels for 1-10 to 11 for 51-60.
-- A mob whose spawn can reach level 61 aggros whatever the gap.
-----------------------------------

describe('Aggro by level', function()
    ---@type CClientEntityPair
    local player
    ---@type CTestEntity
    local mob

    -- A sight-aggro Volcanic_Bomb, past its post-spawn neutral window, with a player walked up in front of it.
    local function bombAt(playerLevel, minLevel, maxLevel, mobLevel)
        player = xi.test.world:spawnPlayer({ zone = xi.zone.IFRITS_CAULDRON, level = playerLevel })

        mob = player.entities:get('Volcanic_Bomb')
        mob:setLevelRange(minLevel, maxLevel)
        mob:respawn()
        mob:setMobLevel(mobLevel)

        mob:setAggressive(true)
        mob:setMobMod(xi.mobMod.DETECTION, xi.detects.SIGHT)
        mob:setMobMod(xi.mobMod.SIGHT_RANGE, 20)
        mob:setMobMod(xi.mobMod.ROAM_COOL, 3600)
        mob:setPos(-97.6, 19.7, -14.2)
        mob:clearPath()

        for _ = 1, 10 do
            xi.test.world:skipTime(5)
            xi.test.world:tickEntity(mob)
        end

        mob:lookAt(mob:getXPos() + 100.0, mob:getYPos(), mob:getZPos())
        player.actions:move(mob:getXPos() + 30.0, mob:getYPos(), mob:getZPos())
        player.actions:move(mob:getXPos() + 3.0, mob:getYPos(), mob:getZPos())
    end

    after_each(function()
        -- The bomb's spawn range in the zone data.
        mob:setLevelRange(71, 75)
        mob:respawn()
    end)

    -- The top spawn level in each row is the last one that leaves the player alone.
    for _, row in ipairs(
    {
        { player = 17, mob = 10, top = 10 },
        { player = 28, mob = 20, top = 20 },
        { player = 39, mob = 30, top = 30 },
        { player = 50, mob = 40, top = 40 },
        { player = 60, mob = 49, top = 50 },
    }) do
        it(string.format('aggros a level %d from level %d only when its spawn can go past level %d', row.player, row.mob, row.top), function()
            bombAt(row.player, row.mob, row.top, row.mob)
            assert(not mob:isEngaged(), 'should leave the player alone when its spawn stops there')

            mob:setLevelRange(row.mob, row.top + 1)
            player.actions:move(mob:getXPos() + 3.0, mob:getYPos(), mob:getZPos())
            assert(mob:isEngaged(), 'should aggro when its spawn can go one level higher')
        end)
    end

    it('leaves a level 51 alone when it is more than 10 levels under', function()
        bombAt(51, 40, 42, 40)
        assert(not mob:isEngaged(), 'a level 40 should leave a level 51 alone')

        mob:setMobLevel(41)
        player.actions:move(mob:getXPos() + 3.0, mob:getYPos(), mob:getZPos())
        assert(mob:isEngaged(), 'a level 41 should aggro a level 51')
    end)

    it('leaves a level 71 alone when it is more than 11 levels under', function()
        bombAt(71, 59, 60, 59)
        assert(not mob:isEngaged(), 'a level 59 should leave a level 71 alone')

        mob:setMobLevel(60)
        player.actions:move(mob:getXPos() + 3.0, mob:getYPos(), mob:getZPos())
        assert(mob:isEngaged(), 'a level 60 should aggro a level 71')
    end)

    it('aggros a level 99 at level 59 when its spawn can reach level 61', function()
        bombAt(99, 59, 60, 59)
        assert(not mob:isEngaged(), 'a level 59 that can only spawn up to 60 should leave a level 99 alone')

        mob:setLevelRange(59, 61)
        player.actions:move(mob:getXPos() + 3.0, mob:getYPos(), mob:getZPos())
        assert(mob:isEngaged(), 'a level 59 that can spawn at 61 should aggro a level 99')
    end)

    it('aggros a resting player whatever the level gap', function()
        bombAt(99, 40, 40, 40)
        assert(not mob:isEngaged(), 'a level 40 should leave a standing level 99 alone')

        player:setAnimation(xi.animation.HEALING)
        player.actions:move(mob:getXPos() + 3.0, mob:getYPos(), mob:getZPos())
        assert(mob:isEngaged(), 'a level 40 should aggro a resting level 99')
    end)

    it('aggros whatever the level gap with ALWAYS_AGGRO', function()
        bombAt(99, 40, 40, 40)
        assert(not mob:isEngaged(), 'a level 40 should leave a level 99 alone')

        mob:setMobMod(xi.mobMod.ALWAYS_AGGRO, 1)
        player.actions:move(mob:getXPos() + 3.0, mob:getYPos(), mob:getZPos())
        assert(mob:isEngaged(), 'a level 40 with ALWAYS_AGGRO should aggro a level 99')
    end)
end)
