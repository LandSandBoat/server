-----------------------------------
-- Trust: Bastok
-----------------------------------
-- !addquest 1 92
-- Clarion Star : !pos 81.478 7.500 -24.169 236
-- Naji         : !pos 64 -14 -4 237
-----------------------------------
local metalworksID = zones[xi.zone.METALWORKS]
-----------------------------------

local quest = Quest:new(xi.questLog.BASTOK, xi.quest.id.bastok.TRUST_BASTOK)

quest.reward =
{
    keyItem = xi.keyItem.BASTOK_TRUST_PERMIT,
}

local function trustMemoryAyame(player)
    local memories = 0

    -- Rescued her from the dragon in Waughroon Shrine.
    if
        player:hasCompletedMission(xi.mission.log_id.SANDORIA, xi.mission.id.sandoria.JOURNEY_TO_BASTOK2) or
        player:hasCompletedMission(xi.mission.log_id.WINDURST, xi.mission.id.windurst.THE_THREE_KINGDOMS_BASTOK2)
    then
        memories = memories + 2
    end

    -- Stood by her when Volker gave up the Musketeers to Zeid.
    if player:hasCompletedMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.WHERE_TWO_PATHS_CONVERGE) then
        memories = memories + 4
    end

    -- Helped her with Viresefilant in Norg.
    if player:hasCompletedQuest(xi.questLog.BASTOK, xi.quest.id.bastok.FADED_PROMISES) then
        memories = memories + 8
    end

    -- Guided her sister Kaede down her path.
    if player:hasCompletedQuest(xi.questLog.BASTOK, xi.quest.id.bastok.AYAME_AND_KAEDE) then
        memories = memories + 16
    end

    -- Survived the airship crash in Aht Urhgan with Naji.
    -- TODO: Needs captures, ToAU mission for Ayame memory
    if player:hasCompletedMission(xi.mission.log_id.TOAU, xi.mission.id.toau.LIGHT_OF_JUDGMENT) then
        memories = memories + 32
    end

    -- Beat Huu Xalmo the Savage.
    if player:hasCompletedQuest(xi.questLog.BASTOK, xi.quest.id.bastok.TRUE_STRENGTH) then
        memories = memories + 64
    end

    -- Beat her Infinity XIII at the Chocobo Circuit.
    -- TODO: Chocobo Circuit races don't exist yet
    local chocoboCircuitWin = false
    if chocoboCircuitWin then
        memories = memories + 128
    end

    -- Beat her in Heroine's Combat.
    -- TODO: Heroine's Combat doesn't exist yet
    local heroinesCombatWin = false
    if heroinesCombatWin then
        memories = memories + 256
    end

    return memories
end

local function trustMemoryIronEater(player)
    local memories = 0

    -- Brought the Mythril Musketeers back together after Volker and Zeid.
    if player:hasCompletedMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.WHERE_TWO_PATHS_CONVERGE) then
        memories = memories + 2
    end

    -- Heard how his master Werei set him on the great axe.
    if player:hasCompletedQuest(xi.questLog.BASTOK, xi.quest.id.bastok.THE_WEIGHT_OF_YOUR_LIMITS) then
        memories = memories + 4
    end

    -- Found the piece of wood Werei left behind.
    if player:hasCompletedMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.ENTER_THE_TALEKEEPER) then
        memories = memories + 8
    end

    -- Renewed his ties with Raogrimm and Deidogg.
    if player:hasCompletedQuest(xi.questLog.BASTOK, xi.quest.id.bastok.THE_TALEKEEPERS_TRUTH) then
        memories = memories + 16
    end

    -- Met him as a child who dreamt of adventure.
    -- TODO: Needs captures, bit 5 condition (JP wiki marks Fires of Discontent with ?)
    if player:hasCompletedQuest(xi.questLog.CRYSTAL_WAR, xi.quest.id.crystalWar.FIRES_OF_DISCONTENT) then
        memories = memories + 32
    end

    -- Answered Zazarg's question in Aht Urhgan.
    if player:hasCompletedQuest(xi.questLog.AHT_URHGAN, xi.quest.id.ahtUrhgan.FIST_OF_THE_PEOPLE) then
        memories = memories + 64
    end

    return memories
end

