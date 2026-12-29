-----------------------------------
-- Assault: Seagull Grounded
-- !instance 56 seagull_grounded
-- Objective: Escort the prisoner
-----------------------------------
local ID = zones[xi.zone.PERIQIA]
-----------------------------------
local content = InstanceAssault:new(
{
    suggestedLevel = 70,
    points         = 1100,
    releaseGrid    = 'F-11',
    runeOfRelease  = { -495.000, -9.695, -75.000, 0 },
    ancientLockbox = { -495.000, -9.900, -72.000, 0 },
})

content.loot =
{
    appraisalReward =
    {
        {
            { itemId = xi.item.UNAPPRAISED_GLOVES,  weight =  4500 },
            { itemId = xi.item.UNAPPRAISED_BOX,     weight =  3000 },
            { itemId = xi.item.UNAPPRAISED_SWORD,   weight =  1300 },
            { itemId = xi.item.UNAPPRAISED_POLEARM, weight =  1200 },
        },
    },

    bonusLoot =
    {
        {
            { itemId = xi.item.HI_POTION_P3,        weight = 10000 },
        },

        {
            { itemId = xi.item.HI_POTION_TANK,      weight =  3300 },
            { itemId = xi.item.NONE,                weight =  6700 },
        },

        {
            { itemId = xi.item.HI_RERAISER,         weight =  1700 },
            { itemId = xi.item.NONE,                weight =  8300 },
        },

        {
            { itemId = xi.item.HI_ETHER_TANK,       weight =  1200 },
            { itemId = xi.item.NONE,                weight =  8800 },
        },
    },
}

