-----------------------------------
-- Area: Ranguemont Pass
--  NPC: Myffore
-- !pos -179.951 4 -172.234 166
-----------------------------------
local ID = zones[xi.zone.RANGUEMONT_PASS]
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrigger = function(player, npc)
    player:startEvent(1)
end

entity.onEventFinish = function(player, csid, option, npc)
    if csid == 1 and option == 0 then
        local door     = GetNPCByID(npc:getID() + 1)
        local openTime = 10

        if
            not door or
            door:getAnimation() ~= xi.animation.CLOSE_DOOR
        then
            return
        end

        -- The Stone Plat's effect goes out while the door is open.
        SendEntityVisualPacket(ID.npc.STONE_PLAT, 'fust')
        SendEntityVisualPacket(ID.npc.STONE_PLAT, 'fued')
        door:openDoor(openTime)

        -- It comes back a second after the door shuts, unless the door has been opened again.
        door:timer((openTime + 1) * 1000, function(doorArg)
            if doorArg:getAnimation() == xi.animation.CLOSE_DOOR then
                SendEntityVisualPacket(ID.npc.STONE_PLAT, 'fust')
            end
        end)
    end
end

return entity
