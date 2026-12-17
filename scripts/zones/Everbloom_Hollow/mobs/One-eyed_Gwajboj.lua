-----------------------------------
-- Area: Everbloom Hollow
--   NM: One-eyed Gwajboj
-- Involved in Mission: A Nation on the Brink (WOTG 14)
-- !instance 8603
-----------------------------------
local ID = zones[xi.zone.EVERBLOOM_HOLLOW]
-----------------------------------
---@type TMobEntity
local entity = {}

local vars =
{
    USED_INVINCIBLE    = 'UsedInvincible',
    NEXT_BATTLE_DANCE  = 'NextBattleDance',
    BATTLE_DANCE_SHOUT = 'BattleDanceShout',
}

entity.onMobEngage = function(mob, target)
    mob:setLocalVar(vars.NEXT_BATTLE_DANCE, 2)
end

-- He dances every few seconds regardless of TP.
entity.onMobFight = function(mob, target)
    if xi.combat.behavior.isEntityBusy(mob) then
        return
    end

    local battleTime = mob:getBattleTime()

    -- Once, under 80% HP, and he holds his dances while it lasts.
    if mob:getLocalVar(vars.USED_INVINCIBLE) == 0 and mob:getHPP() < 80 then
        mob:setLocalVar(vars.USED_INVINCIBLE, 1)
        mob:setLocalVar(vars.NEXT_BATTLE_DANCE, battleTime + 30)
        mob:messageText(mob, ID.text.GWAJBOJ_INVINCIBLE)
        mob:useMobAbility(xi.mobSkill.INVINCIBLE_1)
    elseif battleTime >= mob:getLocalVar(vars.NEXT_BATTLE_DANCE) then
        local shout = mob:getLocalVar(vars.BATTLE_DANCE_SHOUT)

        -- He calls out every other Battle Dance, counting readyings that get interrupted.
        if shout == 0 then
            mob:messageText(mob, ID.text.GWAJBOJ_BATTLE_DANCE)
        end

        mob:setLocalVar(vars.BATTLE_DANCE_SHOUT, 1 - shout)
        mob:setLocalVar(vars.NEXT_BATTLE_DANCE, battleTime + math.randomInt(5, 8))
        mob:useMobAbility(xi.mobSkill.BATTLE_DANCE)
    end
end

entity.onMobMobskillChoose = function(mob, target, skillId)
    return xi.mobSkill.BATTLE_DANCE
end

entity.onMobDeath = function(mob, player, optParams)
    if not optParams.isKiller and not optParams.noKiller then
        return
    end

    local instance = mob:getInstance()
    if not instance then
        return
    end

    mob:messageText(mob, ID.text.GWAJBOJ_DEFEATED)
    instance:complete()
end

return entity
