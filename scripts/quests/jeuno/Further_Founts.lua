-----------------------------------
-- Further Founts
-----------------------------------
-- Log ID: 3, Quest ID: 173
-- Anastase : !pos -36.977 0.000 -38.532 243
-- Founts are recorded in scripts/globals/proto_waypoint.lua.
-----------------------------------
local ruludeID = zones[xi.zone.RULUDE_GARDENS]
-----------------------------------

local quest = Quest:new(xi.questLog.JEUNO, xi.quest.id.jeuno.FURTHER_FOUNTS)

quest.reward =
{
    item = { { xi.item.TRAIL_COOKIE, 12 } },
}

local furtherCategory = xi.protoWaypoint.category.FURTHER

-- 10222 replaces the offer when every fount is already recorded, 10223 ends the accepted quest.
local function completeQuest(player, csid, option, npc)
    if quest:complete(player) then
        player:addCP(3000)
        player:messageSpecial(ruludeID.text.RECEIVED_CONQUEST_POINTS, 0, 3000)
    end
end

-- The riddle menu marks the recorded founts from parameter 3.
local function sendRecords(player, csid, option, npc)
    player:updateEvent(0, 0, 0, player:getCharVar(xi.protoWaypoint.recordVar[furtherCategory]))
end

quest.sections =
{
    {
        check = function(player, status, vars)
            return status == xi.questStatus.QUEST_AVAILABLE and
                player:getQuestStatus(xi.questLog.JEUNO, xi.quest.id.jeuno.MIDDLE_LANDS_INVESTIGATION) == xi.questStatus.QUEST_COMPLETED
        end,

        [xi.zone.RULUDE_GARDENS] =
        {
            ['Anastase'] =
            {
                onTrigger = function(player, npc)
                    -- Small talk until the player has zoned after Middle Lands Investigation.
                    if quest:getMustZone(player) then
                        return quest:event(10220)
                    end

                    if xi.protoWaypoint.allRecorded(player, furtherCategory) then
                        return quest:progressEvent(10222)
                    end

                    return quest:progressEvent(10221)
                end,
            },

            onEventUpdate =
            {
                [10221] = sendRecords,
            },

            onEventFinish =
            {
                [10221] = function(player, csid, option, npc)
                    -- Retail: 1 accepts; 0 only hears about the waypoints and leaves.
                    if option == 1 then
                        quest:begin(player)
                    end
                end,

                [10222] = completeQuest,
            },
        },
    },

    {
        check = function(player, status, vars)
            return status == xi.questStatus.QUEST_ACCEPTED
        end,

        [xi.zone.RULUDE_GARDENS] =
        {
            ['Anastase'] =
            {
                onTrigger = function(player, npc)
                    if xi.protoWaypoint.allRecorded(player, furtherCategory) then
                        -- Retail sends the fount record (1023 = all 10) as parameter 0.
                        return quest:progressEvent(10223, player:getCharVar(xi.protoWaypoint.recordVar[furtherCategory]))
                    end

                    -- Retail replays the offer with 3 in parameter 6 while the quest is open:
                    -- "Would you like to hear more?" and the riddles (Captain capture 2026-12-14).
                    return quest:event(10221, 0, 0, 0, 0, 0, 0, 3)
                end,
            },

            onEventUpdate =
            {
                [10221] = sendRecords,
            },

            onEventFinish =
            {
                [10223] = completeQuest,
            },
        },
    },

    {
        check = function(player, status, vars)
            return status == xi.questStatus.QUEST_COMPLETED
        end,

        [xi.zone.RULUDE_GARDENS] =
        {
            ['Anastase'] =
            {
                -- Retail's talk after the quest (Captain capture 2026-12-16).
                onTrigger = function(player, npc)
                    return quest:event(10224)
                end,
            },
        },
    },
}

return quest
