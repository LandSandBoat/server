-----------------------------------
-- Blue Magic utilities
-- Used for Blue Magic spells.
-- https://docs.google.com/spreadsheets/d/1UdAmVJwx8zCcDQ0KM4uJd-IxbUBEHBvys3jWpmDfrF0/edit?gid=909381162#gid=909381162
-----------------------------------
require('scripts/globals/magic')
require('scripts/globals/mobskills')
require('scripts/globals/spells/damage_spell')
-----------------------------------
xi = xi or {}
xi.spells = xi.spells or {}
xi.spells.blue = xi.spells.blue or {}
-----------------------------------

-- The TP modifier (currently unused)
---@enum xi.spells.blue.tpMod
xi.spells.blue.tpMod =
{
    NONE          = 0,
    CRITICAL      = 1,
    DAMAGE        = 2,
    ACC           = 3,
    ATTACK        = 4,
    DURATION      = 5,
    EFFECT_CHANCE = 6,
}

-----------------------------------
-- Local functions
-----------------------------------

-- Get alpha (level-dependent multiplier on WSC)
local function calculateAlpha(level)
    if level <= 60 then
        return math.ceil(100 - level / 6) / 100
    elseif level <= 75 then
        return math.ceil(100 - (level - 40) / 2) / 100
    else
        return 0.83
    end
end

-- Get WSC
local function calculateWSC(attacker, params)
    local alpha  = calculateAlpha(attacker:getMainLvl())
    local wscSTR = attacker:getStat(xi.mod.STR) * params.str_wsc
    local wscDEX = attacker:getStat(xi.mod.DEX) * params.dex_wsc
    local wscVIT = attacker:getStat(xi.mod.VIT) * params.vit_wsc
    local wscAGI = attacker:getStat(xi.mod.AGI) * params.agi_wsc
    local wscINT = attacker:getStat(xi.mod.INT) * params.int_wsc
    local wscMND = attacker:getStat(xi.mod.MND) * params.mnd_wsc
    local wscCHR = attacker:getStat(xi.mod.CHR) * params.chr_wsc

    local wsc = (wscSTR + wscDEX + wscVIT + wscAGI + wscINT + wscMND + wscCHR) * alpha

    return wsc
end

-- Get the fTP multiplier (by applying 2 straight lines between ftp0-ftp1500 and ftp1500-ftp3000)
xi.spells.blue.calculatefTP = function(tp, ftp0, ftp1500, ftp3000)
    tp = utils.clamp(tp, 0, 3000)

    if tp >= 1500 then
        return ftp1500 + (ftp3000 - ftp1500) * (tp - 1500) / 1500
    else
        return ftp0 + (ftp1500 - ftp0) * tp / 1500
    end
end

-- https://docs.google.com/spreadsheets/d/1UdAmVJwx8zCcDQ0KM4uJd-IxbUBEHBvys3jWpmDfrF0/edit?gid=1069646548#gid=1069646548&range=V30
---@param dSTR number
---@param level number
local function calculatefSTR(dSTR, level)
    if dSTR > 2 then
        return math.floor(math.min((dSTR + 4) / 4, math.floor((level / 5) + 7)))
    else
        return math.floor(math.max((dSTR + 8) / 4, (math.floor((level / 5) - 1) * -1)))
    end
end

-- https://docs.google.com/spreadsheets/d/1UdAmVJwx8zCcDQ0KM4uJd-IxbUBEHBvys3jWpmDfrF0/edit?gid=1069646548#gid=1069646548&range=S30
---@param dSTR number
---@param level number
local function calculatefSTR2(dSTR, level)
    if dSTR > 24 then
        return math.floor(math.min((dSTR + 4) / 2, (math.floor((level / 5) + 7) * 2)))
    elseif dSTR > 2 then
        return math.floor((dSTR + 6) / 4)
    elseif dSTR > -21 then
        return math.floor((dSTR + 8) / 4)
    else
        return math.floor(math.max((dSTR + 10) / 4, (math.floor((level / 5) - 1) * -2)))
    end
end

-- Get hitrate
local function calculateHitrate(attacker, target, bonusacc)
    if
        target:hasStatusEffect(xi.effect.PERFECT_DODGE) or
        target:hasStatusEffect(xi.effect.ALL_MISS)
    then
        return -1
    end

    -- your mainhand may not be a sword, so hit rate would vary here
    -- TODO: verify hit rate of physical blue magic with different weapons

    return xi.combat.physicalHitRate.getPhysicalHitRate(attacker, target, bonusacc + attacker:getMerit(xi.merit.PHYSICAL_POTENCY) * 2, xi.attackAnimation.RIGHT_ATTACK, false)
end

-- Consecutive Elemental Damage Penalty. Most commonly known as "Nuke Wall".
-- NOTE: Duplicate of the same function in damage_spell.lua, until Blue magic gets rewritten.
local function calculateNukeWallFactor(target, spellElement, finalDamage)
    -- Initial check.
    if
        not target:isNM() or               -- Target is not an NM.
        spellElement <= xi.element.NONE or -- Action isn't elemental.
        finalDamage < 0                    -- Action heals target.
    then
        return 1
    end

    -----------------------------------
    -- Fetch current wall potency and math based on time and Ruake
    -----------------------------------
    local potency = 0
    local effect  = target:getStatusEffect(xi.effect.NUKE_WALL)

    if effect then
        -- Current nuke wall effect.
        potency = effect:getPower()

        -- Effect potency is reduced by 20% after 1 second and remains stable for the remaining time, unless refreshed.
        if effect:getTimeRemaining() <= 4000 then
            potency = utils.clamp(potency - 2000, 0, 4000) -- Potency is reduced by 2000 (20%) after first second has happened. Can't go below 0.
        end

        -- Rayke effect.
        if target:hasStatusEffect(xi.effect.RAYKE) then
            local raykeSubpower = target:getStatusEffect(xi.effect.RAYKE):getSubPower()

            -- current bit size of subPower is 16 bits, 4*4 = 16
            -- Step from 0 to 16 in increments of 4...
            for i = 0, 16, 4 do
                -- If element is bitpacked into rayke subeffect...
                if bit.band(bit.rshift(raykeSubpower, i), 0xF) == spellElement then
                    potency = math.floor(potency / 2)

                    break
                end
            end
        end

        target:delStatusEffectSilent(xi.effect.NUKE_WALL)
    end

    -----------------------------------
    -- Calculate new potency after this nuke and renew effect.
    -----------------------------------
    -- Calculate damage needed to reach the potency cap (4000). The lower the level, the easier to hit potency cap.
    local damageCap = target:getMainLvl() * 21 + 500

    -- Calculate new potency, based on existing potency and damage dealt (compared to mob level).
    local finalPotency = utils.clamp(math.floor(4000 * finalDamage / damageCap) + potency, 0, 4000)

    -- Renew status effect without messages.
    target:addStatusEffect(xi.effect.NUKE_WALL, { power = finalPotency, duration = 5, origin = target, icon = 0, subPower = spellElement })

    -----------------------------------
    -- We return JUST the factor based on previous nuke. This nuke only affects the next one.
    -----------------------------------
    return 1 - potency / 10000
