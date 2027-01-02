-----------------------------------
-- Area: Al'Taieu
--   NM: Jailer of Love
-- !pos 431.522 -0.912 -603.503 33
-- Since the September 9, 2008 version update, it is gone two hours after it appears.
-- Source: https://www.playonline.com/pcd/verup/ff11/detail/3656/detail.html
-- Source: https://www.playonline.com/pcd/verup/ff11us/detail/3668/detail.html
-----------------------------------
local ID = zones[xi.zone.ALTAIEU]
-----------------------------------
---@type TMobEntity
local entity = {}

xi.jol = xi.jol or {}
xi.jol.lastEnmityList = {}

-- TODO: capture the following
-- Actual draw in distance & behavior
-- Actual standback distance
-- Bio 3 DoT power
-- better MP estimation and/or does it have refresh
-- MAB if any

-- Its minions come in groups of three. These are the offsets of the first one in each.
-- The first nine calls take turns: Ru'phuabo, Qn'xzomit, Qn'hpemde.
local firstCalls = { 1, 10, 19, 4, 13, 22, 7, 16, 25 }

local spellLists =
{
    [xi.element.FIRE]    = xi.mobSpellList.JAILER_OF_LOVE_FIRE,
    [xi.element.ICE]     = xi.mobSpellList.JAILER_OF_LOVE_ICE,
    [xi.element.WIND]    = xi.mobSpellList.JAILER_OF_LOVE_WIND,
    [xi.element.EARTH]   = xi.mobSpellList.JAILER_OF_LOVE_EARTH,
    [xi.element.THUNDER] = xi.mobSpellList.JAILER_OF_LOVE_LIGHTNING,
    [xi.element.WATER]   = xi.mobSpellList.JAILER_OF_LOVE_WATER,
    [xi.element.LIGHT]   = xi.mobSpellList.JAILER_OF_LOVE_LIGHT,
    [xi.element.DARK]    = xi.mobSpellList.JAILER_OF_LOVE_DARK,
}

-- Animations, action IDs and elemental absorb mods are directly mapped to eachother per retail caps
-- in the 'standard' order, Fire Ice Wind Earth Thunder Water Holy Dark
local eleAbsorbActionID   = { 603, 604, 624, 404, 625, 626, 627, 307 }
local eleAbsorbAnimations = { 432, 433, 434, 435, 436, 437, 438, 439 }

local astralFlowPets = function()
    for i = ID.mob.JAILER_OF_LOVE + 1, ID.mob.JAILER_OF_LOVE + 27 do
        local pet = GetMobByID(i)
        if pet and pet:isAlive() then
            pet:timer(1100, function(petArg)
                if
                    petArg:getSpecies() == xi.mobSpecies.XZOMIT or -- xzomit
                    petArg:getSpecies() == xi.mobSpecies.XZOMIT_CHILD    -- xzomit child
                then
                    petArg:useMobAbility(xi.mobSkill.MANTLE_PIERCE, nil, 350)
                elseif petArg:getSpecies() == xi.mobSpecies.HPEMDE then -- hpemde
                    petArg:useMobAbility(xi.mobSkill.SINUATE_RUSH, nil, 350)
                elseif petArg:getSpecies() == xi.mobSpecies.PHUABO then -- Phuabo
                    petArg:useMobAbility(xi.mobSkill.AERIAL_COLLISION, nil, 350)
                end
            end)
        end
    end
end

local spawnPets = function(mob, groupOffset)
    mob:entityAnimationPacket('casm')
    mob:setAutoAttackEnabled(false)
    mob:setMagicCastingEnabled(false)
    mob:setMobAbilityEnabled(false)
    mob:timer(5000, function(mobArg)
        if not mobArg:isAlive() then
            return
        end

        mobArg:entityAnimationPacket('shsm')
        mobArg:setAutoAttackEnabled(true)
        mobArg:setMagicCastingEnabled(true)
        mobArg:setMobAbilityEnabled(true)

        local pos    = mobArg:getPos()
        local target = mobArg:getTarget()
        for i, offset in ipairs({ { x = 2, z = 2 }, { x = -2, z = 2 }, { x = 2, z = -2 } }) do
            local minion = GetMobByID(mobArg:getID() + groupOffset + i - 1)
            if minion and not minion:isSpawned() then
                minion:setSpawn(pos.x + offset.x, pos.y, pos.z + offset.z)
                SpawnMob(minion:getID())
                if target then
                    minion:updateEnmity(target)
                end
            end
        end
    end)
end

local cleanupPets = function(mob)
    if mob then
        mob:clearTimerQueue()
    end

    for i = ID.mob.JAILER_OF_LOVE + 1, ID.mob.JAILER_OF_LOVE + 27 do
        local pet = GetMobByID(i)
        if pet and pet:isSpawned() then
            DespawnMob(i)
        end
    end
