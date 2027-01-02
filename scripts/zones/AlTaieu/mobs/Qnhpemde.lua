-----------------------------------
-- Area: Al'Taieu
--  Mob: Qn'hpemde
-- Jailor of Love Pet version
-----------------------------------
local ID = zones[xi.zone.ALTAIEU]
-----------------------------------
---@type TMobEntity
local entity = {}

entity.onMobInitialize = function(mob)
    mob:setMobMod(xi.mobMod.SUPERLINK, GetMobByID(ID.mob.JAILER_OF_LOVE):getTargID())
end

entity.onMobSpawn = function(mob)
    mob:setAnimationSub(6) -- Mouth Closed

    mob:setMobMod(xi.mobMod.EXP_BONUS, -100)
    mob:setMobMod(xi.mobMod.GIL_BONUS, -100)
    mob:setMobMod(xi.mobMod.NO_DROPS, 1)
    mob:setMobMod(xi.mobMod.RUN_SPEED_MULT, 370) -- Chases at 148.
end

entity.onMobRoam = function(mob)
    -- Stays with Jailer of Love when nobody is fighting.
    local jailerOfLove = GetMobByID(ID.mob.JAILER_OF_LOVE)
    if
        jailerOfLove and
        jailerOfLove:isAlive() and
        not mob:hasFollowTarget()
    then
        mob:follow(jailerOfLove, xi.followType.ROAM)
    end
end

entity.onMobFight = function(mob, target)
    local changeTime = mob:getLocalVar('changeTime')

    if mob:getAnimationSub() == 6 and mob:getBattleTime() - changeTime > 30 then
        mob:setAnimationSub(3) -- Mouth Open
        -- Double the mob weapon damage
        mob:setMobMod(xi.mobMod.BASE_DAMAGE_MODIFIER, mob:getMainLvl())
        -- Boost all damage taken by 50%
        mob:setMod(xi.mod.UDMGPHYS, 5000)
        mob:setMod(xi.mod.UDMGRANGE, 5000)
        mob:setMod(xi.mod.UDMGMAGIC, 5000)
        mob:setMod(xi.mod.UDMGBREATH, 5000)
        mob:setLocalVar('changeTime', mob:getBattleTime())

    elseif mob:getAnimationSub() == 3 and mob:getBattleTime() - changeTime > 30 then
        mob:setAnimationSub(6) -- Mouth Closed
        mob:setMobMod(xi.mobMod.BASE_DAMAGE_MODIFIER, 0)
        mob:setMod(xi.mod.UDMGPHYS, 0)
        mob:setMod(xi.mod.UDMGRANGE, 0)
        mob:setMod(xi.mod.UDMGMAGIC, 0)
        mob:setMod(xi.mod.UDMGBREATH, 0)
        mob:setLocalVar('changeTime', mob:getBattleTime())
    end
end

entity.onMobDespawn = function(mob)
    -- Only a killed one counts.
    if mob:getHP() > 0 then
        return
    end

    local jailerOfLove = GetMobByID(ID.mob.JAILER_OF_LOVE)

    if jailerOfLove then
        local numHpemdeKilled = jailerOfLove:getLocalVar('JoL_Qn_hpemde_Killed')

        jailerOfLove:setLocalVar('JoL_Qn_hpemde_Killed', numHpemdeKilled + 1)
    end
end

return entity
