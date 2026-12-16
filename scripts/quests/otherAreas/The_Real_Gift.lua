-----------------------------------
-- The Real Gift
-----------------------------------
-- Log ID: 4, Quest ID: 22
-- !addquest 4 22
-- !additem 4484
-- Oswald  : !pos 47.119 -15.273 7.989 248
-----------------------------------

local quest = Quest:new(xi.questLog.OTHER_AREAS, xi.quest.id.otherAreas.THE_REAL_GIFT)

quest.reward =
{
    title = xi.title.THE_LOVE_DOCTOR,
}

quest.sections =
{
    {
        check = function(player, status, vars)
            return status == xi.questStatus.QUEST_AVAILABLE and
                player:getQuestStatus(xi.questLog.OTHER_AREAS, xi.quest.id.otherAreas.UNDER_THE_SEA) == xi.questStatus.QUEST_COMPLETED and
                player:getQuestStatus(xi.questLog.OTHER_AREAS, xi.quest.id.otherAreas.THE_SAND_CHARM) == xi.questStatus.QUEST_COMPLETED
        end,

        [xi.zone.SELBINA] =
        {
            ['Oswald'] = quest:progressEvent(73, xi.item.SHALL_SHELL), -- Bring me a shall shell

            onEventFinish =
            {
                [73] = function(player, csid, option, npc)
                    if option == 50 then
                        quest:begin(player)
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
                onTrade = function(player, npc, trade)
                    if not npcUtil.tradeMatches(trade, { { xi.item.SHALL_SHELL, 1 } }) then
                        return
                    end

                    if not npcUtil.giveItem(player, xi.item.GLASS_FIBER_FISHING_ROD, { silent = true }) then
                        return quest:messageSpecial(zones[xi.zone.SELBINA].text.ITEM_CANNOT_BE_OBTAINED + 4, xi.item.GLASS_FIBER_FISHING_ROD)
                    end

                    -- Retail gives the reward and completes the quest before the event starts.
                    player:tradeComplete()
                    player:addFame(xi.fameArea.SANDORIA, 10)
                    player:addFame(xi.fameArea.BASTOK, 10)
                    quest:complete(player)

                    return quest:progressEvent(75)
                end,

                onTrigger = function(player, npc)
                    return quest:event(74, xi.item.SHALL_SHELL) -- Shall shells yield pearls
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
            ['Oswald'] = quest:progressEvent(76):replaceDefault(),
            -- Thanks for all you've done.

            onEventFinish =
            {
                [75] = function(player, csid, option, npc)
                    player:messageSpecial(zones[xi.zone.SELBINA].text.ITEM_OBTAINED, xi.item.GLASS_FIBER_FISHING_ROD)
                end,
            },
        },
    },
}

return quest
