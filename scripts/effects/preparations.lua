-----------------------------------
-- xi.effect.PREPARATIONS
-----------------------------------
---@type TEffect
local effectObject = {}

-- Nobody can act on a player who is preparing to rejoin the match.
effectObject.onEffectGain = function(target, effect)
    target:setUntargetable(true)
end

effectObject.onEffectTick = function(target, effect)
end

effectObject.onEffectLose = function(target, effect)
    target:setUntargetable(false)
end

return effectObject
