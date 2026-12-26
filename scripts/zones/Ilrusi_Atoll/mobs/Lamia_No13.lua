-----------------------------------
-- Area: Ilrusi Atoll
--  Mob: Lamia No.13
-- Involved in Assault: Lamia No.13
-----------------------------------
mixins = { require('scripts/mixins/weapon_break') }
-----------------------------------
---@type TMobEntity
local entity = {}

-- Free adds within range yalms of her, or at any distance without a range.
local function getFreeAdds(mob, range)
    local mobID    = mob:getID()
    local instance = mob:getInstance()
    local freeAdds = {}

    for addID = mobID + 1, mobID + 3 do
        local add = GetMobByID(addID, instance)
        if
            add and
            add:isAlive() and
            add:isAlly() and
            not add:hasStatusEffect(xi.effect.CHARM_II) and
            (not range or mob:checkDistance(add) <= range)
        then
            table.insert(freeAdds, add)
        end
    end

    return freeAdds
end

entity.onMobInitialize = function(mob)
    mob:setMod(xi.mod.HPP, 219)
    mob:addImmunity(xi.immunity.LIGHT_SLEEP)
    mob:addImmunity(xi.immunity.PETRIFY)
    mob:addImmunity(xi.immunity.PLAGUE)
    mob:addImmunity(xi.immunity.TERROR)
end

entity.onMobSpawn = function(mob)
    xi.assault.adjustMobLevel(mob)

    -- The lamiae species gives 10 MDEF, but instance mobs skip species mods.
    mob:setMod(xi.mod.MDEF, 10)
    mob:setMod(xi.mod.REGAIN, 20)
    mob:setMobMod(xi.mobMod.DONT_ROAM_HOME, 1)
    mob:setRoamFlags(xi.roamFlag.SCRIPTED)

    -- Capture needed
    mob:setMobMod(xi.mobMod.SIGHT_RANGE, 10)

    -- She regains about 1% of her HP every 30 seconds, a tenth of that each 3 second tick.
    mob:setMod(xi.mod.REGEN, math.floor(mob:getMaxHP() / 1000))

    -- She closes to 14 yalms and holds there.
    mob:setMobMod(xi.mobMod.STANDBACK_RANGE, 14)

    -- Ranged Attack every 11 seconds, 7 while her target is past 5 yalms.
    -- It hits for about 70% of what her level would give.
    mob:setMod(xi.mod.RANGED_DMG_RATING, math.floor(mob:getRangedDmg() * -0.3))
    mob:setMobMod(xi.mobMod.SPECIAL_COOL, 11)
    mob:setMobMod(xi.mobMod.STANDBACK_COOL, 4)

    -- She spawns with her weapon out. The mixin breaks it.
    mob:setAnimationSub(12)
end

entity.onMobRoamAction = function(mob)
    xi.assault.contents[xi.assault.mission.LAMIA_NO_13].walkToTurnSpot(mob)
end

-- She walks on to the next turn spot without stopping.
entity.onPath = function(mob)
    if not mob:isFollowingPath() then
        entity.onMobRoamAction(mob)
    end
end

-- Adds on her side within 30 yalms join her fight.
entity.onMobEngage = function(mob, target)
    local mobID    = mob:getID()
    local instance = mob:getInstance()

    for addID = mobID + 1, mobID + 3 do
        local add = GetMobByID(addID, instance)
        if
            add and
            add:isAlive() and
            add:getAllegiance() == xi.allegiance.MOB and
            not add:isEngaged() and
            mob:checkDistance(add) <= 30
        then
            add:updateEnmity(target)
        end
    end
end

-- Belly Dance comes up more often while one of her adds is free.
entity.onMobMobskillChoose = function(mob, target, skillId)
    if math.randomInt(1, 100) <= (#getFreeAdds(mob) > 0 and 36 or 8) then
        return xi.mobSkill.BELLY_DANCE_1950
    end
end

-- Belly Dance is aimed at a free add within its 15 yalm range most of the time.
entity.onMobSkillTarget = function(target, mob, skill)
    if skill:getID() ~= xi.mobSkill.BELLY_DANCE_1950 then
        return target
    end

    local freeAdds = getFreeAdds(mob, 15)
    if #freeAdds > 0 and math.randomInt(1, 100) <= 80 then
        return utils.randomEntry(freeAdds)
    end

    return target
end

entity.onMobDeath = function(mob, player, optParams)
    if not optParams.isKiller and not optParams.noKiller then
        return
    end

    local instance = mob:getInstance()
    if not instance then
        return
    end

    local mobID = mob:getID()

    instance:setProgress(1)

    -- Her surviving adds are freed. They stand a while, then wander off along her walkways.
    for addID = mobID + 1, mobID + 3 do
        local add = GetMobByID(addID, instance)
        if add and add:isAlive() then
            add:disengage()
            add:delStatusEffectSilent(xi.effect.CHARM_II)
            add:unfollow()
        end
    end
end

return entity
