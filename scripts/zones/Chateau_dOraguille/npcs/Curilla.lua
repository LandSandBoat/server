-----------------------------------
-- Area: Chateau d'Oraguille
--  NPC: Curilla
-- Starts and Finishes Quest: The General's Secret, Enveloped in Darkness, Peace for the Spirit,
--                            Lure of the Wildcat (San d'Oria), Old Wounds
-- !pos 27 0.1 0.1 233
-----------------------------------
---@type TNpcEntity
local entity = {}

local sandyQuests = xi.quest.id.sandoria

entity.onTrigger = function(player, npc)
    local mLvl = player:getMainLvl()
    local mJob = player:getMainJob()
    local envelopedInDarkness = player:getQuestStatus(xi.questLog.SANDORIA, sandyQuests.ENVELOPED_IN_DARKNESS)
    local peaceForTheSpirit = player:getQuestStatus(xi.questLog.SANDORIA, sandyQuests.PEACE_FOR_THE_SPIRIT)

    -- "Peace for the Spirit" (RDM AF Body)
    if peaceForTheSpirit == xi.questStatus.QUEST_ACCEPTED then
        local questStatus = player:getCharVar('peaceForTheSpiritCS')
        if questStatus == 5 then
            player:startEvent(51)
        elseif questStatus > 1 then
            player:startEvent(113)
        else
            player:startEvent(108)
        end
    elseif
        mJob == xi.job.RDM and
        mLvl >= xi.settings.main.AF2_QUEST_LEVEL and
        envelopedInDarkness == xi.questStatus.QUEST_COMPLETED and
        peaceForTheSpirit == xi.questStatus.QUEST_AVAILABLE
    then
        player:startEvent(109) -- Start

    -- Default dialogue after "Peace for the Spirit"
    elseif peaceForTheSpirit == xi.questStatus.QUEST_COMPLETED then
        player:startEvent(52)

    -- Default dialogue after "Enveloped in Darkness"
    elseif
        envelopedInDarkness == xi.questStatus.QUEST_COMPLETED and
        peaceForTheSpirit == xi.questStatus.QUEST_AVAILABLE
    then
        player:startEvent(114)

    -- Default dialogue
    else
        player:startEvent(530)
    end
end

entity.onEventFinish = function(player, csid, option, npc)
    if csid == 109 and option == 1 then
        player:addQuest(xi.questLog.SANDORIA, sandyQuests.PEACE_FOR_THE_SPIRIT)
    end
end

return entity
