-----------------------------------
-- Area: Castle Oztroja [S]
--   NM: Asterion
-----------------------------------
mixins = { require('scripts/mixins/job_special') }
-----------------------------------
---@type TMobEntity
local entity = {}

entity.onMobInitialize = function(mob)
    mob:setRespawnTime(math.randomInt(900, 10800))
end

entity.onMobFight = function(mob, target)
    local hpp = mob:getHPP()

    -- As it gets low, its attack speed increases to near perma-hundred fists.
    -- hundred fists is 1700 delay. this formula will range between 4500 and 1700.
    mob:setDelay(170 + hpp * 2.8)

    -- Favors Back Swish when higher HP and at around 50% it starts using Mow and Mortal Ray.
    if hpp < 50 then
        mob:setMobMod(xi.mobMod.SKILL_LIST, xi.mobSkillList.ASTERION_0)
    else
        mob:setMobMod(xi.mobMod.SKILL_LIST, xi.mobSkillList.ASTERION_50)
    end
end

entity.onMobDespawn = function(mob)
    mob:setRespawnTime(math.randomInt(7200, 14400)) -- 2 to 4 hours
end

return entity
