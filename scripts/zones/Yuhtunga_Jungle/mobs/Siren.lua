-----------------------------------
-- Area: Yuhtunga Jungle
--  Mob: Siren NM for ROV
-- !pos -406.471 16.683 -378.071 123
-----------------------------------
mixins = { require('scripts/mixins/job_special') }
-----------------------------------
---@type TMobEntity
local entity = {}

entity.onMobFight = function(mob, target)
    local clarsachCall = mob:getLocalVar('ClarsachCall')
    if mob:getHPP() <= 25 and clarsachCall == 0 then
        mob:useMobAbility(xi.mobSkill.CLARSACH_CALL)
        mob:setLocalVar('ClarsachCall', 1)
    end
end

return entity
