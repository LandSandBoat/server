-----------------------------------
-- Area: Sacrarium
--  Mob: Azren Kuguza
-----------------------------------
---@type TMobEntity
local entity = {}

entity.onMobInitialize = function(mob)
    mob:addImmunity(xi.immunity.DARK_SLEEP)
end

return entity
