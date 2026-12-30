-----------------------------------
-- Einherjar: Chamber planner
-----------------------------------
xi = xi or {}
xi.einherjar = xi.einherjar or {}

local ID = zones[xi.zone.HAZHALM_TESTING_GROUNDS]

-- Ensure two concurrent chambers cannot plan the same mobs
-- Each planned mob, and the chamber that holds it
local lockedMobs = {}

local function lockMobs(mobIds, chamberId)
    for _, mobId in ipairs(mobIds) do
        lockedMobs[mobId] = chamberId
    end
end

local function anyLocked(mobIds)
    return utils.any(mobIds, function(_, mobId)
        return lockedMobs[mobId] ~= nil
    end)
end

-- Frees all mobs planned for a chamber, even those that never spawned
xi.einherjar.unlockMobs = function(chamberId)
    for mobId, owner in pairs(lockedMobs) do
        if owner == chamberId then
            lockedMobs[mobId] = nil
        end
    end
end

local mobPool =
{
    [xi.einherjar.wing.WING_1] =
    {
        ID.mob.BUGARD_X,
        ID.mob.CHIGOE,
        ID.mob.CRAVEN_EINHERJAR,
        ID.mob.DARK_ELEMENTAL,
        ID.mob.EINHERJAR_EATER,
        ID.mob.HAZHALM_BAT,
        ID.mob.HAZHALM_BATS,
        ID.mob.HYNDLA,
        ID.mob.INFECTED_WAMOURA,
        utils.appendArrays(ID.mob.LOGI_GROW, ID.mob.LOGI),
        ID.mob.NICKUR,
        ID.mob.ROTTING_HUSKARL_WAR,
        ID.mob.ROTTING_HUSKARL_BLM,
        ID.mob.SJOKRAKJEN,
    },
    [xi.einherjar.wing.WING_2] =
    {
        ID.mob.BATTLEMITE,
        ID.mob.CHIGOE,
        ID.mob.CORRUPT_EINHERJAR,
        ID.mob.CRAVEN_EINHERJAR_BHOOT,
        ID.mob.EINHERJAR_BREI,
        ID.mob.EINHERJAR_EATER,
        ID.mob.FLAMES_OF_MUSPELHEIM,
        ID.mob.GARDSVOR,
        ID.mob.HAZHALM_BAT,
        ID.mob.HAZHALM_BATS,
        ID.mob.HAZHALM_LEECH,
        ID.mob.ODINS_FOOL,
        utils.appendArrays(ID.mob.ROTTING_HUSKARL_DRK, ID.mob.ROTTING_HUSKARL_THF),
        ID.mob.SJOKRAKJEN,
        ID.mob.UTGARTH_BAT,
        ID.mob.UTGARTH_BATS,
        ID.mob.UTGARTH_LEECH,
        ID.mob.WALDGEIST,
        ID.mob.WINEBIBBER,
    },
    [xi.einherjar.wing.WING_3] =
    {
        ID.mob.AUDHUMBLA,
        utils.appendArrays(ID.mob.BERSERKR_WAR, utils.appendArrays(ID.mob.BERSERKR_BLM, ID.mob.BERSERKR_DRK)),
        ID.mob.CORRUPT_EINHERJAR,
        ID.mob.DJIGGA,
        ID.mob.EXPERIMENTAL_POROGGO,
        ID.mob.FLAMES_OF_MUSPELHEIM,
        ID.mob.HAFGYGR,
        ID.mob.IDUN,
        ID.mob.INFECTED_WAMOURA,
        ID.mob.LIQUIFIED_EINHERJAR,
        ID.mob.LOGI,
        ID.mob.MARGYGR,
        ID.mob.MARID_X,
        ID.mob.MANTICORE_X,
        ID.mob.ODINS_JESTER,
        ID.mob.ORMR,
        ID.mob.SJOKRAKJEN,
        ID.mob.SOULFLAYER,
        ID.mob.UTGARTH_BAT,
        ID.mob.UTGARTH_BATS,
        ID.mob.UTGARTH_LEECH,
        ID.mob.VAMPYR_DOG,
        utils.appendArrays(ID.mob.VANQUISHED_EINHERJAR_THF, utils.appendArrays(ID.mob.VANQUISHED_EINHERJAR_BLM, ID.mob.VANQUISHED_EINHERJAR_DRK)),
        ID.mob.WIVRE_X,
    },
}

