-----------------------------------
-- Assault: Lamia No.13
-- Instance 5501
-- Objective: Eliminate Lamia No.13
-----------------------------------
local ID = zones[xi.zone.ILRUSI_ATOLL]
-----------------------------------

local content = InstanceAssault:new(
{
    zoneID           = xi.zone.ILRUSI_ATOLL,
    assaultID        = xi.assault.mission.LAMIA_NO_13,
    instanceID       = xi.assault.instance.LAMIA_NO_13,
    assaultArea      = xi.assault.assaultArea.ILRUSI_ATOLL,
    requiredOrders   = xi.keyItem.ILRUSI_ASSAULT_ORDERS,

    runeOfReleasePos = { x = 60.000, y = -3.978, z = -145.000, rot = 64 },
    ancientBoxPos    = { x = 63.000, y = -3.927, z = -144.999, rot = 64 },
    releasePos       = { x = 7, z = 8 },

    wallNPCs         = { ID.npc._1jd, ID.npc._jj1, ID.npc._jj2 },

    suggestedLevel   = 70,
    basePoints       = 1200,
    requiredProgress = 1,

    entranceParams   =
    {
        instanceID   = xi.assault.instance.LAMIA_NO_13,
        entryEvent   = { 219, 42, -4, 0, 70, xi.assault.assaultArea.ILRUSI_ATOLL, 1 },
        confirmEvent = { 219, 4 },
        memberEvent  = { 222, 4 },
    },
})

content.mobs =
{
    { baseID = ID.mob.LAMIA_NO13, offset = 3 },
}

content.loot =
{
    appraisalReward =
    {
        {
            { itemId = xi.item.UNAPPRAISED_BOW,      weight =  3334 },
            { itemId = xi.item.UNAPPRAISED_FOOTWEAR, weight =  3333 },
            { itemId = xi.item.UNAPPRAISED_BOX,      weight =  3333 },
        },
    },

    bonusLoot =
    {
        {
            { itemId = xi.item.HI_POTION_P3,         weight = 10000 },
        },

        {
            { itemId = xi.item.HI_RERAISER,          weight =  1500 },
            { itemId = xi.item.NONE,                 weight =  8500 },
        },

        {
            { itemId = xi.item.HI_POTION_TANK,       weight =  5000 },
            { itemId = xi.item.HI_ETHER_TANK,        weight =  3000 },
            { itemId = xi.item.NONE,                 weight =  2000 },
        },
    },
}

