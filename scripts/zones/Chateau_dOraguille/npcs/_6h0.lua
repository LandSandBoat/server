-----------------------------------
-- Area: Chateau d'Oraguille
-- Door: Prince Royal's
-- Finishes Quest: A Boy's Dream, Under Oath
-- Involved in Missions: 3-1, 5-2, 8-2
-- !pos -38 -3 73 233
-----------------------------------
local ID = zones[xi.zone.CHATEAU_DORAGUILLE]
-----------------------------------
---@type TNpcEntity
local entity = {}

local function trustMemory(player)
    local memories = 0

    -- Brought peace to San d'Oria after the Lightbringer incident.
    -- TODO: Needs captures, 9-2 or 8-2 for Trion memory
    if player:hasCompletedMission(xi.mission.log_id.SANDORIA, xi.mission.id.sandoria.THE_HEIR_TO_THE_LIGHT) then
        memories = memories + 2
    end

    -- Did good work in Aht Urhgan.
    -- TODO: Needs captures, ToAU mission for Trion memory
    if player:hasCompletedMission(xi.mission.log_id.TOAU, xi.mission.id.toau.THE_EMPRESS_CROWNED) then
        memories = memories + 4
    end

    -- Helped the knights hunt down Vilbert.
    if player:hasCompletedQuest(xi.questLog.SANDORIA, xi.quest.id.sandoria.UNDER_OATH) then
        memories = memories + 8
    end

    -- Brought him a woman who would make a perfect queen.
    if player:hasCompletedQuest(xi.questLog.SANDORIA, xi.quest.id.sandoria.FIT_FOR_A_PRINCE) then
        memories = memories + 16
    end

    -- Beat him in Hero's Combat.
    -- TODO: Hero's Combat doesn't exist yet
    local herosCombatWin = false
    if herosCombatWin then
        memories = memories + 32
    end

    return memories
end

entity.onTrigger = function(player, npc)
    local mLvl = player:getMainLvl()
    local aBoysDream = player:getQuestStatus(xi.questLog.SANDORIA, xi.quest.id.sandoria.A_BOYS_DREAM)
    local underOath = player:getQuestStatus(xi.questLog.SANDORIA, xi.quest.id.sandoria.UNDER_OATH)

    -- "Under Oath" (PLD AF Body)
    if player:getCharVar('UnderOathCS') == 8 then
        player:startEvent(89)
    elseif
        player:getMainJob() == xi.job.PLD and mLvl >= xi.settings.main.AF2_QUEST_LEVEL and
        aBoysDream == xi.questStatus.QUEST_COMPLETED and underOath == xi.questStatus.QUEST_AVAILABLE
    then
        player:startEvent(90) -- Start

    -- Trust: San d'Oria (Trion)
    elseif
        player:getRank(player:getNation()) >= 6 and
        player:hasKeyItem(xi.keyItem.SAN_DORIA_TRUST_PERMIT) and
        not player:hasSpell(xi.magic.spell.TRION)
    then
        player:startEvent(574, 0, 0, 0, trustMemory(player))

    -- "A Boy's Dream" (PLD AF Feet)
    elseif player:getCharVar('aBoysDreamCS') == 8 then
        player:startEvent(88)

    -- San d'Oria Rank 10 (different default)
    elseif
        player:getNation() == xi.nation.SANDORIA and
        player:getRank(player:getNation()) == 10
    then
        player:startEvent(62)
    end
end

entity.onEventFinish = function(player, csid, option, npc)
    if csid == 88 then
        if player:getFreeSlotsCount() == 0 then
            player:messageSpecial(ID.text.ITEM_CANNOT_BE_OBTAINED, xi.item.GALLANT_LEGGINGS)
        else
            if player:getMainJob() == xi.job.PLD then
                player:addQuest(xi.questLog.SANDORIA, xi.quest.id.sandoria.UNDER_OATH)
            end

            player:delKeyItem(xi.keyItem.KNIGHTS_BOOTS)
            player:addItem(xi.item.GALLANT_LEGGINGS)
            player:messageSpecial(ID.text.ITEM_OBTAINED, xi.item.GALLANT_LEGGINGS) -- Gallant Leggings
            player:setCharVar('aBoysDreamCS', 0)
            player:addFame(xi.fameArea.SANDORIA, 20)
            player:completeQuest(xi.questLog.SANDORIA, xi.quest.id.sandoria.A_BOYS_DREAM)
        end
    elseif csid == 90 and option == 1 then
        player:addQuest(xi.questLog.SANDORIA, xi.quest.id.sandoria.UNDER_OATH)
        player:setCharVar('UnderOathCS', 0)
    elseif csid == 89 then
        if player:getFreeSlotsCount() == 0 then
            player:messageSpecial(ID.text.ITEM_CANNOT_BE_OBTAINED, xi.item.GALLANT_SURCOAT)
        else
            player:addItem(xi.item.GALLANT_SURCOAT)
            player:messageSpecial(ID.text.ITEM_OBTAINED, xi.item.GALLANT_SURCOAT) -- Gallant Surcoat
            player:setCharVar('UnderOathCS', 9)
            player:addFame(xi.fameArea.SANDORIA, 20)
            player:setTitle(xi.title.PARAGON_OF_PALADIN_EXCELLENCE)
            player:completeQuest(xi.questLog.SANDORIA, xi.quest.id.sandoria.UNDER_OATH)
        end
    elseif csid == 574 and option == 2 then
        player:addSpell(xi.magic.spell.TRION, { silentLog = true })
        player:messageSpecial(ID.text.YOU_LEARNED_TRUST, 0, xi.magic.spell.TRION)
    end
end

return entity
