-----------------------------------
-- Area: The Sanctuary of Zi'Tah
--  Mob: Blest Bones
-- Note: A Shantotto Ascension M8 fragment mob. The fragment is handled by the mission script.
-----------------------------------
---@type TMobEntity
local entity = {}

entity.onMobInitialize = function(mob)
    -- The JP wiki says it only takes fire, wind, thunder and light magic.
    mob:setMod(xi.mod.UDMGPHYS,   -10000)
    mob:setMod(xi.mod.UDMGRANGE,  -10000)
    mob:setMod(xi.mod.UDMGBREATH, -10000)
    mob:setMod(xi.mod.ICE_SDT,    -10000)
    mob:setMod(xi.mod.EARTH_SDT,  -10000)
    mob:setMod(xi.mod.WATER_SDT,  -10000)
    mob:setMod(xi.mod.DARK_SDT,   -10000)
end

return entity
