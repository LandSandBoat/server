-----------------------------------
-- Trust: Nashmeira
-----------------------------------
-- Imperial Whitegate : !pos 154.296 -4.199 0.030 50
-----------------------------------
local whitegateID = zones[xi.zone.AHT_URHGAN_WHITEGATE]
-----------------------------------

local quest = HiddenQuest:new('TrustNashmeira')

local trustMemory = function(player)
    local memories = 0

    -- Came to the empire's aid against the barbaric tribes.
    if player:hasCompletedQuest(xi.questLog.AHT_URHGAN, xi.quest.id.ahtUrhgan.SAGA_OF_THE_SKYSERPENT) then
        memories = memories + 2
    end

    -- Came face to face with Odin.
    if player:hasCompletedQuest(xi.questLog.AHT_URHGAN, xi.quest.id.ahtUrhgan.THE_RIDER_COMETH) then
        memories = memories + 4
    end

    -- Wished for the release of Odin's knight.
    -- TODO: Needs captures, knight release guessed as the Sworn to the Dark Divinity title
    if player:hasTitle(xi.title.SWORN_TO_THE_DARK_DIVINITY) then
        memories = memories + 8
    end

    -- Resisted the temptations of the mythic weapons.
    if player:hasCompletedQuest(xi.questLog.AHT_URHGAN, xi.quest.id.ahtUrhgan.COMING_FULL_CIRCLE) then
        memories = memories + 16
    end

    -- Woke the colossus and conquered Alexander.
    if player:hasCompletedQuest(xi.questLog.AHT_URHGAN, xi.quest.id.ahtUrhgan.WAKING_THE_COLOSSUS) then
        memories = memories + 32
    end

    return memories
end

quest.sections =
{
    {
        check = function(player, questVars, vars)
            return xi.settings.main.ENABLE_TRUST_QUESTS == 1 and
                xi.trust.hasPermit(player) and
                not player:hasSpell(xi.magic.spell.NASHMEIRA) and
                player:hasCompletedMission(xi.mission.log_id.TOAU, xi.mission.id.toau.THE_EMPRESS_CROWNED)
        end,

        [xi.zone.AHT_URHGAN_WHITEGATE] =
        {
            ['Imperial_Whitegate'] =
            {
                onTrigger = function(player, npc)
                    return quest:progressEvent(5092, { [3] = trustMemory(player), text_table = 0 })
                end,
            },

            onEventFinish =
            {
                [5092] = function(player, csid, option, npc)
                    if option == 2 and quest:complete(player) then
                        player:addSpell(xi.magic.spell.NASHMEIRA, { silentLog = true })
                        player:messageSpecial(whitegateID.text.YOU_LEARNED_TRUST, 0, xi.magic.spell.NASHMEIRA)
                    end
                end,
            },
        },
    },
}

return quest
