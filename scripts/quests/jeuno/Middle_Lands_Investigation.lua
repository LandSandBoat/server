-----------------------------------
-- Middle Lands Investigation
-----------------------------------
-- Log ID: 3, Quest ID: 172
-- Anastase : !pos -36.977 0.000 -38.532 243
-- Founts are recorded in scripts/globals/proto_waypoint.lua.
-----------------------------------
local ruludeID = zones[xi.zone.RULUDE_GARDENS]
-----------------------------------

local quest = Quest:new(xi.questLog.JEUNO, xi.quest.id.jeuno.MIDDLE_LANDS_INVESTIGATION)

quest.reward =
{
    item = { { xi.item.TRAIL_COOKIE, 6 } },
}

local middleCategory = xi.protoWaypoint.category.MIDDLE

-- 10218 replaces the offer when every fount is already recorded, 10219 ends the accepted quest.
-- Further Founts is offered after zoning.
local function completeQuest(player, csid, option, npc)
    if quest:complete(player) then
        player:addCP(2000)
        player:messageSpecial(ruludeID.text.RECEIVED_CONQUEST_POINTS, 0, 2000)
        xi.quest.setMustZone(player, xi.questLog.JEUNO, xi.quest.id.jeuno.FURTHER_FOUNTS)
    end
end

-- The riddle menu marks the recorded founts from parameter 2.
local function sendRecords(player, csid, option, npc)
    player:updateEvent(0, 0, player:getCharVar(xi.protoWaypoint.recordVar[middleCategory]))
end

quest.sections =
{
    {
        check = function(player, status, vars)
            return status == xi.questStatus.QUEST_AVAILABLE and
                player:getQuestStatus(xi.questLog.JEUNO, xi.quest.id.jeuno.RESEARCHERS_FROM_THE_WEST) == xi.questStatus.QUEST_COMPLETED
        end,

        [xi.zone.RULUDE_GARDENS] =
        {
            ['Anastase'] =
            {
                onTrigger = function(player, npc)
                    -- Until the player zones after Researchers from the West: "I may have more
                    -- information for you at a later date." (retail capture: repeats on every talk)
                    if quest:getMustZone(player) then
                        return quest:event(10216)
                    end

                    if xi.protoWaypoint.allRecorded(player, middleCategory) then
                        return quest:progressEvent(10218)
                    end

                    return quest:progressEvent(10217)
                end,
            },

            onEventUpdate =
            {
                [10217] = sendRecords,
            },

            onEventFinish =
            {
                [10217] = function(player, csid, option, npc)
                    if option == 1 then
                        quest:begin(player)
                    end
                end,

                [10218] = completeQuest,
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
                    if xi.protoWaypoint.allRecorded(player, middleCategory) then
                        -- Retail sends the fount record (2047 = all 11) as parameter 0.
                        return quest:progressEvent(10219, player:getCharVar(xi.protoWaypoint.recordVar[middleCategory]))
                    end

                    -- Same as Further Founts on retail: the offer again, with 3 in parameter 6.
                    return quest:event(10217, 0, 0, 0, 0, 0, 0, 3)
                end,
            },

            onEventUpdate =
            {
                [10217] = sendRecords,
            },

            onEventFinish =
            {
                [10219] = completeQuest,
            },
        },
    },
}

return quest
