-----------------------------------
-- Area: Ro'Maeve
--  Mob: Fired Urn
-- Note: A Shantotto Ascension M8 fragment mob. The fragment is handled by the mission script.
-----------------------------------
---@type TMobEntity
local entity = {}

entity.onMobInitialize = function(mob)
    -- The JP wiki says it only takes slashing damage.
    mob:setMod(xi.mod.PIERCE_SDT, -10000)
    mob:setMod(xi.mod.IMPACT_SDT, -10000)
    mob:setMod(xi.mod.HTH_SDT,    -10000)
    mob:setMod(xi.mod.UDMGMAGIC,  -10000)
    mob:setMod(xi.mod.UDMGBREATH, -10000)
end

return entity
