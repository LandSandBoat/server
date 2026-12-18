-----------------------------------
-- Trust: Cherukiki
-----------------------------------
-- Taillegeas : !pos 31.000 1.995 57.971 243
-----------------------------------
local ruludeID = zones[xi.zone.RULUDE_GARDENS]
-----------------------------------

local quest = HiddenQuest:new('TrustCherukiki')

local trustMemory = function(player)
    local memories = 0

    -- Gathered trinkets for the Duke's guests.
    if player:hasCompletedQuest(xi.questLog.JEUNO, xi.quest.id.jeuno.DUCAL_HOSPITALITY) then
        memories = memories + 2
    end

    -- Her brothers will be the backup dancers.
    -- TODO: Needs captures, Cherukiki bit 2 (brothers as backup dancers) condition unknown
    local brothersBackupDancers = false
    if brothersBackupDancers then
        memories = memories + 4
    end

    -- Met Papa and his ultimate magic in A Meteoric Reunion.
    local copMission = player:getCurrentMission(xi.mission.log_id.COP)
    local dawnStatus = xi.mission.getVar(player, xi.mission.log_id.COP, xi.mission.id.cop.DAWN, 'Status')
    local dawnOption = xi.mission.getVar(player, xi.mission.log_id.COP, xi.mission.id.cop.DAWN, 'Option')
    -- The Dawn epilogues start at Status 4, and A Meteoric Reunion clears Option bit 1.
    if
        copMission > xi.mission.id.cop.DAWN or
        (copMission == xi.mission.id.cop.DAWN and dawnStatus >= 4 and not utils.mask.getBit(dawnOption, 1))
    then
        memories = memories + 8
    end

    return memories
end

quest.sections =
{
    {
        check = function(player, questVars, vars)
            return xi.settings.main.ENABLE_TRUST_QUESTS == 1 and
                xi.trust.hasPermit(player) and
                not player:hasSpell(xi.magic.spell.CHERUKIKI) and
                (
                    -- Between these missions
                    (player:getCurrentMission(xi.mission.log_id.COP) > xi.mission.id.cop.CHAINS_AND_BONDS and
                    player:getCurrentMission(xi.mission.log_id.COP) < xi.mission.id.cop.THE_WARRIORS_PATH)
                    or
                    -- On Dawn, but past "the boss"
                    (player:getCurrentMission(xi.mission.log_id.COP) == xi.mission.id.cop.DAWN and
                    xi.mission.getVar(player, xi.mission.log_id.COP, xi.mission.id.cop.DAWN, 'Status') >= 2)
                    or
                    -- Past Dawn
                    player:getCurrentMission(xi.mission.log_id.COP) > xi.mission.id.cop.DAWN
                )
        end,

        [xi.zone.RULUDE_GARDENS] =
        {
            ['Taillegeas'] =
            {
                onTrigger = function(player, npc)
                    -- Retail sends 1 in slot 7 whatever the race or gender.
                    return quest:progressEvent(10235, { [3] = trustMemory(player), [7] = 1 })
                end,
            },

            onEventFinish =
            {
                [10235] = function(player, csid, option, npc)
                    if option == 2 and quest:complete(player) then
                        player:addSpell(xi.magic.spell.CHERUKIKI, { silentLog = true })
                        player:messageSpecial(ruludeID.text.YOU_LEARNED_TRUST, 0, xi.magic.spell.CHERUKIKI)
                    end
                end,
            },
        },
    },
}

return quest
