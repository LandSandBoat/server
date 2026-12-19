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

-- 10218 when every fount was recorded before the quest was taken, 10219 otherwise.
-- Further Founts is offered after zoning.
local function completeQuest(player, csid, option, npc)
    if quest:complete(player) then
        player:addCP(2000)
        player:messageSpecial(ruludeID.text.RECEIVED_CONQUEST_POINTS, 0, 2000)
        xi.quest.setMustZone(player, xi.questLog.JEUNO, xi.quest.id.jeuno.FURTHER_FOUNTS)
    end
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

                    return quest:progressEvent(10217)
                end,
            },

            onEventFinish =
            {
                [10217] = function(player, csid, option, npc)
                    if option == 1 then
                        quest:begin(player)

                        -- Founts recorded before the quest was taken get their own completion event.
                        quest:setVar(player, 'Early', xi.protoWaypoint.allRecorded(player, middleCategory) and 1 or 0)
                    end
                end,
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
                        local csid = quest:getVar(player, 'Early') == 1 and 10218 or 10219

                        -- Retail sends the fount record (2047 = all 11) as parameter 0.
                        return quest:progressEvent(csid, player:getCharVar(xi.protoWaypoint.recordVar[middleCategory]))
                    end

                    -- Same as Further Founts on retail: the offer again, with 3 in parameter 6.
                    -- (Inferred: not captured for this quest.)
                    return quest:event(10217, 0, 0, 0, 0, 0, 0, 3)
                end,
            },

            onEventFinish =
            {
                [10218] = completeQuest,
                [10219] = completeQuest,
            },
        },
    },
}

return quest
