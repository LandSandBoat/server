-----------------------------------
-- Area: Batallia Downs [S]
--  NPC: Underpass Hatch
-- Type: Entrance to "A Nation on the Brink"
-- !pos 314.083 -1.160 -181.455 84
-----------------------------------
local ID = zones[xi.zone.BATALLIA_DOWNS_S]
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrigger = function(player, npc)
    local leader   = player:getPartyLeader()
    local playerId = player:getID()
    local zoneId   = player:getZoneID()

    if leader and leader:getID() ~= playerId then
        player:messageSpecial(ID.text.ONLY_LEADER_MAY_INSPECT)
        return
    end

    if not xi.instance.onTrigger(player, npc, xi.zone.EVERBLOOM_HOLLOW) then
        player:messageSpecial(ID.text.NO_RESPONSE)
        return
    end

    for _, member in ipairs(player:getParty()) do
        if
            member:getID() ~= playerId and
            member:getZoneID() == zoneId
        then
            member:messageSpecial(ID.text.LEADER_INSPECTING_ENTRANCE)
        end
    end
end

-- The mission's own cutscenes reach these handlers too.
entity.onEventUpdate = function(player, csid, option, npc)
    if csid == 204 then
        xi.instance.onEventUpdate(player, csid, option, npc)
    end
end

entity.onEventFinish = function(player, csid, option, npc)
    if csid == 204 then
        xi.instance.onEventFinish(player, csid, option, npc)
    end
end

return entity
