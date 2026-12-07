-----------------------------------
-- Area: Oldton Movalpolos
--  Mob: Bugallug
-- Note: NM for quest: A Question of Faith
-----------------------------------
---@type TMobEntity
local entity = {}

entity.onMobSpawn = function(mob)
    mob:addImmunity(xi.immunity.GRAVITY)
    -- Immediately uses Bionic Boost and Heavy Whisk
    mob:useMobAbility(xi.mobSkill.BIONIC_BOOST)
    mob:queue(2000, function(mobArg)
        mobArg:useMobAbility(xi.mobSkill.HEAVY_WHISK)
    end)
end

entity.onMobDeath = function(mob, player, isKiller)
end

return entity
