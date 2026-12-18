-----------------------------------
-- Trust: Windurst
-----------------------------------
-- !addquest 2 96
-- Wetata         : !pos -23.825 2.533 -44.567 241
-- Kupipi         : !pos 2 0.1 30 242
-- Nanaa Mihgo    : !pos 62 -4 240 241
-- Ajido-Marujido : Apururu !pos -11 -2 13 241
-----------------------------------
local heavensID = zones[xi.zone.HEAVENS_TOWER]
local woodsID   = zones[xi.zone.WINDURST_WOODS]
-----------------------------------

local quest = Quest:new(xi.questLog.WINDURST, xi.quest.id.windurst.TRUST_WINDURST)

quest.reward =
{
    keyItem = xi.keyItem.WINDURST_TRUST_PERMIT,
}

local function trustMemoryKupipi(player)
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

local function trustMemoryNanaaMihgo(player)
    local memories = 0

    -- Met her when you first came to Windurst.
    if player:hasCompletedUniqueEvent(xi.uniqueEvent.WINDURST_WOODS_ARRIVAL) then
        memories = memories + 2
    end

    -- Sold her sharp stone to the visitor from Bastok.
    if player:hasCompletedQuest(xi.questLog.WINDURST, xi.quest.id.windurst.ROCK_RACKETEER) then
        memories = memories + 4
    end

    -- Split the treasure trove of Atarefaunet's Band with her.
    -- TODO: Needs captures, the THF AF quest is guessed
    if player:hasCompletedQuest(xi.questLog.WINDURST, xi.quest.id.windurst.HITTING_THE_MARQUISATE) then
        memories = memories + 8
    end

    -- Sided with the Star Onion Brigade and spoiled her big chance.
    if player:hasCompletedQuest(xi.questLog.WINDURST, xi.quest.id.windurst.CRYING_OVER_ONIONS) then
        memories = memories + 16
    end

    -- Keeps a likeness of her.
    -- TODO: Needs captures, one statue held may be enough
    local statueOne = player:findItem(xi.item.NANAA_MIHGO_STATUE)
    local statueTwo = player:findItem(xi.item.NANAA_MIHGO_STATUE_II)
    if
        statueOne and
        statueOne:isInstalled() and
        statueTwo and
        statueTwo:isInstalled()
    then
        memories = memories + 32
    end

    -- Nearly shredded her while tussling with her Goblins.
    -- TODO: Needs captures, the AMK mission is guessed
    if player:hasCompletedMission(xi.mission.log_id.AMK, xi.mission.id.amk.ROAR_A_CAT_BURGLAR_BARES_HER_FANGS) then
        memories = memories + 64
    end

    return memories
end

local function trustMemoryAjidoMarujido(player)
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

