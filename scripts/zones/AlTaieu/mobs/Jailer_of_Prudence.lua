-----------------------------------
-- Area: Al'Taieu
--   NM: Jailer of Prudence
-- AnimationSubs: 0 - Normal, 3 - Mouth Open
-----------------------------------
local ID = zones[xi.zone.ALTAIEU]
-----------------------------------
---@type TMobEntity
local entity = {}

entity.onMobInitialize = function(mob)
    mob:setMobMod(xi.mobMod.NO_DROPS, 1)
    mob:setMobMod(xi.mobMod.IDLE_DESPAWN, 180)
    mob:addImmunity(xi.immunity.PARALYZE)
    mob:addImmunity(xi.immunity.BLIND)
    mob:addImmunity(xi.immunity.POISON)
    mob:addImmunity(xi.immunity.BIND)
    mob:addImmunity(xi.immunity.STUN)
    mob:addImmunity(xi.immunity.SLOW)
    mob:addImmunity(xi.immunity.DARK_SLEEP)
    mob:addImmunity(xi.immunity.LIGHT_SLEEP)

    mob:addListener('WEAPONSKILL_BEFORE_USE', 'JOP_WS_MIRROR', function(mobArg, skillid)
        if mobArg:getLocalVar('mirrored_ws') == 1 then
            mobArg:setLocalVar('mirrored_ws', 0)
            return
        end

        local prudenceId = ID.mob.JAILER_OF_PRUDENCE
        local otherPrudence = mobArg:getID() == prudenceId and GetMobByID(prudenceId + 1) or GetMobByID(prudenceId)

        if
            otherPrudence and
            otherPrudence:isAlive() and
            otherPrudence:checkDistance(mob) <= 50 and
            skillid ~= xi.mobSkill.PERFECT_DODGE_1 -- Perfect Dodge is manually controlled
        then
            otherPrudence:setLocalVar('mirrored_ws', 1)
            otherPrudence:useMobAbility(skillid)
        end
    end)

    -- Perfect Dodge raises its chase speed from 100 to 148.
    mob:addListener('EFFECT_GAIN', 'JOP_PERFECT_DODGE_GAIN', function(mobArg, effect)
        if effect:getEffectType() == xi.effect.PERFECT_DODGE then
            mobArg:setMobMod(xi.mobMod.RUN_SPEED_MULT, 370)
        end
    end)

    mob:addListener('EFFECT_LOSE', 'JOP_PERFECT_DODGE_LOSE', function(mobArg, effect)
        if effect:getEffectType() == xi.effect.PERFECT_DODGE then
            mobArg:setMobMod(xi.mobMod.RUN_SPEED_MULT, 0)
        end
    end)
end

entity.onMobSpawn = function(mob)
    mob:setMod(xi.mod.STORETP, 100)
    mob:setAnimationSub(0) -- Mouth closed
    mob:setMod(xi.mod.TRIPLE_ATTACK, 30)
    mob:addMod(xi.mod.DEFP, 33)
    mob:addMobMod(xi.mobMod.BASE_DAMAGE_MODIFIER, 72) -- 180 total weapon damage
    mob:setLocalVar('perfectDodgeReady', GetSystemTime())
end

local teleportToTarget = function(mob)
    mob:setMobMod(xi.mobMod.NO_MOVE, 1)
    mob:timer(500, function(mobArg)
        local target = mobArg:getTarget()
        if not target then
            mobArg:setMobMod(xi.mobMod.NO_MOVE, 0)
            return
        end

        local targetX, targetY, targetZ = target:getXPos(), target:getYPos(), target:getZPos()
        local offsetX = math.randomInt(-2, 2)
        local offsetZ = math.randomInt(-2, 2)
        mobArg:setStatus(xi.status.INVISIBLE)
        mobArg:setPos(targetX + offsetX, targetY, targetZ + offsetZ, target:getRotPos())

        mobArg:timer(500, function(mobArg2)
            if not mobArg2 then
                return
            end

            mobArg2:setStatus(xi.status.UPDATE)
            mobArg2:setMobMod(xi.mobMod.NO_MOVE, 0)
        end)
    end)
end

entity.onMobFight = function(mob, target)
    local currentTime = GetSystemTime()
    local readyTime   = mob:getLocalVar('perfectDodgeReady')
    local usedSteps   = mob:getLocalVar('perfectDodgeSteps')
    local hasStep     = math.floor((105 - mob:getHPP()) / 20) > usedSteps

    -- Each one earns a Perfect Dodge at 85 percent HP and at every 20 percent below it.
    -- With no step left, it comes 169 seconds after the pop, then 200 seconds after the last one.
    -- Capture needed. Fitted to three retail fights.
    if
        currentTime >= readyTime and
        (hasStep or currentTime >= readyTime + 169)
    then
        if hasStep then
            mob:setLocalVar('perfectDodgeSteps', usedSteps + 1)
        end

        mob:useMobAbility(xi.mobSkill.PERFECT_DODGE_1)
        mob:setLocalVar('perfectDodgeReady', currentTime + 31)

        -- The other one uses it at the same time.
        local prudenceId    = ID.mob.JAILER_OF_PRUDENCE
        local otherPrudence = mob:getID() == prudenceId and GetMobByID(prudenceId + 1) or GetMobByID(prudenceId)
        if otherPrudence and otherPrudence:isAlive() then
            otherPrudence:useMobAbility(xi.mobSkill.PERFECT_DODGE_1)
            otherPrudence:setLocalVar('perfectDodgeReady', currentTime + 31)
        end
    end

    -- Track target changes and teleport logic during Perfect Dodge
    if target and mob:hasStatusEffect(xi.effect.PERFECT_DODGE) then
        local previousTarget = mob:getLocalVar('previousTarget')
        local currentTargetId = target:getID()
        local targetSwitched = currentTargetId ~= previousTarget and currentTargetId > 0

        if targetSwitched then
            if
                mob:checkDistance(target) > mob:getMeleeRange(target)
            then
                teleportToTarget(mob)
            end

            mob:setLocalVar('previousTarget', currentTargetId)
        end
    end
end

entity.onMobDeath = function(mob, player, optParams)
    local mobId = mob:getID()
    local prudenceId = ID.mob.JAILER_OF_PRUDENCE

    if player then
        local count = player:getLocalVar('prudenceCount')

        if
            mobId == prudenceId or
            mobId == prudenceId + 1
        then
            player:setLocalVar('prudenceCount', count + 1)
        end

        if count >= 2 and player:hasEminenceRecord(770) then
            xi.roe.onRecordTrigger(player, 770)
            player:setLocalVar('prudenceCount', 0)
        end
    end

    if optParams.isKiller or optParams.noKiller then
        local targetMobId = mobId == prudenceId and prudenceId + 1 or prudenceId
        local targetPrudence = GetMobByID(targetMobId)

        if targetPrudence then
            targetPrudence:setMobMod(xi.mobMod.NO_DROPS, 0)
            targetPrudence:setAnimationSub(3) -- Mouth Open
            targetPrudence:setMod(xi.mod.TRIPLE_ATTACK, 100)
            targetPrudence:addMod(xi.mod.ATTP, 100)
            targetPrudence:delMod(xi.mod.DEFP, 33)
        end
    end
end

return entity
