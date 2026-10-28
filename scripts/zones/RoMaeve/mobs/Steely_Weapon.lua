-----------------------------------
-- Area: Ro'Maeve
--  Mob: Steely Weapon
-- Note: A Shantotto Ascension M8 fragment mob. The fragment is handled by the mission script.
-----------------------------------
---@type TMobEntity
local entity = {}

entity.onMobInitialize = function(mob)
    -- The JP wiki says it only takes damage from ranged attacks.
    mob:setMod(xi.mod.UDMGPHYS,   -10000)
    mob:setMod(xi.mod.UDMGMAGIC,  -10000)
    mob:setMod(xi.mod.UDMGBREATH, -10000)
end

return entity
