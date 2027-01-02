-----------------------------------
-- Area: Al'Taieu
--   NM: Jailer of Hope
-----------------------------------
mixins = { require('scripts/mixins/job_special') }
-----------------------------------
---@type TMobEntity
local entity = {}

-- Always used twice in a row, the second time with no ready time.
-- These are the milliseconds the first one holds it still.
local repeatLocks =
{
    [xi.mobSkill.AERIAL_COLLISION] = 4200,
    [xi.mobSkill.SPINE_LASH]       = 5400,
}

entity.onMobInitialize = function(mob)
    mob:setMobMod(xi.mobMod.ADD_EFFECT, 1)
    mob:setMobMod(xi.mobMod.IDLE_DESPAWN, 180)
    mob:setMobMod(xi.mobMod.GA_CHANCE, 60)
    mob:setMod(xi.mod.UFASTCAST, 150)
    mob:addImmunity(xi.immunity.BIND)
    mob:addImmunity(xi.immunity.BLIND)
    mob:addImmunity(xi.immunity.DARK_SLEEP)
    mob:addImmunity(xi.immunity.GRAVITY)
    mob:addImmunity(xi.immunity.LIGHT_SLEEP)
    mob:addImmunity(xi.immunity.PARALYZE)
    mob:addImmunity(xi.immunity.PETRIFY)
    mob:addImmunity(xi.immunity.POISON)
    mob:addImmunity(xi.immunity.SILENCE)
    mob:addImmunity(xi.immunity.STUN)

    -- It uses no moves during Mighty Strikes, and forgets one it was about to repeat.
    mob:addListener('EFFECT_GAIN', 'JOH_MIGHTY_STRIKES_GAIN', function(mobArg, effect)
        if effect:getEffectType() == xi.effect.MIGHTY_STRIKES then
            mobArg:setMobAbilityEnabled(false)
            mobArg:setLocalVar('repeatMove', 0)
            mobArg:clearActionQueue()
        end
    end)

    mob:addListener('EFFECT_LOSE', 'JOH_MIGHTY_STRIKES_LOSE', function(mobArg, effect)
        if effect:getEffectType() == xi.effect.MIGHTY_STRIKES then
            mobArg:setMobAbilityEnabled(true)
        end
    end)
end

entity.onMobSpawn = function(mob)
    mob:setMod(xi.mod.STORETP, 150)
    mob:setMod(xi.mod.DOUBLE_ATTACK, 56)
    mob:setMobMod(xi.mobMod.RUN_SPEED_MULT, 370) -- Chases at 255, the highest speed there is.
    mob:setMobMod(xi.mobMod.BASE_DAMAGE_MODIFIER, 78) -- 175 total weapon damage
    mob:addMod(xi.mod.EVA, 30)
    mob:addMod(xi.mod.DEFP, 50)
    mob:addMod(xi.mod.ATTP, 50)

    mob:setSpellList(xi.mobSpellList.NONE) -- If it dies with the ability to cast spells, the next spawn would be able to cast from the start.
    mob:setMobMod(xi.mobMod.MAGIC_COOL, 20) -- This gives around 6 - 15 seconds between casts. Doesn't seem to work anywhere except in this function.

    xi.mix.jobSpecial.config(mob, {
        specials =
        {
            -- Capture needed. Seen once a fight, at 43 and 27 percent HP.
            { id = xi.mobSkill.MIGHTY_STRIKES_1, hpp = math.randomInt(25, 45) },
        },
    })

    -- Handle spawn animation
    -- Spawns underwater and surfaces after 3 seconds
    mob:setMobMod(xi.mobMod.NO_MOVE, 1)
    mob:hideName(true)
    mob:setUntargetable(true)
    mob:setAutoAttackEnabled(false)
    mob:setAnimationSub(5)
    mob:timer(3000, function(mobArg)
        mob:setAnimationSub(6)
        mob:setMobMod(xi.mobMod.NO_MOVE, 0)
        mob:hideName(false)
        mob:setUntargetable(false)
        mobArg:setAutoAttackEnabled(true)
    end)
end

entity.onMobEngage = function(mob, target)
    mob:setLocalVar('repeatMove', 0)
end

entity.onMobFight = function(mob, target)
    if xi.combat.behavior.isEntityBusy(mob) then
        return
    end

    if
        mob:getLocalVar('SpellTime') < GetSystemTime() and
        mob:getLocalVar('SpellTime') ~= 0
    then
        -- Checks for it being 0 because it gets set to 0 to avoid setting the spell list repeatedly
        mob:setSpellList(xi.mobSpellList.NONE)
        mob:setLocalVar('SpellTime', 0)
    end

    -- Tries again when its target was out of reach for the second one.
    local repeatMove = mob:getLocalVar('repeatMove')
    if repeatMove ~= 0 then
        mob:useMobAbility(repeatMove, nil, 0)
    end
end

entity.onMobMobskillChoose = function(mob, target, skillId)
    -- Most of its moves are Aerial Collision.
    if math.randomInt(1, 100) <= 62 then
        return xi.mobSkill.AERIAL_COLLISION
    end

    return utils.randomEntry({ xi.mobSkill.SPINE_LASH, xi.mobSkill.VOICELESS_STORM, xi.mobSkill.PLASMA_CHARGE })
end

entity.onMobSkillReadyTime = function(target, mob, skill)
    if skill:getID() == xi.mobSkill.AERIAL_COLLISION then
        return 2000
    end
end

entity.onMobWeaponSkill = function(mob, target, skill, action)
    -- Runs for every target hit, but each move counts once.
    if target:getID() ~= skill:getTargets()[1]:getID() then
        return
    end

    local skillId = skill:getID()
    if skillId == xi.mobSkill.PLASMA_CHARGE then -- Set spell list for Burst2/Thundaga3 upon using Plasma Charge. Allow for 60 seconds.
        mob:setSpellList(xi.mobSpellList.JAILER_OF_HOPE)
        mob:setLocalVar('SpellTime', GetSystemTime() + 60)
    elseif repeatLocks[skillId] then
        if mob:getLocalVar('repeatMove') == skillId then
            mob:setLocalVar('repeatMove', 0)
        else
            mob:setLocalVar('repeatMove', skillId)
            skill:setAnimationTime(repeatLocks[skillId])
            mob:useMobAbility(skillId, nil, 0)
        end
    end
end

entity.onAdditionalEffect = function(mob, target, damage)
    local pTable =
    {
        chance         = 65,
        effectId       = xi.effect.STUN,
        magicalElement = xi.element.THUNDER,
        duration       = math.randomInt(4, 8),
    }

    return xi.combat.action.executeAddEffectEnfeeblement(mob, target, pTable)
end

entity.onMobDespawn = function(mob)
    mob:delStatusEffect(xi.effect.MIGHTY_STRIKES)
end

return entity
