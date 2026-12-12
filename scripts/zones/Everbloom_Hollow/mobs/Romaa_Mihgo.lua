-----------------------------------
-- Area: Everbloom Hollow
--  Mob: Romaa Mihgo
-- Involved in Mission: A Nation on the Brink (WOTG 14)
-- !instance 8603
-----------------------------------
---@type TMobEntity
local entity = {}

-- Once, under 25% HP.
entity.onMobFight = function(mob, target)
    if
        mob:getLocalVar('UsedPerfectDodge') == 1 or
        mob:getHPP() >= 25 or
        xi.combat.behavior.isEntityBusy(mob)
    then
        return
    end

    mob:setLocalVar('UsedPerfectDodge', 1)
    mob:useMobAbility(xi.mobSkill.PERFECT_DODGE_1)
end

return entity
