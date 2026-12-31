-----------------------------------
-- Zone: Palborough Mines (143)
-----------------------------------
local palboroughMinesGlobal = require('scripts/zones/Palborough_Mines/globals')
-----------------------------------
---@type TZone
local zoneObject = {}

zoneObject.onInitialize = function(zone)
    xi.treasure.initZone(zone)
    xi.helm.initZone(zone, xi.helmType.MINING)

    zone:registerCuboidTriggerArea(1, 128.013, -32.374, 11.276, 136.663, -25.274, 16.026) -- raft at _3z2
    zone:registerCuboidTriggerArea(2, 127.998, -32.374, 21.206, 136.648, -25.274, 25.956) -- raft at _3z3
    zone:registerCuboidTriggerArea(3, 129.869, -32.383, 15.956, 134.069, -28.483, 16.456) -- gateway _3z1
    zone:registerCuboidTriggerArea(4, 129.869, -32.476, 26.007, 134.069, -28.576, 26.507) -- gateway _3z0
end

zoneObject.onZoneIn = function(player, prevZone)
    local cs = -1

    -- Logged in with a raft ride unfinished. Event 14 ends the ride.
    if palboroughMinesGlobal.getBoardedDock(player) then
        return 14
    end

    if
        player:getXPos() == 0 and
        player:getYPos() == 0 and
        player:getZPos() == 0
    then
        player:setPos(7, 0, 59, 254)
    end

    return cs
end

zoneObject.onConquestUpdate = function(zone, updatetype, influence, owner, ranking, isConquestAlliance)
    xi.conquest.onConquestUpdate(zone, updatetype, influence, owner, ranking, isConquestAlliance)
end

zoneObject.onTriggerAreaEnter = function(player, triggerArea)
end

zoneObject.onEventUpdate = function(player, csid, option, npc)
end

zoneObject.onEventFinish = function(player, csid, option, npc)
    if csid ~= 1 and csid ~= 14 then
        return
    end

    local dock = palboroughMinesGlobal.getBoardedDock(player)
    if not dock then
        return
    end

    -- The client answers event 1 with 112 when the player is aboard the raft.
    if csid == 1 and option ~= 112 then
        player:setCharVar(dock.mustZone, 0)
        return
    end

    player:timer(0, function(playerArg)
        playerArg:setAnimation(dock.rider)
    end)

    if csid == 14 then
        player:setPos(unpack(dock.landing))
    end
end

zoneObject.onZoneOut = function(player)
    xi.helm.onZoneOut(player)
end

return zoneObject