end

---@param caster CBaseEntity
---@param target CBaseEntity
---@param params blueSkillParams
---@return number
local calculateCritChance = function(caster, target, params)
    if
        params.critChance ~= nil and
        (params.hasAzureLore or
        params.hasEfflux or
        params.hasChainAffinity)
    then
        -- native blue magic crit rate is 0%. Remove 5% on input.
        -- https://docs.google.com/spreadsheets/d/1UdAmVJwx8zCcDQ0KM4uJd-IxbUBEHBvys3jWpmDfrF0/edit?gid=1069646548#gid=1069646548&range=S8:Y8
        local nativecrit = xi.combat.physical.calculateSwingCriticalRate(caster, target, 0, xi.slot.MAIN) - 0.05

        return utils.clamp(params.critChance / 100 + nativecrit, 0.00, 1.0)
    end

    return 0
end

---@param caster CBaseEntity
---@param params blueSkillParams
---@return number
local getTPBonus = function(caster, params)
    local tp = 0

    -- Efflux acts like a 1k tp Chain Affinity
    -- With Chain Affinity, this is effectively TP bonus +1000.
    if params.hasEfflux then
        tp = 1000 -- TOOD: add Efflux bonus gear as mod
    end

    if params.hasChainAffinity then
        tp = tp + caster:getTP() + caster:getMerit(xi.merit.ENCHAINMENT)
        tp = utils.clamp(tp, 0, 3000)
    end

    return tp
end

---@param caster CBaseEntity
---@param params blueSkillParams
---@return number
local getWSCBonuses = function(caster, params)
    local bonusWSC = 0

    -- BLU AF3 bonus (triples the base WSC when it procs)
    if math.randomInt(1, 100) <= caster:getMod(xi.mod.AUGMENT_BLU_MAGIC) then
        bonusWSC = 2
    end

    if params.hasChainAffinity then
        bonusWSC = bonusWSC + 1 -- Chain Affinity doubles base WSC
    end

    return bonusWSC
end

---@param caster CBaseEntity
---@param target CBaseEntity
---@param spell CSpell
---@param params blueSkillParams
---@param isCannonball boolean
---@return number
local function getPhysicalBlueMagicBaseDamage(caster, target, spell, params, isCannonball)
    local skill      = caster:getSkillLevel(xi.skill.BLUE_MAGIC)
    local multiplier = 1
    local extraDmg   = 0

    if params.hasEfflux then
        multiplier = 1.5
    end

    if params.hasChainAffinity then
        extraDmg = caster:getMod(xi.mod.ENHANCES_CHAIN_AFFINITY)
    end

    -- TODO: verify the chain affinity bonus is supposed to be multiplied here.
    -- There's no documentation on it doing that and ilvl gear plainly states +X
    local baseDamage = (math.floor(skill * 0.11) * 2 + 3) * multiplier + extraDmg

    baseDamage = utils.clamp(baseDamage, 0, params.baseDamageCap)

     -- fSTR
    local dSTR = caster:getStat(xi.mod.STR) - target:getStat(xi.mod.VIT)
    local fStr = 0

    if params.attackType and params.attackType == xi.attackType.RANGED then
        fStr = calculatefSTR2(dSTR, caster:getMainLvl())
    else
        fStr = calculatefSTR(dSTR, caster:getMainLvl())
    end

    -- Cannonball specifically is capped to 22 fSTR
    if isCannonball then
        fStr = math.min(fStr, 22)
    end

    -- WSC
    local wsc        = calculateWSC(caster, params)
    local bonusWSC   = getWSCBonuses(caster, params)

    wsc = wsc + wsc * bonusWSC -- Bonus WSC from AF3/CA

    -- Final D
    return math.floor(baseDamage + fStr + wsc)
end

---@class blueReturnInfo
---@field damage number
---@field hybridDamage number
---@field hitsLanded number
---@field attackType xi.attackType
---@field damageType xi.damageType
---@field hybridAttackType xi.physicalAttackType
---@field hybridDamageType xi.damageType
---@field isCritical boolean
---@field hitData physicalHitInfo

---@params params blueSkillParams
---@return blueReturnInfo
local function getDefaultReturnInfo(params)
    local returnInfo = {}

    -- Initialize return structure
    returnInfo.damage           = 0
    returnInfo.hybridDamage     = 0
    returnInfo.hitsLanded       = 0
    returnInfo.attackType       = params.attackType
    returnInfo.damageType       = params.damageType
    returnInfo.hybridAttackType = xi.attackType.NONE
    returnInfo.hybridDamageType = xi.damageType.NONE
    returnInfo.isCritical       = false
    returnInfo.hitData          = {}

    return returnInfo
end

---@params caster BaseEnitity
---@params params blueSkillParams
---@params attackMultiplier number
---@params isCannonball boolean
---@return table
local function getDefaultHitParams(caster, params, attackMultiplier, isCannonball)
    ----------------------------------
    -- Params for the individual hits
    ----------------------------------
    local hitParams =
    {
        hitNumber            = 0,
        attackType           = params.attackType,
        damageType           = params.damageType,
        skipStoneskin        = false,
        canCrit              = params.critChance > 0,
        weaponType           = xi.skill.NONE,
        tpValue              = 0,
        attackMultiplier     = attackMultiplier,
        critModTable         = { 0, 0, 0 },
        applyLevelCorrection = xi.data.levelCorrection.isLevelCorrectedZone(caster),
        isCannonball         = isCannonball,
        ignoreDefense        = false,
        ignoreDefenseFactor  = nil, -- If the table exists, it ignores defense
        skipPDIF             = false,
        skipParry            = params.skipParry,
        skipGuard            = params.skipGuard,
        skipBlock            = params.skipBlock,
    }

    return hitParams
end

