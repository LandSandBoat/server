-----------------------------------
-- Area: Dynamis - Beaucedine
--  Mob: Vanguard's Scorpion
-----------------------------------
---@type TMobEntity
local entity = {}

entity.onMobEngage = function(mob, target)
    mob:setMagicCastingEnabled(false)
    mob:timer(12000, function(mobArg)
        mobArg:setMagicCastingEnabled(true)
    end)
end

return entity
