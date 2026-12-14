-----------------------------------
-- Mob ranged attacks and casts respect line of sight
--
-- A mob that cannot see its target holds its ranged special and offensive
-- casts and walks to it instead. A mob that cannot move at all (rooted,
-- worm types, Bind) acts without the sight check.
-----------------------------------

describe('Mob ranged attack line of sight', function()
    ---@type CClientEntityPair
    local player

    ---@type CTestEntity
    local mob

    local rangedAttacks

    -- Two small rooms off the eastern corridor. A solid wall separates them.
    local blockedMobPos    = { x = 129.0, y = 0.0, z = -30.0 }
    local blockedPlayerPos = { x = 129.0, y = 0.0, z = -12.0 }

    -- An open stretch of the same corridor. The pair can see each other.
    local clearMobPos    = { x = 180.0, y = 0.0, z = -20.0 }
    local clearPlayerPos = { x = 188.0, y = 0.0, z = -20.0 }

    before_each(function()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.TEMPLE_OF_UGGALEPIH, level = 75 })
        mob    = player.entities:get('Tonberry_Cutter')

        mob:respawn()
        mob:clearPath()

        -- Disable ninjutsu so casts do not take the ticks the special skill needs.
        mob:setMagicCastingEnabled(false)

        rangedAttacks = 0
        mob:addListener('WEAPONSKILL_STATE_ENTER', 'TEST_RANGED_LOS', function(_, skillId)
            if skillId == xi.mobSkill.RANGED_ATTACK_1 then
                rangedAttacks = rangedAttacks + 1
            end
        end)
    end)

    after_each(function()
        mob:removeListener('TEST_RANGED_LOS')
        mob:setMagicCastingEnabled(true)
        mob:setMobMod(xi.mobMod.NO_MOVE, 0)
        mob:respawn()
    end)

    -- Keep the whole engagement under the 25 second deaggro window.
    local function engage()
        mob:addEnmity(player, 100, 100)
        mob:engage(player:getTargID())

        -- The special skill cooldown starts on spawn, so skip past it before ticking.
        xi.test.world:skipTime(13)
    end

    it('does not fire through a wall and closes in instead', function()
        mob:setPos(blockedMobPos.x, blockedMobPos.y, blockedMobPos.z)
        player:setPos(blockedPlayerPos.x, blockedPlayerPos.y, blockedPlayerPos.z)

        assert(mob:checkDistance(player) < 20, 'setup: the pair must be inside standback range')
        assert(not mob:canSee(player), 'setup: the wall must block sight between the pair')
        assert(mob:getHPP() > 70, 'setup: the mob must be above its HP standback threshold')

        engage()
        for _ = 1, 4 do
            -- The chase may round the wall; only blocked ticks must hold fire.
            if mob:canSee(player) then
                break
            end

            xi.test.world:tickEntity(mob)
            assert(rangedAttacks == 0, 'mob should not use its ranged attack while a wall blocks sight')
            xi.test.world:skipTime(2)
        end

        assert(mob:isEngaged(), 'setup: the mob must still be engaged after the hold-fire window')
        assert(mob:isFollowingPath() or mob:canSee(player), 'mob should path toward a target it cannot see')
    end)

    it('still fires its ranged attack with clear sight', function()
        mob:setPos(clearMobPos.x, clearMobPos.y, clearMobPos.z)
        player:setPos(clearPlayerPos.x, clearPlayerPos.y, clearPlayerPos.z)

        assert(mob:checkDistance(player) < 20, 'setup: the pair must be inside standback range')
        assert(mob:canSee(player), 'setup: the pair must have clear sight of each other')

        engage()
        for _ = 1, 4 do
            xi.test.world:tickEntity(mob)
            xi.test.world:skipTime(2)
        end

        assert(rangedAttacks > 0, 'mob should use its ranged attack on a target in plain view')
    end)

    it('fires through the wall when it cannot move', function()
        mob:setPos(blockedMobPos.x, blockedMobPos.y, blockedMobPos.z)
        player:setPos(blockedPlayerPos.x, blockedPlayerPos.y, blockedPlayerPos.z)

        assert(not mob:canSee(player), 'setup: the wall must block sight between the pair')

        mob:setMobMod(xi.mobMod.NO_MOVE, 1)
        engage()
        for _ = 1, 4 do
            xi.test.world:tickEntity(mob)
            xi.test.world:skipTime(2)
        end

        assert(rangedAttacks > 0, 'a mob that cannot move should fire without sight instead of idling')
    end)

    it('fires through the wall while bound', function()
        mob:setPos(blockedMobPos.x, blockedMobPos.y, blockedMobPos.z)
        player:setPos(blockedPlayerPos.x, blockedPlayerPos.y, blockedPlayerPos.z)

        assert(not mob:canSee(player), 'setup: the wall must block sight between the pair')

        mob:addStatusEffect(xi.effect.BIND, { duration = 300, origin = mob })
        assert(mob:hasStatusEffect(xi.effect.BIND), 'setup: the mob must be bound')

        engage()
        for _ = 1, 4 do
            xi.test.world:tickEntity(mob)
            xi.test.world:skipTime(2)
        end

        assert(rangedAttacks > 0, 'a bound mob should fire without sight instead of idling')
    end)
