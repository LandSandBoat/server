-----------------------------------
-- Area: Northern San d'Oria
--  NPC: Excenmille
-- Type: Trust NPC, Ballista Pursuivant
-- !pos -229.344 6.999 22.976 231
-----------------------------------
local ID = zones[xi.zone.NORTHERN_SAN_DORIA]
-----------------------------------
---@type TNpcEntity
local entity = {}

local trustMemory = function(player)
    local memories = 0

    -- Stood out in Ballista.
    -- TODO: Needs captures, Excenmille bit 1 needs a Ballista match played or distinguished, not just the licence
    local ballistaStandout = false
    if ballistaStandout then
        memories = memories + 2
    end

    -- Won a chocobo race.
    -- TODO: Chocobo Circuit races don't exist yet
    local chocoboCircuitWin = false
    if chocoboCircuitWin then
        memories = memories + 4
    end

    -- Met him when he was a boy.
    -- TODO: Needs captures, Claws of the Griffon is guessed over Gifts of the Griffon
    if player:hasCompletedQuest(xi.questLog.CRYSTAL_WAR, xi.quest.id.crystalWar.CLAWS_OF_THE_GRIFFON) then
        memories = memories + 8
    end

    -- Fought beside him and his younger self.
    -- TODO: Needs captures, Face of the Future is guessed over Blood of Heroes
    if player:hasCompletedQuest(xi.questLog.CRYSTAL_WAR, xi.quest.id.crystalWar.FACE_OF_THE_FUTURE) then
        memories = memories + 16
    end

    return memories
end

entity.onTrigger = function(player, npc)
    local trustSandoria = player:getQuestStatus(xi.questLog.SANDORIA, xi.quest.id.sandoria.TRUST_SANDORIA)
    local trustBastok = player:getQuestStatus(xi.questLog.BASTOK, xi.quest.id.bastok.TRUST_BASTOK)
    local trustWindurst = player:getQuestStatus(xi.questLog.WINDURST, xi.quest.id.windurst.TRUST_WINDURST)
    local sandoriaFirstTrust = player:getCharVar('SandoriaFirstTrust')
    local excenmilleTrustChatFlag = player:getLocalVar('ExcenmilleTrustChatFlag')
    -- 0 adds Curilla's refusal of those who have done her no favours.
    local rank3 = player:getRank(player:getNation()) >= 3 and 1 or 0
    -- 1 says "your home nation" instead of San d'Oria.
    -- TODO: Needs captures, the nation flag is guessed in 893
    local foreignerFlag = player:getNation() ~= xi.nation.SANDORIA and 1 or 0

    if
        trustSandoria == xi.questStatus.QUEST_ACCEPTED and
        (trustWindurst == xi.questStatus.QUEST_COMPLETED or trustBastok == xi.questStatus.QUEST_COMPLETED)
    then
        player:startEvent(897, 0, 0, 0, trustMemory(player), foreignerFlag, 0, 0, rank3)
    elseif
        trustSandoria == xi.questStatus.QUEST_ACCEPTED and
        sandoriaFirstTrust == 0
    then
        player:startEvent(893, 0, 0, 0, trustMemory(player), foreignerFlag, 0, 0, rank3)
    elseif
        trustSandoria == xi.questStatus.QUEST_ACCEPTED and
        sandoriaFirstTrust == 1 and
        excenmilleTrustChatFlag == 0
    then
        player:startEvent(894)
        player:setLocalVar('ExcenmilleTrustChatFlag', 1)
    elseif
        trustSandoria == xi.questStatus.QUEST_ACCEPTED and
        sandoriaFirstTrust == 2
    then
        player:startEvent(895)
    elseif
        trustSandoria == xi.questStatus.QUEST_COMPLETED and
        not player:hasSpell(xi.magic.spell.CURILLA) and
        excenmilleTrustChatFlag == 0
    then
        player:startEvent(896, 0, 0, 0, 0, 0, 0, 0, rank3)
        player:setLocalVar('ExcenmilleTrustChatFlag', 1)
    else
        player:startEvent(29)
    end
end

entity.onEventFinish = function(player, csid, option, npc)
    -- TRUST
    if csid == 893 then
        player:addSpell(xi.magic.spell.EXCENMILLE, { silentLog = true })
        player:messageSpecial(ID.text.YOU_LEARNED_TRUST, 0, xi.magic.spell.EXCENMILLE)
        player:setCharVar('SandoriaFirstTrust', 1)
    elseif csid == 895 then
        player:delKeyItem(xi.keyItem.RED_INSTITUTE_CARD)
        player:messageSpecial(ID.text.KEYITEM_LOST, xi.keyItem.RED_INSTITUTE_CARD)
        npcUtil.completeQuest(player, xi.questLog.SANDORIA, xi.quest.id.sandoria.TRUST_SANDORIA, {
            keyItem = xi.keyItem.SAN_DORIA_TRUST_PERMIT,
            title = xi.title.THE_TRUSTWORTHY,
            var = 'SandoriaFirstTrust'
        })
        player:messageSpecial(ID.text.CALL_MULTIPLE_ALTER_EGO)
    elseif csid == 897 then
        player:addSpell(xi.magic.spell.EXCENMILLE, { silentLog = true })
        player:messageSpecial(ID.text.YOU_LEARNED_TRUST, 0, xi.magic.spell.EXCENMILLE)
        player:delKeyItem(xi.keyItem.RED_INSTITUTE_CARD)
        player:messageSpecial(ID.text.KEYITEM_LOST, xi.keyItem.RED_INSTITUTE_CARD)
        npcUtil.completeQuest(player, xi.questLog.SANDORIA, xi.quest.id.sandoria.TRUST_SANDORIA, {
            keyItem = xi.keyItem.SAN_DORIA_TRUST_PERMIT
        })
    end
end

return entity
