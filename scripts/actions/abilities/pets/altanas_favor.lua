-----------------------------------
-- Altana's Favor
-----------------------------------
---@type TAbilityPet
local abilityObject = {}

abilityObject.onAbilityCheck = function(player, target, ability)
    return xi.job_utils.summoner.canUseBloodPact(player, player:getPet(), target, ability)
end

abilityObject.onPetAbility = function(target, pet, petskill, summoner, action)
    xi.job_utils.summoner.onUseBloodPact(target, pet, petskill, summoner, action)

    if not target:isPC() then
        petskill:setMsg(xi.msg.basic.JA_NO_EFFECT_2)
        return 0
    end

    summoner:setMP(0)

    if target:isDead() then
        target:sendRaise(4) -- arise
    elseif target:addStatusEffect(xi.effect.RERAISE, { power = 3, origin = pet, flag = xi.effectFlag.ON_LEVEL_SYNC }) then -- Infinite duration http://wiki.ffo.jp/html/30976.html
        petskill:setMsg(xi.msg.basic.JA_GAIN_EFFECT)
        return xi.effect.RERAISE
    else
        petskill:setMsg(xi.msg.basic.JA_NO_EFFECT_2)
        return 0
    end
end

return abilityObject