-- Lamia's walkways, from the retail captures. She walks straight lines between linked points.
-- Points 1 to 14 are the spots where she turns back.
local walkways =
{
    [ 1] = { x =    2.571, y = -4.933, z = -262.703, links = { 15, 16 } },
    [ 2] = { x =  138.244, y = -6.218, z = -119.245, links = { 56, 60 } },
    [ 3] = { x =  138.398, y = -6.398, z = -116.549, links = { 63 } },
    [ 4] = { x =   25.827, y = -4.431, z = -171.721, links = { 34 } },
    [ 5] = { x =   28.101, y = -4.547, z = -176.349, links = { 32, 33 } },
    [ 6] = { x =  137.622, y = -6.195, z =  -79.210, links = { 65 } },
    [ 7] = { x =  -11.582, y = -4.602, z = -139.413, links = { 45, 49 } },
    [ 8] = { x =  -54.454, y = -5.234, z = -179.449, links = { 42 } },
    [ 9] = { x =   18.252, y = -4.316, z =  -61.291, links = { 79 } },
    [10] = { x =   84.151, y = -5.630, z =  -60.890, links = { 77 } },
    [11] = { x =   56.296, y = -7.157, z = -243.835, links = { 24, 25 } },
    [12] = { x =   96.509, y = -5.790, z = -139.358, links = { 47 } },
    [13] = { x =  102.063, y = -6.573, z = -139.001, links = { 50 } },
    [14] = { x =   30.734, y = -6.877, z =  -97.560, links = { 71 } },
    [15] = { x =   11.708, y = -8.684, z = -258.709, links = { 1, 16, 17, 18 } },
    [16] = { x =    7.194, y = -5.789, z = -262.805, links = { 1, 15 } },
    [17] = { x =   29.209, y = -5.571, z = -265.806, links = { 15, 18, 19, 20 } },
    [18] = { x =   19.073, y = -7.341, z = -263.373, links = { 15, 17 } },
    [19] = { x =   46.467, y = -5.216, z = -263.448, links = { 17, 20, 21, 22 } },
    [20] = { x =   42.221, y = -5.286, z = -265.392, links = { 17, 19 } },
    [21] = { x =   50.666, y = -7.353, z = -256.315, links = { 19, 22, 23 } },
    [22] = { x =   55.800, y = -6.845, z = -250.679, links = { 19, 21, 23 } },
    [23] = { x =   60.152, y = -4.246, z = -245.365, links = { 21, 22, 24, 25 } },
    [24] = { x =   50.121, y = -7.642, z = -229.023, links = { 11, 23, 25, 26 } },
    [25] = { x =   55.081, y = -7.033, z = -238.523, links = { 11, 23, 24 } },
    [26] = { x =   39.415, y = -4.272, z = -220.431, links = { 24, 27, 28, 29 } },
    [27] = { x =   22.015, y = -4.363, z = -205.205, links = { 26, 28, 30 } },
    [28] = { x =   25.911, y = -3.973, z = -211.353, links = { 26, 27, 29 } },
    [29] = { x =   33.623, y = -4.248, z = -217.060, links = { 26, 28 } },
    [30] = { x =   21.682, y = -4.628, z = -193.491, links = { 27, 31, 32, 33 } },
    [31] = { x =   11.392, y = -8.011, z = -178.263, links = { 30, 32, 34, 35, 36 } },
    [32] = { x =   14.318, y = -7.312, z = -184.444, links = { 5, 30, 31 } },
    [33] = { x =   31.545, y = -4.136, z = -184.848, links = { 5, 30, 37 } },
    [34] = { x =   20.545, y = -4.424, z = -164.804, links = { 4, 31, 35, 37 } },
    [35] = { x =    4.002, y = -8.081, z = -181.633, links = { 31, 34, 36 } },
    [36] = { x =  -16.863, y = -9.073, z = -186.472, links = { 31, 35, 38 } },
    [37] = { x =   23.002, y = -4.150, z = -155.890, links = { 33, 34, 39, 40, 41 } },
    [38] = { x =  -28.429, y = -6.882, z = -186.194, links = { 36, 42, 43 } },
    [39] = { x =   31.401, y = -4.448, z = -148.722, links = { 37, 40 } },
    [40] = { x =   41.804, y = -4.186, z = -144.545, links = { 37, 39, 44 } },
    [41] = { x =   16.884, y = -6.048, z = -148.496, links = { 37, 45, 46 } },
    [42] = { x =  -44.955, y = -7.863, z = -187.167, links = { 8, 38, 43 } },
    [43] = { x =  -36.410, y = -7.967, z = -188.005, links = { 38, 42 } },
    [44] = { x =   62.534, y = -4.621, z = -145.191, links = { 40, 47, 48 } },
    [45] = { x =    5.023, y = -3.919, z = -136.937, links = { 7, 41 } },
    [46] = { x =    8.860, y = -7.139, z = -145.620, links = { 41, 49 } },
    [47] = { x =   86.899, y = -4.115, z = -139.151, links = { 12, 44, 48, 50 } },
    [48] = { x =   78.587, y = -3.912, z = -142.618, links = { 44, 47, 51 } },
    [49] = { x =    0.967, y = -4.200, z = -139.451, links = { 7, 46 } },
    [50] = { x =  112.543, y = -7.003, z = -138.987, links = { 13, 47, 52, 53 } },
    [51] = { x =   95.999, y = -4.903, z = -132.589, links = { 48, 53 } },
    [52] = { x =  118.729, y = -7.898, z = -135.203, links = { 50, 54 } },
    [53] = { x =  101.123, y = -6.683, z = -126.453, links = { 50, 51, 55 } },
    [54] = { x =  124.586, y = -7.237, z = -137.750, links = { 52, 56, 57 } },
    [55] = { x =   96.132, y = -3.739, z = -118.349, links = { 53, 58 } },
    [56] = { x =  140.200, y = -5.364, z = -124.766, links = { 2, 54, 57, 59, 60 } },
    [57] = { x =  132.683, y = -7.303, z = -132.859, links = { 54, 56, 60 } },
    [58] = { x =   95.250, y = -4.493, z = -112.177, links = { 55, 61, 62 } },
    [59] = { x =  141.478, y = -5.364, z = -113.543, links = { 56, 60, 63 } },
    [60] = { x =  141.458, y = -4.604, z = -121.452, links = { 2, 56, 57, 59 } },
    [61] = { x =   90.367, y = -5.222, z = -106.844, links = { 58, 62, 64 } },
    [62] = { x =   84.412, y = -5.902, z = -105.023, links = { 58, 61, 64 } },
    [63] = { x =  151.243, y = -4.419, z = -101.323, links = { 3, 59, 65, 66 } },
    [64] = { x =   70.706, y = -5.693, z = -104.658, links = { 61, 62, 67, 68 } },
    [65] = { x =  141.263, y = -4.057, z =  -83.670, links = { 6, 63, 66, 69 } },
    [66] = { x =  144.923, y = -3.871, z =  -92.023, links = { 63, 65 } },
    [67] = { x =   53.115, y = -8.190, z =  -89.340, links = { 64, 68, 70, 71 } },
    [68] = { x =   57.454, y = -7.970, z =  -92.241, links = { 64, 67, 70, 71 } },
    [69] = { x =  131.944, y = -7.433, z =  -69.469, links = { 65, 72 } },
    [70] = { x =   55.100, y = -8.257, z =  -72.603, links = { 67, 68, 73, 74 } },
    [71] = { x =   32.303, y = -7.388, z =  -95.590, links = { 14, 67, 68, 75 } },
    [72] = { x =  123.937, y = -4.114, z =  -58.554, links = { 69, 76 } },
    [73] = { x =   72.669, y = -4.336, z =  -57.999, links = { 70, 77 } },
    [74] = { x =   38.843, y = -4.274, z =  -58.928, links = { 70, 78, 79, 80 } },
    [75] = { x =   23.675, y = -7.488, z =  -89.579, links = { 71, 81 } },
    [76] = { x =  109.288, y = -5.263, z =  -55.458, links = { 72, 82 } },
    [77] = { x =   81.131, y = -4.537, z =  -58.599, links = { 10, 73, 83, 84 } },
    [78] = { x =   27.760, y = -7.320, z =  -68.978, links = { 74, 81 } },
    [79] = { x =   29.410, y = -3.762, z =  -55.438, links = { 9, 74 } },
    [80] = { x =   50.103, y = -3.239, z =  -52.970, links = { 74, 85 } },
    [81] = { x =   23.286, y = -8.853, z =  -80.196, links = { 75, 78 } },
    [82] = { x =  103.828, y = -4.668, z =  -50.603, links = { 76, 83 } },
    [83] = { x =   93.229, y = -4.604, z =  -55.932, links = { 77, 82 } },
    [84] = { x =   62.624, y = -3.494, z =  -51.448, links = { 77, 85 } },
    [85] = { x =   55.932, y = -4.027, z =  -54.989, links = { 80, 84 } },
}

