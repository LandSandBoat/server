-----------------------------------
-- Area: Chateau d'Oraguille
--  NPC: Curilla
-- Starts and Finishes Quest: The General's Secret, Enveloped in Darkness, Peace for the Spirit,
--                            Lure of the Wildcat (San d'Oria), Old Wounds
-- !pos 27 0.1 0.1 233
-----------------------------------
local ID = zones[xi.zone.CHATEAU_DORAGUILLE]
-----------------------------------
---@type TNpcEntity
local entity = {}

local sandyQuests = xi.quest.id.sandoria

local trustMemory = function(player)
    local memories = 0

    -- Learned from her father Rainemard that a true warrior does not shirk from defeat.
    if player:hasCompletedQuest(xi.questLog.SANDORIA, xi.quest.id.sandoria.PEACE_FOR_THE_SPIRIT) then
        memories = memories + 2
    end

    -- Earned the Sapara of Trials and Pieuje's reprimand.
    if player:hasCompletedQuest(xi.questLog.SANDORIA, xi.quest.id.sandoria.OLD_WOUNDS) then
        memories = memories + 4
    end

    -- Stood by the Royal Family in its time of need.
    -- TODO: Needs captures, Sandy 9-2 for Curilla memory, JP wiki says ToAU
    if player:hasCompletedMission(xi.mission.log_id.SANDORIA, xi.mission.id.sandoria.THE_HEIR_TO_THE_LIGHT) then
        memories = memories + 8
    end

    -- Beat her in Heroine's Combat.
    -- TODO: Heroine's Combat doesn't exist yet
    local heroinesCombatWin = false
    if heroinesCombatWin then
        memories = memories + 16
    end

    -- Introduced that lovely woman to Prince Trion.
    if player:hasCompletedQuest(xi.questLog.SANDORIA, xi.quest.id.sandoria.FIT_FOR_A_PRINCE) then
        memories = memories + 32
    end

    return memories
end

entity.onTrigger = function(player, npc)
    local mLvl = player:getMainLvl()
    local mJob = player:getMainJob()
    local envelopedInDarkness = player:getQuestStatus(xi.questLog.SANDORIA, sandyQuests.ENVELOPED_IN_DARKNESS)
    local peaceForTheSpirit = player:getQuestStatus(xi.questLog.SANDORIA, sandyQuests.PEACE_FOR_THE_SPIRIT)

    -- Trust: San d'Oria (Curilla)
    if
        player:hasKeyItem(xi.keyItem.SAN_DORIA_TRUST_PERMIT) and
        not player:hasSpell(xi.magic.spell.CURILLA) and
        -- TODO: Needs captures, TrustDialogue replay gate
        player:getLocalVar('TrustDialogue') == 0
    then
        player:setLocalVar('TrustDialogue', 1)

        -- 1 names San d'Oria instead of "your homeland" in the refusal.
        -- TODO: Needs captures, params[5] nation rule
        local sandyFlag = player:getNation() == xi.nation.SANDORIA and 1 or 0

        -- 0 refuses below rank 3, 2 adds the Horlais Peak memory from The General's Secret.
        local ritualFlag = 0
        if player:getRank(player:getNation()) >= 3 then
            ritualFlag = player:hasCompletedQuest(xi.questLog.SANDORIA, sandyQuests.THE_GENERALS_SECRET) and 2 or 1
        end

        player:startEvent(573, { [3] = trustMemory(player), [5] = sandyFlag, [7] = ritualFlag })

    -- "Peace for the Spirit" (RDM AF Body)
    elseif peaceForTheSpirit == xi.questStatus.QUEST_ACCEPTED then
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
    elseif csid == 573 and option == 2 then
        player:addSpell(xi.magic.spell.CURILLA, { silentLog = true })
        player:messageSpecial(ID.text.YOU_LEARNED_TRUST, 0, xi.magic.spell.CURILLA)
    end
end

return entity
