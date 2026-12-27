-----------------------------------
-- Area: Al'Taieu
--  HNM: Absolute Virtue
-- !pos 461.266 -1.643 -580.192 33
-- !exec SpawnMob(zones[xi.zone.ALTAIEU].mob.ABSOLUTE_VIRTUE)
-----------------------------------
local ID = zones[xi.zone.ALTAIEU]
-----------------------------------
--[[
    misc sources:
    http://rukenshin.livejournal.com/15173.html

    Post-nerf HP: 11k heal at 95% HP. 11000 / (1 - .95) = 220,000
    http://home.eyesonff.com/showthread.php/80870-Absolute-Virtue-Beaten

    Stats: +100 MDB, +132 MAB
    https://www.bluegartr.com/threads/81211-Absolute-Virtue-Information-(OP-Updated)

    - Near instant to instant fast cast
    - Enhanced Movement Speed (~150%)
    - Immune to all enfeebles except Shadowbind, Elemental DoTs, Dia, and Bio [?? - any other exceptions?]
    - Quickly gains resistance to Souleater damage (September '08 patch)
    - Resists Modus Veritas (October '09 patch)

    In addition to the magic defense bonus +100 outlined earlier, AV has a general all damage types reduced that gradually
    increases as its current HP decreases. This applies to all forms of damage - magic, physical, and even non-elemental
    such as Shield Bash. This damage reduction seems to increase proportionally to its remaining HP%
    (for instance, at 50% HP, it has roughly -50% damage taken on top of MDB). It is unknown how this modifier works at extremely
    low HP, since if this reduction remained linear, at 1% HP, it would have 99% damage reduction (virtually unkillable).

    TODO:
    - Remove magic numbers
    - Replace all var strings with table entries
    - Move 'JoL_Qn_xzomit_Killed' tracking onto xi.av object instead of local vars
    - Move 'JoL_Qn_hpemde_Killed' tracking onto xi.av object instead of local vars
    - Give all variables better names
    - Address all inline TODOs
    - Align and format file
]]

-----------------------------------
-- Helper Functions, Tables, etc.
-----------------------------------

-- instead of storing a bunch of numeric vars we will store a global object
xi = xi or {}
xi.av = xi.av or {}

-- While this flag is in place, AV's won't drop any loot. Sorry!
xi.av.experimental = true

-- Set to true to get local debug prints about AV's behavior
local debugAV = false
local avdebug = utils.getDebugPlayerPrinter(debugAV)

local combos =
{
    [xi.mobSkill.CHAINSPELL_1    ] = { xi.mobSkill.CHAINSPELL_1,     xi.mobSkill.MANAFONT_1,     { xi.mobSkill.CHAINSPELL_1, xi.mobSkill.SOUL_VOICE_1 } },
    [xi.mobSkill.MIGHTY_STRIKES_1] = { xi.mobSkill.MIGHTY_STRIKES_1, xi.mobSkill.HUNDRED_FISTS_1                                          },
    [xi.mobSkill.MEIKYO_SHISUI_1 ] = { xi.mobSkill.MEIKYO_SHISUI_1,  xi.mobSkill.EES_AERN,     xi.mobSkill.EES_AERN,     xi.mobSkill.EES_AERN     },
    [xi.mobSkill.INVINCIBLE_1    ] = { xi.mobSkill.INVINCIBLE_1,     xi.mobSkill.BENEDICTION_1,  xi.mobSkill.MIJIN_GAKURE_1                      },
    [xi.mobSkill.CALL_WYVERN_1   ] = { xi.mobSkill.CALL_WYVERN_1,    xi.mobSkill.FAMILIAR_1,     xi.mobSkill.ASTRAL_FLOW_1                       },
}

local handleDamageResists = function(mob)
    local nextThreehold = mob:getLocalVar('dmgThreshold')
    local currentHPP    = mob:getHPP()

    if currentHPP <= nextThreehold then
        local dmg = (100 - currentHPP) * -100 -- This modifiers are base 10000
        mob:setMod(xi.mod.UDMGPHYS, dmg)
        mob:setMod(xi.mod.UDMGRANGE, dmg)
        mob:setMod(xi.mod.UDMGMAGIC, dmg)
        mob:setMod(xi.mod.UDMGBREATH, dmg)
        mob:setLocalVar('dmgThreshold', nextThreehold - 10)
    end
end

local playerAbilityToMobSP =
{
    [xi.jobAbility.MIGHTY_STRIKES] = xi.mobSkill.MIGHTY_STRIKES_1,
    [xi.jobAbility.HUNDRED_FISTS ] = xi.mobSkill.HUNDRED_FISTS_1,
    [xi.jobAbility.BENEDICTION   ] = xi.mobSkill.BENEDICTION_1,
    [xi.jobAbility.MANAFONT      ] = xi.mobSkill.MANAFONT_1,
    [xi.jobAbility.CHAINSPELL    ] = xi.mobSkill.CHAINSPELL_1,
    [xi.jobAbility.PERFECT_DODGE ] = xi.mobSkill.PERFECT_DODGE_1,
    [xi.jobAbility.INVINCIBLE    ] = xi.mobSkill.INVINCIBLE_1,
    [xi.jobAbility.BLOOD_WEAPON  ] = xi.mobSkill.BLOOD_WEAPON_1,
    [xi.jobAbility.FAMILIAR      ] = xi.mobSkill.FAMILIAR_1,
    [xi.jobAbility.SOUL_VOICE    ] = xi.mobSkill.SOUL_VOICE_1,
    [xi.jobAbility.EAGLE_EYE_SHOT] = xi.mobSkill.EES_AERN,
    [xi.jobAbility.MEIKYO_SHISUI ] = xi.mobSkill.MEIKYO_SHISUI_1,
    [xi.jobAbility.MIJIN_GAKURE  ] = xi.mobSkill.MIJIN_GAKURE_1,
    [xi.jobAbility.ASTRAL_FLOW   ] = xi.mobSkill.ASTRAL_FLOW_1,
    [xi.jobAbility.CALL_WYVERN   ] = xi.mobSkill.CALL_WYVERN_1,
}

local isLocked = function(sp)
    if #xi.av.sps == 0 then
        return true
    end

    for _, jsa in ipairs(xi.av.sps) do
        if sp == jsa then
            return false
        end
    end

    return true
end

local lock = function(sp)
    for i, jsa in ipairs(xi.av.sps) do
        if jsa == sp then
            avdebug(string.format('locked: %d', sp))
            table.remove(xi.av.sps, i)
            break
        end
    end

    for i, jsa in ipairs(xi.av.braceletsps) do
        if jsa == sp then
            table.remove(xi.av.braceletsps, i)
            break
        end
    end
end

-- TODO: handle pets and pet sp abilities
local handleSP = function(mob)
    local now = GetSystemTime()
    if now > xi.av.nextsp then
        if xi.av.bracelets and #xi.av.braceletsps ~= 0 then
            local trigger = xi.av.braceletsps[math.randomInt(1, #xi.av.braceletsps)]
            local combo = combos[trigger]
            if trigger == xi.mobSkill.CHAINSPELL_1 then
                combo = combos[math.randomInt(1, 2)]
            end

            for _, jsa in ipairs(combo) do
                if not isLocked(jsa) then
                    mob:setLocalVar(string.format('sp_%u', jsa), GetSystemTime())
                    avdebug(string.format('%s using %d', mob:getName(), jsa))
                    mob:useMobAbility(jsa)
                end
            end
        elseif #xi.av.sps ~= 0 then
            local sp = xi.av.sps[math.randomInt(1, #xi.av.sps)]
            mob:setLocalVar(string.format('sp_%u', sp), GetSystemTime())
            avdebug(string.format('%s using %d', mob:getName(), sp))
            mob:useMobAbility(sp)
        end

        -- TODO: minimum should be max of 2hr combos length
        xi.av.nextsp = now + math.randomInt(45, 90)
    end
end

-----------------------------------
-- AV Entity Hooks
-----------------------------------

---@type TMobEntity
local entity = {}

entity.onMobInitialize = function(mob)
    mob:setMobMod(xi.mobMod.ABILITY_RESPONSE, 1)
    mob:setMobMod(xi.mobMod.AOE_HIT_ALL, 1)
    mob:setMobMod(xi.mobMod.IDLE_DESPAWN, 180)

    --[[
    mob:setMobMod(xi.mobMod.MAGIC_COOL, 20)
    mob:setMod(xi.mod.SOULEATERRES, 4)
    mob:setMod(xi.mod.UFASTCAST, 100)
    mob:setMod(xi.mod.MAIN_DMG_RATING, 150)
    mob:setMod(xi.mod.ATT, 300)
    mob:setMod(xi.mod.DEF, 300)
    mob:setMod(xi.mod.MATT, 132)
    mob:setMod(xi.mod.MDEF, 200)
    mob:setMod(xi.mod.REFRESH, 500)
    mob:setMod(xi.mod.REGAIN, 200)

    mob:addImmunity(xi.immunity.SLEEP)
    mob:addImmunity(xi.immunity.GRAVITY)
    mob:addImmunity(xi.immunity.BIND)
    mob:addImmunity(xi.immunity.STUN)
    mob:addImmunity(xi.immunity.SILENCE)
    mob:addImmunity(xi.immunity.PARALYZE)
    mob:addImmunity(xi.immunity.BLIND)
    mob:addImmunity(xi.immunity.SLOW)
    mob:addImmunity(xi.immunity.POISON)
    mob:addImmunity(xi.immunity.ELEGY)
    mob:addImmunity(xi.immunity.REQUIEM)

    mob:speed(60)
    ]]--
end

entity.onMobSpawn = function(mob)
    -- reset av
    mob:setAnimationSub(1)

    if xi.av.experimental then
        mob:setMobMod(xi.mobMod.NO_DROPS, 1)
    end

    xi.av.regen = 250
    xi.av.bracelets = false
    xi.av.locks = {}
    xi.av.sps =
    {
        xi.mobSkill.MIGHTY_STRIKES_1,
        xi.mobSkill.BENEDICTION_1,
        xi.mobSkill.HUNDRED_FISTS_1,
        xi.mobSkill.MANAFONT_1,
        xi.mobSkill.CHAINSPELL_1,
        xi.mobSkill.PERFECT_DODGE_1, -- no combo
        xi.mobSkill.INVINCIBLE_1,
        xi.mobSkill.BLOOD_WEAPON_1, -- no combo
        xi.mobSkill.SOUL_VOICE_1,
        xi.mobSkill.MEIKYO_SHISUI_1,
        xi.mobSkill.MIJIN_GAKURE_1,
        xi.mobSkill.EES_AERN,
        xi.mobSkill.CALL_WYVERN_1,
        xi.mobSkill.FAMILIAR_1,
        xi.mobSkill.ASTRAL_FLOW_1,
    }

    xi.av.braceletsps =
    {
        xi.mobSkill.CHAINSPELL_1,
        xi.mobSkill.MIGHTY_STRIKES_1,
        xi.mobSkill.MEIKYO_SHISUI_1,
        xi.mobSkill.INVINCIBLE_1,
        xi.mobSkill.CALL_WYVERN_1,
    }

    -- Special check for regen modification by JoL pets killed
    local jol = GetMobByID(ID.mob.JAILER_OF_LOVE)
    if jol ~= nil then
        if jol:getLocalVar('JoL_Qn_xzomit_Killed') == 9 then
            mob:addMod(xi.mod.REGEN, 125)
        end

        if jol:getLocalVar('JoL_Qn_hpemde_Killed') == 9 then
            mob:addMod(xi.mod.REGEN, 125)
        end
    end

    -- base regen by day/element
    mob:addMod(xi.mod.REGEN, 250)

    --[[
    mob:setMod(xi.mod.UDMGPHYS, 0)
    mob:setMod(xi.mod.UDMGRANGE, 0)
    mob:setMod(xi.mod.UDMGMAGIC, 0)
    mob:setMod(xi.mod.UDMGBREATH, 0)
    mob:setLocalVar('dmgThreshold', 90)
    ]]--
end

entity.onMobEngage = function(mob, target)
    xi.av.nextsp = GetSystemTime() + math.randomInt(45, 90)
end

entity.onPlayerAbilityUse = function(mob, player, ability)
    avdebug(string.format('%s used ability: %s', player:getName(), ability:getName()))
    local abilityID = ability:getID()
    local sp = playerAbilityToMobSP[abilityID]
    if sp ~= nil and player:checkDistance(mob) <= 15 then
        local now = GetSystemTime()
        local used = mob:getLocalVar(string.format('sp_%u', sp))
        local lockWindowTime = 3 -- Just over 1x game tick
        if used ~= 0 and now < used + lockWindowTime then
            avdebug(string.format('%s used within lock window, trying to lock!', ability:getName()))
            lock(sp)
        end
    end
end

-- TODO: make AV and JoL pets link to mobs current target when idle
entity.onMobFight = function(mob)
    handleDamageResists(mob) -- damage taken scales with HP
    handleSP(mob) -- AV has complex special ability logic

    if not xi.av.bracelets and mob:getHPP() <= 60 then
        mob:queue(0, function(mobArg)
            mobArg:setAnimationSub(2)
            mobArg:stun(2000)

            mobArg:addMod(xi.mod.STR, 50)
            mobArg:addMod(xi.mod.DEX, 50)
            mobArg:addMod(xi.mod.VIT, 50)
            mobArg:addMod(xi.mod.AGI, 50)
            mobArg:addMod(xi.mod.INT, 50)
            mobArg:addMod(xi.mod.MND, 50)
            mobArg:addMod(xi.mod.CHR, 50)
            mobArg:addMod(xi.mod.ATT, 300)
            mobArg:addMod(xi.mod.MATT, 50)

            xi.av.bracelets = true
        end)
    end
end

entity.onSpellPrecast = function(mob, spell)
    if spell:getID() == xi.magic.spell.METEOR then
        spell:setAoE(xi.magic.aoe.RADIAL)
        spell:setRadius(30)
        spell:setAnimation(280) -- AoE Meteor Animation
    end
end

entity.onMagicHit = function(caster, target, spell)
    if
        spell:getSkillType() == xi.skill.ELEMENTAL_MAGIC and
        xi.av.regen >= 2 and xi.av.regen <= 48
    then
        local isCasterPCOrPet = caster:isPC() or caster:isPet()
        if
            VanadielDayElement() == spell:getElement() and
            isCasterPCOrPet
        then
            xi.av.regen = xi.av.regen - 2
            target:delMod(xi.mod.REGEN, 2)
        else
            xi.av.regen = xi.av.regen + 2
            target:addMod(xi.mod.REGEN, 2)
        end
    end
end

entity.onMobDeath = function(mob, player, optParams)
    local firstCall = optParams.isKiller or optParams.noKiller
    if firstCall then
        local mobid = mob:getID()
        for i = 1, 6 do
            DespawnMob(mobid + i)
        end
    end
end

entity.onMobDespawn = function(mob)
    local mobid = mob:getID()
    for i = 1, 6 do
        DespawnMob(mobid + i)
    end
end

return entity
