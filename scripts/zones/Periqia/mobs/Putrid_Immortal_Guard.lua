-----------------------------------
-- Area: Periqia
--  Mob: Putrid Immortal Guard
-- Involved in Assault: Requiem
-----------------------------------
---@type TMobEntity
local entity = {}

entity.onMobInitialize = function(mob)
    mob:setMod(xi.mod.HPP, -10)
    mob:setMod(xi.mod.ATTP, 15)
    mob:setMod(xi.mod.STORETP, 5)
end

return entity