local function trustMemoryNaji(player)
    local memories = 0

    -- Went to San d'Oria and Windurst for President Karst.
    if player:hasCompletedMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.THE_EMISSARY) then
        memories = memories + 2
    end

    -- Reforged his father's sword for his grandmother.
    if player:hasCompletedQuest(xi.questLog.BASTOK, xi.quest.id.bastok.THE_DOORMAN) then
        memories = memories + 4
    end

    -- Got him out of the King of Hearts debacle in Aht Urhgan.
    -- TODO: Needs captures, ToAU mission for Naji memory
    if player:hasCompletedMission(xi.mission.log_id.TOAU, xi.mission.id.toau.LIGHT_OF_JUDGMENT) then
        memories = memories + 8
    end

    -- Beat him at the Chocobo Circuit.
    -- TODO: Chocobo Circuit races don't exist yet
    local chocoboCircuitWin = false
    if chocoboCircuitWin then
        memories = memories + 16
    end

    return memories
end

local function trustMemoryVolker(player)
    local memories = 0

    -- Heard what went on between him and Werei.
    if player:hasCompletedQuest(xi.questLog.BASTOK, xi.quest.id.bastok.BLADE_OF_DARKNESS) then
        memories = memories + 2
    end

    -- Helped him face his past in Xarcabard.
    if player:hasCompletedMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.WHERE_TWO_PATHS_CONVERGE) then
        memories = memories + 4
    end

    -- Looked after Naji in Aht Urhgan.
    -- TODO: Needs captures, ToAU mission for Volker memory
    if player:hasCompletedMission(xi.mission.log_id.TOAU, xi.mission.id.toau.LIGHT_OF_JUDGMENT) then
        memories = memories + 8
    end

    -- Beat him in Hero's Combat.
    -- TODO: Hero's Combat doesn't exist yet
    local herosCombatWin = false
    if herosCombatWin then
        memories = memories + 16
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

        [xi.zone.PORT_BASTOK] =
        {
            ['Clarion_Star'] =
            {
                onTrigger = function(player, npc)
                    local trustSandoria = player:getQuestStatus(xi.questLog.SANDORIA, xi.quest.id.sandoria.TRUST_SANDORIA)
                    local trustWindurst = player:getQuestStatus(xi.questLog.WINDURST, xi.quest.id.windurst.TRUST_WINDURST)

                    -- Haven't started any other trust tutorial quest.
                    if
                        trustWindurst == xi.questStatus.QUEST_AVAILABLE and
                        trustSandoria == xi.questStatus.QUEST_AVAILABLE
                    then
                        return quest:progressEvent(434)

                    -- Has finished other trust quest.
                    elseif
                        trustWindurst == xi.questStatus.QUEST_COMPLETED or
                        trustSandoria == xi.questStatus.QUEST_COMPLETED
                    then
                        return quest:progressEvent(438)
                    end
                end,
            },

            onEventFinish =
            {
                [434] = function(player, csid, option, npc)
                    if option == 2 then
                        quest:begin(player)
                        npcUtil.giveKeyItem(player, xi.keyItem.BLUE_INSTITUTE_CARD)
                    end
                end,

                [438] = function(player, csid, option, npc)
                    if option == 2 then
                        quest:begin(player)
                        npcUtil.giveKeyItem(player, xi.keyItem.BLUE_INSTITUTE_CARD)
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

        [xi.zone.METALWORKS] =
        {
            ['Naji'] =
            {
                onTrigger = function(player, npc)
                    local rank3 = player:getRank(player:getNation()) >= 3 and 1 or 0
                    local bastokFirstTrust = quest:getVar(player, 'Prog')

                    -- 1 swaps "crying street urchin" for "interesting times together".
                    -- TODO: Needs captures, p5 nation flag inferred from Ayame text and sibling events
                    local foreignerFlag = player:getNation() ~= xi.nation.BASTOK and 1 or 0

                    if
                        player:getQuestStatus(xi.questLog.SANDORIA, xi.quest.id.sandoria.TRUST_SANDORIA) == xi.questStatus.QUEST_COMPLETED or
                        player:getQuestStatus(xi.questLog.WINDURST, xi.quest.id.windurst.TRUST_WINDURST) == xi.questStatus.QUEST_COMPLETED
                    then
                        return quest:progressEvent(984, { [3] = trustMemoryNaji(player), [5] = foreignerFlag, [7] = rank3 })
                    elseif bastokFirstTrust == 0 then
                        return quest:progressEvent(980, { [3] = trustMemoryNaji(player), [5] = foreignerFlag, [7] = rank3 })
                    elseif bastokFirstTrust == 1 then
                        return quest:progressEvent(981):oncePerZone()
                    elseif bastokFirstTrust == 2 then
                        return quest:progressEvent(982)
                    end
                end,
            },

            onEventFinish =
            {
                [980] = function(player, csid, option, npc)
                    player:addSpell(xi.magic.spell.NAJI, { silentLog = true })
                    player:messageSpecial(metalworksID.text.YOU_LEARNED_TRUST, 0, xi.magic.spell.NAJI)
                    quest:setVar(player, 'Prog', 1)
                end,

                [982] = function(player, csid, option, npc)
                    if quest:complete(player) then
                        player:addTitle(xi.title.THE_TRUSTWORTHY)
                        player:delKeyItem(xi.keyItem.BLUE_INSTITUTE_CARD)
                        player:messageSpecial(metalworksID.text.KEYITEM_LOST, xi.keyItem.BLUE_INSTITUTE_CARD)
                        player:messageSpecial(metalworksID.text.CALL_MULTIPLE_ALTER_EGO)
                    end
                end,

                [984] = function(player, csid, option, npc)
                    if quest:complete(player) then
                        player:addSpell(xi.magic.spell.NAJI, { silentLog = true })
                        player:messageSpecial(metalworksID.text.YOU_LEARNED_TRUST, 0, xi.magic.spell.NAJI)
                        player:delKeyItem(xi.keyItem.BLUE_INSTITUTE_CARD)
                        player:messageSpecial(metalworksID.text.KEYITEM_LOST, xi.keyItem.BLUE_INSTITUTE_CARD)
                    end
                end,
            },
        },

        [xi.zone.PORT_BASTOK] =
        {
            ['Clarion_Star'] =
            {
                onTrigger = function(player, npc)
                    if player:hasKeyItem(xi.keyItem.BLUE_INSTITUTE_CARD) then
                        return quest:progressEvent(435)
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

        [xi.zone.METALWORKS] =
        {
            ['Ayame'] =
            {
                onTrigger = function(player, npc)
                    local rank3 = player:getRank(player:getNation()) >= 3 and 1 or 0

                    -- 1 says "your homeland" instead of Bastok when she refuses.
                    -- TODO: Needs captures, p5 nation flag inferred from one Windurst capture
                    local foreignerFlag = player:getNation() ~= xi.nation.BASTOK and 1 or 0

                    if not player:hasSpell(xi.magic.spell.AYAME) then
                        return quest:event(985, { [3] = trustMemoryAyame(player), [5] = foreignerFlag, [7] = rank3 })
                    end
                end,
            },

            ['Iron_Eater'] =
            {
                onTrigger = function(player, npc)
                    if
                        player:hasSpell(xi.magic.spell.NAJI) and
                        player:hasSpell(xi.magic.spell.AYAME) and
                        player:hasSpell(xi.magic.spell.VOLKER) and
                        not player:hasSpell(xi.magic.spell.IRON_EATER)
                    then
                        return quest:progressEvent(988, { [3] = trustMemoryIronEater(player) }):oncePerZone()
                    end
                end,
            },

            ['Lucius'] =
            {
                onTrigger = function(player, npc)
                    local rank6 = player:getRank(player:getNation()) >= 6 and 1 or 0

                    if not player:hasSpell(xi.magic.spell.VOLKER) then
                        return quest:event(986, { [3] = trustMemoryVolker(player), [7] = rank6 })
                    end
                end,
            },

            ['Naji'] =
            {
                onTrigger = function(player, npc)
                    local rank3 = player:getRank(player:getNation()) >= 3 and 1 or 0

                    if not player:hasSpell(xi.magic.spell.AYAME) then
                        return quest:progressEvent(983, 0, 0, 0, 0, 0, 0, 0, rank3):oncePerZone()
                    end
                end,
            },

            onEventFinish =
            {
                [985] = function(player, csid, option, npc)
                    if option == 2 then
                        player:addSpell(xi.magic.spell.AYAME, { silentLog = true })
                        player:messageSpecial(metalworksID.text.YOU_LEARNED_TRUST, 0, xi.magic.spell.AYAME)
                    end
                end,

                [986] = function(player, csid, option, npc)
                    if option == 2 then
                        player:addSpell(xi.magic.spell.VOLKER, { silentLog = true })
                        player:messageSpecial(metalworksID.text.YOU_LEARNED_TRUST, 0, xi.magic.spell.VOLKER)
                    end
                end,

                [988] = function(player, csid, option, npc)
                    if option == 2 then
                        player:addSpell(xi.magic.spell.IRON_EATER, { silentLog = true })
                        player:messageSpecial(metalworksID.text.YOU_LEARNED_TRUST, 0, xi.magic.spell.IRON_EATER)
                    end
                end,
            },
        },

        [xi.zone.PORT_BASTOK] =
        {
            ['Clarion_Star'] = quest:progressEvent(436),
        },
    },
}

return quest