-- Walks the mob over the walkways to a turn spot more than 10 yalms away, by the route with the fewest points.
-- The walk starts at the walkway point nearest the mob.
content.walkToTurnSpot = function(mob)
    local start = 1
    for index, point in ipairs(walkways) do
        if mob:checkDistance(point) < mob:checkDistance(walkways[start]) then
            start = index
        end
    end

    local turnSpots = {}
    for index = 1, 14 do
        if mob:checkDistance(walkways[index]) > 10 then
            table.insert(turnSpots, index)
        end
    end

    local destination = utils.randomEntry(turnSpots)
    local previous    = { [start] = start }
    local queue       = { start }
    local head        = 1

    -- Each point remembers the point it was first reached from.
    while not previous[destination] do
        local current = queue[head]
        head          = head + 1

        for _, linked in ipairs(walkways[current].links) do
            if not previous[linked] then
                previous[linked] = current
                table.insert(queue, linked)
            end
        end
    end

    local route   = { walkways[destination] }
    local current = destination
    while current ~= start do
        current = previous[current]
        table.insert(route, 1, walkways[current])
    end

    mob:pathThrough(route, xi.path.flag.COORDS)
end

-- Lamia joins her adds' fight when she is idle within 30 yalms.
content.pullLamia = function(add, target)
    local lamia = GetMobByID(ID.mob.LAMIA_NO13, add:getInstance())
    if
        lamia and
        lamia:isAlive() and
        not lamia:isEngaged() and
        add:checkDistance(lamia) <= 30
    then
        lamia:updateEnmity(target)
    end
end

