-----------------------------------
-- Area: The Sanctuary of Zi'Tah
--  Mob: Skeleton Scuffler
-- Note: A Shantotto Ascension M8 fragment mob. The fragment is handled by the mission script.
-----------------------------------
---@type TMobEntity
local entity = {}

entity.onMobInitialize = function(mob)
    -- The JP wiki says it only takes blunt damage. Observed on retail: hand-to-hand kills dropped the fragment.
    mob:setMod(xi.mod.SLASH_SDT,  -10000)
    mob:setMod(xi.mod.PIERCE_SDT, -10000)
    mob:setMod(xi.mod.UDMGMAGIC,  -10000)
    mob:setMod(xi.mod.UDMGBREATH, -10000)
end

return entity