end)

describe('Mob cast line of sight', function()
    -- CLuaBaseEntity::getCurrentAction() value, as in combat/interrupt.lua
    local actionMagicCasting = 30

    ---@type CClientEntityPair
    local player

    ---@type CTestEntity
    local mob

    local castsOnPlayer

    local blockedMobPos    = { x = 129.0, y = 0.0, z = -30.0 }
    local blockedPlayerPos = { x = 129.0, y = 0.0, z = -12.0 }

    local clearMobPos    = { x = 180.0, y = 0.0, z = -20.0 }
    local clearPlayerPos = { x = 188.0, y = 0.0, z = -20.0 }

    before_each(function()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.TEMPLE_OF_UGGALEPIH, level = 75 })
        mob    = player.entities:get('Tonberry_Maledictor')

        mob:respawn()
        mob:clearPath()

        -- Self casts such as Blaze Spikes are exempt, so only count casts aimed at the player.
        castsOnPlayer = 0
        mob:addListener('MAGIC_START', 'TEST_CAST_LOS', function(_, castTarget)
            if castTarget:getID() == player:getID() then
                castsOnPlayer = castsOnPlayer + 1
            end
        end)
    end)

    after_each(function()
        mob:removeListener('TEST_CAST_LOS')
        mob:respawn()
    end)

    local function engage()
        mob:addEnmity(player, 100, 100)
        mob:engage(player:getTargID())

        -- The spawn magic cooldown is 1.5 seconds; skip past it before ticking.
        xi.test.world:skipTime(4)
    end

    it('does not start a cast on a player behind a wall and closes in instead', function()
        mob:setPos(blockedMobPos.x, blockedMobPos.y, blockedMobPos.z)
        player:setPos(blockedPlayerPos.x, blockedPlayerPos.y, blockedPlayerPos.z)

        assert(not mob:canSee(player), 'setup: the wall must block sight between the pair')
        assert(mob:getHPP() > 70, 'setup: the mob must be above its HP standback threshold')

        engage()
        for _ = 1, 6 do
            -- The chase may round the wall; only blocked ticks must hold the cast.
            if mob:canSee(player) then
                break
            end

            xi.test.world:tickEntity(mob)
            assert(castsOnPlayer == 0, 'mob should not start a cast on a player a wall blocks from sight')
            xi.test.world:skipTime(2)
        end

        assert(mob:isEngaged(), 'setup: the mob must still be engaged after the hold-cast window')
        -- A self cast such as Blaze Spikes may hold the mob in place for a tick or two.
        local stillBusy = mob:getCurrentAction() == actionMagicCasting
        assert(mob:isFollowingPath() or mob:canSee(player) or stillBusy, 'mob should path toward a target it cannot see')
    end)

    it('still casts on a player in plain view', function()
        mob:setPos(clearMobPos.x, clearMobPos.y, clearMobPos.z)
        player:setPos(clearPlayerPos.x, clearPlayerPos.y, clearPlayerPos.z)

        assert(mob:canSee(player), 'setup: the pair must have clear sight of each other')

        engage()
        for _ = 1, 6 do
            if castsOnPlayer > 0 then
                break
            end

            xi.test.world:tickEntity(mob)
            xi.test.world:skipTime(2)
        end

        assert(castsOnPlayer > 0, 'mob should cast on a target in plain view')
    end)

    it('casts through the wall while bound', function()
        mob:setPos(blockedMobPos.x, blockedMobPos.y, blockedMobPos.z)
        player:setPos(blockedPlayerPos.x, blockedPlayerPos.y, blockedPlayerPos.z)

        assert(not mob:canSee(player), 'setup: the wall must block sight between the pair')

        mob:addStatusEffect(xi.effect.BIND, { duration = 300, origin = mob })
        assert(mob:hasStatusEffect(xi.effect.BIND), 'setup: the mob must be bound')

        engage()
        for _ = 1, 6 do
            if castsOnPlayer > 0 then
                break
            end

            xi.test.world:tickEntity(mob)
            xi.test.world:skipTime(2)
        end

        assert(castsOnPlayer > 0, 'a bound mob should cast without sight instead of idling')
    end)
end)
