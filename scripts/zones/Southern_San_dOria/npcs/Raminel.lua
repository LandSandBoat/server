-----------------------------------
-- Area: Southern San d'Oria
--  NPC: Raminel
-- Involved in Quests: Riding on the Clouds
-- !pos -56 2 -21 230
-----------------------------------
local ID = zones[xi.zone.SOUTHERN_SAN_DORIA]
-----------------------------------
---@type TNpcEntity
local entity = {}

local toAuctionHouse =
{
    { x = -140.347, y = -2.000, z = 15.665, wait = 1100 },
    { x = -106.910, y = -2.000, z = 16.560 },
    { x = -58.160, y = 2.000, z = -20.630 },
    { x = -13.241, y = 1.699, z = -29.616, rotation = 8, wait = 9500 },
}

local toLusiane =
{
    { rotation = 137, wait = 300 },
    { x = -58.160, y = 2.000, z = -20.630 },
    { x = -106.910, y = -2.000, z = 16.560 },
    { x = -140.347, y = -2.000, z = 15.665, wait = 700 },
    { rotation = 92 },
}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:setPos(xi.path.first(toAuctionHouse))
    npc:pathThrough(toAuctionHouse, xi.path.flag.PATROL)
end

entity.onPathComplete = function(npc)
    if npc:atPoint(xi.path.last(toAuctionHouse)) then
        -- Every 10 seconds there is a 1 in 3 chance to leave.
        if math.randomInt(1, 3) == 1 then
            npc:pathThrough(toLusiane, xi.path.flag.PATROL)
        else
            npc:pathThrough({ { wait = 9500 } }, xi.path.flag.PATROL)
        end

        return
    end

    -- Back at Lusiane with the delivery.
    npc:messageText(npc, ID.text.RAMINEL_DELIVERY)

    local lusiane = GetNPCByID(ID.npc.LUSIANE)
    if lusiane then
        lusiane:timer(500, function(lusianeArg)
            lusianeArg:messageText(lusianeArg, ID.text.LUSIANE_THANK)
        end)
    end

    npc:pathThrough(toAuctionHouse, xi.path.flag.PATROL)
end

entity.onTrigger = function(player, npc)
    player:startEvent(614)
end

return entity