-- helper function to handle a single hit and check for parrying, guarding, and blocking
---@param caster CBaseEntity
---@param target CBaseEntity
---@param baseHitDamage number
---@param params physicalMobSkillHitParams
---@param isSneakAttack boolean
---@param critChance number
---@param action CAction
---@return physicalHitInfo
local handleSinglePhysicalHit = function(caster, target, baseHitDamage, params, isSneakAttack, critChance, action)
    local hitParried               = xi.combat.physical.isParried(target, caster) and not params.skipParry
    local hitGuarded               = xi.combat.physical.isGuarded(target, caster) and not params.skipGuard
    local isCritical               = isSneakAttack or math.randomFloat(0, 1) < critChance -- TODO: check if ranged can crit with SA
    local hitBlocked               = false
    local blockedWithShieldMastery = false
    local hitInfo                  = xi.mobskills.defaultHitInfo(params.hitNumber)

    ----------------------------------
    -- Parry / Guard
    ----------------------------------
    if hitParried then
        hitInfo.hitParried = true
        hitInfo.missType   = 'Parried'

        return hitInfo
    end

    ----------------------------------
    -- PDIF + Damage
    ----------------------------------
    local pDif             = xi.combat.physical.calculateMeleePDIF(caster, target, xi.skill.BLUE_MAGIC, params.attackMultiplier, isCritical, params.applyLevelCorrection, params.ignoreDefense, params.ignoreDefenseFactor, false, xi.slot.MAIN, params.isCannonball)
    local hitDamage        = 0

    -- Guard does work and isnt a miss like mobskills
    if hitGuarded then
        hitInfo.hitGuarded = true
        pDif               = math.max(pDif - 1, 0)

        action:resolution(target:getID(), xi.action.resolution.GUARD)
    end

    hitDamage = math.floor(baseHitDamage * pDif)

    if
        xi.combat.physical.isBlocked(target, caster) and
        not params.skipBlock
    then
        hitBlocked = true

        hitDamage = hitDamage - xi.combat.physical.getDamageReductionForBlock(target, caster, hitDamage)

        if target:getMod(xi.mod.SHIELD_MASTERY_TP) > 0 then
            blockedWithShieldMastery = true
        end

        action:resolution(target:getID(), xi.action.resolution.BLOCK)
    end

    hitDamage = math.floor(hitDamage * xi.combat.damage.physicalElementSDT(target, params.damageType))
    hitDamage = math.floor(hitDamage * xi.combat.damage.calculateDamageAdjustment(target, true, false, false, false))

    -- TODO: check if Scarlet Delirium works on blue magic
    -- Souleater (yes really)
    if params.attackType ~= xi.attackType.RANGED then
        hitDamage = hitDamage + xi.combat.damage.souleaterAddition(caster)
    end

    hitDamage = xi.automaton.handleEqualizer(target, hitDamage)

    -- TODO: Need captures for different severe damage mechanics. Do they proc per hit or per skill
    hitDamage = math.floor(target:handleSevereDamage(hitDamage, true))

    hitDamage = utils.handlePhalanx(target, hitDamage)

    if not params.skipStoneskin then
        hitDamage = utils.handleStoneskin(target, hitDamage, xi.attackType.PHYSICAL)
    end

    hitDamage = math.floor(target:checkDamageCap(hitDamage))

    if hitDamage > 0 then
        target:trySkillUp(xi.skill.EVASION, target:getMainLvl())

        if not blockedWithShieldMastery then
            target:tryHitInterrupt(target)
        end
    end

    if params.attackType ~= xi.attackType.RANGED then
        caster:delStatusEffect(xi.effect.SNEAK_ATTACK)
        caster:delStatusEffect(xi.effect.TRICK_ATTACK)
    end

    ----------------------------------
    -- Successful Hit
    ----------------------------------
    hitInfo.hitLanded  = true
    hitInfo.hitDamage  = hitDamage
    hitInfo.hitBlocked = hitBlocked
    hitInfo.isCritical = isCritical
    hitInfo.pDif       = pDif

    return hitInfo
end

-- Apply spell damage
---@param caster CBaseEntity
---@param target CBaseEntity
---@param spell CSpell
---@param params blueSkillParams
---@param returnInfo blueReturnInfo
---@param trickAttackTarget CBaseEntity?
local function applyPhysicalSpellDamage(caster, target, spell, params, returnInfo, trickAttackTarget)
    ----------------------------------
    -- Tally All Hit Results
    ----------------------------------
    local totalDamage, hitsLanded, _, _, hitsAbsorbed, shadowsAbsorbed, anyCrit = xi.mobskills.tallyHitResults(returnInfo.hitData) -- Param 3, 4 aren't used in blue magic. TODO: check yaegasumi and TE messages just to be sure.

    ----------------------------------
    -- TODO: Automaton analyzer? probably the most edge of cases....
    ----------------------------------

    ----------------------------------
    -- TODO: Hybrid skill damage?
    ----------------------------------

    ----------------------------------
    -- Handle Miss Messaging
    ----------------------------------
    if hitsLanded == 0 then
        -- TODO: Yaegasumi?
        if hitsAbsorbed > 0 then
            -- Utsusemi and Blink
            spell:setMsg(xi.msg.basic.SHADOW_ABSORB)
            totalDamage = shadowsAbsorbed
        else
            spell:setMsg(xi.msg.basic.MAGIC_FAIL)
            totalDamage = 0
        end
    end

    returnInfo.damage       = totalDamage * xi.settings.main.BLUE_POWER
    returnInfo.hybridDamage = 0
    returnInfo.hitsLanded   = hitsLanded
    returnInfo.isCritical   = anyCrit

    if anyCrit and hitsLanded > 0 or hitsAbsorbed > 0 then
        target:triggerListener('CRITICAL_TAKE', target, caster)
    end

    spell:setCritical(anyCrit)

    if hitsLanded > 0 and totalDamage > 0 then
        local tpToCaster = xi.combat.tp.calculateTPGainOnMagicalDamage(caster, target, totalDamage) * math.max(params.tpHitsLanded - 1, 0) -- Calculate extra TP gained from multihits. takeSpellDamage accounts for one already.

        if tpToCaster > 0 then
            target:addTP(tpToCaster)
        end

        target:takeSpellDamage(caster, spell, totalDamage, params.attackType, params.damageType)

        -- Handle Afflatus Misery.
        target:handleAfflatusMiseryDamage(totalDamage)

        -- Handle Enmity
        if trickAttackTarget then
            target:updateEnmityFromDamage(trickAttackTarget, totalDamage)
        else
            target:updateEnmityFromDamage(caster, totalDamage)
        end
    end

    return totalDamage
end

-- Set Burst Affinity to be removed when the cast is finished for AoE purposes
-- Only runs on the first target
---@param caster CBaseEntity
---@param target CBaseEntity
---@param action CAction
local setBurstAffinityCleanup = function(caster, target, action)
    if target:getID() == action:getPrimaryTargetID() then
        local burstAffinityEffect = caster:getStatusEffect(xi.effect.BURST_AFFINITY)

        if burstAffinityEffect then
            burstAffinityEffect:addEffectFlag(xi.effectFlag.MAGIC_END)
        end
    end
end

-----------------------------------
-- Global functions
-----------------------------------

-- get old style blue magic attack. Not used normally. see combat utils
---@param caster CBaseEntity
---@return number
xi.spells.blue.getBlueMagicBaseAttack = function(caster)
    local baseAttack = 8 + caster:getSkillLevel(xi.skill.BLUE_MAGIC) + math.floor(caster:getStat(xi.mod.STR) * xi.settings.main.ONE_HAND_MAIN_HAND_STR_ATTACK_MULTIPLIER)

    return baseAttack
end