local section =
{
    startPoints =
    {
        [1] = { -311.427, -16.171,  380.434 },
        [2] = { -306.218, -16.394,  376.906 },
        [3] = { -304.320, -16.310,  369.537 },
        [4] = { -300.172, -16.159,  363.752 },
    },

    initialPath =
    {
        [ 1] = { -240.000, -15.620,  420.000 },
        [ 2] = { -244.353, -16.109,  419.121 },
        [ 3] = { -253.095, -15.975,  415.364 },
        [ 4] = { -259.992, -16.011,  411.470 },
        [ 5] = { -265.910, -16.386,  414.958 },
        [ 6] = { -270.617, -16.300,  420.347 },
        [ 7] = { -285.937, -16.172,  421.105 },
        [ 8] = { -287.426, -16.190,  421.537 },
        [ 9] = { -293.400, -16.340,  425.800 },
        [10] = { -300.280, -15.964,  426.120 },
        [11] = { -303.010, -15.637,  418.183 },
        [12] = { -299.148, -16.433,  410.676 },
        [13] = { -299.382, -16.025,  397.021 },
        [14] = { -302.133, -16.135,  390.716 },
        [15] = { -302.073, -16.280,  386.479 },
        [16] = { -299.586, -16.090,  380.067 },
        [17] = { -296.129, -16.319,  375.366 },
        [18] = { -295.874, -16.361,  373.553 },
        [19] = { -299.382, -16.140,  362.300 },
        [20] = { -298.429, -16.140,  342.763 },
        [21] = { -308.588, -16.278,  340.953 },
        [22] = { -324.166, -16.174,  340.258 },
        [23] = { -325.166, -16.178,  340.376 },
        [24] = { -331.779, -16.281,  344.733 },
        [25] = { -337.689, -16.161,  347.081 },
        [26] = { -338.334, -16.128,  347.046 },
        [27] = { -342.448, -15.524,  341.266 },
        [28] = { -340.097, -16.395,  333.285 },
        [29] = { -339.163, -16.312,  324.616 },
        [30] = { -339.031, -16.135,  311.706 },
        [31] = { -340.000, -15.752,  300.000 },
        [32] = { -339.125, -16.207,  294.714 },
        [33] = { -337.400, -16.250,  262.600 },
        [34] = { -339.490, -16.268,  254.195 },
        [35] = { -338.807, -16.115,  247.592 },
        [36] = { -338.712, -16.355,  222.700 },
        [37] = { -339.215, -16.285,  215.881 },
        [38] = { -339.162, -16.237,  198.496 },
        [39] = { -342.953, -16.159,  192.803 },
        [40] = { -343.300, -16.350,  187.100 },
    },

    sideRooms =
    {
        sideRoomOne =
        {
            west =
            {
                [1] = { -356.409, -16.132,  299.665 },
                [2] = { -362.488, -16.141,  299.575 },
                [3] = { -365.691, -16.035,  300.555 },
                [4] = { -385.800, -15.693,  300.198 },
                [5] = { -389.831, -15.748,  302.730 },
                [6] = { -390.031, -15.481,  301.343 },
            },
            east =
            {
                [1] = { -332.645, -16.147,  300.703 },
                [2] = { -323.262, -16.104,  299.115 },
                [3] = { -317.463, -16.183,  299.061 },
                [4] = { -293.495, -15.723,  300.787 },
                [5] = { -290.000, -15.245,  300.000 },
            },
        },

        sideRoomTwo =
        {
            west =
            {
                [1] = { -345.325, -16.193,  260.865 },
                [2] = { -365.063, -16.090,  260.988 },
                [3] = { -379.556, -15.808,  259.648 },
                [4] = { -385.077, -15.818,  260.303 },
                [5] = { -390.000, -15.261,  260.000 },
            },
            east =
            {
                [1] = { -330.251, -16.139,  260.601 },
                [2] = { -311.042, -16.018,  259.619 },
                [3] = { -302.363, -15.754,  264.075 },
                [4] = { -296.234, -15.803,  261.627 },
                [5] = { -290.201, -15.773,  261.328 },
                [6] = { -289.513, -15.672,  261.050 },
                [7] = { -289.923, -15.312,  260.165 },
            },
        },

        sideRoomThree =
        {
            west =
            {
                [1] = { -346.153, -16.236,  220.347 },
                [2] = { -356.428, -16.148,  220.026 },
                [3] = { -365.906, -16.005,  220.785 },
                [4] = { -386.462, -15.793,  219.010 },
                [5] = { -390.000, -15.245,  220.000 },
            },
            east =
            {
                [1] = { -330.255, -16.139,  220.015 },
                [2] = { -317.352, -16.151,  220.591 },
                [3] = { -310.799, -16.019,  219.858 },
                [4] = { -303.162, -15.843,  219.930 },
                [5] = { -291.294, -15.817,  220.836 },
                [6] = { -290.696, -15.809,  220.681 },
                [7] = { -289.903, -15.365,  219.450 },
            },
        },
    },

    lowerFork =
    {
        west =
        {
            [ 1] = { -349.380, -16.187,  185.222 },
            [ 2] = { -355.752, -16.137,  181.029 },
            [ 3] = { -374.879, -16.187,  178.631 },
            [ 4] = { -377.567, -16.093,  171.737 },
            [ 5] = { -379.308, -16.177,  164.260 },
            [ 6] = { -378.903, -16.287,  151.932 },
            [ 7] = { -384.466, -16.357,  146.695 },
            [ 8] = { -387.182, -16.028,  141.600 },
            [ 9] = { -380.123, -16.109,  125.349 },
            [10] = { -379.176, -16.033,  119.887 },
            [11] = { -376.252, -16.104,  111.672 },
            [12] = { -377.127, -16.459,  106.477 },
            [13] = { -379.202, -16.080,  100.783 },
            [14] = { -382.994, -16.299,   94.765 },
        },

        east =
        {
            [ 1] = { -334.210, -16.270,  189.140 },
            [ 2] = { -332.380, -16.240,  184.710 },
            [ 3] = { -327.995, -16.120,  183.339 },
            [ 4] = { -322.123, -16.016,  181.003 },
            [ 5] = { -306.962, -16.340,  179.115 },
            [ 6] = { -300.189, -16.111,  174.499 },
            [ 7] = { -299.222, -15.989,  169.554 },
            [ 8] = { -299.522, -16.252,  158.490 },
            [ 9] = { -302.870, -16.210,  152.605 },
            [10] = { -302.824, -16.400,  147.329 },
            [11] = { -309.356, -16.292,  145.173 },
            [12] = { -315.181, -16.151,  141.080 },
            [13] = { -324.153, -15.838,  140.443 },
            [14] = { -335.726, -15.934,  131.351 },
            [15] = { -338.241, -16.079,  123.296 },
            [16] = { -338.368, -16.088,  110.702 },
            [17] = { -334.235, -16.176,  104.564 },
            [18] = { -332.606, -16.200,  103.709 },
            [19] = { -311.740, -15.936,  101.007 },
            [20] = { -307.578, -15.808,  101.551 },
            [21] = { -301.914, -15.782,   97.236 },
            [22] = { -300.222, -15.720,   92.478 },
            [23] = { -300.000, -15.309,   95.000 },
            [24] = { -300.585, -15.539,   95.828 },
            [25] = { -306.164, -15.766,  100.870 },
            [26] = { -331.173, -16.445,   99.307 },
            [27] = { -335.813, -16.195,  100.339 },
            [28] = { -359.838, -16.286,  100.703 },
            [29] = { -372.999, -16.521,   92.426 },
        },
    },

    finalPath =
    {
        [ 1] = { -377.160, -16.130,   88.558 },
        [ 2] = { -378.482, -16.139,   84.031 },
        [ 3] = { -379.401, -16.241,   74.315 },
        [ 4] = { -375.370, -15.467,   61.008 },
        [ 5] = { -375.713, -15.573,   56.332 },
        [ 6] = { -377.823, -15.960,   53.003 },
        [ 7] = { -382.155, -16.086,   53.221 },
        [ 8] = { -390.062, -16.052,   58.919 },
        [ 9] = { -405.316, -16.109,   60.108 },
        [10] = { -411.645, -16.349,   64.864 },
        [11] = { -418.268, -16.196,   67.472 },
        [12] = { -422.123, -15.540,   61.139 },
        [13] = { -419.891, -16.369,   53.640 },
        [14] = { -419.214, -16.145,   34.359 },
        [15] = { -421.697, -16.678,   28.603 },
        [16] = { -422.582, -16.429,   23.933 },
        [17] = { -428.293, -16.132,   18.866 },
        [18] = { -428.999, -16.136,   12.626 },
        [19] = { -428.412, -16.161,    7.661 },
        [20] = { -420.830, -16.096,    6.212 },
        [21] = { -420.433, -16.096,    5.663 },
        [22] = { -419.332, -16.118,    1.032 },
        [23] = { -419.083, -16.131,   -5.882 },
        [24] = { -416.431, -16.220,  -14.212 },
        [25] = { -415.198, -15.613,  -20.422 },
        [26] = { -415.620, -15.638,  -21.303 },
        [27] = { -419.786, -16.058,  -27.061 },
        [28] = { -434.263, -16.202,  -20.546 },
        [29] = { -442.929, -16.171,  -20.063 },
        [30] = { -452.453, -15.150,  -27.295 },
        [31] = { -458.569, -10.989,  -27.494 },
        [32] = { -458.776,  -8.647,  -34.805 },
        [33] = { -457.681,  -9.599,  -51.307 },
        [34] = { -459.024, -10.045,  -59.911 },
        [35] = { -467.172, -10.172,  -64.002 },
        [36] = { -478.190, -10.118,  -62.838 },
        [37] = { -485.000,  -9.811,  -75.000 },
    },
}