end

entity.onMobInitialize = function(mob)
    mob:setMobMod(xi.mobMod.IDLE_DESPAWN, 180)
    mob:setMobMod(xi.mobMod.SUPERLINK, mob:getTargID())
end

local function getAbsorbMod(element)
    local absorbMod = xi.data.element.getElementalAbsorptionModifier(element)

    return absorbMod
end

entity.onMobSpawn = function(mob)
    mob:setAnimationSub(0)
    mob:setLocalVar('vanishTime', GetSystemTime() + utils.hours(2))

    -- Both are off while it calls minions, and it can die or vanish then.
    mob:setAutoAttackEnabled(true)
    mob:setMobAbilityEnabled(true)

    mob:setBehavior(xi.behavior.STANDBACK)
    mob:setMobMod(xi.mobMod.STANDBACK_RANGE, 13) -- Guessed, seems approximate based on era videos
    mob:setMobMod(xi.mobMod.MAGIC_COOL, 20)      -- Seems to be 20~22 depending if a TP move is in the way

    mob:addMod(xi.mod.REGEN, 260)
    mob:setMod(xi.mod.DMGMAGIC, -5000) -- starts the fight with -50% magic damage taken, reduced to 25% after regen is taken off.
    mob:setMod(xi.mod.ATT, 452)
    mob:setMod(xi.mod.DEF, 620)
    mob:setMod(xi.mod.EVA, 328)

    -- TODO - used to be catch all for SLEEP immunity, but I assume it's immune to both
    mob:addImmunity(xi.immunity.LIGHT_SLEEP)
    mob:addImmunity(xi.immunity.DARK_SLEEP)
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
    mob:addImmunity(xi.immunity.TERROR)

    local currentAbsorb = math.randomInt(1, 8) -- pick a random element to absorb after engaging

    mob:setLocalVar('currentAbsorb', currentAbsorb)
    mob:setSpellList(spellLists[currentAbsorb])
    mob:setMod(getAbsorbMod(currentAbsorb), 100)
end

entity.onMobEngage = function(mob, target)
    mob:hideName(false)
    mob:setUntargetable(false)
    mob:setMagicCastingEnabled(true)
    mob:setAnimationSub(2)
    mob:setLocalVar('elementAbsorb', GetSystemTime() + math.randomInt(125, 185))
    mob:setLocalVar('pop_pets', GetSystemTime() + math.randomInt(125, 185))
    mob:setLocalVar('astralFlowHPP', 80)
end

