-----------------------------------
-- Area: Ilrusi Atoll
--  Mob: Fallen Imperial Trooper
-- Involved in Assault: Lamia No.13
-----------------------------------
local ID = zones[xi.zone.ILRUSI_ATOLL]
-----------------------------------
---@type TMobEntity
local entity = {}

entity.onMobInitialize = function(mob)
    mob:setMod(xi.mod.HPP, 30)
    xi.assault.contents[xi.assault.mission.LAMIA_NO_13].addListeners(mob)
end

entity.onMobSpawn = function(mob)
    xi.assault.adjustMobLevel(mob)

    mob:setMod(xi.mod.REGAIN, 20)
    mob:setMod(xi.mod.REGEN, math.floor(mob:getMaxHP() / 1000))
    mob:setMobMod(xi.mobMod.RUN_SPEED_MULT, 150)
    mob:setMobMod(xi.mobMod.MAGIC_COOL, 44)

    -- Trails 5 yalms behind Lamia.
    mob:setMobMod(xi.mobMod.FOLLOW_LEASH_RANGE, 5)
    mob:setMobMod(xi.mobMod.FOLLOW_STOP_RANGE, 5)

    xi.assault.contents[xi.assault.mission.LAMIA_NO_13].charmAdd(mob)
end

-- Follows Lamia while idle and on her side.
entity.onMobRoam = function(mob)
    if
        mob:hasFollowTarget() or
        mob:getAllegiance() ~= xi.allegiance.MOB
    then
        return
    end

    local lamia = GetMobByID(ID.mob.LAMIA_NO13, mob:getInstance())
    if lamia and lamia:isAlive() then
        mob:follow(lamia, xi.followType.ROAM)
    end
end

-- Walks Lamia's walkways once freed.
entity.onMobRoamAction = function(mob)
    xi.assault.contents[xi.assault.mission.LAMIA_NO_13].walkToTurnSpot(mob)
end

-- Adds move at speed 60 out of combat and run at 100 in it.
entity.onMobEngage = function(mob, target)
    mob:setMobMod(xi.mobMod.RUN_SPEED_MULT, 250)

    -- Casts as soon as it engages, whatever its last cast.
    mob:castSpell(entity.onMobSpellChoose(mob, target))
end

entity.onMobDisengage = function(mob)
    mob:setMobMod(xi.mobMod.RUN_SPEED_MULT, 150)
end

entity.onMobFight = function(mob, target)
    xi.assault.contents[xi.assault.mission.LAMIA_NO_13].pullLamia(mob, target)
end

-- A spell that frees an idle add still pulls Lamia.
entity.onMagicHit = function(caster, target, spell)
    xi.assault.contents[xi.assault.mission.LAMIA_NO_13].pullLamia(target, caster)
end

-- Capture needed. The spell list comes from uncapped runs.
entity.onMobSpellChoose = function(mob, target, spellId)
    local spellList =
    {
        [ 1] = { xi.magic.spell.STUN,        target, false, xi.action.type.ENFEEBLING_TARGET, xi.effect.STUN,     0, 100 },
        [ 2] = { xi.magic.spell.SLEEP_II,    target, false, xi.action.type.ENFEEBLING_TARGET, xi.effect.SLEEP_I,  2, 100 },
        [ 3] = { xi.magic.spell.BIND,        target, false, xi.action.type.ENFEEBLING_TARGET, xi.effect.BIND,     0, 100 },
        [ 4] = { xi.magic.spell.POISON_II,   target, false, xi.action.type.ENFEEBLING_TARGET, xi.effect.POISON,   2, 100 },
        [ 5] = { xi.magic.spell.BIO_II,      target, false, xi.action.type.ENFEEBLING_TARGET, xi.effect.BIO,      4, 100 },
        [ 6] = { xi.magic.spell.ABSORB_STR,  target, false, xi.action.type.ENFEEBLING_TARGET, xi.effect.STR_DOWN, 0, 100 },
        [ 7] = { xi.magic.spell.ABSORB_DEX,  target, false, xi.action.type.ENFEEBLING_TARGET, xi.effect.DEX_DOWN, 0, 100 },
        [ 8] = { xi.magic.spell.ABSORB_AGI,  target, false, xi.action.type.ENFEEBLING_TARGET, xi.effect.AGI_DOWN, 0, 100 },
        [ 9] = { xi.magic.spell.ABSORB_INT,  target, false, xi.action.type.ENFEEBLING_TARGET, xi.effect.INT_DOWN, 0, 100 },
        [10] = { xi.magic.spell.ABSORB_TP,   target, false, xi.action.type.DAMAGE_TARGET,     nil,                0, 100 },
        [11] = { xi.magic.spell.DRAIN,       target, false, xi.action.type.DRAIN_HP,          nil,                0, 100 },
        [12] = { xi.magic.spell.ASPIR,       target, false, xi.action.type.DAMAGE_TARGET,     nil,                0, 100 },
        [13] = { xi.magic.spell.STONE_II,    target, false, xi.action.type.DAMAGE_TARGET,     nil,                0, 100 },
        [14] = { xi.magic.spell.WATER_II,    target, false, xi.action.type.DAMAGE_TARGET,     nil,                0, 100 },
        [15] = { xi.magic.spell.AERO_II,     target, false, xi.action.type.DAMAGE_TARGET,     nil,                0, 100 },
        [16] = { xi.magic.spell.BLIZZARD_II, target, false, xi.action.type.DAMAGE_TARGET,     nil,                0, 100 },
        [17] = { xi.magic.spell.THUNDER_II,  target, false, xi.action.type.DAMAGE_TARGET,     nil,                0, 100 },
    }

    return xi.combat.behavior.chooseAction(mob, target, nil, spellList)
end

return entity