-- Max HP per tier
local hpTiers =
{
    { ids = ID.mob.AUDHUMBLA,                hp = { 11226, 23537, 35579 } },
    { ids = ID.mob.BATTLEMITE,               hp = {  8111, 14590, 21070 } },
    { ids = ID.mob.BERSERKR_BLM,             hp = {  7392, 13228, 19077 } },
    { ids = ID.mob.BERSERKR_DRK,             hp = {  7101, 12000, 16898 } },
    { ids = ID.mob.BERSERKR_WAR,             hp = {  7451, 12635, 17815 } },
    { ids = ID.mob.CHIGOE,                   hp = {  4856,  7262,  9668 } },
    { ids = ID.mob.CORRUPT_EINHERJAR,        hp = {  8972, 16092, 23211 } },
    { ids = ID.mob.CRAVEN_EINHERJAR_BHOOT,   hp = {  6395, 10490, 14585 } },
    { ids = ID.mob.DARK_ELEMENTAL,           hp = {  5527,  8837, 12147 } },
    { ids = ID.mob.DJIGGA,                   hp = {  5820,  9310, 12800 } },
    { ids = ID.mob.EINHERJAR_BREI,           hp = {  6388, 10168, 13948 } },
    { ids = ID.mob.EINHERJAR_EATER,          hp = {  8778, 17034, 25310 } },
    { ids = ID.mob.EXPERIMENTAL_POROGGO,     hp = {  7524, 13525, 19524 } },
    { ids = ID.mob.FLAMES_OF_MUSPELHEIM,     hp = {  8517, 15318, 22118 } },
    { ids = ID.mob.GARDSVOR,                 hp = {  7450, 12634, 17814 } },
    { ids = ID.mob.HAFGYGR,                  hp = { 13310, 29935, 46560 } },
    { ids = ID.mob.HAZHALM_BAT,              hp = {  8517, 15318, 22117 } },
    { ids = ID.mob.HAZHALM_BATS,             hp = {  7456, 12635, 17814 } },
    { ids = ID.mob.HAZHALM_LEECH,            hp = {  6922, 11403, 15884 } },
    { ids = ID.mob.HYNDLA,                   hp = {  7456, 12635, 17814 } }, -- Capture needed
    { ids = ID.mob.IDUN,                     hp = {  6395, 10490, 14585 } }, -- Capture needed
    { ids = ID.mob.INFECTED_WAMOURA,         hp = { 11613, 24340, 37070 } },
    { ids = ID.mob.LIQUIFIED_EINHERJAR,      hp = {  6908, 11741, 16563 } },
    { ids = ID.mob.LOGI,                     hp = {  8214, 14770, 21325 } },
    { ids = ID.mob.LOGI_GROW,                hp = {  7180, 12155, 17130 } },
    { ids = ID.mob.MANTICORE_X,              hp = { 13840, 31781, 49721 } },
    { ids = ID.mob.MARGYGR,                  hp = {  7188, 12152, 17121 } },
    { ids = ID.mob.MARID_X,                  hp = { 12772, 28020, 43260 } },
    { ids = ID.mob.NICKUR,                   hp = { 13843, 31850, 49723 } }, -- Capture needed
    { ids = ID.mob.ODINS_FOOL,               hp = {  7852, 14485, 21118 } },
    { ids = ID.mob.ODINS_JESTER,             hp = {  7854, 14490, 21126 } },
    { ids = ID.mob.ORMR,                     hp = { 13848, 32490, 51104 } },
    { ids = ID.mob.ROTTING_HUSKARL_BLM,      hp = {  6467, 10947, 15427 } }, -- Capture needed
    { ids = ID.mob.ROTTING_HUSKARL_DRK,      hp = {  7101, 12000, 16898 } },
    { ids = ID.mob.ROTTING_HUSKARL_THF,      hp = {  4870,  7268,  9670 } },
    { ids = ID.mob.SJOKRAKJEN,               hp = {  8520, 15316, 22113 } },
    { ids = ID.mob.SOULFLAYER,               hp = {  6467, 10946, 15470 } },
    { ids = ID.mob.UTGARTH_BAT,              hp = { 10115, 19709, 29300 } },
    { ids = ID.mob.UTGARTH_BATS,             hp = {  9051, 16701, 24349 } },
    { ids = ID.mob.UTGARTH_LEECH,            hp = {  9050, 16700, 24349 } },
    { ids = ID.mob.VAMPYR_DOG,               hp = {  7452, 12635, 17814 } }, -- Capture needed
    { ids = ID.mob.VANQUISHED_EINHERJAR_BLM, hp = {  6467, 10827, 15187 } },
    { ids = ID.mob.VANQUISHED_EINHERJAR_DRK, hp = {  7101, 12000, 16898 } },
    { ids = ID.mob.VANQUISHED_EINHERJAR_THF, hp = {  4870,  7268,  9670 } },
    { ids = ID.mob.WALDGEIST,                hp = {  7896, 14139, 20378 } },
    { ids = ID.mob.WINEBIBBER,               hp = {  6388, 10169, 13945 } },
    { ids = ID.mob.WIVRE_X,                  hp = { 13843, 31850, 49723 } },
}