---@class blueSkillParams
---@field numHits          number
---@field ftp0             number
---@field ftp1500          number
---@field ftp3000          number
---@field ftpAzure         number
---@field azureBonus       number
---@field baseDamageCap    number
---@field critChance       number
---@field bonusAcc         number
---@field bonusMacc        number
---@field attackMult       number
---@field ecosystem        xi.ecosystem
---@field attackType       xi.attackType
---@field damageType       xi.damageType
---@field dStat            xi.mod
---@field dStatMultiplier  number
---@field tpModifier       xi.spells.blue.tpMod
---@field skillchainType   xi.skillchainType
---@field skillchainType2  xi.skillchainType
---@field shadowBehavior   xi.mobskills.shadowBehavior
---@field skipParry        boolean
---@field skipGuard        boolean
---@field skipBlock        boolean
---@field skipYaegasumi    boolean
---@field str_wsc          number
---@field dex_wsc          number
---@field vit_wsc          number
---@field agi_wsc          number
---@field int_wsc          number
---@field mnd_wsc          number
---@field chr_wsc          number
---@field halfThreshold    number
---@field lowThreshold     number
---@field hasEfflux        boolean
---@field hasAzureLore     boolean
---@field hasBurstAffinity boolean
---@field hasChainAffinity boolean
---@field hasConvergence   boolean
---@field hasSneakAttack   boolean
---@field tpHitsLanded     number
---@field hitsLanded       number

---@param caster CBaseEntity
---@return blueSkillParams
xi.spells.blue.getDefaultParams = function(caster)
    local params = {}

    params.numHits       = 1
    params.ftp0          = 0
    params.ftp1500       = 0
    params.ftp3000       = 0
    params.ftpAzure      = 0
    params.azureBonus    = 0
    params.baseDamageCap = 0
    params.critChance    = 0
    params.bonusAcc      = 0
    params.bonusMacc     = 0
    params.attackMult    = 1.0

    params.ecosystem       = xi.ecosystem.UNCLASSIFIED
    params.attackType      = xi.attackType.NONE
    params.damageType      = xi.damageType.NONE
    params.dStat           = xi.mod.INT
    params.dStatMultiplier = 1
    params.tpModifier      = xi.spells.blue.tpMod.NONE
    params.skillchainType  = xi.skillchainType.NONE
    params.skillchainType2 = xi.skillchainType.NONE
    params.shadowBehavior  = xi.mobskills.shadowBehavior.NUMSHADOWS_1 -- sane default for 1 per hit
    params.skipParry       = false
    params.skipGuard       = false
    params.skipBlock       = false
    params.skipYaegasumi   = false -- ??? TODO: test this

    params.str_wsc = 0.0
    params.dex_wsc = 0.0
    params.vit_wsc = 0.0
    params.agi_wsc = 0.0
    params.int_wsc = 0.0
    params.mnd_wsc = 0.0
    params.chr_wsc = 0.0

    -- Default of no effective upper and very low minimum
    params.halfThreshold = 999
    params.lowThreshold  = -399

    params.hasEfflux        = caster:hasStatusEffect(xi.effect.EFFLUX)
    params.hasAzureLore     = caster:hasStatusEffect(xi.effect.AZURE_LORE)
    params.hasBurstAffinity = caster:hasStatusEffect(xi.effect.BURST_AFFINITY)
    params.hasChainAffinity = caster:hasStatusEffect(xi.effect.CHAIN_AFFINITY)
    params.hasConvergence   = caster:hasStatusEffect(xi.effect.CONVERGENCE)
    params.hasSneakAttack   = caster:hasStatusEffect(xi.effect.SNEAK_ATTACK)

    params.tpHitsLanded = 0
    params.hitsLanded   = 0

    return params
end

-- Get the damage for a physical Blue Magic spell
---@param caster CBaseEntity
---@param target CBaseEntity
---@param spell CSpell
---@param params blueSkillParams
---@param action CAction
---@return number
-- TODO: Reduce complexity
-- Disable cyclomatic complexity check for this function:
-- luacheck: ignore 561
xi.spells.blue.usePhysicalSpell = function(caster, target, spell, params, action)
    spell:setCritical(false)

    local isCannonball = spell:getID() == xi.magic.spell.CANNONBALL
    local baseDamage   = getPhysicalBlueMagicBaseDamage(caster, target, spell, params, isCannonball)
    local ftp          = params.ftp0 or 1
    local tp           = getTPBonus(caster, params)

    -- Set effects to be removed when the cast is finished for AoE purposes
    -- Only run on the first target
    if target:getID() == action:getPrimaryTargetID() then
        if params.hasEfflux then
            local effluxEffect = caster:getStatusEffect(xi.effect.EFFLUX)

            if effluxEffect then
                effluxEffect:addEffectFlag(xi.effectFlag.MAGIC_END)
            end
        end

        -- Player Chain Affinity is removed in CCharEntity::OnCastFinished() when skillchains are checked
        -- TODO: non-players couldn't get a skillchain because of the above, should they?
        if
            params.hasChainAffinity and
            not caster:isPC()
        then
            local chainAffinityEffect = caster:getStatusEffect(xi.effect.CHAIN_AFFINITY)

            if chainAffinityEffect then
                chainAffinityEffect:addEffectFlag(xi.effectFlag.MAGIC_END)
            end
        end
    end

    if tp > 0 then
        ftp = xi.spells.blue.calculatefTP(tp, params.ftp0, params.ftp1500, params.ftp3000)
    end

    -- Monster correlation
    local correlationBonus = xi.combat.damage.ecosystemMultiplier(caster, target, params.ecosystem or 0) - 1

    -- Azure Lore
    if params.hasAzureLore then
        ftp = params.ftpAzure
    end

    ----------------------------------------------
    -- Get the possible pDIF range and hit rate --
    ----------------------------------------------

    params.bonusAcc     = params.bonusAcc or 0
    params.critChance   = calculateCritChance(caster, target, params)

    local potencyAttackMod  = 1 + (caster:getMerit(xi.merit.PHYSICAL_POTENCY) * 2) / 256 -- Each merit value is 2, but SE uses 4/256 for attack merit values.
    local spellAttackMod    = params.attackMult
    local attackMultiplier  = spellAttackMod * potencyAttackMod
    local firstHitrate      = calculateHitrate(caster, target, params.bonusAcc + 100)
    local subsequentHitrate = calculateHitrate(caster, target, params.bonusAcc)
    local finaldmg          = 0
    local sneakIsApplicable = false
    local trickAttackTarget = nil
    if
        firstHitrate ~= -1 and -- -1 = PD/ALL_MISS
        params.attackType ~= xi.attackType.RANGED
    then
        if
            caster:hasStatusEffect(xi.effect.SNEAK_ATTACK) and
            (caster:isBehind(target) or caster:hasStatusEffect(xi.effect.HIDE))
        then
            sneakIsApplicable = true
        end

        if caster:hasStatusEffect(xi.effect.TRICK_ATTACK) then
            trickAttackTarget = caster:getTrickAttackChar(target)
        end
    end

    params.tpHitsLanded    = 0
    params.hitsLanded      = 0
    local firstHitDamage   = baseDamage * (ftp + correlationBonus)
    local subsequentDamage = finaldmg + baseDamage * (1 + correlationBonus)
    local hitParams        = getDefaultHitParams(caster, params, attackMultiplier, isCannonball)
    local returnInfo       = getDefaultReturnInfo(params)

    for hitNumber = 1, params.numHits do
        local hitInfo           = nil
        local shadowsConsumed   = 0
        local hitAbsorbed       = false
        local attackAnticipated = false
        local attackYaegasumi   = false
        local chance            = math.randomFloat(0, 1)
        local hitrate           = hitNumber == 1 and firstHitrate or subsequentHitrate

        ----------------------------------
        -- Handle Utsusemi and Blink
        ----------------------------------
        hitAbsorbed, shadowsConsumed = xi.mobskills.handleShadowConsumption(target, target, spell, params, params.shadowBehavior)

        -- If the skill did not penetrate and deal damage through the target's shadows, record hit as absorbed.
        if hitAbsorbed then
            hitInfo                  = xi.mobskills.defaultHitInfo(hitNumber)
            hitInfo.hitAbsorbed      = true
            hitInfo.missType         = 'Shadow'
            hitInfo.shadowsConsumed  = shadowsConsumed or 0
        elseif
            not params.skipYaegasumi and
            target:hasStatusEffect(xi.effect.YAEGASUMI)
            -- TODO: Fully implement mechanics of this ability (TP Return to target evading, WS damage bonus)
            -- TODO: How does this interact with shadows/third eye? Do they overwrite? If they coexist, which takes priority?
        then
            attackYaegasumi      = true -- TODO: Assuming this acts like Third Eye for now in that it blocks all hits.
            hitInfo              = xi.mobskills.defaultHitInfo(hitNumber)
            hitInfo.hitYaegasumi = true
            hitInfo.missType     = 'Yaegasumi Evade'
        elseif xi.combat.physicalHitRate.checkAnticipated(caster, target) then
            attackAnticipated      = true -- We use this below to break the attack loop since Third Eye blocks the whole skill.
            hitInfo                = xi.mobskills.defaultHitInfo(hitNumber)
            hitInfo.hitAnticipated = true
            hitInfo.missType       = 'Anticipated'
        elseif sneakIsApplicable or chance <= hitrate then
            hitParams.hitNumber = hitNumber

            local damageForThisHit = (hitNumber == 1) and firstHitDamage or subsequentDamage

            hitInfo = handleSinglePhysicalHit(caster, target, damageForThisHit, hitParams, sneakIsApplicable, params.critChance, action)

            hitInfo.shadowsConsumed  = shadowsConsumed

            if hitInfo.hitDamage > 0 then
                params.tpHitsLanded = params.tpHitsLanded + 1
            end

            params.hitsLanded = params.hitsLanded + 1
            sneakIsApplicable = false -- SA is deleted after the first hit
        else
            hitInfo          = xi.mobskills.defaultHitInfo(hitNumber)
            hitInfo.missType = 'Evaded / Missed'
        end

            -- Debugging
        if not hitInfo then
            error('hitInfo was never assigned for hit #' .. tostring(hitNumber))
        end

        -- Record the individual hit into hitData table.
        table.insert(returnInfo.hitData, hitInfo)

        -- Third Eye treats multi hit attacks as a single hit.
        -- Exit early if there are remaining hits after the anticipated hit.
        if
            (hitAbsorbed and
            shadowsConsumed == 0) or
            attackAnticipated or
            attackYaegasumi
        then
            break
        end
    end

    return applyPhysicalSpellDamage(caster, target, spell, params, returnInfo, trickAttackTarget)
