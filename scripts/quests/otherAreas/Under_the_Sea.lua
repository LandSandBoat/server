-----------------------------------
-- Under the Sea
-----------------------------------
-- Log ID: 4, Quest ID: 17
-- !addquest 4 17
-- Yaya    : !pos -18.770 -2.597 -14.929 248
-- Oswald  : !pos 47.119 -15.273 7.989 248
-- Jimaida : !pos -17.342 -2.597 -18.766 248
-- Zaldon  : !pos -11.810 -7.287 -6.742 248
-----------------------------------

local quest = Quest:new(xi.questLog.OTHER_AREAS, xi.quest.id.otherAreas.UNDER_THE_SEA)

quest.reward =
{
    title = xi.title.LIL_CUPID,
}

quest.sections =
{
    {
        check = function(player, status, vars)
            return status == xi.questStatus.QUEST_AVAILABLE and
                player:getFameLevel(xi.fameArea.SELBINA_RABAO) >= 2
        end,

        [xi.zone.SELBINA] =
        {
            ['Yaya'] =
            {
                onTrigger = function(player, npc)
                    if quest:getVar(player, 'Prog') == 0 then
                        return quest:progressEvent(31)
                    end
                end,
            },

            ['Oswald'] =
            {
                onTrigger = function(player, npc)
                    if quest:getVar(player, 'Prog') == 1 then
                        return quest:progressEvent(32) -- Oswald is looking for his ring
                    end
                end,
            },

            ['Jimaida'] =
            {
                onTrigger = function(player, npc)
                    if quest:getVar(player, 'Prog') == 2 then
                        return quest:progressEvent(33) -- Go see Zaldon
                    end
                end,
            },

            onEventFinish =
            {
                [31] = function(player, csid, option, npc)
                    if option == 50 then
                        quest:setVar(player, 'Prog', 1)
                    end
                end,

                [32] = function(player, csid, option, npc)
                    if option == 50 then
                        quest:setVar(player, 'Prog', 2)
                    end
                end,

                [33] = function(player, csid, option, npc)
                    if option == 51 then
                        quest:begin(player)
                        quest:setVar(player, 'Prog', 3)
                    end
                end,
            },
        },
    },

    {
        check = function(player, status, vars)
            return status == xi.questStatus.QUEST_ACCEPTED
        end,

        [xi.zone.SELBINA] =
        {
            ['Oswald'] =
            {
                onTrigger = function(player, npc)
                    if not player:hasKeyItem(xi.keyItem.ETCHED_RING) then
                        return
                    end

                    if not npcUtil.giveItem(player, xi.item.AMBER_EARRING, { silent = true }) then
                        return quest:messageSpecial(zones[xi.zone.SELBINA].text.ITEM_CANNOT_BE_OBTAINED, xi.item.AMBER_EARRING)
                    end

                    -- Retail gives the reward and completes the quest before the event starts.
                    player:delKeyItem(xi.keyItem.ETCHED_RING)
                    player:addFame(xi.fameArea.SANDORIA, 10)
                    player:addFame(xi.fameArea.BASTOK, 10)
                    quest:complete(player)

                    return quest:progressEvent(37)
                end,
            },

            ['Zaldon'] =
            {
                onTrade = function(player, npc, trade)
                    if
                        quest:getVar(player, 'Prog') ~= 4 or
                        player:hasKeyItem(xi.keyItem.ETCHED_RING)
                    then
                        return
                    end

                    if npcUtil.tradeMatches(trade, { { xi.item.FAT_GREEDIE, 1 } }) then
                        player:tradeComplete()
                        player:addKeyItem(xi.keyItem.ETCHED_RING)

                        return quest:progressEvent(35)
                    elseif npcUtil.tradeMatches(trade, { { xi.item.GREEDIE, 1 } }) then
                        player:tradeComplete()

                        return quest:progressEvent(36)
                    end
                end,

                onTrigger = function(player, npc)
                    if quest:getVar(player, 'Prog') == 3 then
                        return quest:progressEvent(34, xi.item.GREEDIE, 1, 0, 0, xi.item.LU_SHANGS_FISHING_ROD, xi.item.MINNOW, 6, 0)
                    end
                end,
            },

            onEventFinish =
            {
                [34] = function(player, csid, option, npc)
                    if option == 50 then
                        quest:setVar(player, 'Prog', 4)
                    end
                end,

                [35] = function(player, csid, option, npc)
                    player:messageSpecial(zones[xi.zone.SELBINA].text.KEYITEM_OBTAINED, xi.keyItem.ETCHED_RING)
                end,
            },
        },
    },

    {
        check = function(player, status, vars)
            return status == xi.questStatus.QUEST_COMPLETED
        end,

        [xi.zone.SELBINA] =
        {
            ['Oswald'] =
            {
                onTrigger = function(player, npc)
                    if player:getQuestStatus(xi.questLog.OTHER_AREAS, xi.quest.id.otherAreas.THE_SAND_CHARM) == xi.questStatus.QUEST_AVAILABLE then
                        return quest:event(38)
                    end
                end,
            },

            onEventFinish =
            {
                [37] = function(player, csid, option, npc)
                    player:messageSpecial(zones[xi.zone.SELBINA].text.ITEM_OBTAINED, xi.item.AMBER_EARRING)
                end,
            },
        },
    },
}

return quest
