-----------------------------------
-- Area: Heaven's Tower
--  NPC: Kupipi
-- Involved in Mission 2-3
-- Involved in Quest: Riding on the Clouds
-- !pos 2 0.1 30 242
-----------------------------------
local ID = zones[xi.zone.HEAVENS_TOWER]
-----------------------------------
---@type TNpcEntity
local entity = {}

local trustMemory = function(player)
    local memories = 0

    -- Went to Jeuno for The Three Kingdoms and brought her no present.
    if player:hasCompletedMission(xi.mission.log_id.WINDURST, xi.mission.id.windurst.THE_THREE_KINGDOMS) then
        memories = memories + 2
    end

    -- Made up for it with rolanberries.
    -- TODO: Needs captures, whether a berry traded before Written in the Stars counts
    if player:hasKeyItem(xi.keyItem.PORTAL_CHARM) then
        memories = memories + 4
    end

    -- Saw her vanish looking for the rank 10 documents.
    if player:hasCompletedMission(xi.mission.log_id.WINDURST, xi.mission.id.windurst.MOON_READING) then
        memories = memories + 8
    end

    -- Beat her chocobo Starlight at the Chocobo Races.
    -- TODO: Chocobo Circuit races don't exist yet
    local chocoboRaceWin = false
    if chocoboRaceWin then
        memories = memories + 16
    end

    return memories
end

entity.onTrigger = function(player, npc)
    local trustSandoria = player:getQuestStatus(xi.questLog.SANDORIA, xi.quest.id.sandoria.TRUST_SANDORIA)
    local trustBastok   = player:getQuestStatus(xi.questLog.BASTOK, xi.quest.id.bastok.TRUST_BASTOK)
    local trustWindurst = player:getQuestStatus(xi.questLog.WINDURST, xi.quest.id.windurst.TRUST_WINDURST)
    local windurstFirstTrust = player:getCharVar('WindurstFirstTrust')
    local kupipiTrustChatFlag = player:getLocalVar('KupipiTrustChatFlag')

    -- 1 swaps the cat burglar warning for encouragement once Nanaa Mihgo's trust is in reach.
    -- TODO: Needs captures, whether both rank 3 and Mihgo's Amigo are needed
    local nanaaFlag = player:getRank(player:getNation()) >= 3 and
        player:hasCompletedQuest(xi.questLog.WINDURST, xi.quest.id.windurst.MIHGOS_AMIGO) and 1 or 0

    if
        trustWindurst == xi.questStatus.QUEST_ACCEPTED and
        (trustSandoria == xi.questStatus.QUEST_COMPLETED or trustBastok == xi.questStatus.QUEST_COMPLETED)
    then
        player:startEvent(439, 0, 0, 0, trustMemory(player), 0, 0, 0, nanaaFlag)
    elseif
        trustWindurst == xi.questStatus.QUEST_ACCEPTED and
        windurstFirstTrust == 0
    then
        player:startEvent(435, 0, 0, 0, trustMemory(player))
    elseif
        trustWindurst == xi.questStatus.QUEST_ACCEPTED and
        windurstFirstTrust == 1 and
        kupipiTrustChatFlag == 0
    then
        player:startEvent(436)
        player:setLocalVar('KupipiTrustChatFlag', 1)
    elseif
        trustWindurst == xi.questStatus.QUEST_ACCEPTED and
        windurstFirstTrust == 2
    then
        player:startEvent(437, 0, 0, 0, 0, 0, 0, 0, nanaaFlag)
    elseif
        trustWindurst == xi.questStatus.QUEST_COMPLETED and
        not player:hasSpell(xi.magic.spell.NANAA_MIHGO) and
        kupipiTrustChatFlag == 0
    then
        player:startEvent(438, 0, 0, 0, 0, 0, 0, 0, nanaaFlag)
        player:setLocalVar('KupipiTrustChatFlag', 1)
    elseif player:getNation() == xi.nation.WINDURST then
        if player:getRank(player:getNation()) == 10 then
            player:startEvent(408) -- After achieving Windurst Rank 10, Kupipi has more to say
        else
            player:startEvent(251)
        end
    else
        player:startEvent(251)
    end
end

entity.onEventFinish = function(player, csid, option, npc)
    --TRUST
    if csid == 435 then
        player:addSpell(xi.magic.spell.KUPIPI, { silentLog = true })
        player:messageSpecial(ID.text.YOU_LEARNED_TRUST, 0, xi.magic.spell.KUPIPI)
        player:setCharVar('WindurstFirstTrust', 1)
    elseif csid == 437 then
        player:delKeyItem(xi.keyItem.GREEN_INSTITUTE_CARD)
        player:messageSpecial(ID.text.KEYITEM_LOST, xi.keyItem.GREEN_INSTITUTE_CARD)
        npcUtil.completeQuest(player, xi.questLog.WINDURST, xi.quest.id.windurst.TRUST_WINDURST, {
            keyItem = xi.keyItem.WINDURST_TRUST_PERMIT,
            title = xi.title.THE_TRUSTWORTHY,
            var = 'WindurstFirstTrust' })
        player:messageSpecial(ID.text.CALL_MULTIPLE_ALTER_EGO)
    elseif csid == 439 then
        player:addSpell(xi.magic.spell.KUPIPI, { silentLog = true })
        player:messageSpecial(ID.text.YOU_LEARNED_TRUST, 0, xi.magic.spell.KUPIPI)
        player:delKeyItem(xi.keyItem.GREEN_INSTITUTE_CARD)
        player:messageSpecial(ID.text.KEYITEM_LOST, xi.keyItem.GREEN_INSTITUTE_CARD)
        npcUtil.completeQuest(player, xi.questLog.WINDURST, xi.quest.id.windurst.TRUST_WINDURST, {
            keyItem = xi.keyItem.WINDURST_TRUST_PERMIT })
    end
end

return entity