end

-- Get the damage for a magical Blue Magic spell. Called from spell scripts.
---@param caster CBaseEntity
---@param target CBaseEntity
---@param spell CSpell
---@param params blueSkillParams
---@param action CAction
---@return number
xi.spells.blue.useMagicalSpell = function(caster, target, spell, params, action)
    -- In individual magical spells, don't use params.effect for the added effect
    -- This would affect the resistance check for damage here
    -- We just want that to affect the resistance check for the added effect
    -- Use params.addedEffect instead

    setBurstAffinityCleanup(caster, target, action)

    -- Initial values
    local initialD   = utils.clamp(caster:getMainLvl() + 2, 0, params.baseDamageCap)

    -- WSC
    local wsc           = calculateWSC(caster, params)
    local wscMultiplier = 1

    -- BLU AF3 bonus (triples the base WSC when it procs)
    if math.randomInt(1, 100) <= caster:getMod(xi.mod.AUGMENT_BLU_MAGIC) then
        wscMultiplier = wscMultiplier + 1
    end

    if params.hasBurstAffinity then
        wscMultiplier = wscMultiplier + 1 + caster:getMod(xi.mod.ENHANCES_BURST_AFFINITY) / 100
    end

    wsc = wsc * wscMultiplier -- Bonus WSC from AF3/BA

    -- INT/MND/CHR dmg bonuses
    local statDiff  = caster:getStat(params.dStat) - target:getStat(params.dStat)
    local statBonus = statDiff * params.dStatMultiplier

    -- Apply statBonus halfThrehold and lowThreshold. These are not performed on dSTAT according to the sheet.
    -- When you are above halfThreshold, any points above it count for half
    -- Most are uncapped
    if statBonus > params.halfThreshold then
        statBonus = math.floor((statBonus - params.halfThreshold) * 0.5 + params.halfThreshold)
    end

    -- statBonus cannot go below this number. Most do not have a reasonable floor.
    statBonus = math.max(statBonus, params.lowThreshold)

    -- Azure Lore
    local azureBonus = 0
    if params.hasAzureLore then
        azureBonus = params.azureBonus or 0
    end

    -- Monster correlation
    local correlationBonus = xi.combat.damage.ecosystemMultiplier(caster, target, params.ecosystem or 0) - 1

    -- Data
    local spellId          = spell:getID()
    local spellElement     = spell:getElement()
    local spellGroup       = spell:getSpellGroup()
    local skillType        = xi.skill.BLUE_MAGIC
    local canMB            = params.hasBurstAffinity or caster:getMod(xi.mod.AZURE_LORE_CHAIN_BURST) > 0
    local skillchainCount  = canMB and xi.combat.magicBurst.getMagicBurstTier(target, spellElement) or 0
    local convergenceBonus = 1
    local bonusMacc        = 0

    if params.hasConvergence then
        local meritCount = caster:getMerit(xi.merit.CONVERGENCE) -- 5/5 merits = 25

        convergenceBonus = 1 + 0.01 * meritCount
        bonusMacc        = bonusMacc + meritCount
    end

    -- Final D value
    local finalDamage = ((initialD + wsc) * (params.ftp0 + azureBonus + correlationBonus) * convergenceBonus) + statBonus

    local maccParams =
    {
        magicalElement = spellElement,
        magicBurstTier = skillchainCount,
        actorStat      = params.dStat,
        skillType      = skillType,
        spellGroup     = spellGroup,
        bonusMacc      = bonusMacc,
    }

    finalDamage = math.floor(finalDamage * xi.combat.magicHitRate.calculateResistRate(caster, target, maccParams))
    finalDamage = math.floor(finalDamage * xi.spells.damage.calculateElementalStaffBonus(caster, spellElement))
    finalDamage = math.floor(finalDamage * xi.combat.damage.magicalElementSDT(target, spellElement))
    finalDamage = math.floor(finalDamage * xi.spells.damage.calculateDayAndWeather(caster, spellElement, false))
    finalDamage = math.floor(finalDamage * xi.combat.damage.steamJacketMultiplier(target, spellElement))
    finalDamage = math.floor(finalDamage * xi.spells.damage.calculateMagicBonusDiff(caster, target, spellId, skillType, spellElement, 0))

    if skillchainCount > 0 then
        finalDamage = math.floor(finalDamage * xi.spells.damage.calculateIfMagicBurst(caster, target, spellElement, skillchainCount))
        finalDamage = math.floor(finalDamage * xi.spells.damage.calculateIfMagicBurstBonus(caster, target, spellId, skillType, spellElement))

        spell:setMsg(spell:getMagicBurstMessage()) -- "Magic Burst!"

        caster:triggerRoeEvent(xi.roeTrigger.MAGIC_BURST)
    end

    finalDamage = math.floor(finalDamage * xi.spells.damage.calculateEbullienceMultiplier(caster, spellGroup))
    finalDamage = math.floor(finalDamage * xi.settings.main.BLUE_POWER)

    return xi.spells.blue.applySpellDamage(caster, target, spell, finalDamage, params, nil)