local restPoints =
{
    [section.initialPath[31]]    = 'restPointOne',
    [section.lowerFork.west[13]] = 'restPointTwo',
    [section.lowerFork.east[22]] = 'restPointThree',
}

local branchPoints =
{
    [section.initialPath[31]] = 'sideRoomOne',
    [section.initialPath[33]] = 'sideRoomTwo',
    [section.initialPath[36]] = 'sideRoomThree',
    [section.initialPath[40]] = 'lowerFork',
}

for roomName, room in pairs(section.sideRooms) do
    restPoints[room.west[#room.west]] = string.format('%sWest', roomName)
    restPoints[room.east[#room.east]] = string.format('%sEast', roomName)
end

local branchOrder = { 'sideRoomOne', 'sideRoomTwo', 'sideRoomThree', 'lowerFork' }

local savedRoute = {}

-- Generates a route to travel - when fleeing he does not return to previously visited side rooms.
---@param instance CInstance
---@return table[] route
local function generateRoute(instance)
    local routeKey = 0

    for _, branch in ipairs(branchOrder) do
        routeKey = routeKey * 2 + instance:getLocalVar(string.format('[Seagull]%s', branch))
    end

    if savedRoute[routeKey] then
        return savedRoute[routeKey]
    end

    local route = {}

    ---@param point number[]
    local function add(point)
        if restPoints[point] then
            table.insert(route, { point[1], point[2], point[3], pause = true })
        else
            table.insert(route, point)
        end
    end

    ---@param branch string
    ---@return 'west'|'east'
    local function choose(branch)
        return instance:getLocalVar(string.format('[Seagull]%s', branch)) == 1 and 'west' or 'east'
    end

    for _, point in ipairs(section.initialPath) do
        add(point)

        local junction = #route
        local branch   = branchPoints[point]
        local rooms    = branch and section.sideRooms[branch]

        if rooms then
            local room = rooms[choose(branch)]

            for i = 1, #room do
                add(room[i])
            end

            for i = #room - 1, 1, -1 do
                add(room[i])
            end

            table.insert(route, { point[1], point[2], point[3], rejoin = junction })

            if not restPoints[point] then
                route[junction] = { point[1], point[2], point[3] }
            end

            route[junction].detour = #route

            -- Handles the escape route for points inside a side room.
            for index = junction + 1, #route - 1 do
                local roomPoint = route[index]

                route[index] =
                {
                    roomPoint[1],
                    roomPoint[2],
                    roomPoint[3],
                    pause     = roomPoint.pause,
                    escapeVia = #route,
                }
            end

        elseif branch == 'lowerFork' then
            for _, forkPoint in ipairs(section.lowerFork[choose(branch)]) do
                add(forkPoint)
            end

            for _, finalPoint in ipairs(section.finalPath) do
                add(finalPoint)
            end
        end
    end

    savedRoute[routeKey] = route

    return route
end

local escortState =
{
    WAITING   = 0, -- Initial state, waiting for someone to approach to start the escort.
    STARTING  = 1, -- Walking the start points onto the route. He never returns to these points once has left them.
    ADVANCING = 2, -- Advancing towards the victory point.
    FLEEING   = 3, -- Fleeing, pathing to the escape point.
    RESTING   = 4, -- Resting to catch his breath.
    DONE      = 5, -- At the escape point or victory point. No more pathing.
}

-- The speed that Excaliace runs at when fleeing, based on the level difference between him and the monster. Also changes the flavor text.
local fleeTiers =
{
    { maxLevelDifference = -2, text = ID.text.EXCALIACE_MESSAGE_OFFSET +  9, speed =  40 }, -- Over to you.
    { maxLevelDifference =  0, text = ID.text.EXCALIACE_MESSAGE_OFFSET + 10, speed =  52 }, -- What's this guy up to?
    { maxLevelDifference =  1, text = ID.text.EXCALIACE_MESSAGE_OFFSET + 11, speed =  68 }, -- Uh-oh.
    { maxLevelDifference =  2, text = ID.text.EXCALIACE_MESSAGE_OFFSET + 12, speed =  80 }, -- Wh-what the...!?
    { maxLevelDifference =  4, text = ID.text.EXCALIACE_MESSAGE_OFFSET + 13, speed = 120 }, -- H-help!!!
}

---@param excaliace CBaseEntity
---@param currentTime integer
---@param flee { text: integer?, speed: integer?, catchTime: integer }
local function startFleeing(excaliace, currentTime, flee)
    excaliace:clearPath()

    if flee.text then
        excaliace:showText(excaliace, flee.text)
    end

    if flee.speed then
        excaliace:setBaseSpeed(flee.speed)
    end

    excaliace:setLocalVar('catchableAt', currentTime + flee.catchTime)
    excaliace:setLocalVar('state', escortState.FLEEING)
    excaliace:setLocalVar('fleeTime', currentTime + math.randomInt(20, 30))
    excaliace:setLocalVar('reachedAt', 0)
    excaliace:setLocalVar('waitTime', 0)
end

---@param excaliace CBaseEntity
---@param currentTime integer
local function stopFleeing(excaliace, currentTime)
    excaliace:showText(excaliace, ID.text.EXCALIACE_MESSAGE_OFFSET + 17) -- Damn...
    excaliace:setBaseSpeed(40)
    excaliace:clearPath()
    excaliace:setLocalVar('state', escortState.ADVANCING)
    excaliace:setLocalVar('reachedAt', 0)
    excaliace:setLocalVar('waypoint', excaliace:getLocalVar('waypoint') + 1)
    excaliace:setLocalVar('waitTime', currentTime + 7)
end

local escortHandlers =
{
    -- Waiting in the doorway for someone to approach - this begins the escort.
    [escortState.WAITING] = function(excaliace, instance, currentTime, playerDistance)
        if playerDistance < 10 then
            excaliace:showText(excaliace, ID.text.EXCALIACE_MESSAGE_OFFSET) -- Such a lot of trouble for one little corsair... Shall we be on our way?
            excaliace:setLocalVar('state', escortState.STARTING)
        end
    end,

    [escortState.STARTING] = function(excaliace, instance, currentTime, playerDistance)
        local step  = excaliace:getLocalVar('approachStep') + 1
        local point = section.startPoints[step]

        if point then
            if not excaliace:atPoint(point) then
                excaliace:pathThrough(point)

                return
            end

            excaliace:setLocalVar('approachStep', step)

            point = section.startPoints[step + 1]

            if point then
                excaliace:pathThrough(point)

                return
            end
        end

        -- Point 19 is the point on the main path where the Assault begins. The points before it are used for the escape route.
        excaliace:setLocalVar('waypoint', 19)
        excaliace:setLocalVar('state', escortState.ADVANCING)
    end,

    [escortState.ADVANCING] = function(excaliace, instance, currentTime, playerDistance)
        local flee

        -- Excaliace flees when encountering an enemy, the higher level the enemy, the faster he runs.
        for _, enemy in pairs(instance:getMobs()) do
            if
                enemy:getID() ~= excaliace:getID() and
                enemy:isAlive() and
                excaliace:checkDistance(enemy) < 12
            then
                local levelDifference = enemy:getMainLvl() - excaliace:getMainLvl()

                for _, tier in ipairs(fleeTiers) do
                    if levelDifference <= tier.maxLevelDifference then
                        flee = { text = tier.text, speed = tier.speed, catchTime = 15 }
                        break
                    end
                end

                break
            end
        end

        -- If Excaliace hasn't been escorted for 10 seconds, he flees.
        if
            not flee and
            currentTime - excaliace:getLocalVar('escortSeen') >= 10
        then
            flee = { text = ID.text.EXCALIACE_MESSAGE_OFFSET + 14, speed = 80, catchTime = 10 } -- Now's my chance!
        end

        if flee then
            local waypoint  = excaliace:getLocalVar('waypoint')
            local fleePoint = generateRoute(instance)[waypoint]

            excaliace:setLocalVar('waypoint', fleePoint.escapeVia or fleePoint.rejoin or math.max(waypoint - 1, 1))
            startFleeing(excaliace, currentTime, flee)

            return escortState.FLEEING
        end

        if playerDistance < 2 then
            excaliace:clearPath()
            excaliace:setLocalVar('waitTime', math.max(excaliace:getLocalVar('waitTime'), currentTime + 3))

            if currentTime >= excaliace:getLocalVar('complainTime') then
                excaliace:showText(excaliace, ID.text.EXCALIACE_MESSAGE_OFFSET + 15) -- Okay, okay, you got me! I promise I won't run again if you step back a bit...please.
                excaliace:setLocalVar('complainTime', currentTime + 30)
            end
        end

        return escortState.ADVANCING
    end,

    -- Excaliace is fleeing, will continue until he runs out of breath or a player catches him.
    [escortState.FLEEING] = function(excaliace, instance, currentTime, playerDistance)
        if
            playerDistance < 6 and
            currentTime >= excaliace:getLocalVar('catchableAt')
        then
            stopFleeing(excaliace, currentTime)

            return
        end

        if currentTime >= excaliace:getLocalVar('fleeTime') then
            excaliace:showText(excaliace, ID.text.EXCALIACE_MESSAGE_OFFSET + 16) -- <Pant>...<wheeze>...
            excaliace:clearPath()
            excaliace:setLocalVar('state', escortState.RESTING)
            excaliace:setLocalVar('waitTime', currentTime + 30)

            return
        end

        return escortState.FLEEING
    end,

    -- Excaliace is catching his breath, he will resume fleeing once he has rested enough unless intercepted by a player.
    [escortState.RESTING] = function(excaliace, instance, currentTime, playerDistance)
        if playerDistance < 6 then
            local reachedAt = excaliace:getLocalVar('reachedAt')

            if reachedAt == 0 then
                excaliace:setLocalVar('reachedAt', currentTime)
            elseif currentTime >= reachedAt + 2 then
                stopFleeing(excaliace, currentTime)
            end

            return
        end

        excaliace:setLocalVar('reachedAt', 0)

        if currentTime < excaliace:getLocalVar('waitTime') then
            return
        end

        startFleeing(excaliace, currentTime, { catchTime = 10 })

        return escortState.FLEEING
    end,
}

---@param excaliace CBaseEntity
---@param instance CInstance
local function updateEscort(excaliace, instance)
    -- Excaliace has reached the escape point or end point. Nothing else to do.
    local pathingState = excaliace:getLocalVar('state')
    if pathingState == escortState.DONE then
        return
    end

    local currentTime    = GetSystemTime()
    local playerDistance = math.huge

    -- Check if Excaliace is being escorted by a player.
    for _, player in pairs(instance:getChars()) do
        playerDistance = math.min(playerDistance, excaliace:checkDistance(player))
    end

    if playerDistance < 10 then
        excaliace:setLocalVar('escortSeen', currentTime)
    end

    local handler = escortHandlers[pathingState]
    local pathing = handler and handler(excaliace, instance, currentTime, playerDistance)

    if not pathing then
        return
    end

    local route    = generateRoute(instance)
    local waypoint = excaliace:getLocalVar('waypoint')
    local point    = route[waypoint]

    if
        not point or
        currentTime < excaliace:getLocalVar('waitTime')
    then
        return
    end

    if not excaliace:atPoint(point) then
        excaliace:pathThrough(point)

        return
    end

    if pathing == escortState.ADVANCING then
        if
            point.pause and
            waypoint > excaliace:getLocalVar('pausedThrough')
        then
            excaliace:setLocalVar('pausedThrough', waypoint)
            excaliace:setLocalVar('waitTime', currentTime + 17)

            return
        end

        -- The goal is the last waypoint on the route, the escape point the first.
        if waypoint == #route then
            excaliace:setLocalVar('state', escortState.DONE)
            excaliace:showText(excaliace, ID.text.EXCALIACE_MESSAGE_OFFSET + 1) -- Yeah, I got it. Stay here and keep quiet.

            excaliace:timer(2000, function(excaliaceArg)
                excaliaceArg:showText(excaliaceArg, ID.text.EXCALIACE_MESSAGE_OFFSET + 2) -- Hey... It was a short trip, but nothing is ever dull around you, huh?
            end)

            excaliace:timer(7000, function()
                instance:complete()
            end)

            return
        end

        if
            point.detour and
            excaliace:getLocalVar('pausedThrough') > waypoint
        then
            waypoint = point.detour
        end

        waypoint = waypoint + 1
    else
        if waypoint == 1 then
            excaliace:showText(excaliace, ID.text.EXCALIACE_MESSAGE_OFFSET + 3) -- Heh. The Immortals really must be having troubles finding troops if they sent this bunch of slowpokes...
            excaliace:setLocalVar('state', escortState.DONE)
            instance:fail()

            return
        end

        waypoint = (point.rejoin or waypoint) - 1
    end

    excaliace:setLocalVar('waypoint', waypoint)

    local nextPoint = route[waypoint]
    if nextPoint then
        excaliace:pathThrough(nextPoint)
    end
end

-- The instance tick runs once per second which is too slow to emulate retail. Use a 400ms timer instead.
---@param excaliace CBaseEntity
---@param instance CInstance
local function scheduleEscortUpdate(excaliace, instance)
    excaliace:timer(400, function(excaliaceArg)
        if
            not excaliaceArg:isSpawned() or
            instance:failed() or
            instance:completed() or
            excaliaceArg:getLocalVar('state') == escortState.DONE
        then
            return
        end

        updateEscort(excaliaceArg, instance)
        scheduleEscortUpdate(excaliaceArg, instance)
    end)
end

-- Excaliace leaves once his route is rolled.
function content:onCreated(instance, leader)
    for _, branch in ipairs(branchOrder) do
        instance:setLocalVar(string.format('[Seagull]%s', branch), math.randomInt(0, 1))
    end

    local excaliace = SpawnMob(ID.mob.EXCALIACE, instance)
    if excaliace then
        scheduleEscortUpdate(excaliace, instance)
    end
end

return content
