-----------------------------------
-- Area: Hazhalm Testing Grounds
--   Mob: Logi (Growing) (Einherjar)
-- Notes: Unlike the other Logi, these grow in size before eventually self-destructing.
-- Immune to all immobilizing effects.
-----------------------------------
---@type TMobEntity
local entity = {}

-- Highest HP% at which each size was seen growing, in 5 retail runs
local growthHPP =
{
    [4] = 88,
    [5] = 70,
    [6] = 60,
}

-- TP moves seen at each size
local movesBySize =
{
    [4] = { xi.mobSkill.BERSERK_BOMB_BIG },
    [5] = { xi.mobSkill.VULCANIAN_IMPACT_2, xi.mobSkill.HELLSTORM },
    [6] = { xi.mobSkill.HEAT_WAVE_2, xi.mobSkill.HELLSTORM },
    [7] = { xi.mobSkill.HEAT_WAVE_2, xi.mobSkill.HELLSTORM, xi.mobSkill.SELF_DESTRUCT_BOMB_BIG },
}

entity.onMobInitialize = function(mob)
    mob:addImmunity(xi.immunity.PETRIFY)
    mob:addImmunity(xi.immunity.DARK_SLEEP)
    mob:addImmunity(xi.immunity.LIGHT_SLEEP)
    mob:addImmunity(xi.immunity.STUN)
    mob:addImmunity(xi.immunity.TERROR)
end

entity.onMobSpawn = function(mob)
    mob:setAnimationSub(4)
end

-- Grows one size at a time, at least 5 seconds apart
entity.onMobFight = function(mob)
    local size = mob:getAnimationSub()

    if
        size >= 7 or
        mob:getHPP() > growthHPP[size] or
        GetSystemTime() < mob:getLocalVar('nextGrowth')
    then
        return
    end

    mob:setAnimationSub(size + 1)
    mob:setLocalVar('nextGrowth', GetSystemTime() + 5)
end

entity.onMobMobskillChoose = function(mob, target, skillId)
    return utils.randomEntry(movesBySize[mob:getAnimationSub()])
end

return entity