end

-- Spell script Helper function.
xi.spells.blue.useDrainSpell = function(caster, target, spell, params, damageCap, mpDrain, action)
    local finalDamage = 0

    -- Early returns
    if
        xi.spells.damage.calculateAbsorption(target, spell:getElement(), false, true, false, false) ~= 1 or
        xi.spells.damage.calculateNullification(target, spell:getElement(), false, true, false, false) ~= 1 or
        target:isUndead()
    then
        spell:setMsg(xi.msg.basic.MAGIC_NO_EFFECT)

        return 0
    end

    -- Base damage
    finalDamage = math.floor(caster:getSkillLevel(xi.skill.BLUE_MAGIC) * 0.11)
    finalDamage = math.floor(finalDamage * params.dmgMultiplier)
    if damageCap > 0 then
        finalDamage = utils.clamp(finalDamage, 0, damageCap)
    end

    -- Data
    local spellId         = spell:getID()
    local spellElement    = spell:getElement()
    local spellGroup      = spell:getSpellGroup()
    local skillType       = xi.skill.BLUE_MAGIC
    local canMB           = caster:getMod(xi.mod.AZURE_LORE_CHAIN_BURST) > 0 or caster:hasStatusEffect(xi.effect.BURST_AFFINITY)
    local skillchainCount = canMB and xi.combat.magicBurst.getMagicBurstTier(target, spellElement) or 0
    local bonusMacc       = 0

    if params.hasConvergence then
        local meritCount = caster:getMerit(xi.merit.CONVERGENCE) -- 5/5 merits = 25

        bonusMacc   = bonusMacc + meritCount
        finalDamage = math.floor(finalDamage * (1 + 0.01 * meritCount))
    end

    local maccParams =
    {
        magicalElement = spellElement,
        magicBurstTier = skillchainCount,
        actorStat      = params.dStat,
        skillType      = skillType,
        spellGroup     = spellGroup,
        bonusMacc      = bonusMacc,
    }

    finalDamage = math.floor(finalDamage * xi.combat.magicHitRate.calculateResistRate(caster, target, maccParams))
    finalDamage = math.floor(finalDamage * xi.spells.damage.calculateElementalStaffBonus(caster, spellElement))
    finalDamage = math.floor(finalDamage * xi.combat.damage.magicalElementSDT(target, spellElement))
    finalDamage = math.floor(finalDamage * xi.spells.damage.calculateDayAndWeather(caster, spellElement, false))
    finalDamage = math.floor(finalDamage * xi.spells.damage.calculateMagicBonusDiff(caster, target, spellId, skillType, spellElement, 0))

    if skillchainCount > 0 then
        finalDamage = math.floor(finalDamage * xi.spells.damage.calculateIfMagicBurst(caster, target, spellElement, skillchainCount))
        finalDamage = math.floor(finalDamage * xi.spells.damage.calculateIfMagicBurstBonus(caster, target, spellId, skillType, spellElement))

        spell:setMsg(spell:getMagicBurstMessage()) -- "Magic Burst!"

        caster:triggerRoeEvent(xi.roeTrigger.MAGIC_BURST)
    end

    setBurstAffinityCleanup(caster, target, action)

    finalDamage = math.floor(finalDamage * xi.spells.damage.calculateEbullienceMultiplier(caster, spellGroup))
    finalDamage = math.floor(finalDamage * xi.combat.damage.calculateDamageAdjustment(target, false, true, false, false))
    finalDamage = math.floor(finalDamage * xi.settings.main.BLUE_POWER)

    -- MP drain
    if mpDrain then
        finalDamage = utils.clamp(finalDamage, 0, target:getMP())

        target:delMP(finalDamage)
        caster:addMP(finalDamage)

        return finalDamage
    end

    -- Handle Phalanx, One for All, Stoneskin and target HP (Cant be higher than current HP)
    finalDamage = utils.clamp(utils.handlePhalanx(target, finalDamage), 0, 99999)
    finalDamage = utils.clamp(utils.handleOneForAll(target, finalDamage), 0, 99999)
    finalDamage = utils.handleStoneskin(target, finalDamage, xi.attackType.MAGICAL)
    finalDamage = utils.clamp(finalDamage, 0, target:getHP())

    -- Check if the mob has a damage cap
    finalDamage = target:checkDamageCap(finalDamage)

    target:takeSpellDamage(caster, spell, finalDamage, xi.attackType.MAGICAL, xi.damageType.ELEMENTAL + spell:getElement())

    if not target:isPC() then
        target:updateEnmityFromDamage(caster, finalDamage)
    end

    target:handleAfflatusMiseryDamage(finalDamage)
    caster:addHP(finalDamage)

    caster:delStatusEffectSilent(xi.effect.CONVERGENCE)

    return finalDamage
end

