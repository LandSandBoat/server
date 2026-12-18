-----------------------------------
-- Area: Windurst Woods
--  NPC: Apururu
-- Involved in Quests: The Kind Cardian, Can Cardians Cry?
-- !pos -11 -2 13 241
-----------------------------------
local ID = zones[xi.zone.WINDURST_WOODS]
-----------------------------------
---@type TNpcEntity
local entity = {}

local trustMemory = function(player)
    local memories = 0

    -- Showed you around Windurst when you first arrived.
    -- TODO: Needs captures, Ajido bit 1 never seen set, and whether Port Windurst 305 counts
    if player:hasCompletedUniqueEvent(xi.uniqueEvent.WINDURST_WATERS_ARRIVAL) then
        memories = memories + 2
    end

    -- The Orastery mages owe you for the wands.
    if player:hasCompletedQuest(xi.questLog.WINDURST, xi.quest.id.windurst.WONDER_WANDS) then
        memories = memories + 4
    end

    -- Met your double years ago, back in the Crystal War.
    -- TODO: Needs captures, The Tigress Stirs completed is guessed over seeing the Waters [S] meeting
    if player:hasCompletedQuest(xi.questLog.CRYSTAL_WAR, xi.quest.id.crystalWar.THE_TIGRESS_STIRS) then
        memories = memories + 8
    end

    -- Brought Carbuncle's Ruby to Karaha-Baruha's abode.
    if player:hasCompletedQuest(xi.questLog.WINDURST, xi.quest.id.windurst.I_CAN_HEAR_A_RAINBOW) then
        memories = memories + 16
    end

    -- Beat him in Hero's Combat.
    -- TODO: Hero's Combat doesn't exist yet
    local herosCombatWin = false
    if herosCombatWin then
        memories = memories + 32
    end

    -- Brought the blessings of the moon and stars back to Windurst.
    if player:hasCompletedMission(xi.mission.log_id.WINDURST, xi.mission.id.windurst.MOON_READING) then
        memories = memories + 64
    end

    return memories
end

entity.onTrade = function(player, npc, trade)
    -- THE KIND CARDIAN
    if
        player:getQuestStatus(xi.questLog.JEUNO, xi.quest.id.jeuno.THE_KIND_CARDIAN) == xi.questStatus.QUEST_ACCEPTED and
        npcUtil.tradeHas(trade, xi.item.TEN_OF_CUPS_CARD)
    then
        player:startEvent(397)

        -- CAN CARDIANS CRY?
    elseif
        player:getQuestStatus(xi.questLog.WINDURST, xi.quest.id.windurst.CAN_CARDIANS_CRY) == xi.questStatus.QUEST_ACCEPTED and
        npcUtil.tradeHas(trade, xi.item.BRUISED_STARFRUIT)
    then
        player:startEvent(325, 0, 20000, 5000)
    end
end

entity.onTrigger = function(player, npc)
    local kindCardian = player:getQuestStatus(xi.questLog.JEUNO, xi.quest.id.jeuno.THE_KIND_CARDIAN)
    local kindCardianCS = player:getCharVar('theKindCardianVar')
    local allNewC3000 = player:getQuestStatus(xi.questLog.WINDURST, xi.quest.id.windurst.THE_ALL_NEW_C_3000)
    local canCardiansCry = player:getQuestStatus(xi.questLog.WINDURST, xi.quest.id.windurst.CAN_CARDIANS_CRY)

        -- THE KIND CARDIAN
    if kindCardian == xi.questStatus.QUEST_ACCEPTED then
        if kindCardianCS == 0 then
            player:startEvent(392)
        elseif kindCardianCS == 1 then
            player:startEvent(393)
        elseif kindCardianCS == 2 then
            player:startEvent(398)
        end

        -- CAN CARDIANS CRY?
    elseif
        allNewC3000 == xi.questStatus.QUEST_COMPLETED and
        canCardiansCry == xi.questStatus.QUEST_AVAILABLE and
        player:getFameLevel(xi.fameArea.WINDURST) >= 5
    then
        player:startEvent(319, 0, 20000) -- start quest
    elseif canCardiansCry == xi.questStatus.QUEST_ACCEPTED then
        player:startEvent(320, 0, 20000) -- reminder
    elseif canCardiansCry == xi.questStatus.QUEST_COMPLETED then
        player:startEvent(330) -- new standard dialog

        -- TRUST
    elseif
        player:hasKeyItem(xi.keyItem.WINDURST_TRUST_PERMIT) and
        not player:hasSpell(xi.magic.spell.AJIDO_MARUJIDO)
    then
        local rank6 = player:getRank(player:getNation()) >= 6 and 1 or 0

        player:startEvent(866, 0, 0, 0, trustMemory(player), 0, 0, 0, rank6)
    end
end

entity.onEventFinish = function(player, csid, option, npc)
        -- THE KIND CARDIAN
    if csid == 392 and option == 1 then
        player:setCharVar('theKindCardianVar', 1)
    elseif csid == 397 then
        player:delKeyItem(xi.keyItem.TWO_OF_SWORDS)
        player:setCharVar('theKindCardianVar', 2)
        player:addFame(xi.fameArea.WINDURST, 30)
        player:confirmTrade()

        -- CAN CARDIANS CRY?
    elseif csid == 319 then
        player:addQuest(xi.questLog.WINDURST, xi.quest.id.windurst.CAN_CARDIANS_CRY)
    elseif
        csid == 325 and
        npcUtil.completeQuest(player, xi.questLog.WINDURST, xi.quest.id.windurst.CAN_CARDIANS_CRY, {
            gil   = 5000,
            title = xi.title.DELIVERER_OF_TEARFUL_NEWS
        })
    then
        player:confirmTrade()

        -- TRUST
    elseif csid == 866 and option == 2 then
        player:addSpell(xi.magic.spell.AJIDO_MARUJIDO, { silentLog = true })
        player:messageSpecial(ID.text.YOU_LEARNED_TRUST, 0, xi.magic.spell.AJIDO_MARUJIDO)
    end
end

return entity
