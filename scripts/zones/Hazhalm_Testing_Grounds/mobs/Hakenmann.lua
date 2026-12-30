-----------------------------------
-- Area: Hazhalm Testing Grounds
--   NM: Hakenmann (Einherjar)
-- Notes: Can use Gnash, Seismic Tail and Seaspray 3 times in a row.
-----------------------------------
mixins =
{
    require('scripts/mixins/draw_in'),
}
-----------------------------------
---@type TMobEntity
local entity = {}

local repeatableMoves = set{
    xi.mobSkill.GNASH,
    xi.mobSkill.SEISMIC_TAIL,
    xi.mobSkill.SEASPRAY,
}

local function notBusy(mob)
    local action = mob:getCurrentAction()
    if
        action == xi.action.category.MOBABILITY_START or
        action == xi.action.category.MOBABILITY_USING or
        action == xi.action.category.MOBABILITY_FINISH
    then
        return false
    end

    return true
end

entity.onMobInitialize = function(mob)
    xi.einherjar.onBossInitialize(mob)
end

entity.onMobSpawn = function(mob)
    mob:setLocalVar('repeatsLeft', 0)
end

entity.onMobMobskillChoose = function(mob, target, skillId)
    if mob:getLocalVar('repeatsLeft') > 0 then
        return mob:getLocalVar('tpMove')
    end

    return 0
end

entity.onMobWeaponSkill = function(mob, target, skill, action)
    -- Called once per target hit
    if target:getID() ~= action:getPrimaryTargetID() then
        return
    end

    -- TODO: If one move is stunned, the sequence is stopped
    local repeatsLeft = mob:getLocalVar('repeatsLeft')
    if repeatsLeft > 0 then
        mob:setLocalVar('repeatsLeft', repeatsLeft - 1)
    elseif
        repeatableMoves[skill:getID()] and
        math.randomInt(1, 100) <= 60 -- Capture needed
    then
        mob:setLocalVar('repeatsLeft', 2)
        mob:setLocalVar('tpMove', skill:getID())
    end
end

entity.onMobFight = function(mob)
    if notBusy(mob) and mob:getLocalVar('repeatsLeft') > 0 then
        mob:setTP(3000)
    end
end

return entity
