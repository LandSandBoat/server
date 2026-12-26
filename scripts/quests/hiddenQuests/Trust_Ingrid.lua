-----------------------------------
-- Trust: Ingrid
-----------------------------------
-- Rigobertine : !pos 68.022 -40.150 10.703 257
-----------------------------------
local easternAdoulinID = zones[xi.zone.EASTERN_ADOULIN]
-----------------------------------

local quest = HiddenQuest:new('TrustIngrid')

quest.sections =
{
    {
        check = function(player, questVars, vars)
            return xi.settings.main.ENABLE_TRUST_QUESTS == 1 and
                xi.trust.hasPermit(player) and
                not player:hasSpell(xi.magic.spell.INGRID) and
                player:hasCompletedMission(xi.mission.log_id.SOA, xi.mission.id.soa.THE_MERCILESS_ONE)
        end,

        [xi.zone.EASTERN_ADOULIN] =
        {
            ['Rigobertine'] =
            {
                onTrigger = function(player, npc)
                    local afterStonewalled = player:hasCompletedMission(xi.mission.log_id.SOA, xi.mission.id.soa.STONEWALLED)

                    -- Came to her in her time of need, and her alter ego tells her to thank the player.
                    local timeOfNeedFlag = afterStonewalled and 1 or 0

                    -- Insolent from the first time the player opened their mouth.
                    -- TODO: Needs captures, the flag after Stonewalled is guessed
                    local insolenceFlag = afterStonewalled and 0 or 1

                    return quest:event(5062, { [3] = timeOfNeedFlag, [7] = insolenceFlag })
                end,
            },

            onEventFinish =
            {
                [5062] = function(player, csid, option, npc)
                    if option == 2 then
                        player:addSpell(xi.magic.spell.INGRID, { silentLog = true })
                        player:messageSpecial(easternAdoulinID.text.YOU_LEARNED_TRUST, 0, xi.magic.spell.INGRID)
                    end
                end,
            },
        },
    },
}

return quest
