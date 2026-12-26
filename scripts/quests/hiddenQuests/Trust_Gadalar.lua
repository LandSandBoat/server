-----------------------------------
-- Trust: Gadalar
-----------------------------------
-- Fari-Wari : !pos 80 -6 -137 50
-----------------------------------
local whitegateID = zones[xi.zone.AHT_URHGAN_WHITEGATE]
-----------------------------------

local quest = HiddenQuest:new('TrustGadalar')

local trustMemory = function(player)
    local memories = 0

    -- Faced the light of judgment head-on.
    -- TODO: Needs captures, ToAU mission for Gadalar memory
    if player:hasCompletedMission(xi.mission.log_id.TOAU, xi.mission.id.toau.THE_EMPRESS_CROWNED) then
        memories = memories + 2
    end

    -- Beat the five Serpent Generals as the Sixth Serpent.
    -- TODO: Needs captures, title guessed, beating Gadalar without clearing Mercenary Camp may count too
    if player:hasTitle(xi.title.THE_SIXTH_SERPENT) then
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
                not player:hasSpell(xi.magic.spell.GADALAR) and
                player:hasCompletedQuest(xi.questLog.AHT_URHGAN, xi.quest.id.ahtUrhgan.EMBERS_OF_HIS_PAST) and
                -- Gadalar is not held by the beastmen.
                -- TODO: Needs captures, the Besieged gate is from the English wikis only
                bit.band(GetVolatileServerVariable('[Besieged]GeneralsCaptured'), 2) == 0
        end,

        [xi.zone.AHT_URHGAN_WHITEGATE] =
        {
            ['Fari-Wari'] =
            {
                onTrigger = function(player, npc)
                    -- 1 adds his rant about Mihli Aliapoh doing the ritual first.
                    local mihliFlag = player:hasSpell(xi.magic.spell.MIHLI_ALIAPOH) and 1 or 0

                    -- Plays before the Mercenary Camp slip from Embers of His Past.
                    -- TODO: Needs captures, the order is from BG Wiki
                    return quest:progressEvent(5091, { [3] = trustMemory(player), [7] = mihliFlag, text_table = 0 }):setPriority(1005)
                end,
            },

            onEventFinish =
            {
                [5091] = function(player, csid, option, npc)
                    if option == 2 and quest:complete(player) then
                        player:addSpell(xi.magic.spell.GADALAR, { silentLog = true })
                        player:messageSpecial(whitegateID.text.YOU_LEARNED_TRUST, 0, xi.magic.spell.GADALAR)
                    end
                end,
            },
        },
    },
}

return quest
