-----------------------------------
-- Trust: Zazarg
-----------------------------------
-- Fari-Wari : !pos 80 -6 -137 50
-----------------------------------
local whitegateID = zones[xi.zone.AHT_URHGAN_WHITEGATE]
-----------------------------------

local quest = HiddenQuest:new('TrustZazarg')

local trustMemory = function(player)
    local memories = 0

    -- Watched Razfahd pass on.
    -- TODO: Needs captures, the ToAU mission is guessed
    if player:hasCompletedMission(xi.mission.log_id.TOAU, xi.mission.id.toau.THE_EMPRESS_CROWNED) then
        memories = memories + 2
    end

    -- Saw Razfahd's star flare up again.
    -- TODO: Needs captures, Waking the Colossus is guessed
    if player:hasCompletedQuest(xi.questLog.AHT_URHGAN, xi.quest.id.ahtUrhgan.WAKING_THE_COLOSSUS) then
        memories = memories + 4
    end

    -- Beat the Serpent Generals in Mercenary Camp.
    -- TODO: Needs captures, the title stands in for a Mercenary Camp clear
    if player:hasTitle(xi.title.THE_SIXTH_SERPENT) then
        memories = memories + 8
    end

    -- Fought beside him in the Seventh Cohors.
    -- TODO: Needs captures, The Fighting Fourth alone may be enough
    if
        player:hasCompletedQuest(xi.questLog.CRYSTAL_WAR, xi.quest.id.crystalWar.THE_FIGHTING_FOURTH) and
        player:hasCompletedMission(xi.mission.log_id.WOTG, xi.mission.id.wotg.A_NATION_ON_THE_BRINK)
    then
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
                not player:hasSpell(xi.magic.spell.ZAZARG) and
                player:hasCompletedQuest(xi.questLog.AHT_URHGAN, xi.quest.id.ahtUrhgan.FIST_OF_THE_PEOPLE) and
                -- Zazarg is not a Besieged prisoner.
                -- TODO: Needs captures, Fari-Wari's line while Zazarg is captured
                bit.band(GetVolatileServerVariable('[Besieged]GeneralsCaptured'), 8) == 0
        end,

        [xi.zone.AHT_URHGAN_WHITEGATE] =
        {
            ['Fari-Wari'] =
            {
                onTrigger = function(player, npc)
                    return quest:progressEvent(5093, { [3] = trustMemory(player), text_table = 0 })
                end,
            },

            onEventFinish =
            {
                [5093] = function(player, csid, option, npc)
                    if option == 2 and quest:complete(player) then
                        player:addSpell(xi.magic.spell.ZAZARG, { silentLog = true })
                        player:messageSpecial(whitegateID.text.YOU_LEARNED_TRUST, 0, xi.magic.spell.ZAZARG)
                    end
                end,
            },
        },
    },
}

return quest
