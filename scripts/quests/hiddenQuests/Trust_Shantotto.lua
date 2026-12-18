-----------------------------------
-- Trust: Shantotto
-----------------------------------
-- Shantotto : !pos 122 -2 112 239
-----------------------------------
local wallsID = zones[xi.zone.WINDURST_WALLS]
-----------------------------------

local quest = HiddenQuest:new('TrustShantotto')

local requiredTrusts =
{
    xi.magic.spell.KUPIPI,
    xi.magic.spell.NANAA_MIHGO,
    xi.magic.spell.AJIDO_MARUJIDO,
    xi.magic.spell.EXCENMILLE,
    xi.magic.spell.CURILLA,
    xi.magic.spell.TRION,
    xi.magic.spell.AYAME,
    xi.magic.spell.NAJI,
    xi.magic.spell.VOLKER,
}

local function hasRequiredTrusts(player)
    for _, trustSpellId in ipairs(requiredTrusts) do
        if not player:hasSpell(trustSpellId) then
            return false
        end
    end

    return true
end

local trustMemory = function(player)
    local memories = 0

    -- Saved the Star Sibyl.
    if player:hasCompletedMission(xi.mission.log_id.WINDURST, xi.mission.id.windurst.MOON_READING) then
        memories = memories + 2
    end

    -- Brought Prishe back and cleared Yoran-Oran's name.
    -- TODO: Needs captures, the whole of The Road Forks is guessed
    if player:hasCompletedMission(xi.mission.log_id.COP, xi.mission.id.cop.THE_ROAD_FORKS) then
        memories = memories + 4
    end

    -- Stopped the second coming of Ragnarok.
    -- TODO: Needs captures, the ToAU mission is guessed
    if player:hasCompletedMission(xi.mission.log_id.TOAU, xi.mission.id.toau.THE_EMPRESS_CROWNED) then
        memories = memories + 8
    end

    -- Beat her custom Cardians at the Chocobo Circuit.
    -- TODO: Chocobo Circuit races don't exist yet
    local chocoboCircuitWin = false
    if chocoboCircuitWin then
        memories = memories + 16
    end

    -- Beat her in Heroine's Combat.
    -- TODO: Heroine's Combat doesn't exist yet
    local heroinesCombatWin = false
    if heroinesCombatWin then
        memories = memories + 32
    end

    -- Saved the Star Tree.
    if player:hasCompletedQuest(xi.questLog.WINDURST, xi.quest.id.windurst.THE_ROOT_OF_THE_PROBLEM) then
        memories = memories + 64
    end

    return memories
end

quest.sections =
{
    {
        check = function(player, questVars, vars)
            return xi.settings.main.ENABLE_TRUST_QUESTS == 1 and
                not player:hasSpell(xi.magic.spell.SHANTOTTO) and
                player:hasKeyItem(xi.keyItem.WINDURST_TRUST_PERMIT)
        end,

        [xi.zone.WINDURST_WALLS] =
        {
            ['Shantotto'] =
            {
                onTrigger = function(player, npc)
                    if
                        player:hasCompletedQuest(xi.questLog.WINDURST, xi.quest.id.windurst.CURSES_FOILED_A_GOLEM) and
                        hasRequiredTrusts(player)
                    then
                        -- 2 adds her complaint about the impostors from A Shantotto Ascension.
                        local ritualFlag = player:hasCompletedMission(xi.mission.log_id.ASA, xi.mission.id.asa.AN_UNEASY_PEACE) and 2 or 1

                        return quest:progressEvent(529, { [3] = trustMemory(player), [7] = ritualFlag })
                    else
                        return quest:event(529):importantEvent()
                    end
                end,
            },

            onEventFinish =
            {
                [529] = function(player, csid, option, npc)
                    if option == 2 then
                        player:addSpell(xi.magic.spell.SHANTOTTO, { silentLog = true })
                        player:messageSpecial(wallsID.text.YOU_LEARNED_TRUST, 0, xi.magic.spell.SHANTOTTO)
                    end
                end,
            },
        },
    },
}

return quest