-- An add stops acting at once and changes sides 5 seconds later.
-- A cast under way runs to its end and fails.
-- The stun holds the add, and the queue waits for the stun to end.
local function onCharmChange(add, effect)
    if
        effect:getEffectType() ~= xi.effect.CHARM_II or
        not add:isAlive() or
        add:getLocalVar('[Lamia]Spawned') == 0
    then
        return
    end

    add:disengage()

    -- The flag keeps the add out of a fight until it changes sides.
    add:setRoamFlags(xi.roamFlag.IGNORE)
    add:delStatusEffectSilent(xi.effect.STUN)
    add:addStatusEffect(xi.effect.STUN, { duration = 5, origin = add })
    add:setLocalVar('[Lamia]CharmChange', 1)

    -- Lamia and the other adds leave a charmed add alone at once.
    if add:hasStatusEffect(xi.effect.CHARM_II) then
        local instance = add:getInstance()
        for mobID = ID.mob.LAMIA_NO13, ID.mob.LAMIA_NO13 + 3 do
            local mob = GetMobByID(mobID, instance)
            if mob then
                mob:clearEnmityForEntity(add)
            end
        end
    end

    add:queue(5000, function(addArg)
        addArg:setLocalVar('[Lamia]CharmChange', 0)

        if not addArg:isAlive() then
            return
        end

        local isCharmed = addArg:hasStatusEffect(xi.effect.CHARM_II)
        local instance  = addArg:getInstance()
        local lamia     = GetMobByID(ID.mob.LAMIA_NO13, instance)

        -- Drops the claim and the enmity it picked up since the charm changed.
        addArg:disengage()

        -- A freed add walks Lamia's walkways while it has nothing to fight.
        addArg:setRoamFlags(isCharmed and xi.roamFlag.NONE or xi.roamFlag.SCRIPTED)
        addArg:setAllegiance(isCharmed and xi.allegiance.MOB or xi.allegiance.PLAYER)
        addArg:setAggressive(isCharmed)

        if not lamia or not lamia:isAlive() then
            return
        end

        -- A freed add turns on Lamia and on her charmed adds. It goes for a charmed add first about 7 times in 40.
        -- The first target on an empty enmity list gets the most enmity.
        if not isCharmed then
            local lamiaID     = lamia:getID()
            local charmedAdds = {}

            for addID = lamiaID + 1, lamiaID + 3 do
                local otherAdd = GetMobByID(addID, instance)
                if
                    otherAdd and
                    otherAdd:isAlive() and
                    otherAdd:hasStatusEffect(xi.effect.CHARM_II)
                then
                    table.insert(charmedAdds, otherAdd)
                end
            end

            if
                #charmedAdds > 0 and
                math.randomInt(1, 100) <= 18
            then
                addArg:addEnmity(utils.randomEntry(charmedAdds), 1, 0)
            end

            addArg:addEnmity(lamia, 1, 0)

            for _, otherAdd in ipairs(charmedAdds) do
                addArg:addEnmity(otherAdd, 1, 0)
            end

            return
        end

        -- A charmed add takes on Lamia's enmity, her own target first.
        local target = lamia:getTarget()
        if target then
            addArg:addEnmity(target, 1, 0)
        end

        for _, entry in pairs(lamia:getEnmityList()) do
            addArg:addEnmity(entry.entity, entry.ce, entry.ve)
        end
    end)
end

-- Lamia's adds spawn charmed and fight on her side.
-- Dispel or Lamia's death frees an add and Belly Dance charms it again.
content.charmAdd = function(mob)
    -- Dispel ignores effects without a duration.
    mob:addStatusEffect(xi.effect.CHARM_II, { duration = 3600, origin = mob, flag = xi.effectFlag.DISPELABLE })

    -- The charm an add spawns with is not a charm change.
    mob:setLocalVar('[Lamia]Spawned', 1)

    -- Adds go all over the atoll with Lamia, so they never walk back to their spawn.
    mob:setMobMod(xi.mobMod.DONT_ROAM_HOME, 1)
end

content.addListeners = function(mob)
    mob:addListener('EFFECT_GAIN', 'LAMIA_CHARM_GAIN', onCharmChange)
    mob:addListener('EFFECT_LOSE', 'LAMIA_CHARM_LOSE', onCharmChange)

    -- Lamia gains TP faster for each dead add.
    mob:addListener('DEATH', 'LAMIA_ADD_DEATH', function(addArg)
        local lamia = GetMobByID(ID.mob.LAMIA_NO13, addArg:getInstance())
        if lamia then
            lamia:addMod(xi.mod.REGAIN, 50)
        end
    end)

    -- A cast that fails at a charm change holds the add another 7 seconds before it changes sides.
    mob:addListener('MAGIC_INTERRUPTED', 'LAMIA_CHARM_CAST', function(addArg)
        if addArg:getLocalVar('[Lamia]CharmChange') == 1 then
            addArg:delStatusEffectSilent(xi.effect.STUN)
            addArg:addStatusEffect(xi.effect.STUN, { duration = 7, origin = addArg })
        end
    end)
end

return content:register()
