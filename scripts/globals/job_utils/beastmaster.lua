-----------------------------------
-- Beastmaster Job Utilities
-----------------------------------
require('scripts/globals/ability')
-----------------------------------
xi = xi or {}
xi.job_utils = xi.job_utils or {}
xi.job_utils.beastmaster = xi.job_utils.beastmaster or {}

-----------------------------------
-- Helper Tables
-----------------------------------

xi.job_utils.beastmaster.petFoodData =
{
    [xi.item.PET_FOOD_ALPHA_BISCUIT]   = { minHealing =   50, regen =  1, mndMult = 2, mndThreshold = 10 },
    [xi.item.PET_FOOD_BETA_BISCUIT]    = { minHealing =  180, regen =  3, mndMult = 1, mndThreshold = 33 },
    [xi.item.PET_FOOD_GAMMA_BISCUIT]   = { minHealing =  300, regen =  5, mndMult = 1, mndThreshold = 35 }, -- TO BE VERIFIED.
    [xi.item.PET_FOOD_DELTA_BISCUIT]   = { minHealing =  530, regen =  8, mndMult = 2, mndThreshold = 40 }, -- TO BE VERIFIED.
    [xi.item.PET_FOOD_EPSILON_BISCUIT] = { minHealing =  750, regen = 11, mndMult = 2, mndThreshold = 45 },
    [xi.item.PET_FOOD_ZETA_BISCUIT]    = { minHealing =  900, regen = 14, mndMult = 3, mndThreshold = 45 },
    [xi.item.PET_FOOD_ETA_BISCUIT]     = { minHealing = 1200, regen = 17, mndMult = 4, mndThreshold = 50 },
    [xi.item.PET_FOOD_THETA_BISCUIT]   = { minHealing = 1600, regen = 20, mndMult = 4, mndThreshold = 55 },
}

-----------------------------------
-- Helper Functions
-----------------------------------

