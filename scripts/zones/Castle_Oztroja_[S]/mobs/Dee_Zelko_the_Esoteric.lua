-----------------------------------
-- Area: Castle Oztroja [S]
--   NM: Dee Zelko the Esoteric
-----------------------------------
mixins = { require('scripts/mixins/job_special') }
-----------------------------------
---@type TMobEntity
local entity = {}

entity.onMobInitialize = function(mob)
    mob:setRespawnTime(math.randomInt(900, 10800))

    mob:setMobMod(xi.mobMod.MAGIC_COOL, 14)
    mob:setMod(xi.mod.UFASTCAST, 100)
end

entity.onMobFight = function(mob, target)
    -- Starts out with tier-1 Aero and Aeroga, but gradually increases magic tier
    -- as its HP declines, until it starts spamming insta-cast Tornado II.
    local hpp = mob:getHPP()

    if hpp < 25 then
        mob:setSpellList(xi.mobSpellList.DEE_ZELKO_0)
    elseif hpp < 40 then
        mob:setSpellList(xi.mobSpellList.DEE_ZELKO_25)
    elseif hpp < 55 then
        mob:setSpellList(xi.mobSpellList.DEE_ZELKO_40)
    elseif hpp < 70 then
        mob:setSpellList(xi.mobSpellList.DEE_ZELKO_55)
    elseif hpp < 85 then
        mob:setSpellList(xi.mobSpellList.DEE_ZELKO_70)
    else
        mob:setSpellList(xi.mobSpellList.DEE_ZELKO_85)
    end
end

entity.onMobDespawn = function(mob)
    mob:setRespawnTime(math.randomInt(7200, 14400)) -- 2 to 4 hours
end

return entity
