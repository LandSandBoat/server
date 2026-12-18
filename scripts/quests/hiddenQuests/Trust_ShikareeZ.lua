-----------------------------------
-- Trust: Shikaree Z
-----------------------------------
-- Perih Vashai !gotoid 17764470 / !pos 117.5 -3.7 90.453 241
-----------------------------------
local woodsID = zones[xi.zone.WINDURST_WOODS]
-----------------------------------

local quest = HiddenQuest:new('TrustShikareeZ')

local trustMemory = function(player)
    local memories = 0

    -- Brought her back from Bibiki Bay.
    if player:hasCompletedMission(xi.mission.log_id.COP, xi.mission.id.cop.CALM_BEFORE_THE_STORM) then
        memories = memories + 2
    end

    -- Heard Mildaurion ask for her help against Bahamut.
    -- TODO: Needs captures, Flames in the Darkness is guessed over Storms of Fate
    if player:hasCompletedMission(xi.mission.log_id.COP, xi.mission.id.cop.FLAMES_IN_THE_DARKNESS) then
        memories = memories + 4
    end

    -- Vanquished the Keeper of the Apocalypse.
    -- TODO: Needs captures, Apocalypse Nigh is guessed over the Dawn battle
    if player:hasCompletedQuest(xi.questLog.JEUNO, xi.quest.id.jeuno.APOCALYPSE_NIGH) then
        memories = memories + 8
    end

    -- Answered her challenge and learnt the delta attack.
    -- TODO: Needs captures, Requiem of Sin is guessed over Tango with a Tracker
    if player:hasCompletedQuest(xi.questLog.OTHER_AREAS, xi.quest.id.otherAreas.REQUIEM_OF_SIN) then
        memories = memories + 16
    end

    -- Saw her give up the sin hunter name in Mhaura.
    -- TODO: Needs captures, the Dawn epilogue var test is guessed
    local dawnStatus = xi.mission.getVar(player, xi.mission.log_id.COP, xi.mission.id.cop.DAWN, 'Status')
    local dawnOption = xi.mission.getVar(player, xi.mission.log_id.COP, xi.mission.id.cop.DAWN, 'Option')
    if
        player:hasCompletedMission(xi.mission.log_id.COP, xi.mission.id.cop.DAWN) or
        (dawnStatus >= 4 and not utils.mask.getBit(dawnOption, 2))
    then
        memories = memories + 32
    end

    -- Aided both of her sisters in their duties.
    -- TODO: Needs captures, bit 6 may need only one sister quest
    if
        player:hasCompletedQuest(xi.questLog.OTHER_AREAS, xi.quest.id.otherAreas.X_MARKS_THE_SPOT) and
        player:hasCompletedQuest(xi.questLog.WINDURST, xi.quest.id.windurst.TUNING_OUT)
    then
        memories = memories + 64
    end

    -- Helped Shikaree X with her first survey in Tavnazia.
    if player:hasCompletedQuest(xi.questLog.OTHER_AREAS, xi.quest.id.otherAreas.X_MARKS_THE_SPOT) then
        memories = memories + 128
    end

    -- Followed Shikaree Y and her tuning fork to Uleguerand Range.
    if player:hasCompletedQuest(xi.questLog.WINDURST, xi.quest.id.windurst.TUNING_OUT) then
        memories = memories + 256
    end

    return memories
end

quest.sections =
{
    {
        check = function(player, questVars, vars)
            return xi.settings.main.ENABLE_TRUST_QUESTS == 1 and
                xi.trust.hasPermit(player) and
                not player:hasSpell(xi.magic.spell.SHIKAREE_Z) and
                player:hasCompletedMission(xi.mission.log_id.COP, xi.mission.id.cop.THREE_PATHS) and
                -- TODO BG WIKI States acquisition can be blocked while Shikaree Z is "out of town".
                --      Verify which Missions this comment refers to, though likely the following:
                --      FLAMES_IN_THE_DARKNESS, FIRE_IN_THE_EYES_OF_MEN, A_FATE_DECIDED
                --      https://www.bg-wiki.com/ffxi/Promathia_Mission_5-3
                --      https://www.bg-wiki.com/ffxi/BGWiki:Trusts#Shikaree_Z
                not (player:getCurrentMission(xi.mission.log_id.COP) >= xi.mission.id.cop.FLAMES_IN_THE_DARKNESS and
                player:getCurrentMission(xi.mission.log_id.COP) <= xi.mission.id.cop.FIRE_IN_THE_EYES_OF_MEN) and
                player:getCurrentMission(xi.mission.log_id.COP) ~= xi.mission.id.cop.A_FATE_DECIDED and
                player:hasKeyItem(xi.keyItem.WINDURST_TRUST_PERMIT)
        end,

        [xi.zone.WINDURST_WOODS] =
        {
            ['Perih_Vashai'] =
            {
                onTrigger = function(player, npc)
                    return quest:progressEvent(869, { [3] = trustMemory(player) })
                end,
            },

            onEventFinish =
            {
                [869] = function(player, csid, option, npc)
                    if xi.trust.hasPermit(player) then
                        player:addSpell(xi.magic.spell.SHIKAREE_Z, { silentLog = true })
                        player:messageSpecial(woodsID.text.YOU_LEARNED_TRUST, 0, xi.magic.spell.SHIKAREE_Z)
                    end
                end,
            },
        },
    },
}

return quest