local function getCharmDuration(charmer, target)
    local charmDuration = 0

    -- Calculate base duration (see https://www.bg-wiki.com/ffxi/Charm_Duration) and dLvl
    local baseCharmDuration = math.floor(1.25 * charmer:getStat(xi.mod.CHR) + 150)
    local dLvl = charmer:getMainLvl() - target:getMainLvl()

    -- Default multiplier for dLvl -6 or lower
    local dLvlCharmMult = 1 / 24

    if dLvl >= -6 and dLvl < 9 then
        -- Quintic least squares fitting of duration multiplier as function of dLvl (r^2 > 0.999)
        -- Fitting on values from table at https://www.bg-wiki.com/ffxi/Charm_Duration
        -- See fitting at https://mycurvefit.com/index.html?action=openshare&id=358a5d99-4499-4a6a-bbfe-0a667739335c
        dLvlCharmMult = 0.9997336 + 0.3652882 * dLvl + 0.02097742 * dLvl ^ 2
            - 0.004106429 * dLvl ^ 3 + 0.000007231037 * dLvl ^ 4
            + 0.00005102634 * dLvl ^ 5
        -- Caps at dLvl > 9
    elseif dLvl >= 9 then
        dLvlCharmMult = 6
    end

    -- Apply the dLvl multiplier
    charmDuration = baseCharmDuration * dLvlCharmMult

    -- Apply charm duration extension from gear
    local charmTimeMod = charmer:getMod(xi.mod.CHARM_TIME)
    local extraDurationFromMod = charmDuration * (charmTimeMod * 0.5 / 10) -- Assumes 5% per charmTimeMod
    charmDuration = charmDuration + extraDurationFromMod

    return math.floor(charmDuration)
end

local getValidJugPetID = function(player)
    -- jug pet reagents are
    -- - equipped in the ammo slot
    -- - have skillid 0
    -- - the subskill maps to the jug petid
    local petId        = player:getWeaponSubSkillType(xi.slot.AMMO)
    local ammoEquip    = player:getEquippedItem(xi.slot.AMMO)
    local ammoSkill    = player:getWeaponSkillType(xi.slot.AMMO)
    local minimumLevel = ammoEquip and ammoEquip:getReqLvl() or nil
    if
        ammoSkill ~= 0 or
        minimumLevel == nil or
        player:getMainLvl() < minimumLevel
    then
        petId = nil
    end

    -- there are certain ammo items that have subskill < 20, double check we exclude that
    if petId and petId >= xi.petId.SHEEP_FAMILIAR then
        return petId
    end

    return nil
end

local function doSic(mob)
    if mob:getTP() >= 1000 then
        mob:setLocalVar('sicQueued', 0)
        mob:useMobAbility()
    elseif mob:hasSpellList() then
        mob:setLocalVar('sicQueued', 0)
        mob:castSpell()
    else
        mob:queue(0, doSic)
    end
end

xi.job_utils.beastmaster.getCharmChance = function(charmer, target, includeMods)
    if
        not charmer or                                -- Invalid charmer
        not target or                                 -- Invalid target
        not charmer:isPC() or                         -- Charmer not a player
        not target:isMob() or                         -- Target not a mob
        target:getMobMod(xi.mobMod.CHARMABLE) == 0 or -- Not charmable
        target:getMaster() ~= nil                     -- Someone else's pet
    then
        return 0
    end

    -- Use the players BST level (even if subjob) for charm chance calc
    local charmerJobLevel = charmer:getJobLevel(xi.job.BST)
    local targetLevel     = target:getMainLvl()
    local charmres        = target:getMod(xi.mod.CHARMRES)
    local charmChance     = 50 - charmres
    -- dLvl only applies when player lvl < mob lvl
    -- and varies for different target levels
    if charmerJobLevel < targetLevel then
        if targetLevel >= 71 then
            charmChance = charmChance - 10 * (targetLevel - charmerJobLevel)
        elseif targetLevel >= 51 then
            charmChance = charmChance - 5 * (targetLevel - charmerJobLevel)
        else
            charmChance = charmChance - 3 * (targetLevel - charmerJobLevel)
        end
    end

    -- Another multiplier determined by target light res rank
    -- as charm is a light based ability
    local rank = target:getMod(xi.mod.LIGHT_RES_RANK)
    if rank <= -3 then
        charmChance = charmChance * 1.5
    elseif rank <= -2 then
        charmChance = charmChance * 1.4
    elseif rank <= -1 then
        charmChance = charmChance * 1.2
    elseif rank <= 0 then
        charmChance = charmChance
    else
        charmChance = charmChance / 2
    end

    -- Need a includeMods param because staves (which give CHARM_CHANCE) are not taken into account for Gauge
    if includeMods then
        charmChance = charmChance + charmer:getMod(xi.mod.CHARM_CHANCE)
    end

    -- apply the dCHR component
    local dCHR = charmer:getStat(xi.mod.CHR) - target:getStat(xi.mod.CHR)
    charmChance = charmChance + dCHR

    return utils.clamp(charmChance, 0, 95)
end

xi.job_utils.beastmaster.attemptCharm = function(charmer, target)
    if
        not charmer or         -- Invalid charmer
        not target or          -- Invalid target
        not charmer:isPC() or  -- Charmer not a player
        not (target:isMob() or -- Target not a mob or PC
        target:isPC())
    then
        return xi.msg.basic.JA_MISS
    elseif -- Not charmable so apply bind
        target:getMobMod(xi.mobMod.CHARMABLE) == 0 or -- Target is not charmable
        target:isPC() or                              -- Target is a PC (ballista)
        target:getMaster()                            -- Target already has a master
    then
        local resist = applyResistanceAddEffect(charmer, target, xi.element.ICE, 0)
        if not target:hasStatusEffect(xi.effect.BIND) and resist >= 0.5 then
            target:addStatusEffect(xi.effect.BIND, { power = 1, duration = math.randomInt(1, 5), origin = charmer })
            return xi.msg.basic.JA_ENFEEB_IS
        else
            return xi.msg.basic.JA_MISS
        end
    end

    -- Calculate charm chance
    local chance = xi.job_utils.beastmaster.getCharmChance(charmer, target, true)

    -- If successful then calculate duration and charm
    if chance > math.randomInt(1, 100) then
        local duration = getCharmDuration(charmer, target)

        if duration > 0 then
            charmer:charm(target, duration)
            return xi.msg.basic.CHARM_SUCCESS
        end
    end

    return xi.msg.basic.CHARM_FAIL
end

-----------------------------------
-- Ability Check Functions
-----------------------------------

xi.job_utils.beastmaster.checkCallBeast = function(player, target, ability)
    local petId = getValidJugPetID(player)

    if player:getPet() ~= nil then
        return xi.msg.basic.ALREADY_HAS_A_PET, 0
    elseif not petId then
        return xi.msg.basic.NO_JUG_PET_ITEM, 0
    elseif not player:canUseMisc(xi.zoneMisc.PET) then
        return xi.msg.basic.CANT_BE_USED_IN_AREA, 0
    end

    return 0, 0
end

xi.job_utils.beastmaster.checkBestialLoyalty = function(player, target, ability)
    local petId = getValidJugPetID(player)

    if player:getPet() ~= nil then
        return xi.msg.basic.ALREADY_HAS_A_PET, 0
    elseif not petId then
        return xi.msg.basic.NO_JUG_PET_ITEM, 0
    elseif not player:canUseMisc(xi.zoneMisc.PET) then
        return xi.msg.basic.CANT_BE_USED_IN_AREA, 0
    end

    return 0, 0
end

xi.job_utils.beastmaster.checkFamiliar = function(player, target, ability)
    local pet = player:getPet()

    if not pet then
        return xi.msg.basic.REQUIRES_A_PET, 0
    elseif
        pet:getLocalVar('hasFamiliarBuffs') == 1 or
        (not player:hasJugPet() and not pet:isCharmed())
    then
        return xi.msg.basic.NO_EFFECT_ON_PET, 0
    end

    ability:setRecast(math.max(0, ability:getRecast() - player:getMod(xi.mod.ONE_HOUR_RECAST) * 60))

    return 0, 0
end

xi.job_utils.beastmaster.checkCharm = function(player, target, ability)
    if player:getPet() ~= nil then
        return xi.msg.basic.ALREADY_HAS_A_PET, 0
    elseif
        target:getMaster() ~= nil and
        target:getMaster():isPC()
    then
        return xi.msg.basic.THAT_SOMEONES_PET, 0
    end

    return 0, 0
end

xi.job_utils.beastmaster.checkGauge = function(player, target, ability)
    if player:getPet() ~= nil then
        return xi.msg.basic.ALREADY_HAS_A_PET, 0
    end

    return 0, 0
end

xi.job_utils.beastmaster.checkTame = function(player, target, ability)
    if player:getPet() ~= nil then
        return xi.msg.basic.ALREADY_HAS_A_PET, 0
    end

    for _, member in pairs(player:getPartyWithTrusts()) do
        if member:isTrust() then
            return xi.msg.basic.UNABLE_TO_USE_JA, 0
        end
    end

    return 0, 0
end

xi.job_utils.beastmaster.checkReward = function(player, target, ability)
    local pet = player:getPet()

    if not pet then
        return xi.msg.basic.REQUIRES_A_PET, 0 --TODO this currently will not hit this function. Returns You cannot attack that target. Targetfind.cpp line 564
    elseif
        not player:hasJugPet() and
        pet:getObjType() ~= xi.objType.MOB
    then
        return xi.msg.basic.NO_EFFECT_ON_PET, 0
    else
        local id = xi.equipment.getUsableEquipID(player, xi.slot.AMMO)
        if
            id >= xi.item.PET_FOOD_ALPHA_BISCUIT and
            id <= xi.item.PET_FOOD_THETA_BISCUIT
        then
            return 0, 0
        else
            return xi.msg.basic.MUST_HAVE_FOOD, 0
        end
    end
end

xi.job_utils.beastmaster.checkUnleash = function(player, target, ability)
    ability:setRecast(math.max(0, ability:getRecast() - player:getMod(xi.mod.ONE_HOUR_RECAST) * 60))

    return 0, 0
end

-- On Ability Check For Leave, Heel and Stay.
xi.job_utils.beastmaster.checkPetCommand = function(player, target, ability)
    local pet = player:getPet()
    if not pet then
        return xi.msg.basic.REQUIRES_A_PET, 0
    end

    if
        not player:hasJugPet() and
        pet:getObjType() ~= xi.objType.MOB
    then
        return xi.msg.basic.REQUIRES_A_PET, 0
    end

    return 0, 0
end

xi.job_utils.beastmaster.checkFight = function(player, target, ability)
    local pet = player:getPet()
    if not pet then
        return xi.msg.basic.REQUIRES_A_PET, 0
    end

    local targetMaster = target:getMaster()
    if
        target:getID() == pet:getID() or
        (targetMaster and targetMaster:isPC())
    then
        return xi.msg.basic.CANNOT_ATTACK_TARGET, 0
    end

    return 0, 0
end

xi.job_utils.beastmaster.checkKillerInstinct = function(player, target, ability)
    local pet = player:getPet()

    if
        pet == nil or                                                   -- No pet currently spawned
        (not player:hasJugPet() and pet:getObjType() ~= xi.objType.MOB) -- The pet spawned is not a jug pet or charmed mob
    then
        return xi.msg.basic.REQUIRES_A_PET, 0
    end

    return 0, 0
end

xi.job_utils.beastmaster.checkSnarl = function(player, target, ability)
    if player:getPet() == nil then
        return xi.msg.basic.REQUIRES_A_PET, 0
    else
        if
            player:getPet():getTarget() ~= nil and
            player:hasJugPet()
        then
            return 0, 0
        else
            return xi.msg.basic.PET_CANNOT_DO_ACTION, 0
        end
    end
end

xi.job_utils.beastmaster.checkSic = function(player, target, ability)
    local pet = player:getPet()

    if pet == nil then
        return xi.msg.basic.REQUIRES_A_PET, 0
    elseif
        pet:getHP() == 0 or
        not pet:hasTPMoves()
    then
        return xi.msg.basic.UNABLE_TO_USE_JA, 0
    elseif pet:getTarget() == nil then
        return xi.msg.basic.PET_CANNOT_DO_ACTION, 0
    end

    return 0, 0
end

xi.job_utils.beastmaster.checkFeralHowl = function(player, target, ability)
    return 0, 0
end

-----------------------------------
-- Ability Use Functions
-----------------------------------

xi.job_utils.beastmaster.useCallBeast = function(player, target, ability)
    local petId = getValidJugPetID(player)
    if not petId then
        return
    end

    xi.pet.spawnPet(player, petId)
    player:removeAmmo(1)

    -- Briefly put the recastId for READY/SIC (102) into a recast state to
    -- toggle charges accumulating. 102 is the shared recast id for all jug
    -- pet abilities and for SIC when using a charmed mob.
    -- see the ready charges in data/abilities.yaml
    player:addRecast(xi.recast.ABILITY, 102, 1)
end

xi.job_utils.beastmaster.useBestialLoyalty = function(player, target, ability)
    local petId = getValidJugPetID(player)
    if not petId then
        return
    end

    xi.pet.spawnPet(player, petId)

    player:addRecast(xi.recast.ABILITY, 102, 1)
end

xi.job_utils.beastmaster.useFamiliar = function(player, target, ability, action)
    local pet = player:getPet()

    xi.pet.applyFamiliarBuffs(player, pet)

    -- Redirect animation from player to pet
    action:ID(player:getID(), pet:getID())

    ability:setMsg(xi.msg.basic.FAMILIAR_PC)

    return 0
end

xi.job_utils.beastmaster.useCharm = function(player, target, ability)
    local isTamed = false

    if player:getLocalVar('Tamed_Mob') == target:getID() then
        player:addMod(xi.mod.CHARM_CHANCE, 10)
        isTamed = true
    end

    -- attempt the charm and get the return message
    local msg = xi.job_utils.beastmaster.attemptCharm(player, target)
    ability:setMsg(msg)

    if isTamed then
        player:delMod(xi.mod.CHARM_CHANCE, 10)
        player:setLocalVar('Tamed_Mob', 0)
    end

    -- if charm bound mob then need to return bind to generate correct message
    if msg == xi.msg.basic.JA_ENFEEB_IS then
        return xi.effect.BIND
    end
end

xi.job_utils.beastmaster.useGauge = function(player, target, ability)
    local charmChance = xi.job_utils.beastmaster.getCharmChance(player, target, false)

    if charmChance >= 75 then
        ability:setMsg(xi.msg.basic.SHOULD_BE_ABLE_CHARM) -- The <player> should be able to charm <target>.
    elseif charmChance >= 50 then
        ability:setMsg(xi.msg.basic.MIGHT_BE_ABLE_CHARM)  -- The <player> might be able to charm <target>.
    elseif charmChance >= 25 then
        ability:setMsg(xi.msg.basic.DIFFICULT_TO_CHARM)   -- It would be difficult for the <player> to charm <target>.
    elseif charmChance >= 1 then
        ability:setMsg(xi.msg.basic.VERY_DIFFICULT_CHARM) -- It would be very difficult for the <player> to charm <target>.
    else
        ability:setMsg(xi.msg.basic.CANNOT_CHARM)         -- The <player> cannot charm <target>!
    end
end

-- **NOTE** Use of Battlemod may remove message
xi.job_utils.beastmaster.useTame = function(player, target, ability)
    if player:getPet() ~= nil then
        ability:setMsg(xi.msg.basic.JA_NO_EFFECT)
        target:addEnmity(player, 1, 0)

        return 0
    end

    if target:getMobMod(xi.mobMod.CHARMABLE) == 0 then
        ability:setMsg(xi.msg.basic.JA_NO_EFFECT)
        target:addEnmity(player, 1, 0)

        return 0
    end

    local resist = xi.combat.magicHitRate.calculateResistRate(player, target, { actorStat = xi.mod.INT })

    if resist <= 0.25 then
        ability:setMsg(xi.msg.basic.JA_MISS_2)
        target:addEnmity(player, 1, 0)

        return 0
    else
        if target:isEngaged() then
            local enmitylist = target:getEnmityList()

            for _, enmity in ipairs(enmitylist) do
                if enmity.active and enmity.entity:getID() ~= player:getID() then
                    ability:setMsg(xi.msg.basic.JA_NO_EFFECT)
                    target:addEnmity(player, 1, 0)

                    return 0
                elseif enmity.entity:getID() == player:getID() then
                    if not enmity.tameable then
                        ability:setMsg(xi.msg.basic.JA_NO_EFFECT)
                        target:addEnmity(player, 1, 0)

                        return 0
                    end
                end
            end

            ability:setMsg(xi.msg.basic.ACTOR_USES_ABILITY_TARGET_SEEMS_FRIENDLIER)
            target:disengage()
        else
            player:setLocalVar('Tamed_Mob', target:getID())
            ability:setMsg(xi.msg.basic.ACTOR_USES_ABILITY_TARGET_SEEMS_FRIENDLIER)
        end
    end
end

xi.job_utils.beastmaster.useReward = function(player, target, ability, action)
    -- 1st need to get the pet food is equipped in the range slot.
    local rangeObj         = xi.equipment.getUsableEquipID(player, xi.slot.AMMO)
    local minimumHealing   = 0
    local totalHealing     = 0
    local playerMnd        = player:getStat(xi.mod.MND)
    local rewardHealingMod = player:getMod(xi.mod.REWARD_HP_BONUS)
    local regenAmount      = 1   -- 1 is the minimum.
    local regenTime        = 180 -- 3 minutes
    local pet              = player:getPet()
    local petCurrentHP     = pet:getHP()
    local petMaxHP         = pet:getMaxHP()

    -- Set target to pet for messaging
    action:ID(player:getID(), pet:getID())

    -- Need to start to calculate the HP to restore to the pet.
    -- Please note that I used this as base for the calculations:
    -- http://wiki.ffxiclopedia.org/wiki/Reward

    local foodData = xi.job_utils.beastmaster.petFoodData[rangeObj]
    if foodData then
        minimumHealing = foodData.minHealing
        regenAmount    = foodData.regen
        totalHealing   = math.floor(minimumHealing + foodData.mndMult * (playerMnd - foodData.mndThreshold))
    end

    -- Now calculating the bonus based on gear.
    switch(xi.equipment.getUsableEquipID(player, xi.slot.BODY)):caseof
    {
        [xi.item.BEAST_JACKCOAT] = function() -- beast jackcoat
            -- This will remove Paralyze, Poison and Blind from the pet.
            pet:delStatusEffect(xi.effect.PARALYSIS)
            pet:delStatusEffect(xi.effect.POISON)
            pet:delStatusEffect(xi.effect.BLINDNESS)
        end,

        [xi.item.BEAST_JACKCOAT_P1] = function() -- beast jackcoat +1
            -- This will remove Paralyze, Poison, Blind, Weight, Slow and Silence from the pet.
            pet:delStatusEffect(xi.effect.PARALYSIS)
            pet:delStatusEffect(xi.effect.POISON)
            pet:delStatusEffect(xi.effect.BLINDNESS)
            pet:delStatusEffect(xi.effect.WEIGHT)
            pet:delStatusEffect(xi.effect.SLOW)
            pet:delStatusEffect(xi.effect.SILENCE)
        end,

        [xi.item.MONSTER_JACKCOAT] = function() -- monster jackcoat
            -- This will remove Weight, Slow and Silence from the pet.
            pet:delStatusEffect(xi.effect.WEIGHT)
            pet:delStatusEffect(xi.effect.SLOW)
            pet:delStatusEffect(xi.effect.SILENCE)
        end,

        [xi.item.MONSTER_JACKCOAT_P1] = function() -- monster jackcoat +1
            -- This will remove Paralyze, Poison, Blind, Weight, Slow and Silence from the pet.
            pet:delStatusEffect(xi.effect.PARALYSIS)
            pet:delStatusEffect(xi.effect.POISON)
            pet:delStatusEffect(xi.effect.BLINDNESS)
            pet:delStatusEffect(xi.effect.WEIGHT)
            pet:delStatusEffect(xi.effect.SLOW)
            pet:delStatusEffect(xi.effect.SILENCE)
        end,
    }

    -- Adding bonus to the total to heal.

    if
        rewardHealingMod ~= nil and
        rewardHealingMod > 0
    then
        totalHealing = totalHealing + math.floor(totalHealing * rewardHealingMod / 100)
    end

    local diff = petMaxHP - petCurrentHP

    if diff < totalHealing then
        totalHealing = diff
    end

    -- Note: this does not seem to add enmity to the pet or the player
    pet:addHP(totalHealing)
    pet:wakeUp()

    -- Apply regen xi.effect.

    pet:delStatusEffect(xi.effect.REGEN)
    pet:addStatusEffect(xi.effect.REGEN, { power = regenAmount, duration = regenTime, origin = player, tick = 3 }) -- 3 = tick, each 3 seconds.
    player:removeAmmo(1)

    return totalHealing
end

xi.job_utils.beastmaster.useUnleash = function(player, target, ability)
    player:addStatusEffect(xi.effect.UNLEASH, { power = 9, duration = 60, origin = player })

    return xi.effect.UNLEASH
end

xi.job_utils.beastmaster.useLeave = function(player, target, ability)
    local pet = target:getPet()

    if
        pet and
        pet:hasStatusEffect(xi.effect.HEALING)
    then
        pet:delStatusEffect(xi.effect.HEALING)
    end

    target:despawnPet()
end

xi.job_utils.beastmaster.useSnarl = function(player, target, ability)
    player:transferEnmity(player:getPet(), 99, 11.5)
end

xi.job_utils.beastmaster.useSic = function(player, target, ability)
    local pet = player:getPet()

    if pet:getLocalVar('sicQueued') == 1 then
        return
    end

    pet:setLocalVar('sicQueued', 1)
    pet:queue(0, doSic)
end

xi.job_utils.beastmaster.useHeel = function(player, target, ability)
    local pet = player:getPet()

    if pet:hasStatusEffect(xi.effect.HEALING) then
        pet:delStatusEffect(xi.effect.HEALING)
    end

    player:petRetreat()
end

xi.job_utils.beastmaster.useStay = function(player, target, ability)
    local pet = player:getPet()

    if not pet:hasPreventActionEffect() then
        -- reduce tick speed based on level. but never less than 5 and never
        -- more than 10.  This seems to mimic retail.  There is no formula
        -- that I can find, but this seems close.
        local level = 0
        if player:getMainJob() == xi.job.BST then
            level = player:getMainLvl()
        elseif player:getSubJob() == xi.job.BST then
            level = player:getSubLvl()
        end

        local tick = 10 - math.ceil(math.max(0, level / 20))

        pet:addStatusEffect(xi.effect.HEALING, { origin = player, tick = tick, icon = 0 })
        pet:setAnimation(0)
    end
end

xi.job_utils.beastmaster.useFight = function(player, target, ability)
    local pet = player:getPet()

    if player:checkDistance(pet) <= 25 then
        if pet:hasStatusEffect(xi.effect.HEALING) then
            pet:delStatusEffect(xi.effect.HEALING)
        end

        player:petAttack(target)
    end
end

xi.job_utils.beastmaster.useKillerInstinct = function(player, target, ability, action)
    -- Notes: Pet ecosystem is assigned to the subPower, then mapped to the correct killer mod in the effect script.
    local pet          = player:getPet()
    local petEcosystem = pet:getEcosystem()
    local power        = 10
    local duration     = 180 + (player:getMerit(xi.merit.KILLER_INSTINCT) - 10)

    target:addStatusEffect(xi.effect.KILLER_INSTINCT, { power = power, duration = duration, origin = player, subPower = petEcosystem })

    return xi.effect.KILLER_INSTINCT
end

xi.job_utils.beastmaster.useSpur = function(player)
    local power = 20 + player:getMod(xi.mod.ENHANCES_SPUR)          -- bonus STORETP
    local subpower = player:getJobPointLevel(xi.jp.SPUR_EFFECT) * 3 -- bonus attack
    local pet = player:getPet()
    if pet then
        pet:addStatusEffect(xi.effect.SPUR, { power = power, duration = 90, origin = player, subPower = subpower })
    end
end

xi.job_utils.beastmaster.useRunWild = function(player, target, ability, action)
    -- all but regen are a 25% bonus
    local power = 25
    local pet = player:getPet()
    if pet then
        -- mods aren't tied to an effect, just applied to the pet. They leave when the pet dies or despawns
        pet:addMod(xi.mod.ATTP, power)
        pet:addMod(xi.mod.ACC, pet:getACC() * power / 100)
        -- Yep, it's an MAB % addition
        -- "If you have no sources of Magic Attack Bonus while using the slug pet, then Run Wild actually makes his innate MAB penalty even more negative, thus reducing damage."
        pet:addMod(xi.mod.MATT, pet:getMod(xi.mod.MATT) * power / 100)
        pet:addMod(xi.mod.EVA, pet:getEVA() * power / 100)
        pet:addMod(xi.mod.DEFP, power)
        -- TODO find out this potency, but appears to be consistently 1% per tick with hare familiar at lvl 99
        pet:addMod(xi.mod.REGEN, 0.01 * pet:getMaxHP())

        -- After 5 minutes, the pet just despawns
        pet:setJugRemainingTime(300)
    end

    -- seems to display nothing in console, but this it the msg id from capture
    ability:setMsg(xi.msg.basic.TARG_OUT_OF_RANGE_2)

    return ability:getID()
end

xi.job_utils.beastmaster.useFeralHowl = function(player, target, ability, action)
    local modAcc       = player:getMerit(xi.merit.FERAL_HOWL)
    local feralHowlMod = player:getMod(xi.mod.FERAL_HOWL_DURATION)
    local duration     = 10

    -- Calculate duration bonus from gear
    if feralHowlMod >= 1 then
        -- https://ffxiclopedia.fandom.com/wiki/Monster_Jackcoat_%2B2
        -- Add 1 second duration per merit level if wearing Monster Jackcoat +2
        duration = duration + (modAcc / 5)
    end

    if
        xi.data.statusEffect.isTargetImmune(target, xi.effect.TERROR, xi.element.DARK) or
        xi.data.statusEffect.isTargetResistant(player, target, xi.effect.TERROR) or
        xi.data.statusEffect.isEffectNullified(target, xi.effect.TERROR, 0)
    then
        ability:setMsg(xi.msg.basic.JA_MISS_2)
    else
        -- modAcc returns 5 per merit level (5, 10, 15, 20, 25), providing 5% accuracy bonus per merit
        local params =
        {
            effectId       = xi.effect.TERROR,
            skillRank      = xi.skillRank.B_MINUS,
            magicalElement = xi.element.DARK,
            actorStat      = xi.mod.CHR,
            bonusMacc      = modAcc,
        }
        local resistanceRate = xi.combat.magicHitRate.calculateResistRate(player, target, params)

        if xi.data.statusEffect.isResistRateSuccessfull(xi.effect.TERROR, resistanceRate, 0) then
            target:addStatusEffect(xi.effect.TERROR, { power = 1, duration = duration * resistanceRate, origin = player })
        end
    end

    return xi.effect.TERROR
end
