-----------------------------------
-- Researchers from the West
-----------------------------------
-- Log ID: 3, Quest ID: 171
-- Anastase      : !pos -36.977 0.000 -38.532 243
-- Jillia        : !pos -30.104 -0.708 -30.299 248
-- Zurko-Bazurko : !pos 39.580 -19.225 86.000 249
-- Quwi Orihbhe  : !pos 14.581 7.999 10.301 247
-- Wistful Bison : !pos -79.756 -1.467 42.434 252
-----------------------------------
local ruludeID = zones[xi.zone.RULUDE_GARDENS]
-----------------------------------

local quest = Quest:new(xi.questLog.JEUNO, xi.quest.id.jeuno.RESEARCHERS_FROM_THE_WEST)

quest.reward =
{
    item = { { xi.item.TRAIL_COOKIE, 3 } },
}

local townCategory = xi.protoWaypoint.category.TOWN
local townVar      = xi.protoWaypoint.recordVar[townCategory]

-- The keeper beside each town's Proto-Waypoint records it once the quest is taken. Their
-- introduction (no quest yet) is in each zone's DefaultActions.
local keeper =
{
    [xi.zone.SELBINA] = { npc = 'Jillia',        record = 10015, idle = { 10016, 10017 } },
    [xi.zone.MHAURA ] = { npc = 'Zurko-Bazurko', record = 348,   idle = { 349, 350 }     },
    [xi.zone.RABAO  ] = { npc = 'Quwi_Orihbhe',  record = 144,   idle = { 145, 146 }     },
    [xi.zone.NORG   ] = { npc = 'Wistful_Bison', record = 269,   idle = { 270, 271 }     },
}

-- Anastase's offer (event 10213), as seen on retail: finishing with 1 turns it down, 2 accepts.
-- After a refusal retail sends 3 in parameter 6 and he only asks "Have you changed your mind?".
local offerDeclined = 1
local offerAccepted = 2
local askAgain      = 3

-- Option of the keeper's recording event that means "yes, record it" (seen in game for all four).
local recordYes = 1

quest.sections =
{
    {
        check = function(player, status, vars)
            return status == xi.questStatus.QUEST_AVAILABLE
        end,

        [xi.zone.RULUDE_GARDENS] =
        {
            ['Anastase'] =
            {
                onTrigger = function(player, npc)
                    -- Parameter 6 skips the long introduction once the offer was turned down.
                    return quest:progressEvent(10213, 0, 0, 0, 0, 0, 0, quest:getVar(player, 'Declined') == 1 and askAgain or 0)
                end,
            },

            onEventFinish =
            {
                [10213] = function(player, csid, option, npc)
                    if option == offerDeclined then
                        quest:setVar(player, 'Declined', 1)
                        return
                    end

                    if option == offerAccepted then
                        quest:begin(player)
                        npcUtil.giveKeyItem(player, xi.keyItem.PROTOTYPE_ATTUNER)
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
                    if xi.protoWaypoint.allRecorded(player, townCategory) then
                        -- Retail sends the town record (15) here as well.
                        return quest:progressEvent(10215, player:getCharVar(townVar))
                    end

                    -- Riddles about the four Proto-Waypoints.
                    return quest:event(10214, player:getCharVar(townVar))
                end,
            },

            onEventUpdate =
            {
                -- The riddle menu marks the recorded towns from parameter 1.
                [10214] = function(player, csid, option, npc)
                    local records = player:getCharVar(townVar)
                    player:updateEvent(records, records)
                end,
            },

            onEventFinish =
            {
                [10215] = function(player, csid, option, npc)
                    if quest:complete(player) then
                        player:addCP(400)
                        player:messageSpecial(ruludeID.text.RECEIVED_CONQUEST_POINTS, 0, 400)
                        xi.quest.setMustZone(player, xi.questLog.JEUNO, xi.quest.id.jeuno.MIDDLE_LANDS_INVESTIGATION)
                    end
                end,
            },
        },
    },
}

-- Keepers: record the town while the quest is active, then small talk.
local keeperSection =
{
    check = function(player, status, vars)
        return status ~= xi.questStatus.QUEST_AVAILABLE and
            player:hasKeyItem(xi.keyItem.PROTOTYPE_ATTUNER)
    end,
}

for zoneId, info in pairs(keeper) do
    local index = xi.protoWaypoint.spot[zoneId].index

    keeperSection[zoneId] =
    {
        [info.npc] =
        {
            onTrigger = function(player, npc)
                if not utils.mask.getBit(player:getCharVar(townVar), index) then
                    return quest:progressEvent(info.record)
                end

                return quest:event(info.idle[math.random(1, #info.idle)])
            end,
        },

        onEventFinish =
        {
            [info.record] = function(player, csid, option, npc)
                if option ~= recordYes then
                    return
                end

                player:setCharVar(townVar, utils.mask.setBit(player:getCharVar(townVar), index, true))

                -- Retail shows only the travel line after the keeper's dialogue.
                player:messageSpecial(zones[zoneId].text.MAY_NOW_TRAVEL, index)
            end,
        },
    }
end

table.insert(quest.sections, keeperSection)

return quest