entity.onMobFight = function(mob, target)
    local currentTime = GetSystemTime()
    if currentTime >= mob:getLocalVar('vanishTime') then
        mob:messageText(mob, ID.text.VOIDWALKER_DESPAWN, false, 6)
        DespawnMob(mob:getID())
        return
    end

    local distance = mob:checkDistance(target)
    local drawInTable =
    {
        conditions =
        {
            distance >= mob:getMeleeRange(target) and distance >= 20,
        },
        position = mob:getPos(), -- Guessed
    }

    utils.drawIn(target, drawInTable)

    -- reduce regen after nine Xzomits and Hpemdes (total of both) groups are killed
    if
        mob:getLocalVar('JoL_Regen_Reduction') == 0 and
        mob:getLocalVar('JoL_Qn_xzomit_Killed') >= 9 and
        mob:getLocalVar('JoL_Qn_hpemde_Killed') >= 9
    then
        mob:setLocalVar('JoL_Regen_Reduction', 1)
        mob:delMod(xi.mod.REGEN, 260)
        mob:setMod(xi.mod.DMGMAGIC, -2500) -- magic damage taken reduced from 50% to 25% after killing nine xzomits and hpemdes
    end

    -- every 2 to 3 minutes JoL will change the element it absorbs/casts spells this change happens after a two hour animation
    if currentTime > mob:getLocalVar('elementAbsorb') then

        local previousAbsorb = mob:getLocalVar('currentAbsorb')
        mob:setLocalVar('elementAbsorb', currentTime + math.randomInt(125, 185))
        mob:setLocalVar('twohour_tp', mob:getTP())

        -- remove previous absorb mod, if set
        if previousAbsorb > 0 then
            mob:setMod(getAbsorbMod(previousAbsorb), 0)
        end

        -- add new absorb mod
        local currentAbsorb = math.randomInt(1, 8)
        mob:setLocalVar('currentAbsorb', currentAbsorb)

        -- Inject 2hr animation based on element, this shows in the captures.
        mob:injectActionPacket(mob:getID(), 11, eleAbsorbAnimations[currentAbsorb], 0x18, 0, 0, eleAbsorbActionID[currentAbsorb], 0)
        mob:setSpellList(spellLists[mob:getLocalVar('currentAbsorb')])

        mob:setMod(getAbsorbMod(currentAbsorb), 100)
        mob:addTP(mob:getLocalVar('twohour_tp'))
        mob:setLocalVar('twohour_tp', 0)
    end

    -- Calls minions every 2 to 3 minutes.
    if
        currentTime > mob:getLocalVar('pop_pets') and
        mob:canUseAbilities() and
        mob:actionQueueEmpty()
    then
        mob:setLocalVar('pop_pets', currentTime + math.randomInt(125, 185))

        local calls       = mob:getLocalVar('SPAWNS') + 1
        local groupOffset = firstCalls[calls]
        mob:setLocalVar('SPAWNS', calls)

        -- Later calls fill the first group with someone missing.
        for i = 1, 27 do
            if groupOffset then
                break
            end

            local minion = GetMobByID(mob:getID() + i)
            if minion and not minion:isSpawned() then
                groupOffset = i - (i - 1) % 3
            end
        end

        if groupOffset then
            spawnPets(mob, groupOffset)
        end
    end

    -- Uses Astral Flow at 80 percent HP and each time it has lost another 20, but only with a minion alive.
    -- Capture needed. Only the 80 percent is certain. The next one came 10 seconds later, near 50.
    local hpp = mob:getHPP()
    if
        hpp <= mob:getLocalVar('astralFlowHPP') and
        currentTime >= mob:getLocalVar('astralFlowTime') and
        mob:canUseAbilities() and
        mob:actionQueueEmpty()
    then
        for offset = 1, 27 do
            local minion = GetMobByID(mob:getID() + offset)
            if minion and minion:isAlive() then
                -- It has no avatar. Astral Flow calls the mob at this offset unless it is already up, so this is one that is.
                mob:setMobMod(xi.mobMod.ASTRAL_PET_OFFSET, offset)
                mob:setLocalVar('astralFlowHPP', math.max(hpp - 20, 0))
                mob:useMobAbility(xi.mobSkill.ASTRAL_FLOW_1)
                break
            end
        end
    end

    -- empty table
    for key in pairs(xi.jol.lastEnmityList) do
        xi.jol.lastEnmityList[key] = nil
    end

    local enmityList = mob:getEnmityList()
    for index in ipairs(enmityList) do

        xi.jol.lastEnmityList[index] = {}
        local tempEntity = enmityList[index]['entity']
        local ce         = enmityList[index]['ce']
        local ve         = enmityList[index]['ve']

        xi.jol.lastEnmityList[index]['id'] = tempEntity:getID()
        xi.jol.lastEnmityList[index]['ce'] = ce
        xi.jol.lastEnmityList[index]['ve'] = ve
    end
end

entity.onMobWeaponSkill = function(mob, target, skill, action)
    local skillId = skill:getID()

    if skillId == xi.mobSkill.ASTRAL_FLOW_1 then
        mob:setLocalVar('astralFlowTime', GetSystemTime() + 10)
        astralFlowPets()
    end
end

entity.onMobDeath = function(mob, player, optParams)
    cleanupPets(mob)

    if math.randomInt(1, 100) <= 25 then -- 25% chance to spawn Absolute Virtue
        local highestEnmityTarget = nil
        local highestEnmity = -1

        for index in ipairs(xi.jol.lastEnmityList) do
            local id = xi.jol.lastEnmityList[index]['id']
            local ce = xi.jol.lastEnmityList[index]['ce']
            local ve = xi.jol.lastEnmityList[index]['ve']

            local target = GetPlayerByID(id)
            if target == nil then
                -- try mob
                target = GetEntityByID(id, mob:getInstance(), true)
            end

            local enmity = ce + ve
            if target then
                if enmity > highestEnmity then
                    highestEnmityTarget = target
                    highestEnmity       = enmity
                end
            end
        end

        local av = GetMobByID(ID.mob.ABSOLUTE_VIRTUE)

        if av then
            local pos = mob:getPos()

            av:setSpawn(pos.x, pos.y, pos.z, pos.rot)

            mob:timer(10000, function(mobArg)
                SpawnMob(ID.mob.ABSOLUTE_VIRTUE)

                if highestEnmityTarget then
                    av:updateEnmity(highestEnmityTarget)
                    av:updateClaim(highestEnmityTarget)
                end
            end)
        end
    end
end

entity.onMobDespawn = function(mob)
    -- In case JoL despawns on its own, despawn the mobs. note: mob:isAlive returns false here
    cleanupPets(mob)
end

return entity