local tierHPByMob = {}
for _, entry in ipairs(hpTiers) do
    for _, mobId in ipairs(entry.ids) do
        tierHPByMob[mobId] = entry.hp
    end
end

-- Rolls a tier for each family until they add up to the total, then returns the max HP of each mob
local function rollMaxHP(families, tierTotal)
    local tiers = {}
    local sum   = 0

    while sum ~= tierTotal do
        sum = 0
        for i = 1, #families do
            tiers[i] = math.randomInt(1, 3)
            sum      = sum + tiers[i]
        end
    end

    local maxHP = {}
    for index, family in ipairs(families) do
        for _, mobId in ipairs(family) do
            maxHP[mobId] = tierHPByMob[mobId] and tierHPByMob[mobId][tiers[index]]
        end
    end

    return maxHP
end

-- Returns a random mob family for given chamber tier
-- The family stays locked until the chamber closes
local function getRandomMobFamily(chamberTier, chamberId)
    local availableFamilies = {}

    -- Collect families that are not locked
    for _, mobFamily in ipairs(mobPool[chamberTier]) do
        -- Families can share mobs, like Logi in wings 1 and 3
        if not anyLocked(mobFamily) then
            table.insert(availableFamilies, mobFamily)
        end
    end

    if #availableFamilies == 0 then
        return nil
    end

    -- Lock the selected family
    local selectedFamily = availableFamilies[math.randomInt(1, #availableFamilies)]
    lockMobs(selectedFamily, chamberId)

    return selectedFamily
end

local bossPool =
{
    [xi.einherjar.wing.WING_1] =
    {
        ID.mob.HAKENMANN,
        ID.mob.HILDESVINI,
        ID.mob.HIMINRJOT,
        ID.mob.HRAESVELG,
        ID.mob.MORBOL_EMPEROR,
        ID.mob.NIHHUS,
    },
    [xi.einherjar.wing.WING_2] =
    {
        ID.mob.ANDHRIMNIR,
        ID.mob.ARIRI_SAMARIRI,
        ID.mob.BALRAHN,
        ID.mob.HRUNGNIR,
        ID.mob.MOKKURALFI,
        ID.mob.TANNGRISNIR,
    },
    [xi.einherjar.wing.WING_3] =
    {
        ID.mob.DENDAINSONNE,
        ID.mob.FREKE,
        ID.mob.GORGIMERA,
        ID.mob.MOTSOGNIR,
        ID.mob.STOORWORM,
        ID.mob.VAMPYR_JARL,
    },
}

-- Returns a random boss for given chamber tier
-- The boss stays locked until the chamber closes
local function getRandomBoss(chamberTier, chamberId)
    local availableBosses = {}

    -- Collect bosses that are not locked
    for _, boss in ipairs(bossPool[chamberTier]) do
        if not lockedMobs[boss] then
            table.insert(availableBosses, boss)
        end
    end

    if #availableBosses == 0 then
        return nil
    end

    -- Select a random boss
    local index        = math.randomInt(1, #availableBosses)
    local selectedBoss = availableBosses[index]

    -- Lock the selected boss and return it
    lockMobs({ selectedBoss }, chamberId)

    return selectedBoss
end

local specialPool =
{
    { ids = 0,                 chance =  2 },  -- Special mob may not spawn
    { ids = ID.mob.HUGINN,     chance = 30 },
    { ids = ID.mob.MUNINN,     chance = 30 },
    { ids = ID.mob.HEITHRUN,   chance =  8 },
    { ids = ID.mob.SAEHRIMNIR, chance = 30 },
}

-- Returns a random special mob
-- No lock is necessary since 9 copies exist
local function getRandomSpecial(chamberId)
    local rand       = math.randomInt(1, 100)
    local cumulative = 0

    for _, choice in ipairs(specialPool) do
        cumulative = cumulative + choice.chance
        if rand <= cumulative then
            return choice.ids ~= 0 and choice.ids[chamberId] or 0
        end
    end
end

local function generateDistribution(familyCount, waveCount)
    local distribution = {}

    -- Start by giving each wave at least one family
    for i = 1, waveCount do
        distribution[i] = 1
    end

    -- Distribute remaining families with a max limit of 2 per wave
    local remainingFamilies = familyCount - waveCount
    local validWaves        = {}

    for i = 1, waveCount do
        table.insert(validWaves, i)
    end

    while remainingFamilies > 0 and #validWaves > 0 do
        local waveIndex         = validWaves[math.randomInt(1, #validWaves)]
        distribution[waveIndex] = distribution[waveIndex] + 1
        remainingFamilies       = remainingFamilies - 1

        if distribution[waveIndex] == 2 then
            for i, v in ipairs(validWaves) do
                if v == waveIndex then
                    table.remove(validWaves, i)
                    break
                end
            end
        end
    end

    return distribution
end

local function getWaveCount(familyCount, chamberTier)
    if chamberTier == 1 then
        return 1  -- Always 1 wave
    end

    -- Generate wave count, but it cannot exceed family count
    local maxWaves = math.min(familyCount, (chamberTier == 2 and 2) or 3)

    if chamberTier == 2 then
        -- 1 or 2 waves (40%-60%)
        return math.randomInt(1, 100) > 40 and maxWaves or 1
    elseif chamberTier == 3 then
        -- 1 to 3 waves (5%-45%-45%), but max cannot exceed family count
        local roll = math.randomInt(1, 100)

        return (roll > 50 and maxWaves) or (roll > 5 and math.min(2, maxWaves)) or 1
    end
end

-- Generates a chamber plan based on the chamber ID and tier
-- All selected mobs are locked until released by the chamber
xi.einherjar.makeChamberPlan = function(chamberId)
    local chamberTier = math.ceil(chamberId / 3)
    local chamberConfig =
    {
        boss    = getRandomBoss(chamberTier, chamberId),
        special = getRandomSpecial(chamberId),
        waves   = {}
    }

    local demonFamily =
    {
        ID.mob.HERVARTH,
        ID.mob.HJORVARTH,
        ID.mob.HRANI,
        ID.mob.ANGANTYR,
        ID.mob.BUI,
        ID.mob.BRAMI,
        ID.mob.BARRI,
        ID.mob.REIFNIR,
        ID.mob.TIND,
        ID.mob.TYRFING,
        ID.mob.HADDING_THE_ELDER,
        ID.mob.HADDING_THE_YOUNGER
    }

    if not chamberConfig.boss then
        print('ERROR: Einherjar unable to plan chamber: no boss available for tier ', chamberTier)
        return nil
    end

    -- Get family count first before deciding on number of waves
    local familyCount
    if chamberTier == 1 then
        -- 1 to 2 families (40%-60%) over 1 wave
        familyCount = math.randomInt(1, 100) > 40 and 2 or 1
    elseif chamberTier == 2 then
        -- 2 to 3 families (75%-25%) over 1 or 2 waves (40%-60%)
        familyCount = math.randomInt(1, 100) > 25 and 2 or 3
    elseif chamberTier == 3 then
        -- 2 to 4 families (25%-50%-25%) over 1, 2, or 3 waves (5%-45%-45%)
        local roll  = math.randomInt(1, 100)
        familyCount = (roll > 75 and 4) or (roll > 25 and 3) or 2
    end

    local families = {}
    local isMotsognir = chamberConfig.boss == ID.mob.MOTSOGNIR
    local normalFamilyCount = isMotsognir and math.min(familyCount - 1, 2) or familyCount

    for j = 1, normalFamilyCount do
        local family = getRandomMobFamily(chamberTier, chamberId)
        if not family then
            print('ERROR: Einherjar unable to plan chamber: no mob family available for tier ', chamberTier)
            xi.einherjar.unlockMobs(chamberId)
            return nil
        end

        table.insert(families, family)
    end

    -- The number of families plus their tiers is always 4, 6 or 8 for wings 1, 2 and 3, and 4 with Motsognir
    local familyBudget = isMotsognir and 4 or 2 + chamberTier * 2
    chamberConfig.maxHP = rollMaxHP(families, familyBudget - normalFamilyCount)

    -- Enforce max 3 waves total
    local maxWaveCount = 3
    local waveCount = getWaveCount(familyCount, chamberTier)

    if isMotsognir and waveCount > maxWaveCount - 1 then
        waveCount = maxWaveCount - 1
    elseif waveCount > maxWaveCount then
        waveCount = maxWaveCount
    end

    -- Get wave count based on normal family count
    local normalWaveCount = isMotsognir and (waveCount - 1) or waveCount
    local distribution = generateDistribution(normalFamilyCount, normalWaveCount)

    local familyIndex = 1
    for _, numFamilies in ipairs(distribution) do
        local wave = {}

        for _ = 1, numFamilies do
            if families[familyIndex] then
                for _, id in ipairs(families[familyIndex]) do
                    table.insert(wave, id)
                end

                familyIndex = familyIndex + 1
            end
        end

        table.insert(chamberConfig.waves, wave)
    end

    if isMotsognir then
        table.insert(chamberConfig.waves, demonFamily)
    end

    chamberConfig.waveCount = #chamberConfig.waves
    return chamberConfig
end

-- Subdivides a list of mob IDs into random-sized subgroups
xi.einherjar.subDivideMobs = function(mobIds)
    local subdividedGroups = {}
    local shuffled         = utils.shuffle(mobIds)
    local index            = 1

    -- Divide into random-sized subgroups (between 2 and 5)
    while index <= #shuffled do
        local remaining = #shuffled - index + 1
        -- Random group size between 2 and 5, but not exceeding remaining mobs
        local groupSize = math.min(math.randomInt(2, 5), remaining)
        local subGroup  = {}

        for i = 0, groupSize - 1 do
            table.insert(subGroup, shuffled[index + i])
        end

        table.insert(subdividedGroups, subGroup)
        index = index + groupSize
    end

    return subdividedGroups
end

xi.einherjar.getRandomPosForMobGroup = function(chamberId, min, max)
    local groupOffsetX = math.randomInt(min, max)
    local groupOffsetZ = math.randomInt(min, max)

    if math.randomInt(1, 100) <= 50 then
        groupOffsetX = -groupOffsetX
    end

    if math.randomInt(1, 100) <= 50 then
        groupOffsetZ = -groupOffsetZ
    end

    return
    {
        xi.einherjar.chambers[chamberId].center[1] + groupOffsetX,
        xi.einherjar.chambers[chamberId].center[2],
        xi.einherjar.chambers[chamberId].center[3] + groupOffsetZ
    }
end
