-----------------------------------
-- Trust: Maat
-----------------------------------
-- Maat : !pos 8 3 118 243
-----------------------------------
local ruludeID = zones[xi.zone.RULUDE_GARDENS]
-----------------------------------

local quest = HiddenQuest:new('TrustMaat')

local trustMemory = function(player)
    local memories = 0

    -- Passed the Magian Moogles' trials.
    -- TODO: Needs captures, New Worlds Await is guessed
    if player:hasCompletedQuest(xi.questLog.JEUNO, xi.quest.id.jeuno.NEW_WORLDS_AWAIT) then
        memories = memories + 2
    end

    -- Suffered the brown magic experiment.
    if player:hasCompletedQuest(xi.questLog.JEUNO, xi.quest.id.jeuno.EXPANDING_HORIZONS) then
        memories = memories + 4
    end

    -- Got caught up in his squabbles with Degenhard.
    if player:hasCompletedQuest(xi.questLog.JEUNO, xi.quest.id.jeuno.BEYOND_THE_STARS) then
        memories = memories + 8
    end

    -- Went through Chamama's eastern techniques.
    if player:hasCompletedQuest(xi.questLog.JEUNO, xi.quest.id.jeuno.DORMANT_POWERS_DISLODGED) then
        memories = memories + 16
    end

    -- Signed Atori-Tutori's contract.
    if player:hasCompletedQuest(xi.questLog.JEUNO, xi.quest.id.jeuno.BEYOND_INFINITY) then
        memories = memories + 32
    end

    -- Received his cap.
    if player:hasCompletedQuest(xi.questLog.JEUNO, xi.quest.id.jeuno.BEYOND_THE_SUN) then
        memories = memories + 64
    end

    return memories
end

quest.sections =
{
    {
        check = function(player, questVars, vars)
            return xi.settings.main.ENABLE_TRUST_QUESTS == 1 and
                xi.trust.hasPermit(player) and
                not player:hasSpell(xi.magic.spell.MAAT)
        end,

        [xi.zone.RULUDE_GARDENS] =
        {
            ['Maat'] =
            {
                onTrigger = function(player, npc)
                    if utils.mask.countBits(player:getCharVar('maatsCap'), 16) >= 6 then
                        return quest:progressEvent(10241, { [3] = trustMemory(player) })
                    else
                        return quest:event(10242)
                    end
                end,
            },

            onEventFinish =
            {
                [10241] = function(player, csid, option, npc)
                    if option == 2 and quest:complete(player) then
                        player:addSpell(xi.magic.spell.MAAT, { silentLog = true })
                        player:messageSpecial(ruludeID.text.YOU_LEARNED_TRUST, 0, xi.magic.spell.MAAT)
                    end
                end,
            },
        },
    },
}

return quest
