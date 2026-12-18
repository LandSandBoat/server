-----------------------------------
-- Trust: San d'Oria
-----------------------------------
-- !addquest 0 119
-- Gondebaud  : !pos 123.754 0.000 92.125 230
-- Excenmille : !pos -229.344 6.999 22.976 231
-- Curilla    : !pos 27 0.1 0.1 233
-- Trion      : !pos -38 -3 73 233
-----------------------------------
local northernID = zones[xi.zone.NORTHERN_SAN_DORIA]
local chateauID  = zones[xi.zone.CHATEAU_DORAGUILLE]
-----------------------------------

local quest = Quest:new(xi.questLog.SANDORIA, xi.quest.id.sandoria.TRUST_SANDORIA)

quest.reward =
{
    keyItem = xi.keyItem.SAN_DORIA_TRUST_PERMIT,
}

local function trustMemoryExcenmille(player)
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

local function trustMemoryCurilla(player)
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

local function trustMemoryTrion(player)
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

quest.sections =
{
    -- Section: Quest available
    {
        check = function(player, status, vars)
            return status == xi.questStatus.QUEST_AVAILABLE and
                player:getMainLvl() >= 5 and
                xi.settings.main.ENABLE_TRUST_QUESTS == 1
        end,

        [xi.zone.SOUTHERN_SAN_DORIA] =
        {
            ['Gondebaud'] =
            {
                onTrigger = function(player, npc)
                    local trustBastok   = player:getQuestStatus(xi.questLog.BASTOK, xi.quest.id.bastok.TRUST_BASTOK)
                    local trustWindurst = player:getQuestStatus(xi.questLog.WINDURST, xi.quest.id.windurst.TRUST_WINDURST)

                    -- Haven't started any other trust tutorial quest.
                    if
                        trustWindurst == xi.questStatus.QUEST_AVAILABLE and
                        trustBastok == xi.questStatus.QUEST_AVAILABLE
                    then
                        return quest:progressEvent(3500)

                    -- Has finished other trust quest.
                    elseif
                        trustWindurst == xi.questStatus.QUEST_COMPLETED or
                        trustBastok == xi.questStatus.QUEST_COMPLETED
                    then
                        return quest:progressEvent(3504)
                    end
                end,
            },

            onEventFinish =
            {
                [3500] = function(player, csid, option, npc)
                    if option == 2 then
                        quest:begin(player)
                        npcUtil.giveKeyItem(player, xi.keyItem.RED_INSTITUTE_CARD)
                    end
                end,

                [3504] = function(player, csid, option, npc)
                    if option == 2 then
                        quest:begin(player)
                        npcUtil.giveKeyItem(player, xi.keyItem.RED_INSTITUTE_CARD)
                    end
                end,
            },
        },
    },

    -- Section: Quest accepted
    {
        check = function(player, status, vars)
            return status == xi.questStatus.QUEST_ACCEPTED
        end,

        [xi.zone.NORTHERN_SAN_DORIA] =
        {
            ['Excenmille'] =
            {
                onTrigger = function(player, npc)
                    -- 0 adds Curilla's refusal of those who have done her no favours.
                    local rank3 = player:getRank(player:getNation()) >= 3 and 1 or 0
                    local sandoriaFirstTrust = quest:getVar(player, 'Prog')

                    -- 1 says "your home nation" instead of San d'Oria.
                    -- TODO: Needs captures, the nation flag is guessed in 893
                    local foreignerFlag = player:getNation() ~= xi.nation.SANDORIA and 1 or 0

                    if
                        player:getQuestStatus(xi.questLog.BASTOK, xi.quest.id.bastok.TRUST_BASTOK) == xi.questStatus.QUEST_COMPLETED or
                        player:getQuestStatus(xi.questLog.WINDURST, xi.quest.id.windurst.TRUST_WINDURST) == xi.questStatus.QUEST_COMPLETED
                    then
                        return quest:progressEvent(897, { [3] = trustMemoryExcenmille(player), [5] = foreignerFlag, [7] = rank3 })
                    elseif sandoriaFirstTrust == 0 then
                        return quest:progressEvent(893, { [3] = trustMemoryExcenmille(player), [5] = foreignerFlag, [7] = rank3 })
                    elseif sandoriaFirstTrust == 1 then
                        return quest:progressEvent(894):oncePerZone()
                    elseif sandoriaFirstTrust == 2 then
                        return quest:progressEvent(895)
                    end
                end,
            },

            onEventFinish =
            {
                [893] = function(player, csid, option, npc)
                    player:addSpell(xi.magic.spell.EXCENMILLE, { silentLog = true })
                    player:messageSpecial(northernID.text.YOU_LEARNED_TRUST, 0, xi.magic.spell.EXCENMILLE)
                    quest:setVar(player, 'Prog', 1)
                end,

                [895] = function(player, csid, option, npc)
                    if quest:complete(player) then
                        player:addTitle(xi.title.THE_TRUSTWORTHY)
                        player:delKeyItem(xi.keyItem.RED_INSTITUTE_CARD)
                        player:messageSpecial(northernID.text.KEYITEM_LOST, xi.keyItem.RED_INSTITUTE_CARD)
                        player:messageSpecial(northernID.text.CALL_MULTIPLE_ALTER_EGO)
                    end
                end,

                [897] = function(player, csid, option, npc)
                    if quest:complete(player) then
                        player:addSpell(xi.magic.spell.EXCENMILLE, { silentLog = true })
                        player:messageSpecial(northernID.text.YOU_LEARNED_TRUST, 0, xi.magic.spell.EXCENMILLE)
                        player:delKeyItem(xi.keyItem.RED_INSTITUTE_CARD)
                        player:messageSpecial(northernID.text.KEYITEM_LOST, xi.keyItem.RED_INSTITUTE_CARD)
                    end
                end,
            },
        },

        [xi.zone.SOUTHERN_SAN_DORIA] =
        {
            ['Gondebaud'] =
            {
                onTrigger = function(player, npc)
                    if player:hasKeyItem(xi.keyItem.RED_INSTITUTE_CARD) then
                        return quest:progressEvent(3501)
                    end
                end,
            },
        },
    },

    -- Section: Quest completed
    {
        check = function(player, status, vars)
            return status == xi.questStatus.QUEST_COMPLETED
        end,

        [xi.zone.CHATEAU_DORAGUILLE] =
        {
            ['Curilla'] =
            {
                onTrigger = function(player, npc)
                    if player:hasSpell(xi.magic.spell.CURILLA) then
                        return
                    end

                    -- 1 names San d'Oria instead of "your homeland" in the refusal.
                    -- TODO: Needs captures, params[5] nation rule
                    local sandyFlag = player:getNation() == xi.nation.SANDORIA and 1 or 0

                    -- 0 refuses below rank 3, 2 adds the Horlais Peak memory from The General's Secret.
                    local ritualFlag = 0
                    if player:getRank(player:getNation()) >= 3 then
                        ritualFlag = player:hasCompletedQuest(xi.questLog.SANDORIA, xi.quest.id.sandoria.THE_GENERALS_SECRET) and 2 or 1
                    end

                    -- TODO: Needs captures, whether the ritual replays before zoning
                    return quest:progressEvent(573, { [3] = trustMemoryCurilla(player), [5] = sandyFlag, [7] = ritualFlag }):oncePerZone()
                end,
            },

            ['_6h0'] =
            {
                onTrigger = function(player, npc)
                    if
                        player:getRank(player:getNation()) >= 6 and
                        not player:hasSpell(xi.magic.spell.TRION)
                    then
                        return quest:event(574, { [3] = trustMemoryTrion(player) })
                    end
                end,
            },

            onEventFinish =
            {
                [573] = function(player, csid, option, npc)
                    if option == 2 then
                        player:addSpell(xi.magic.spell.CURILLA, { silentLog = true })
                        player:messageSpecial(chateauID.text.YOU_LEARNED_TRUST, 0, xi.magic.spell.CURILLA)
                    end
                end,

                [574] = function(player, csid, option, npc)
                    if option == 2 then
                        player:addSpell(xi.magic.spell.TRION, { silentLog = true })
                        player:messageSpecial(chateauID.text.YOU_LEARNED_TRUST, 0, xi.magic.spell.TRION)
                    end
                end,
            },
        },

        [xi.zone.NORTHERN_SAN_DORIA] =
        {
            ['Excenmille'] =
            {
                onTrigger = function(player, npc)
                    if not player:hasSpell(xi.magic.spell.CURILLA) then
                        local rank3 = player:getRank(player:getNation()) >= 3 and 1 or 0

                        return quest:progressEvent(896, { [7] = rank3 }):oncePerZone()
                    end
                end,
            },
        },

        [xi.zone.SOUTHERN_SAN_DORIA] =
        {
            ['Gondebaud'] = quest:progressEvent(3502),
        },
    },
}

return quest
