-----------------------------------
-- Area: Ro'Maeve
--  Mob: Lode Golem
-- Note: A Shantotto Ascension M8 fragment mob. The fragment is handled by the mission script.
-----------------------------------
---@type TMobEntity
local entity = {}

entity.onMobInitialize = function(mob)
    -- The JP wiki says it only takes ice, earth, water and dark magic.
    mob:setMod(xi.mod.UDMGPHYS,    -10000)
    mob:setMod(xi.mod.UDMGRANGE,   -10000)
    mob:setMod(xi.mod.UDMGBREATH,  -10000)
    mob:setMod(xi.mod.FIRE_SDT,    -10000)
    mob:setMod(xi.mod.WIND_SDT,    -10000)
    mob:setMod(xi.mod.THUNDER_SDT, -10000)
    mob:setMod(xi.mod.LIGHT_SDT,   -10000)
end

return entity