-- Breath-type blue magic spells.
xi.spells.blue.useBreathSpell = function(caster, target, spell, params, action)
    -- Early return.
    if
        params.isConal and               -- Conal breath spells
        not target:isInfront(caster, 32) -- Conal check (45° cone)
    then
        return 0
    end

    -- Initial damage
    local dmg = caster:getHP() / params.hpMod
    if params.lvlMod > 0 then
        dmg = dmg + caster:getMainLvl() / params.lvlMod
    end

    -- Parameters
    local spellId          = spell:getID() or 0
    local spellFamily      = spell:getSpellFamily() or 0
    local spellElement     = spell:getElement() or 0
    local attackType       = params.attackType or xi.attackType.NONE
    local damageType       = params.damageType or xi.damageType.NONE
    local canMB            = caster:getMod(xi.mod.AZURE_LORE_CHAIN_BURST) > 0 or caster:hasStatusEffect(xi.effect.BURST_AFFINITY)
    local skillchainCount  = canMB and xi.combat.magicBurst.getMagicBurstTier(target, spellElement) or 0
    local bonusMacc        = 0

    if params.hasConvergence then
        local meritCount = caster:getMerit(xi.merit.CONVERGENCE) -- 5/5 merits = 25

        bonusMacc = bonusMacc + meritCount
        dmg       = dmg * (1 + 0.01 * meritCount)
    end

    local maccParams =
    {
        magicalElement = spellElement,
        skillType      = xi.skill.BLUE_MAGIC,
        magicBurstTier = skillchainCount,
        spellGroup     = spellFamily,
        bonusMacc      = bonusMacc
    }

    -- Multipliers
    local correlationMultiplier       = xi.combat.damage.ecosystemMultiplier(caster, target, params.ecosystem or 0)
    local breathSDT                   = 1 + caster:getMod(xi.mod.BREATH_DMG_DEALT) / 100
    local absorb                      = xi.spells.damage.calculateAbsorption(target, spellElement, false, true, false, true)
    local nullify                     = xi.spells.damage.calculateNullification(target, spellElement, false, true, false, true)
    local targetMagicDamageAdjustment = xi.combat.damage.calculateDamageAdjustment(target, false, false, false, true)
    local elementalStaffBonus         = xi.spells.damage.calculateElementalStaffBonus(caster, spellElement)
    local elementalAffinityBonus      = xi.spells.damage.calculateElementalAffinityBonus(caster, spellElement)
    local resistTier                  = xi.combat.magicHitRate.calculateResistRate(caster, target, maccParams)
    local additionalResistTier        = xi.spells.damage.calculateAdditionalResistTier(caster, target, spellElement)
    local elementalSDT                = xi.combat.damage.magicalElementSDT(target, spellElement)
    local dayAndWeather               = xi.spells.damage.calculateDayAndWeather(caster, spellElement, false)
    local magicBonusDiff              = xi.spells.damage.calculateMagicBonusDiff(caster, target, spellId, xi.skill.BLUE_MAGIC, spellElement, 0)
    local skillTypeMultiplier         = xi.spells.damage.calculateSkillTypeMultiplier(xi.skill.BLUE_MAGIC)
    local ninFutaeBonus               = xi.spells.damage.calculateNinFutaeBonus(caster, xi.skill.BLUE_MAGIC)
    local ninjutsuMultiplier          = xi.spells.damage.calculateNinjutsuMultiplier(caster, target, xi.skill.BLUE_MAGIC)
    local scarletDeliriumMultiplier   = xi.combat.damage.scarletDeliriumMultiplier(caster)
    local areaOfEffectResistance      = xi.spells.damage.calculateAreaOfEffectResistance(target, spell)

    dmg = math.floor(dmg * correlationMultiplier)
    dmg = math.floor(dmg * breathSDT)
    dmg = math.floor(dmg * absorb)
    dmg = math.floor(dmg * nullify)
    dmg = math.floor(dmg * targetMagicDamageAdjustment)
    dmg = math.floor(dmg * elementalStaffBonus)
    dmg = math.floor(dmg * elementalAffinityBonus)
    dmg = math.floor(dmg * resistTier)
    dmg = math.floor(dmg * additionalResistTier)
    dmg = math.floor(dmg * elementalSDT)
    dmg = math.floor(dmg * dayAndWeather)
    dmg = math.floor(dmg * magicBonusDiff)
    dmg = math.floor(dmg * skillTypeMultiplier)
    dmg = math.floor(dmg * ninFutaeBonus)
    dmg = math.floor(dmg * ninjutsuMultiplier)
    dmg = math.floor(dmg * scarletDeliriumMultiplier)
    dmg = math.floor(dmg * areaOfEffectResistance)
    dmg = math.floor(dmg * calculateNukeWallFactor(target, spellElement, dmg))

    -- Handle Magic Absorb message and HP recovery.
    if dmg < 0 then
        dmg = target:addHP(-dmg)
        spell:setMsg(xi.msg.basic.MAGIC_RECOVERS_HP)

        return dmg
    end

    dmg = math.floor(target:handleSevereDamage(dmg, false))

    -- Final adjustments.
    if dmg > 0 then
        dmg = utils.clamp(utils.handlePhalanx(target, dmg), 0, 99999)
        dmg = utils.clamp(utils.handleOneForAll(target, dmg), 0, 99999)
        dmg = utils.handleStoneskin(target, dmg, attackType)
        dmg = utils.clamp(dmg, 0, target:getHP())
        dmg = target:checkDamageCap(dmg)
    end

    target:takeSpellDamage(caster, spell, dmg, attackType, damageType)

    -- Handle Afflatus Misery.
    target:handleAfflatusMiseryDamage(dmg)

    -- Handle Enmity.
    target:updateEnmityFromDamage(caster, dmg)

    caster:delStatusEffectSilent(xi.effect.CONVERGENCE)

    if skillchainCount > 0 then
        spell:setMsg(spell:getMagicBurstMessage())

        caster:triggerRoeEvent(xi.roeTrigger.MAGIC_BURST)
    end

    setBurstAffinityCleanup(caster, target, action)

    return dmg
end

-- Apply spell damage
---@param caster CBaseEntity
---@param target CBaseEntity
---@param spell CSpell
---@param dmg number
---@param params blueSkillParams
---@param trickAttackTarget CBaseEntity?
xi.spells.blue.applySpellDamage = function(caster, target, spell, dmg, params, trickAttackTarget)
    dmg                 = math.floor(dmg * xi.settings.main.BLUE_POWER)
    local attackType    = params.attackType or xi.attackType.NONE
    local damageType    = params.damageType or xi.damageType.NONE
    local tpHits        = params.tpHitsLanded or 0
    local extraTPGained = xi.combat.tp.calculateTPGainOnMagicalDamage(caster, target, dmg) * math.max(tpHits - 1, 0) -- Calculate extra TP gained from multihits. takeSpellDamage accounts for one already.

    -- handle MDT, One For All, Liement
    if attackType == xi.attackType.MAGICAL then
        local absorb   = xi.spells.damage.calculateAbsorption(target, spell:getElement(), false, true, false, false)
        local nullify  = xi.spells.damage.calculateNullification(target, spell:getElement(), false, true, false, false)
        dmg            = math.floor(dmg * absorb * nullify)

        if dmg < 0 then
            target:takeSpellDamage(caster, spell, dmg, attackType, damageType)
            target:addTP(extraTPGained)
            -- TODO: verify Afflatus/enmity from absorb?
            return dmg
        end

        dmg = dmg * xi.combat.damage.calculateDamageAdjustment(target, false, true, false, false)
        dmg = utils.handleOneForAll(target, dmg)
    end

    dmg = utils.handlePhalanx(target, dmg)
    dmg = utils.handleStoneskin(target, dmg, attackType)

    -- Check if the mob has a damage cap
    dmg = target:checkDamageCap(dmg)

    target:takeSpellDamage(caster, spell, dmg, attackType, damageType)
    target:addTP(extraTPGained)

    if not target:isPC() then
        if trickAttackTarget then
            target:updateEnmityFromDamage(trickAttackTarget, dmg)
        else
            target:updateEnmityFromDamage(caster, dmg)
        end
    end

    target:handleAfflatusMiseryDamage(dmg)

    if
        params.hasConvergence and
        params.attackType ~= xi.attackType.RANGED and
        params.attackType ~= xi.attackType.PHYSICAL
    then
        caster:delStatusEffectSilent(xi.effect.CONVERGENCE)
    end

    return dmg
