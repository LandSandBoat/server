-----------------------------------
-- Area: Misareaux Coast
--   NM: Odqan
-----------------------------------
---@type TMobEntity
local entity = {}

entity.onMobSpawn = function(mob)
    mob:setRespawnTime(math.randomInt(7200, 18000)) -- 2 to 5 hours
end

entity.onMobDeath = function(mob, player, optParams)
    xi.hunts.checkHunt(mob, player, 443)
end

return entity
