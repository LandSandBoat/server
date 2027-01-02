-----------------------------------
-- Area: Al'Taieu
--  Mob: Qn'xzomit
-- Note: Pet for JoL and JoJ
-----------------------------------
mixins = { require('scripts/mixins/job_special') }
local ID = zones[xi.zone.ALTAIEU]
-----------------------------------
---@type TMobEntity
local entity = {}

entity.onMobInitialize = function(mob)
    mob:setMobMod(xi.mobMod.IDLE_DESPAWN, 180)
    if mob:getID() < ID.mob.JAILER_OF_LOVE then
        mob:setMobMod(xi.mobMod.SUPERLINK, GetMobByID(ID.mob.JAILER_OF_JUSTICE):getTargID())
        mob:addImmunity(xi.immunity.BIND)
        mob:addImmunity(xi.immunity.BLIND)
        mob:addImmunity(xi.immunity.DARK_SLEEP)
        mob:addImmunity(xi.immunity.LIGHT_SLEEP)
        mob:addImmunity(xi.immunity.PETRIFY)
        mob:addImmunity(xi.immunity.STUN)

        -- The ones that die with Jailer of Justice give no experience.
        -- onMobDeath is too late for this, since it runs a second after the death.
        mob:addListener('DEATH', 'QNXZOMIT_DEATH', function(mobArg)
            local jailerOfJustice = GetMobByID(ID.mob.JAILER_OF_JUSTICE)
            if jailerOfJustice and not jailerOfJustice:isAlive() then
                mobArg:setMobMod(xi.mobMod.EXP_BONUS, -100)
            end
        end)
    else
        mob:setMobMod(xi.mobMod.SUPERLINK, GetMobByID(ID.mob.JAILER_OF_LOVE):getTargID())
    end
end

entity.onMobSpawn = function(mob)
    mob:setMobMod(xi.mobMod.GIL_BONUS, -100)
    mob:setMobMod(xi.mobMod.NO_DROPS, 1)
    mob:setMobMod(xi.mobMod.RUN_SPEED_MULT, 370) -- Chases at 255, the highest speed there is.

    -- only JoJ pops
    if mob:getID() < ID.mob.JAILER_OF_LOVE then
        mob:setMod(xi.mod.STORETP, 45)
        xi.mix.jobSpecial.config(mob, { specials = { { id = xi.mobSkill.MIJIN_GAKURE_1, hpp = 20 }, }, })
    else
        mob:setMobMod(xi.mobMod.EXP_BONUS, -100)
    end
end

entity.onMobRoam = function(mob)
    -- only JoL pops, they stay with her when nobody is fighting
    if mob:getID() < ID.mob.JAILER_OF_LOVE then
        return
    end

    local jailerOfLove = GetMobByID(ID.mob.JAILER_OF_LOVE)
    if
        jailerOfLove and
        jailerOfLove:isAlive() and
        not mob:hasFollowTarget()
    then
        mob:follow(jailerOfLove, xi.followType.ROAM)
    end
end

entity.onMobEngage = function(mob, target)
    -- These are needed to make their NIN main job not behave like a beastmen NIN (no throwing or standing at range to cast)
    mob:setMobMod(xi.mobMod.NO_STANDBACK, 1)
    mob:setMobMod(xi.mobMod.SPECIAL_SKILL, 0)
    mob:setMobMod(xi.mobMod.SPECIAL_COOL, 0)
end

entity.onMobDespawn = function(mob)
    -- only JoL pops, and only a killed one counts
    if
        mob:getID() > ID.mob.JAILER_OF_LOVE and
        mob:getHP() == 0
    then
        local jailerOfLove = GetMobByID(ID.mob.JAILER_OF_LOVE)

        if jailerOfLove then
            local xzomitsKilled = jailerOfLove:getLocalVar('JoL_Qn_xzomit_Killed')

            jailerOfLove:setLocalVar('JoL_Qn_xzomit_Killed', xzomitsKilled + 1)
        end
    end
end

return entity
