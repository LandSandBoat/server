-----------------------------------
-- Trust: Prishe
-----------------------------------
-- Walnut Door : !pos 117.029 -42.799 41.997 26
-----------------------------------
local tavnaziaID = zones[xi.zone.TAVNAZIAN_SAFEHOLD]
-----------------------------------

local quest = HiddenQuest:new('TrustPrishe')

local trustMemory = function(player)
    local memories = 0

    -- Heard the old jeweller in Jeuno on what love is.
    if player:hasCompletedQuest(xi.questLog.JEUNO, xi.quest.id.jeuno.IN_THE_MOOD_FOR_LOVE) then
        memories = memories + 2
    end

    -- Learned from a young girl that animals have pure hearts.
    if player:hasCompletedQuest(xi.questLog.JEUNO, xi.quest.id.jeuno.A_CHOCOBOS_TALE) then
        memories = memories + 4
    end

    -- Got glared at by the old fisherman on the Jeuno docks.
    if player:hasCompletedQuest(xi.questLog.JEUNO, xi.quest.id.jeuno.HOOK_LINE_AND_SINKER) then
        memories = memories + 8
    end

    -- Outlasted the Shadow Lord, Kam'lanaut, Eald'narche and Nag'Molada.
    if player:hasCompletedQuest(xi.questLog.JEUNO, xi.quest.id.jeuno.APOCALYPSE_NIGH) then
        memories = memories + 16
    end

    return memories
end

quest.sections =
{
    {
        check = function(player, questVars, vars)
            return xi.settings.main.ENABLE_TRUST_QUESTS == 1 and
                xi.trust.hasPermit(player) and
                not player:hasSpell(xi.magic.spell.PRISHE) and
                (player:getCurrentMission(xi.mission.log_id.COP) > xi.mission.id.cop.DAWN and
                xi.mission.getVar(player, xi.mission.log_id.COP, xi.mission.id.cop.DAWN, 'Status') >= 5)
                -- TODO: Additional conditions
        end,

        [xi.zone.TAVNAZIAN_SAFEHOLD] =
        {
            -- Walnut Door
            ['_0qa'] =
            {
                onTrigger = function(player, npc)
                    -- Nonzero has her cheer that Ulmia went along with it. The race picks the camera.
                    -- TODO: Needs captures, race or 1 when Ulmia is known
                    local ulmiaFlag = player:hasSpell(xi.magic.spell.ULMIA) and player:getRace() or 0

                    return quest:progressEvent(633, { [3] = trustMemory(player), [7] = ulmiaFlag })
                end,
            },

            onEventFinish =
            {
                [633] = function(player, csid, option, npc)
                    if option == 2 and quest:complete(player) then
                        player:addSpell(xi.magic.spell.PRISHE, { silentLog = true })
                        player:messageSpecial(tavnaziaID.text.YOU_LEARNED_TRUST, 0, xi.magic.spell.PRISHE)
                    end
                end,
            },
        },
    },
}

return quest