-- 1 swaps the cat burglar warning for encouragement once Nanaa Mihgo's trust is in reach.
-- TODO: Needs captures, whether both rank 3 and Mihgo's Amigo are needed
local function nanaaFlag(player)
    return player:getRank(player:getNation()) >= 3 and
        player:hasCompletedQuest(xi.questLog.WINDURST, xi.quest.id.windurst.MIHGOS_AMIGO) and 1 or 0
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

        [xi.zone.WINDURST_WOODS] =
        {
            ['Wetata'] =
            {
                onTrigger = function(player, npc)
                    local trustSandoria = player:getQuestStatus(xi.questLog.SANDORIA, xi.quest.id.sandoria.TRUST_SANDORIA)
                    local trustBastok   = player:getQuestStatus(xi.questLog.BASTOK, xi.quest.id.bastok.TRUST_BASTOK)

                    -- Haven't started any other trust tutorial quest.
                    if
                        trustBastok == xi.questStatus.QUEST_AVAILABLE and
                        trustSandoria == xi.questStatus.QUEST_AVAILABLE
                    then
                        return quest:progressEvent(863)

                    -- Has finished other trust quest.
                    elseif
                        trustBastok == xi.questStatus.QUEST_COMPLETED or
                        trustSandoria == xi.questStatus.QUEST_COMPLETED
                    then
                        return quest:progressEvent(867)
                    end
                end,
            },

            onEventFinish =
            {
                [863] = function(player, csid, option, npc)
                    if option == 2 then
                        quest:begin(player)
                        npcUtil.giveKeyItem(player, xi.keyItem.GREEN_INSTITUTE_CARD)
                    end
                end,

                [867] = function(player, csid, option, npc)
                    if option == 2 then
                        quest:begin(player)
                        npcUtil.giveKeyItem(player, xi.keyItem.GREEN_INSTITUTE_CARD)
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

        [xi.zone.HEAVENS_TOWER] =
        {
            ['Kupipi'] =
            {
                onTrigger = function(player, npc)
                    local windurstFirstTrust = quest:getVar(player, 'Prog')

                    if
                        player:getQuestStatus(xi.questLog.SANDORIA, xi.quest.id.sandoria.TRUST_SANDORIA) == xi.questStatus.QUEST_COMPLETED or
                        player:getQuestStatus(xi.questLog.BASTOK, xi.quest.id.bastok.TRUST_BASTOK) == xi.questStatus.QUEST_COMPLETED
                    then
                        return quest:progressEvent(439, { [3] = trustMemoryKupipi(player), [7] = nanaaFlag(player) })
                    elseif windurstFirstTrust == 0 then
                        return quest:progressEvent(435, { [3] = trustMemoryKupipi(player) })
                    elseif windurstFirstTrust == 1 then
                        return quest:progressEvent(436):oncePerZone()
                    elseif windurstFirstTrust == 2 then
                        return quest:progressEvent(437, { [7] = nanaaFlag(player) })
                    end
                end,
            },

            onEventFinish =
            {
                [435] = function(player, csid, option, npc)
                    player:addSpell(xi.magic.spell.KUPIPI, { silentLog = true })
                    player:messageSpecial(heavensID.text.YOU_LEARNED_TRUST, 0, xi.magic.spell.KUPIPI)
                    quest:setVar(player, 'Prog', 1)
                end,

                [437] = function(player, csid, option, npc)
                    if quest:complete(player) then
                        player:addTitle(xi.title.THE_TRUSTWORTHY)
                        player:delKeyItem(xi.keyItem.GREEN_INSTITUTE_CARD)
                        player:messageSpecial(heavensID.text.KEYITEM_LOST, xi.keyItem.GREEN_INSTITUTE_CARD)
                        player:messageSpecial(heavensID.text.CALL_MULTIPLE_ALTER_EGO)
                    end
                end,

                [439] = function(player, csid, option, npc)
                    if quest:complete(player) then
                        player:addSpell(xi.magic.spell.KUPIPI, { silentLog = true })
                        player:messageSpecial(heavensID.text.YOU_LEARNED_TRUST, 0, xi.magic.spell.KUPIPI)
                        player:delKeyItem(xi.keyItem.GREEN_INSTITUTE_CARD)
                        player:messageSpecial(heavensID.text.KEYITEM_LOST, xi.keyItem.GREEN_INSTITUTE_CARD)
                    end
                end,
            },
        },

        [xi.zone.WINDURST_WOODS] =
        {
            ['Wetata'] =
            {
                onTrigger = function(player, npc)
                    if player:hasKeyItem(xi.keyItem.GREEN_INSTITUTE_CARD) then
                        return quest:progressEvent(864)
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

        [xi.zone.HEAVENS_TOWER] =
        {
            ['Kupipi'] =
            {
                onTrigger = function(player, npc)
                    if not player:hasSpell(xi.magic.spell.NANAA_MIHGO) then
                        return quest:progressEvent(438, { [7] = nanaaFlag(player) }):oncePerZone()
                    end
                end,
            },
        },

        [xi.zone.WINDURST_WOODS] =
        {
            ['Nanaa_Mihgo'] =
            {
                onTrigger = function(player, npc)
                    if player:hasSpell(xi.magic.spell.NANAA_MIHGO) then
                        return
                    end

                    local hasRank  = player:getRank(player:getNation()) >= 3
                    local hasAmigo = player:hasCompletedQuest(xi.questLog.WINDURST, xi.quest.id.windurst.MIHGOS_AMIGO)

                    -- 0 refuses for rank, 1 for Mihgo's Amigo, 2 for both, 3 offers the trust.
                    local trustFlag = 2
                    if hasRank and hasAmigo then
                        trustFlag = 3
                    elseif hasRank then
                        trustFlag = 1
                    elseif hasAmigo then
                        trustFlag = 0
                    end

                    return quest:progressEvent(865, { [3] = trustMemoryNanaaMihgo(player), [7] = trustFlag }):oncePerZone()
                end,
            },

            ['Apururu'] =
            {
                onTrigger = function(player, npc)
                    if not player:hasSpell(xi.magic.spell.AJIDO_MARUJIDO) then
                        local rank6 = player:getRank(player:getNation()) >= 6 and 1 or 0

                        return quest:event(866, { [3] = trustMemoryAjidoMarujido(player), [7] = rank6 })
                    end
                end,
            },

            ['Wetata'] = quest:progressEvent(861),

            onEventFinish =
            {
                [865] = function(player, csid, option, npc)
                    if option == 2 then
                        player:addSpell(xi.magic.spell.NANAA_MIHGO, { silentLog = true })
                        player:messageSpecial(woodsID.text.YOU_LEARNED_TRUST, 0, xi.magic.spell.NANAA_MIHGO)
                    end
                end,

                [866] = function(player, csid, option, npc)
                    if option == 2 then
                        player:addSpell(xi.magic.spell.AJIDO_MARUJIDO, { silentLog = true })
                        player:messageSpecial(woodsID.text.YOU_LEARNED_TRUST, 0, xi.magic.spell.AJIDO_MARUJIDO)
                    end
                end,
            },
        },
    },
}

return quest
