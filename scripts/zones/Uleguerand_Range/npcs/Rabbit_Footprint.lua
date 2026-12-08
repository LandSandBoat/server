-----------------------------------
-- Area: Uleguerand_Range
--  NPC: Rabbit Footprint (Spawns White/Black Coney)
-----------------------------------
local ID = zones[xi.zone.ULEGUERAND_RANGE]
-----------------------------------
---@type TNpcEntity
local entity = {}

local points =
{
    [1]  = { 400.458, -0.213, -409.720 },
    [2]  = { 439.256, -0.627, -446.558 },
    [3]  = { 429.110, -0.155, -442.944 },
    [4]  = { 432.120, -0.305, -396.474 },
    [5]  = { 437.899, -0.500, -398.987 },
    [6]  = { 406.710, -0.300, -392.979 },
    [7]  = { 434.465, -0.248, -434.037 },
    [8]  = { 445.859, -0.592, -398.744 },
    [9]  = { 422.783, -0.216, -421.674 },
    [10] = { 417.428,  0.263, -434.924 },
    [11] = { 419.377,  0.468, -398.980 },
    [12] = { 409.208, -0.239, -441.027 },
    [13] = { 393.854,  0.190, -421.878 },
    [14] = { 426.146, -0.033, -395.207 },
    [15] = { 410.160, -0.095, -418.202 },
    [16] = { 407.221, -0.418, -412.037 },
    [17] = { 449.983, -0.946, -413.586 },
    [18] = { 409.799, -0.413, -447.130 },
    [19] = { 437.587,  0.392, -417.850 },
    [20] = { 443.643,  0.070, -413.704 },
    [21] = { 440.870, -0.636, -393.258 },
    [22] = { 405.529, -0.423, -437.518 },
    [23] = { 413.824,  0.118, -394.560 },
    [24] = { 441.222, -0.450, -435.015 },
    [25] = { 438.701, -0.484, -404.304 },
    [26] = { 422.137,  0.100, -428.123 },
    [27] = { 417.454,  0.372, -441.082 },
    [28] = { 408.567, -0.271, -402.336 },
    [29] = { 402.194,  0.470, -420.592 },
    [30] = { 446.354, -0.617, -440.780 },
    [31] = { 425.804, -0.005, -425.895 },
    [32] = { 443.147,  0.452, -420.951 },
    [33] = { 422.259, -0.633, -388.615 },
    [34] = { 426.282, -0.230, -407.021 },
    [35] = { 428.500, -0.871, -391.102 },
    [36] = { 435.433, -0.471, -440.408 },
    [37] = { 425.977,  0.100, -431.673 },
    [38] = { 419.238, -0.318, -413.131 },
    [39] = { 410.868, -0.211, -434.906 },
    [40] = { 431.285,  0.079, -426.984 },
    [41] = { 426.274, -0.296, -414.039 },
    [42] = { 419.589,  0.337, -406.836 },
    [43] = { 432.190, -0.677, -408.074 },
    [44] = { 445.938, -0.591, -406.053 },
    [45] = { 400.286, -0.491, -395.835 },
    [46] = { 400.351, -0.500, -437.961 },
    [47] = { 402.710, -0.193, -429.876 },
    [48] = { 449.033, -0.915, -435.299 },
    [49] = { 397.604, -0.500, -402.486 },
    [50] = { 413.462, -0.353, -409.845 },
    [51] = { 417.857, -0.303, -417.934 },
    [52] = { 383.166, -1.456, -421.581 },
    [53] = { 394.034, -0.479, -430.375 },
    [54] = { 423.986,  0.300, -442.955 },
    [55] = { 412.926, -0.007, -443.657 },
    [56] = { 389.120, -0.213, -416.617 },
    [57] = { 396.403, -0.500, -443.747 },
    [58] = { 437.041, -0.186, -410.279 },
    [59] = { 386.393,  0.060, -403.771 },
    [60] = { 429.323, -0.166, -436.534 },
    [61] = { 423.131,  0.343, -437.150 },
    [62] = { 431.441,  0.244, -421.303 },
    [63] = { 392.397, -0.300, -406.649 },
    [64] = { 432.108,  0.000, -414.943 },
    [65] = { 417.315, -0.284, -447.252 },
    [66] = { 393.290, -0.365, -398.449 },
    [67] = { 448.589, -0.568, -421.824 },
    [68] = { 386.813, -1.340, -425.920 },
    [69] = { 434.950, -0.700, -391.823 },
    [70] = { 392.218, -0.689, -436.100 },
    [71] = { 384.124, -0.659, -412.686 },
    [72] = { 431.744, -0.624, -447.373 },
    [73] = { 445.661, -0.266, -429.155 },
    [74] = { 394.282, -0.215, -412.559 },
    [75] = { 438.380,  0.209, -424.908 },
    [76] = { 387.850, -1.136, -431.500 },
    [77] = { 431.200, -0.260, -402.743 },
}

local function updateFootprint(npc)
    npc:timer(math.randomInt(10000, 15000), updateFootprint)

    -- Not a full or new moon.
    local moonCycle = getVanadielMoonCycle()
    if
        moonCycle ~= xi.moonCycle.FULL_MOON and
        moonCycle ~= xi.moonCycle.NEW_MOON
    then
        npc:setLocalVar('activeTime', 0)
        npc:setStatus(xi.status.DISAPPEAR)
        return
    end

    -- Coney is already spawned
    if
        GetMobByID(ID.mob.WHITE_CONEY):isSpawned() or
        GetMobByID(ID.mob.BLACK_CONEY):isSpawned()
    then
        return
    end

    local activeTime = npc:getLocalVar('activeTime')

    -- Moon phase just changed. Set a 900 second timer
    if activeTime == 0 then
        npc:setLocalVar('activeTime', GetSystemTime() + 900)
        return
    end

    -- Still waiting on for the initial 900 second after moon phase change
    if GetSystemTime() < activeTime then
        return
    end

    -- Time to move the spot
    npc:setStatus(xi.status.DISAPPEAR)
    npc:timer(1000, function(npcArg)
        npcArg:setPos(unpack(points[math.randomInt(1, #points)]))
        npcArg:setStatus(xi.status.NORMAL)
    end)
end

entity.onSpawn = function(npc)
    npc:timer(math.randomInt(10000, 15000), updateFootprint)
end

local coneyTable =
{
    [xi.moonCycle.NEW_MOON ] = ID.mob.BLACK_CONEY,
    [xi.moonCycle.FULL_MOON] = ID.mob.WHITE_CONEY,
}

entity.onTrade = function(player, npc, trade)
    if not npcUtil.tradeMatches(trade, { { xi.item.SAN_DORIAN_CARROT, 1 } }) then
        return
    end

    local moonCycle = getVanadielMoonCycle()
    if
        moonCycle ~= xi.moonCycle.FULL_MOON and
        moonCycle ~= xi.moonCycle.NEW_MOON
    then
        return
    end

    local coney = coneyTable[moonCycle]
    GetMobByID(coney):setSpawn(npc:getXPos(), npc:getYPos(), npc:getZPos())

    if npcUtil.popFromQM(player, npc, coney, { hide = 0, look = true }) then
        player:tradeComplete()
        npc:setStatus(xi.status.DISAPPEAR)
    end
end

entity.onTrigger = function(player, npc)
    player:messageSpecial(ID.text.FRESH_RABBIT_TRACKS)
end

return entity
