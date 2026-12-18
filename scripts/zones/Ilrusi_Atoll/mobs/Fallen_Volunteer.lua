-----------------------------------
-- Area: Ilrusi Atoll
--  Mob: Fallen Volunteer
-- Involved in Assault: Lamia No.13
-----------------------------------
local ID = zones[xi.zone.ILRUSI_ATOLL]
-----------------------------------
---@type TMobEntity
local entity = {}

entity.onMobInitialize = function(mob)
    mob:setMod(xi.mod.HPP, 33)
    xi.assault.contents[xi.assault.mission.LAMIA_NO_13].addListeners(mob)
end

entity.onMobSpawn = function(mob)
    xi.assault.adjustMobLevel(mob)

    mob:setMod(xi.mod.REGAIN, 20)
    mob:setMod(xi.mod.REGEN, math.floor(mob:getMaxHP() / 1000))
    mob:setMobMod(xi.mobMod.RUN_SPEED_MULT, 150)

    -- Trails 3 yalms behind Lamia.
    mob:setMobMod(xi.mobMod.FOLLOW_LEASH_RANGE, 3)
    mob:setMobMod(xi.mobMod.FOLLOW_STOP_RANGE, 3)

    xi.assault.contents[xi.assault.mission.LAMIA_NO_13].charmAdd(mob)
end

-- Follows Lamia while idle and on her side.
entity.onMobRoam = function(mob)
    if
        mob:hasFollowTarget() or
        mob:getAllegiance() ~= xi.allegiance.MOB
    then
        return
    end

    local lamia = GetMobByID(ID.mob.LAMIA_NO13, mob:getInstance())
    if lamia and lamia:isAlive() then
        mob:follow(lamia, xi.followType.ROAM)
    end
end

-- Walks Lamia's walkways once freed.
entity.onMobRoamAction = function(mob)
    xi.assault.contents[xi.assault.mission.LAMIA_NO_13].walkToTurnSpot(mob)
end

-- Adds move at speed 60 out of combat and run at 100 in it.
entity.onMobEngage = function(mob, target)
    mob:setMobMod(xi.mobMod.RUN_SPEED_MULT, 250)
end

entity.onMobDisengage = function(mob)
    mob:setMobMod(xi.mobMod.RUN_SPEED_MULT, 150)
end

entity.onMobFight = function(mob, target)
    xi.assault.contents[xi.assault.mission.LAMIA_NO_13].pullLamia(mob, target)
end

-- A spell that frees an idle add still pulls Lamia.
entity.onMagicHit = function(caster, target, spell)
    xi.assault.contents[xi.assault.mission.LAMIA_NO_13].pullLamia(target, caster)
end

return entity
