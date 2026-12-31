-----------------------------------
-- Zone: Palborough Mines (143)
-----------------------------------
local ID = zones[xi.zone.PALBOROUGH_MINES]
-----------------------------------
local palboroughMinesGlobal = {}

-- Dock data: Both rafts have their own dock and only one is present at a time.
-- mustZone is set from boarding until the player reaches another zone.
palboroughMinesGlobal.docks =
{
    [1] =
    {
        lever    = ID.npc.RAFT_LEVER_SOUTH,
        gate     = ID.npc.RAFT_GATE_SOUTH,
        tunnel   = ID.npc.RAFT_TUNNEL_SOUTH,
        raft     = ID.npc.RAFT_SOUTH,
        moored   = xi.animation.ANIMATION_27,
        away     = xi.animation.ANIMATION_26,
        rider    = xi.animation.ANIMATION_28,
        mustZone = '[dock1]mustZone',
        landing  = { -96.258, 2.957, 68.492, 7, xi.zone.ZERUHN_MINES },
    },
    [2] =
    {
        lever    = ID.npc.RAFT_LEVER_NORTH,
        gate     = ID.npc.RAFT_GATE_NORTH,
        tunnel   = ID.npc.RAFT_TUNNEL_NORTH,
        raft     = ID.npc.RAFT_NORTH,
        moored   = xi.animation.ANIMATION_30,
        away     = xi.animation.ANIMATION_29,
        rider    = xi.animation.ANIMATION_31,
        mustZone = '[dock2]mustZone',
        landing  = { -106.584, 2.957, 68.444, 13, xi.zone.ZERUHN_MINES },
    },
}

-- The dock whose raft the player boarded, if they have not zoned since.
palboroughMinesGlobal.getBoardedDock = function(player)
    for _, dock in ipairs(palboroughMinesGlobal.docks) do
        if player:getCharVar(dock.mustZone) ~= 0 then
            return dock
        end
    end
end

local function animate(npcId, animation)
    local npc = GetNPCByID(npcId)
    if npc then
        npc:setAnimation(animation)
    end
end

-- Trigger areas 1 and 2 are the rafts, 3 and 4 are the gateways.
local function startRide(zone, dock)
    for _, player in pairs(zone:getPlayers()) do
        -- Anyone still in an event misses the raft.
        if not player:isInEvent() then
            if player:isPlayerInTriggerArea(dock) then
                player:setCharVar(palboroughMinesGlobal.docks[dock].mustZone, player:getZoneID())
                player:startEvent(1, {
                    [0]   = dock - 1,
                    [1]   = math.floor(player:getXPos() * 1000),
                    [2]   = math.floor(player:getZPos() * 1000),
                    [3]   = math.floor(player:getYPos() * 1000),
                    [4]   = player:getRotPos() * 16,
                    flags = bit.bor(xi.cutsceneFlag.SEND_POSITION, xi.cutsceneFlag.UNKNOWN_0008),
                })
            elseif player:isPlayerInTriggerArea(dock + 2) then
                player:startEvent(15, {
                    [0]   = dock - 1,
                    flags = bit.bor(xi.cutsceneFlag.SEND_POSITION, xi.cutsceneFlag.UNKNOWN_0008),
                })
            end
        end
    end
end

-- Sends one raft off to Zeruhn Mines and brings the other in.
palboroughMinesGlobal.launchRaft = function(lever, dock)
    local zone     = lever:getZone()
    local leaving  = palboroughMinesGlobal.docks[dock]
    local arriving = palboroughMinesGlobal.docks[3 - dock]

    -- A lever can only be targeted while its raft is in.
    lever:setUntargetable(true)
    lever:setAnimation(xi.animation.OPEN_DOOR)
    animate(leaving.gate, xi.animation.CLOSE_DOOR)

    lever:timer(2600, function()
        startRide(zone, dock)
    end)

    lever:timer(7500, function()
        animate(leaving.tunnel, xi.animation.OPEN_DOOR)
    end)

    lever:timer(9700, function()
        animate(leaving.raft, leaving.away)
    end)

    lever:timer(15200, function()
        for _, player in pairs(zone:getPlayers()) do
            if player:getCharVar(leaving.mustZone) ~= 0 then
                player:startEvent(14)
                player:setAnimation(leaving.rider) -- the event resets it
            end
        end
    end)

    lever:timer(23800, function()
        animate(leaving.tunnel, xi.animation.CLOSE_DOOR)
    end)

    -- A rider whose client dropped out never ends event 14. Retail still lands them in Zeruhn Mines.
    lever:timer(25000, function()
        for _, player in pairs(zone:getPlayers()) do
            if player:getCharVar(leaving.mustZone) ~= 0 then
                player:setPos(unpack(leaving.landing))
            end
        end
    end)

    lever:timer(29000, function()
        animate(arriving.tunnel, xi.animation.OPEN_DOOR)
        animate(arriving.raft, arriving.moored)
    end)

    lever:timer(45200, function()
        animate(arriving.tunnel, xi.animation.CLOSE_DOOR)
        animate(arriving.gate, xi.animation.OPEN_DOOR)

        local arrivingLever = GetNPCByID(arriving.lever)
        if arrivingLever then
            arrivingLever:setUntargetable(false)
            arrivingLever:setAnimation(xi.animation.CLOSE_DOOR)
        end
    end)
end

return palboroughMinesGlobal
