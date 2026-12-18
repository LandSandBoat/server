-----------------------------------
-- Trust: Gessho
-----------------------------------
-- Cushion : !pos 68.703 -6.779 -125.686 50
-----------------------------------
local whitegateID = zones[xi.zone.AHT_URHGAN_WHITEGATE]
-----------------------------------

local quest = HiddenQuest:new('TrustGessho')

local trustMemory = function(player)
    local memories = 0

    -- Told him to keep on living after his defeat.
    if player:hasCompletedMission(xi.mission.log_id.TOAU, xi.mission.id.toau.GAZE_OF_THE_SABOTEUR) then
        memories = memories + 2
    end

    -- Stood for Nashmeira and the empire.
    if player:hasCompletedMission(xi.mission.log_id.TOAU, xi.mission.id.toau.THE_EMPRESS_CROWNED) then
        memories = memories + 4
    end

    return memories
end

quest.sections =
{
    {
        check = function(player, questVars, vars)
            return xi.settings.main.ENABLE_TRUST_QUESTS == 1 and
                xi.trust.hasPermit(player) and
                not player:hasSpell(xi.magic.spell.GESSHO) and
                player:getCurrentMission(xi.mission.log_id.TOAU) >= xi.mission.id.toau.PASSING_GLORY
        end,

        [xi.zone.AHT_URHGAN_WHITEGATE] =
        {
            ['Cushion'] =
            {
                onTrigger = function(player, npc)
                    return quest:progressEvent(5090, { [3] = trustMemory(player) })
                end,
            },

            onEventFinish =
            {
                [5090] = function(player, csid, option, npc)
                    if option == 2 and quest:complete(player) then
                        player:addSpell(xi.magic.spell.GESSHO, { silentLog = true })
                        player:messageSpecial(whitegateID.text.YOU_LEARNED_TRUST, 0, xi.magic.spell.GESSHO)
                    end
                end,
            },
        },
    },
}

return quest
