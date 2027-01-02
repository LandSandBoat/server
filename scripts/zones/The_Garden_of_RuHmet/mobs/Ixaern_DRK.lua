-----------------------------------
-- Area: The Garden of Ru'Hmet
-- NM: Ix'aern DRK
-- !pos -240 5.00 440 35
-- !pos -280 5.00 240 35
-- !pos -560 5.00 239 35
-- !pos -600 5.00 440 35
-----------------------------------
---@type TMobEntity
local entity = {}

entity.onMobInitialize = function(IxAernDrkMob)
    IxAernDrkMob:setMobMod(xi.mobMod.IDLE_DESPAWN, 300)
    IxAernDrkMob:addImmunity(xi.immunity.BIND)
    IxAernDrkMob:addImmunity(xi.immunity.BLIND)
    IxAernDrkMob:addImmunity(xi.immunity.DARK_SLEEP)
    IxAernDrkMob:addImmunity(xi.immunity.ELEGY)
    IxAernDrkMob:addImmunity(xi.immunity.GRAVITY)
    IxAernDrkMob:addImmunity(xi.immunity.LIGHT_SLEEP)
    IxAernDrkMob:addImmunity(xi.immunity.PARALYZE)
    IxAernDrkMob:addImmunity(xi.immunity.SILENCE)
    IxAernDrkMob:addImmunity(xi.immunity.SLOW)
    IxAernDrkMob:addImmunity(xi.immunity.STUN)
    IxAernDrkMob:addImmunity(xi.immunity.TERROR)

    -- It uses no moves or spells during Blood Weapon, and attacks faster and harder.
    IxAernDrkMob:addListener('EFFECT_GAIN', 'IX_DRK_BLOOD_WEAPON_GAIN', function(mob, effect)
        if effect:getEffectType() == xi.effect.BLOOD_WEAPON then
            mob:setDelay(180)
            mob:setMobMod(xi.mobMod.BASE_DAMAGE_MULTIPLIER, 150)
            mob:setMagicCastingEnabled(false)
            mob:setMobAbilityEnabled(false)
        end
    end)

    IxAernDrkMob:addListener('EFFECT_LOSE', 'IX_DRK_BLOOD_WEAPON_LOSE', function(mob, effect)
        if effect:getEffectType() == xi.effect.BLOOD_WEAPON then
            mob:setDelay(240)
            mob:setMobMod(xi.mobMod.BASE_DAMAGE_MULTIPLIER, 0)
            mob:setMagicCastingEnabled(true)
            mob:setMobAbilityEnabled(true)
        end
    end)

    IxAernDrkMob:addListener('DEATH', 'AERN_DEATH', function(mob, killer)
        local timesReraised = mob:getLocalVar('AERN_RERAISES')
        if math.randomInt(1, 10) < 10 then
            -- reraise
            local target = mob:getTarget()
            if
                target and
                target:isPet() and
                not target:isAlive()
            then
                target = target:getMaster()
            end

            -- It gets up on its last target, or else on someone from the alliance that killed it.
            -- These are ids, since anyone can be gone by then.
            local candidateIds = {}
            if target then
                table.insert(candidateIds, target:getID())
            end

            if killer then
                for _, allianceMember in pairs(killer:getAlliance()) do --TODO add enmity list check when binding avail
                    table.insert(candidateIds, allianceMember:getID())
                end
            end

            mob:setMobMod(xi.mobMod.NO_DROPS, 1)
            mob:timer(9000, function(mobArg)
                mobArg:setHP(mobArg:getMaxHP())
                mobArg:setMP(mobArg:getMaxMP())
                mobArg:setAnimationSub(3)
                mobArg:resetAI()
                mobArg:stun(3000)

                local newTarget
                for _, candidateId in ipairs(candidateIds) do
                    local candidate = GetPlayerByID(candidateId) or GetEntityByID(candidateId, mobArg:getInstance(), true)
                    if
                        candidate and
                        candidate:getZoneID() == mobArg:getZoneID() and
                        candidate:isAlive() and
                        mobArg:checkDistance(candidate) < 25
                    then
                        newTarget = candidate
                        break
                    end
                end

                if newTarget then
                    mobArg:updateClaim(newTarget)
                    mobArg:updateEnmity(newTarget)
                else
                    mobArg:disengage()
                end

                mobArg:triggerListener('AERN_RERAISE', mobArg, timesReraised)
            end)
        else
            -- death
            mob:setMobMod(xi.mobMod.NO_DROPS, 0)
            -- DespawnMob(QnAernA)
            -- DespawnMob(QnAernB)
        end
    end)

    IxAernDrkMob:addListener('AERN_RERAISE', 'IX_DRK_RERAISE', function(mob, timesReraised)
        mob:setLocalVar('AERN_RERAISES', timesReraised + 1)
        mob:timer(5000, function(mobArg)
            mobArg:setAnimationSub(1)
        end)
    end)
