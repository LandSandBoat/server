-----------------------------------
-- Area: Al'Taieu
--  Mob: Ru'phuabo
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
    mob:setMobMod(xi.mobMod.EXP_BONUS, -100)
    mob:setMobMod(xi.mobMod.GIL_BONUS, -100)
    mob:setMobMod(xi.mobMod.NO_DROPS, 1)
    mob:setMobMod(xi.mobMod.RUN_SPEED_MULT, 370) -- Chases at 255, the highest speed there is.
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

return entity
