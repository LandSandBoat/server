-----------------------------------
-- Area: Toraimarai Canal
--  Mob: Impish Bats
-----------------------------------
---@type TMobEntity
local entity = {}

entity.onMobSpawn = function(mob)
    mob:setMobMod(xi.mobMod.ALWAYS_AGGRO, 1)
end

return entity