end

entity.onMobSpawn = function(mob)
    mob:setMod(xi.mod.STORETP, 100)
    mob:setAnimationSub(1)
end

entity.onMobEngage = function(mob, target)
    mob:setLocalVar('bloodWeaponTime', GetSystemTime() + math.randomInt(115, 155))
end

entity.onMobFight = function(mob, target)
    if xi.combat.behavior.isEntityBusy(mob) then
        return
    end

    local currentTime = GetSystemTime()
    if currentTime < mob:getLocalVar('bloodWeaponTime') then
        return
    end

    mob:setLocalVar('bloodWeaponTime', currentTime + math.randomInt(150, 210))
    mob:useMobAbility(xi.mobSkill.BLOOD_WEAPON_1)
end

entity.onMobSpellChoose = function(mob, target, spellId)
    local spellList =
    {
        [ 1] = { xi.magic.spell.FIRE_II,     target, false, xi.action.type.DAMAGE_TARGET,     nil,                0, 100 },
        [ 2] = { xi.magic.spell.BLIZZARD_II, target, false, xi.action.type.DAMAGE_TARGET,     nil,                0, 100 },
        [ 3] = { xi.magic.spell.AERO_II,     target, false, xi.action.type.DAMAGE_TARGET,     nil,                0, 100 },
        [ 4] = { xi.magic.spell.STONE_III,   target, false, xi.action.type.DAMAGE_TARGET,     nil,                0, 100 },
        [ 5] = { xi.magic.spell.THUNDER_II,  target, false, xi.action.type.DAMAGE_TARGET,     nil,                0, 100 },
        [ 6] = { xi.magic.spell.WATER_III,   target, false, xi.action.type.DAMAGE_TARGET,     nil,                0, 100 },
        [ 7] = { xi.magic.spell.POISON,      target, false, xi.action.type.ENFEEBLING_TARGET, xi.effect.POISON,   0, 100 },
        [ 8] = { xi.magic.spell.BIO_II,      target, false, xi.action.type.ENFEEBLING_TARGET, xi.effect.BIO,      4, 100 },
        [ 9] = { xi.magic.spell.STUN,        target, false, xi.action.type.ENFEEBLING_TARGET, xi.effect.STUN,     0, 100 },
        [10] = { xi.magic.spell.ABSORB_STR,  target, false, xi.action.type.ENFEEBLING_TARGET, xi.effect.STR_DOWN, 0, 100 },
        [11] = { xi.magic.spell.ABSORB_DEX,  target, false, xi.action.type.ENFEEBLING_TARGET, xi.effect.DEX_DOWN, 0, 100 },
        [12] = { xi.magic.spell.ABSORB_VIT,  target, false, xi.action.type.ENFEEBLING_TARGET, xi.effect.VIT_DOWN, 0, 100 },
        [13] = { xi.magic.spell.ABSORB_AGI,  target, false, xi.action.type.ENFEEBLING_TARGET, xi.effect.AGI_DOWN, 0, 100 },
        [14] = { xi.magic.spell.ABSORB_INT,  target, false, xi.action.type.ENFEEBLING_TARGET, xi.effect.INT_DOWN, 0, 100 },
        [15] = { xi.magic.spell.ABSORB_MND,  target, false, xi.action.type.ENFEEBLING_TARGET, xi.effect.MND_DOWN, 0, 100 },
        [16] = { xi.magic.spell.ABSORB_CHR,  target, false, xi.action.type.ENFEEBLING_TARGET, xi.effect.CHR_DOWN, 0, 100 },
        [17] = { xi.magic.spell.ABSORB_TP,   target, false, xi.action.type.DAMAGE_TARGET,     nil,                0, 100 },
    }

    return xi.combat.behavior.chooseAction(mob, target, nil, spellList)
end

entity.onMobDespawn = function(mob)
    mob:delStatusEffect(xi.effect.BLOOD_WEAPON)
    mob:setLocalVar('AERN_RERAISES', 0)
end

return entity