end

-- Get the duration of an enhancing Blue Magic spell
xi.spells.blue.calculateDurationWithDiffusion = function(caster, duration)
    if caster:hasStatusEffect(xi.effect.DIFFUSION) then
        local merits = caster:getMerit(xi.merit.DIFFUSION)

        if merits > 0 then -- each merit after the first increases duration by 5%
            duration = duration + (merits - 5) * duration / 100
        end

        caster:delStatusEffect(xi.effect.DIFFUSION)
    end

    return duration
end

-- Perform an enfeebling Blue Magic spell
xi.spells.blue.useEnfeeblingSpell = function(caster, target, spell, params)
    local spellElement = spell:getElement()
    local effect       = params.effect
    local tier         = params.tier or 0

    -- Early return: Out of cone.
    if
        params.isConal and
        not target:isInfront(caster, 32)
    then
        spell:setMsg(xi.msg.basic.MAGIC_NO_EFFECT)
        return effect
    end

    -- Early return: Out of gaze.
    if params.isGaze and not target:isFacing(caster) then
        spell:setMsg(xi.msg.basic.MAGIC_NO_EFFECT)
        return effect
    end

    -- Early return: Target is immune.
    if xi.data.statusEffect.isTargetImmune(target, effect, spellElement) then
        spell:setMsg(xi.msg.basic.MAGIC_COMPLETE_RESIST)
        return effect
    end

    -- Early return: Trait nullification trigger.
    if xi.data.statusEffect.isTargetResistant(caster, target, effect) then
        spell:setModifier(xi.msg.actionModifier.RESIST)
        spell:setMsg(xi.msg.basic.MAGIC_RESIST)
        return effect
    end

    -- Early return: Target already has an status effect that nullifies current.
    if xi.data.statusEffect.isEffectNullified(target, effect, tier) then
        spell:setMsg(xi.msg.basic.MAGIC_NO_EFFECT)
        return effect
    end

    local canMB           = caster:getMod(xi.mod.AZURE_LORE_CHAIN_BURST) > 0 or caster:hasStatusEffect(xi.effect.BURST_AFFINITY)
    local skillchainCount = canMB and xi.combat.magicBurst.getMagicBurstTier(target, spellElement) or 0
    local maccParams =
    {
        magicalElement = spellElement,
        magicBurstTier = skillchainCount,
        actorStat      = xi.mod.INT,
        skillType      = xi.skill.BLUE_MAGIC,
    }

    local resist = xi.combat.magicHitRate.calculateResistRate(caster, target, maccParams)
    if resist < params.resistThreshold then
        spell:setMsg(xi.msg.basic.MAGIC_RESIST)
        return effect
    end

    if target:addStatusEffect(effect, { power = params.power, duration = math.floor(params.duration * resist), origin = caster, tick = params.tick }) then
        -- Add "Magic Burst!" message
        if skillchainCount > 0 then
            spell:setMsg(xi.msg.basic.MAGIC_BURST_ENFEEB_IS)
            caster:triggerRoeEvent(xi.roeTrigger.MAGIC_BURST)
        else
            spell:setMsg(xi.msg.basic.MAGIC_ENFEEB_IS)
        end
    else
        spell:setMsg(xi.msg.basic.MAGIC_NO_EFFECT)
    end

    return effect
end

-- Perform a curative Blue Magic spell
xi.spells.blue.useCuringSpell = function(caster, target, spell, params)
    local power    = getCurePowerOld(caster)
    local divisor  = params.divisor0
    local constant = params.constant0

    if power > params.powerThreshold2 then
        divisor  = params.divisor2
        constant = params.constant2
    elseif power > params.powerThreshold1 then
        divisor  = params.divisor1
        constant = params.constant1
    end

    local final = getCureFinal(caster, spell, getBaseCureOld(power, divisor, constant), params.minCure, true)
    final       = final + final * target:getMod(xi.mod.CURE_POTENCY_RCVD) / 100
    final       = final * xi.settings.main.CURE_POWER
    final       = utils.clamp(final, 0, target:getMaxHP() - target:getHP())

    target:addHP(final)
    target:wakeUp()
    caster:updateEnmityFromCure(target, final)

    if target:getID() == spell:getPrimaryTargetID() then
        spell:setMsg(xi.msg.basic.MAGIC_RECOVERS_HP)
    else
        spell:setMsg(xi.msg.basic.SELF_HEAL_SECONDARY)
    end

    return final
end

xi.spells.blue.applyBlueAdditionalEffect = function(caster, target, params, effectTable)
    -- Sanitize parameters.
    local element = params.damageType and params.damageType - 5 or 0
    local stat    = params.dStat or xi.mod.INT
    if params.attackType == xi.attackType.BREATH then
        stat = 0
    end

    -- Calculate resist and early return.
    local maccParams =
    {
        magicalElement = element,
        actorStat      = stat,
        skillType      = xi.skill.BLUE_MAGIC,
    }

    local resist = xi.combat.magicHitRate.calculateResistRate(caster, target, maccParams)

    if resist <= 0.25 then
        return
    end

    for entry = 1, #effectTable do
        local effect   = effectTable[entry][1]
        local power    = effectTable[entry][2]
        local tick     = effectTable[entry][3]
        local duration = effectTable[entry][4]

        if
            not xi.data.statusEffect.isTargetImmune(target, effect, element) and   -- Target isn't immune.
            not xi.data.statusEffect.isTargetResistant(caster, target, effect) and -- Target didn't trigger a job trait resistance.
            not xi.data.statusEffect.isEffectNullified(target, effect, 0)          -- Target doesn't have an status effect that nullifies current. TODO: Tier.
        then
            target:addStatusEffect(effect, { power = power, duration = math.floor(duration * resist), origin = caster, tick = tick })
        end
    end
end

--[[
+-------+
| NOTES |
+-------+
- Spell values (multiplier, TP, D, WSC, TP etc) from:
    - https://www.bg-wiki.com/ffxi/Calculating_Blue_Magic_Damage
    - https://ffxiclopedia.fandom.com/wiki/Calculating_Blue_Magic_Damage
    - BG-wiki spell pages
    - Blue Gartr threads with data, such as
        https://www.bluegartr.com/threads/37619-Blue-Mage-Best-thread-ever?p=5832112&viewfull=1#post5832112
        https://www.bluegartr.com/threads/37619-Blue-Mage-Best-thread-ever?p=5437135&viewfull=1#post5437135
        https://www.bluegartr.com/threads/107650-Random-Question-Thread-XXIV-Occupy-the-RQT?p=4906565&viewfull=1#post4906565
    - When values were absent, spell values were decided based on Blue Gartr threads and Wiki page discussions.
    - Assumed INT as the main magic accuracy modifier for physical spells' additional effects (when no data was found).
]]--
