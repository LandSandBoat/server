-----------------------------------
-- Assault: Lamia No.13
-- Lamia spawns with three adds she has charmed.
-- Dispel or her death frees an add, and Belly Dance charms a free add again.
-----------------------------------
local ID                  = zones[xi.zone.ILRUSI_ATOLL]
local randomInt           = math.randomInt
local mobStatusEffectMove = xi.mobskills.mobStatusEffectMove

describe('Lamia No.13', function()
    local player
    local lamia
    local volunteer
    local wizard
    local trooper

    -- One skipTime is a single world tick, so time moves in logic ticks instead.
    local function runFor(seconds)
        local endAt = xi.test.world:getSteadyTime() + seconds
        while xi.test.world:getSteadyTime() < endAt do
            xi.test.world:tick()
        end
    end

    local function runUntil(seconds, check)
        local endAt = xi.test.world:getSteadyTime() + seconds
        while xi.test.world:getSteadyTime() < endAt do
            xi.test.world:tick()
            if check() then
                return true
            end
        end

        return false
    end

    -- A cast under way holds the add longer, so this allows for one.
    local function free(add)
        add:delStatusEffect(xi.effect.CHARM_II)
        assert(runUntil(20, function()
            return add:getAllegiance() == xi.allegiance.PLAYER
        end), string.format('%s never changed sides', add:getName()))
    end

    -- Runs the clock and returns how far each mob walked. Fails at the first step on water.
    -- Water counts at the feet and a yalm higher, so a bridge over water does not count.
    local function walkFor(seconds, mobs)
        local walked = {}
        local last   = {}
        for index, mob in ipairs(mobs) do
            walked[index] = 0
            last[index]   = mob:getPos()
        end

        runUntil(seconds, function()
            for index, mob in ipairs(mobs) do
                local zone  = assert(mob:getZone())
                local pos   = mob:getPos()
                local here  = zone:getTerrainType(pos)
                local above = zone:getTerrainType({ x = pos.x, y = pos.y - 1, z = pos.z })
                local wet   = (here == xi.terrain.SHALLOW_WATER or here == xi.terrain.DEEP_WATER) and
                    (above == xi.terrain.SHALLOW_WATER or above == xi.terrain.DEEP_WATER)

                assert(not wet, string.format('%s stepped on water at %.1f %.1f %.1f', mob:getName(), pos.x, pos.y, pos.z))
                walked[index] = walked[index] + math.sqrt((pos.x - last[index].x) ^ 2 + (pos.z - last[index].z) ^ 2)
                last[index]   = pos
            end

            return false
        end)

        return walked
    end

    local function hasEnmityOn(mob, target)
        for _, entry in pairs(mob:getEnmityList()) do
            if entry.entity:getID() == target:getID() then
                return true
            end
        end

        return false
    end

    -- A Stun from a freed add would cut Belly Dance off.
    local function quietAdds()
        for _, add in ipairs({ volunteer, wizard, trooper }) do
            xi.combat.behavior.disableAllActions(add)
            add:addStatusEffect(xi.effect.SILENCE, { duration = 600, origin = add })
        end
    end

    -- Every percent roll comes out as the given value.
    local function fixRolls(value)
        stub('math.randomInt', function(low, high)
            if low == 1 and high == 100 then
                return value
            end

            return randomInt(low, high)
        end)
    end

    before_each(function()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.AHT_URHGAN_WHITEGATE, job = xi.job.WAR, level = 75 })
        player:createInstance(xi.assault.instance.LAMIA_NO_13)

        -- The instance is made on the next time tick, and the player is sent in on the tick after.
        xi.test.world:tick(xi.tick.TIME)
        xi.test.world:tick()

        local instance = player:getInstance()
        assert(instance and player:getZoneID() == xi.zone.ILRUSI_ATOLL, 'player is not in the Lamia No.13 instance')

        -- Zoning clears this, so it is set inside.
        player:setUnkillable(true)

        local mobs = {}
        for mobID = ID.mob.LAMIA_NO13, ID.mob.LAMIA_NO13 + 3 do
            local mob = GetMobByID(mobID, instance)
            assert(mob, string.format('mob %d is not in the instance', mobID))
            table.insert(mobs, player.entities:get(mob))
        end

        lamia     = mobs[1]
        volunteer = mobs[2]
        wizard    = mobs[3]
        trooper   = mobs[4]

        -- She stays where a test puts her and uses no TP move of her own unless a test forces one.
        lamia:setMobMod(xi.mobMod.NO_MOVE, 1)
        lamia:setMod(xi.mod.REGAIN, 0)
        lamia:setTP(0)
    end)

    it('spawns Lamia with three charmed adds on her side', function()
        lamia.assert:isAlive()

        for _, add in ipairs({ volunteer, wizard, trooper }) do
            add.assert:isAlive()
            assert(add:hasStatusEffect(xi.effect.CHARM_II), string.format('%s spawned without the charm', add:getName()))
            assert(add:getAllegiance() == xi.allegiance.MOB, string.format('%s spawned off her side', add:getName()))
            assert(not add:hasStatusEffect(xi.effect.STUN), string.format('%s was held at spawn as if its charm changed', add:getName()))
        end
    end)

    it('pulls Lamia and her other adds into a fight one of her adds starts', function()
        for _, mob in ipairs({ lamia, volunteer, wizard, trooper }) do
            assert(not mob:isEngaged(), string.format('%s was already fighting', mob:getName()))
        end

        volunteer:setMobMod(xi.mobMod.NO_MOVE, 1)
        volunteer:updateEnmity(player)
        runFor(2)

        for _, mob in ipairs({ lamia, wizard, trooper }) do
            assert(mob:isEngaged(), string.format('%s did not join the fight', mob:getName()))
        end
    end)

    it('lets a charmed add finish its spells', function()
        local landed = 0
        wizard:addListener('MAGIC_USE', 'TEST_MAGIC_USE', function()
            landed = landed + 1
        end)

        player:setPos(wizard:getXPos() + 5, wizard:getYPos(), wizard:getZPos())
        wizard:castSpell(xi.magic.spell.STONE_IV, player)

        assert(runUntil(15, function()
            return landed > 0
        end), 'the charmed Wizard never finished its spell')
    end)

    it('holds a freed add still and changes its side 5 seconds later', function()
        volunteer:delStatusEffect(xi.effect.CHARM_II)
        volunteer:addEnmity(player, 1, 1)
        runFor(4)

        assert(volunteer:hasStatusEffect(xi.effect.STUN), 'the freed add is not held')
        assert(not volunteer:isEngaged(), 'the freed add went back into a fight before it changed sides')
        assert(volunteer:getAllegiance() == xi.allegiance.MOB, 'the freed add changed sides before 5 seconds')

        runFor(2)

        assert(volunteer:getAllegiance() == xi.allegiance.PLAYER, 'the freed add did not change sides')
        assert(not volunteer:hasStatusEffect(xi.effect.STUN), 'the freed add is still held')
    end)

    it('turns a freed add on Lamia first, and on her charmed adds', function()
        -- 19 just misses the 18% chance to go for a charmed add first.
        fixRolls(19)
        free(volunteer)
        runFor(1)

        local target = volunteer:getTarget()
        assert(target and target:getID() == lamia:getID(), 'the freed add did not go for Lamia first')
        assert(hasEnmityOn(volunteer, wizard), 'the freed add has no enmity on the charmed Wizard')
        assert(hasEnmityOn(volunteer, trooper), 'the freed add has no enmity on the charmed Trooper')
    end)

    it('can turn a freed add on a charmed add first', function()
        -- 18 is the top of the 18% chance.
        fixRolls(18)
        free(volunteer)
        runFor(1)

        local target = volunteer:getTarget()
        assert(target and target:hasStatusEffect(xi.effect.CHARM_II), 'the freed add did not go for a charmed add first')
        assert(hasEnmityOn(volunteer, lamia), 'the freed add has no enmity on Lamia')
    end)

    it('clears the claim and the enmity on the player who dispels an add', function()
        player:changeJob(xi.job.RDM)
        player:setLevel(75)
        player:addSpell(xi.magic.spell.DISPEL, { silentLog = true })
        player:setMod(xi.mod.MACC, 1000)
        player:setPos(volunteer:getXPos() + 5, volunteer:getYPos(), volunteer:getZPos())

        -- Nothing interrupts the casts, though Dispel can still be resisted.
        xi.combat.behavior.disableAllActions(lamia)
        quietAdds()

        for _ = 1, 5 do
            player:resetRecasts()
            player.actions:useSpell(volunteer, xi.magic.spell.DISPEL)
            if
                runUntil(6, function()
                    return not volunteer:hasStatusEffect(xi.effect.CHARM_II)
                end)
            then
                break
            end
        end

        -- The Dispel's enmity and claim land after the charm is gone, and the add still holds them until it changes sides.
        assert(player:hasClaim(volunteer), 'the Dispel did not claim the add')
        assert(hasEnmityOn(volunteer, player), 'the Dispel gave the add no enmity on the player')
        assert(lamia:isEngaged(), 'the Dispel did not pull Lamia')

        assert(runUntil(10, function()
            return volunteer:getAllegiance() == xi.allegiance.PLAYER
        end), 'the dispelled add never changed sides')

        assert(not player:hasClaim(volunteer), 'the player still has the claim')
        assert(not hasEnmityOn(volunteer, player), 'the add still has enmity on the player')
        assert(hasEnmityOn(volunteer, lamia), 'the add has no enmity on Lamia')
    end)

    it('keeps a freed add without a target from following Lamia', function()
        free(volunteer)
        for _, mob in ipairs({ lamia, wizard, trooper }) do
            mob:clearEnmityForEntity(volunteer)
        end

        volunteer:disengage()
        runFor(5)

        assert(wizard:hasFollowTarget(), 'the charmed Wizard does not follow Lamia')
        assert(not volunteer:hasFollowTarget(), 'the freed add follows Lamia')
    end)

    it('lets a cast under way at a charm change finish and fail', function()
        local failed = false
        local landed = 0
        wizard:addListener('MAGIC_INTERRUPTED', 'TEST_MAGIC_INTERRUPTED', function()
            failed = true
        end)

        wizard:addListener('MAGIC_USE', 'TEST_MAGIC_USE', function()
            landed = landed + 1
        end)

        player:setPos(wizard:getXPos() + 5, wizard:getYPos(), wizard:getZPos())
        wizard:castSpell(xi.magic.spell.STONE_IV, player)
        runFor(1)
        assert(wizard:getCurrentAction() == xi.action.category.MAGIC_CASTING, 'the Wizard is not casting')

        wizard:delStatusEffect(xi.effect.CHARM_II)
        runFor(1)
        assert(wizard:getCurrentAction() == xi.action.category.MAGIC_CASTING, 'the charm change cut the cast short')

        assert(runUntil(15, function()
            return failed
        end), 'the cast never failed')

        assert(landed == 0, 'the cast landed')

        -- The add changes sides 7 seconds after the failed cast.
        runFor(5)
        assert(wizard:getAllegiance() == xi.allegiance.MOB, 'the Wizard changed sides too soon after its failed cast')

        runFor(3)
        assert(wizard:getAllegiance() == xi.allegiance.PLAYER, 'the Wizard did not change sides')
    end)

    it('charms the free adds and no player when Belly Dance is aimed at a free add', function()
        quietAdds()

        -- Only the charm Belly Dance tries on a player is caught here. Every other effect goes through as normal.
        local playersHit = 0
        stub('xi.mobskills.mobStatusEffectMove', function(mob, target, effect, ...)
            if effect ~= xi.effect.CHARM_II then
                return mobStatusEffectMove(mob, target, effect, ...)
            end

            playersHit = playersHit + 1
            return xi.msg.basic.SKILL_MISS
        end)

        free(volunteer)
        free(trooper)

        trooper:setPos(volunteer:getXPos() + 2, volunteer:getYPos(), volunteer:getZPos())
        player:setPos(volunteer:getXPos() - 2, volunteer:getYPos(), volunteer:getZPos())
        lamia:setPos(volunteer:getXPos() + 6, volunteer:getYPos(), volunteer:getZPos())

        -- She is fighting the player and has no enmity on either free add.
        lamia:updateEnmity(player)
        lamia:clearEnmityForEntity(volunteer)
        lamia:clearEnmityForEntity(trooper)
        local target = lamia:getTarget()
        assert(target and target:getID() == player:getID(), 'she is not fighting the player')

        lamia:useMobAbility(xi.mobSkill.BELLY_DANCE_1950, volunteer)
        assert(runUntil(15, function()
            return volunteer:hasStatusEffect(xi.effect.CHARM_II)
        end), 'Belly Dance missed the Volunteer it was aimed at')

        assert(trooper:hasStatusEffect(xi.effect.CHARM_II), 'Belly Dance missed the free Trooper beside it')
        assert(playersHit == 0, 'Belly Dance reached the player')
    end)

    it('charms the free adds within 15 yalms of Lamia, not those near her target', function()
        quietAdds()

        free(volunteer)
        free(wizard)
        free(trooper)

        for _, add in ipairs({ volunteer, wizard, trooper }) do
            add:setMobMod(xi.mobMod.NO_MOVE, 1)
        end

        -- The Trooper is 3 yalms from her and 15 from the Volunteer. The Wizard is 5 from the Volunteer and 17 from her.
        lamia:setPos(volunteer:getXPos() + 12, volunteer:getYPos(), volunteer:getZPos())
        trooper:setPos(lamia:getXPos() + 3, lamia:getYPos(), lamia:getZPos())
        wizard:setPos(volunteer:getXPos() - 5, volunteer:getYPos(), volunteer:getZPos())

        lamia:useMobAbility(xi.mobSkill.BELLY_DANCE_1950, volunteer)
        assert(runUntil(15, function()
            return volunteer:hasStatusEffect(xi.effect.CHARM_II)
        end), 'Belly Dance missed the Volunteer 12 yalms from her')

        assert(trooper:hasStatusEffect(xi.effect.CHARM_II), 'Belly Dance missed the Trooper beside her')
        assert(not wizard:hasStatusEffect(xi.effect.CHARM_II), 'Belly Dance reached the Wizard 17 yalms from her')
    end)

    it('leaves the free adds alone when Belly Dance is aimed at a player', function()
        quietAdds()

        -- Only the charm Belly Dance tries on a player is caught here. Every other effect goes through as normal.
        local playersHit = 0
        stub('xi.mobskills.mobStatusEffectMove', function(mob, target, effect, ...)
            if effect ~= xi.effect.CHARM_II then
                return mobStatusEffectMove(mob, target, effect, ...)
            end

            playersHit = playersHit + 1
            return xi.msg.basic.SKILL_MISS
        end)

        free(volunteer)

        player:setPos(volunteer:getXPos() + 2, volunteer:getYPos(), volunteer:getZPos())
        lamia:setPos(volunteer:getXPos() + 6, volunteer:getYPos(), volunteer:getZPos())

        -- An area aimed at a player only looks at the player's alliance and at her enmity list.
        lamia:addEnmity(volunteer, 1, 1)

        lamia:useMobAbility(xi.mobSkill.BELLY_DANCE_1950, player)
        assert(runUntil(15, function()
            return playersHit == 1
        end), 'Belly Dance did not reach the player it was aimed at')

        assert(not volunteer:hasStatusEffect(xi.effect.CHARM_II), 'Belly Dance charmed a free add beside the player')
    end)

    it('aims Belly Dance at her target when no free add is within its 15 yalm range', function()
        quietAdds()

        -- Every roll picks Belly Dance and aims it at a free add if one is in range.
        fixRolls(1)

        local playersHit = 0
        stub('xi.mobskills.mobStatusEffectMove', function(mob, target, effect, ...)
            if effect ~= xi.effect.CHARM_II then
                return mobStatusEffectMove(mob, target, effect, ...)
            end

            playersHit = playersHit + 1
            return xi.msg.basic.SKILL_MISS
        end)

        free(volunteer)
        volunteer:setMobMod(xi.mobMod.NO_MOVE, 1)
        volunteer:setPos(lamia:getXPos() - 20, lamia:getYPos(), lamia:getZPos())
        player:setPos(lamia:getXPos() + 5, lamia:getYPos(), lamia:getZPos())

        lamia:updateEnmity(player)
        lamia:setTP(3000)

        assert(runUntil(10, function()
            return playersHit == 1
        end), 'she never used Belly Dance on her target')

        assert(not volunteer:hasStatusEffect(xi.effect.CHARM_II), 'Belly Dance charmed the add 20 yalms from her')
    end)

    it('makes Lamia leave an add alone as soon as she charms it', function()
        quietAdds()

        -- 36 is the top of the 36% chance of Belly Dance while an add is free, and over the 8% while none is.
        fixRolls(36)
        free(volunteer)

        local lastSkill = 0
        lamia:addListener('WEAPONSKILL_STATE_ENTER', 'TEST_SKILL_START', function(mob, skillId)
            lastSkill = skillId
        end)

        lamia:setPos(volunteer:getXPos() + 6, volunteer:getYPos(), volunteer:getZPos())
        player:setPos(volunteer:getXPos() + 3, volunteer:getYPos(), volunteer:getZPos())
        lamia:updateEnmity(volunteer)
        lamia:addEnmity(player, 1, 1)
        lamia:addEnmity(volunteer, 1000, 1000)
        lamia:setTP(3000)

        assert(runUntil(10, function()
            return volunteer:hasStatusEffect(xi.effect.CHARM_II)
        end), 'she did not charm the free add')

        lamia:setTP(3000)
        lastSkill = 0
        runFor(1)

        local target = lamia:getTarget()
        assert(volunteer:getAllegiance() == xi.allegiance.PLAYER, 'the charmed add changed sides too soon')
        assert(target and target:getID() == player:getID(), 'she did not go back to the player')

        assert(runUntil(3, function()
            return lastSkill ~= 0
        end), 'she used no other TP move')

        assert(lastSkill ~= xi.mobSkill.BELLY_DANCE_1950, 'she used Belly Dance again with no add free')
    end)

    it('brings a charmed add back to her side with her enmity', function()
        quietAdds()

        free(volunteer)

        lamia:setPos(volunteer:getXPos() + 6, volunteer:getYPos(), volunteer:getZPos())
        lamia:addEnmity(player, 1, 1)
        lamia:addEnmity(volunteer, 1, 1)

        lamia:useMobAbility(xi.mobSkill.BELLY_DANCE_1950, volunteer)
        assert(runUntil(15, function()
            return volunteer:getAllegiance() == xi.allegiance.MOB
        end), 'the charmed add never came back to her side')

        assert(hasEnmityOn(volunteer, player), 'the charmed add did not take on the enmity Lamia holds')
        assert(not hasEnmityOn(volunteer, volunteer), 'the charmed add has enmity on itself')
    end)

    it('sends a charmed add after her own target ahead of the rest of her enmity list', function()
        -- Nobody hits anybody, so no enmity is lost to damage taken.
        quietAdds()
        xi.combat.behavior.disableAllActions(lamia)

        free(volunteer)
        free(trooper)

        -- The Trooper stays out of Belly Dance's 15 yalm reach, and neither add can reach her to get on her enmity list.
        trooper:setMobMod(xi.mobMod.NO_MOVE, 1)
        volunteer:setMobMod(xi.mobMod.NO_MOVE, 1)
        lamia:setPos(volunteer:getXPos() + 6, volunteer:getYPos(), volunteer:getZPos())
        trooper:setPos(lamia:getXPos() + 20, lamia:getYPos(), lamia:getZPos())
        player:setPos(lamia:getXPos() + 2, lamia:getYPos(), lamia:getZPos())

        -- The first entry on an empty list gets 200 cumulative and 900 volatile enmity on top.
        lamia:addEnmity(player, 1, 0)
        lamia:addEnmity(trooper, 1, 0)

        -- The add copies her enmity list in order, so its first copy gets that bonus too.
        -- Her target is the other entry, 1000 ahead of the first: enough to lead her list, less than the bonus.
        local entries = lamia:getEnmityList()
        local first   = entries[1]
        local target  = entries[2].entity
        lamia:addEnmity(target, first.ce + 1000 - entries[2].ce, 0)
        runFor(1)

        local lamiaTarget = lamia:getTarget()
        assert(lamiaTarget and lamiaTarget:getID() == target:getID(), 'she is not on the last entry of her enmity list')

        lamia:useMobAbility(xi.mobSkill.BELLY_DANCE_1950, volunteer)
        assert(runUntil(15, function()
            return volunteer:getAllegiance() == xi.allegiance.MOB
        end), 'the charmed add never came back to her side')

        runFor(1)

        local addTarget = volunteer:getTarget()
        assert(addTarget and addTarget:getID() == target:getID(), 'the charmed add did not go after her target')
    end)

    it('frees her adds when she dies and completes the assault, and they never turn on the player', function()
        lamia:updateEnmity(player)
        runFor(2)

        for _, add in ipairs({ volunteer, wizard, trooper }) do
            local target = add:getTarget()
            assert(target and target:getID() == player:getID(), string.format('%s did not join her fight', add:getName()))
        end

        lamia:takeDamage(lamia:getHP(), player)
        lamia.assert.no:isAlive()

        runFor(10)

        assert(player:getInstance():getProgress() == 1, 'her death did not complete the assault')

        for _, add in ipairs({ volunteer, wizard, trooper }) do
            assert(not add:hasStatusEffect(xi.effect.CHARM_II), string.format('%s is still charmed', add:getName()))
            assert(add:getAllegiance() == xi.allegiance.PLAYER, string.format('%s did not change sides', add:getName()))
            assert(not add:isEngaged(), string.format('%s is still fighting', add:getName()))
            assert(not hasEnmityOn(add, player), string.format('%s has enmity on the player', add:getName()))
        end
    end)

    it('releases a charmed player when she dies', function()
        quietAdds()

        -- Belly Dance always lands on the player here. Every other effect goes through as normal.
        stub('xi.mobskills.mobStatusEffectMove', function(mob, target, effect, power, tick, duration, ...)
            if effect ~= xi.effect.CHARM_II then
                return mobStatusEffectMove(mob, target, effect, power, tick, duration, ...)
            end

            target:addStatusEffect(effect, { power = power, duration = duration, origin = mob, tick = tick })
            return xi.msg.basic.SKILL_ENFEEB_IS
        end)

        lamia:setPos(player:getXPos() + 6, player:getYPos(), player:getZPos())
        lamia:useMobAbility(xi.mobSkill.BELLY_DANCE_1950, player)
        assert(runUntil(5, function()
            return player:hasStatusEffect(xi.effect.CHARM_II)
        end), 'Belly Dance did not charm the player')

        lamia:takeDamage(lamia:getHP())
        runFor(2)

        assert(not player:hasStatusEffect(xi.effect.CHARM_II), 'the player is still charmed after Lamia died')
    end)

    it('breaks her weapon as other lamias do, on her own animation subs', function()
        stub('math.randomInt', function(low, high)
            if low == 1 and high == 1000 then
                return 1
            end

            return randomInt(low, high)
        end)

        assert(lamia:getAnimationSub() == 12, 'she did not spawn with her weapon out')

        lamia:triggerListener('CRITICAL_TAKE', lamia, player)
        assert(lamia:getAnimationSub() == 13, 'her weapon did not break')
        assert(lamia:getMod(xi.mod.POWER_MULTIPLIER_BASIC_ATTACK) < 0, 'her attacks are not weaker')
    end)

    it('gains TP faster for each dead add', function()
        for _, add in ipairs({ volunteer, wizard, trooper }) do
            local before = lamia:getMod(xi.mod.REGAIN)
            add:takeDamage(add:getHP(), player)
            runFor(1)

            lamia.assert:hasModifier(xi.mod.REGAIN, before + 50)
        end
    end)

    it('makes the casters cast as soon as they engage', function()
        for _, add in ipairs({ wizard, trooper }) do
            local landed = false
            add:addListener('MAGIC_USE', 'TEST_MAGIC_USE', function()
                landed = true
            end)

            -- This cast starts the wait before the next one.
            player:setPos(add:getXPos() + 5, add:getYPos(), add:getZPos())
            add:castSpell(xi.magic.spell.POISON_II, player)
            assert(runUntil(15, function()
                return landed
            end), string.format('%s never finished its first spell', add:getName()))

            runFor(3)
            add:disengage()
            runFor(1)
            assert(not add:isEngaged(), string.format('%s is still in the fight', add:getName()))

            add:updateEnmity(player)

            assert(runUntil(3, function()
                return add:getCurrentAction() == xi.action.category.MAGIC_CASTING
            end), string.format('%s did not cast as it engaged', add:getName()))
        end
    end)

    it('lets the Volunteer use Foxfire', function()
        local used = false
        volunteer:addListener('WEAPONSKILL_STATE_ENTER', 'TEST_SKILL_START', function(mob, skillId)
            used = used or skillId == xi.mobSkill.FOXFIRE
        end)

        player:setPos(volunteer:getXPos() + 2, volunteer:getYPos(), volunteer:getZPos())
        volunteer:setMod(xi.mod.REGAIN, 3000)
        volunteer:updateEnmity(player)

        assert(runUntil(400, function()
            return used
        end), 'the Volunteer never used Foxfire')
    end)

    it('moves her adds at speed 60 behind her and 100 in a fight', function()
        local function fastest(seconds)
            local speed = 0
            runUntil(seconds, function()
                if volunteer:isFollowingPath() then
                    speed = math.max(speed, volunteer:getSpeed())
                end

                return false
            end)

            return speed
        end

        lamia:setMobMod(xi.mobMod.NO_MOVE, 0)
        assert(fastest(40) == 60, 'the idle add does not walk at speed 60')

        lamia:setMobMod(xi.mobMod.NO_MOVE, 1)
        player:setPos(volunteer:getXPos() + 15, volunteer:getYPos(), volunteer:getZPos())
        volunteer:updateEnmity(player)
        assert(fastest(5) == 100, 'the engaged add does not run at speed 100')
    end)

    it('regenerates about 1% of HP every 30 seconds, adds included', function()
        -- No Drain or other move can add HP, and all four stay in the fight so none rests.
        -- The player stands among them so none loses track of its target.
        quietAdds()
        xi.combat.behavior.disableAllActions(lamia)
        player:setPos(lamia:getXPos() + 2, lamia:getYPos(), lamia:getZPos())

        local halfHP = {}
        for index, mob in ipairs({ lamia, volunteer, wizard, trooper }) do
            mob:updateEnmity(player)
            mob:setHP(math.floor(mob:getMaxHP() / 2))
            halfHP[index] = mob:getHP()
        end

        runFor(30)

        for index, mob in ipairs({ lamia, volunteer, wizard, trooper }) do
            local gained = mob:getHP() - halfHP[index]
            local maxHP  = mob:getMaxHP()
            assert(mob:isEngaged(), string.format('%s left the fight', mob:getName()))
            assert(gained >= maxHP * 0.008 and gained <= maxHP * 0.012, string.format('%s regained %d of %d HP in 30 seconds', mob:getName(), gained, maxHP))
        end
    end)

    it('holds at 14 yalms until she is under 70% HP', function()
        lamia:setMobMod(xi.mobMod.NO_MOVE, 0)
        player:setPos(lamia:getXPos() + 18, lamia:getYPos(), lamia:getZPos())
        lamia:updateEnmity(player)
        runFor(10)

        local distance = lamia:checkDistance(player)
        assert(distance < 14 and distance > 10, string.format('she held at %.1f yalms', distance))

        lamia:setHP(math.floor(lamia:getMaxHP() / 2))
        runFor(10)

        distance = lamia:checkDistance(player)
        assert(distance < 5, string.format('she held at %.1f yalms at half HP', distance))
    end)

    it('keeps Lamia and her adds on dry ground while she roams', function()
        -- The walk runs as long as the instance's 30 minute limit, so the limit is lifted.
        player:getInstance():setTimeLimit(3600)

        local mobs = { lamia, volunteer, wizard, trooper }
        for _, mob in ipairs(mobs) do
            mob:setAggressive(false)
        end

        lamia:setMobMod(xi.mobMod.NO_MOVE, 0)

        local walked = walkFor(1800, mobs)
        for index, mob in ipairs(mobs) do
            assert(walked[index] > 1000, string.format('%s walked %.0f yalms in 30 minutes', mob:getName(), walked[index]))
        end
    end)

    it('walks her freed adds along her walkways after she dies', function()
        -- The walk runs as long as the instance's 30 minute limit, so the limit is lifted.
        player:getInstance():setTimeLimit(3600)

        local adds = { volunteer, wizard, trooper }
        for _, add in ipairs(adds) do
            add:setAggressive(false)
        end

        lamia:takeDamage(lamia:getHP(), player)
        lamia.assert.no:isAlive()

        local walked = walkFor(1800, adds)
        for index, add in ipairs(adds) do
            assert(walked[index] > 1000, string.format('%s walked %.0f yalms in 30 minutes', add:getName(), walked[index]))
        end
    end)
end)
