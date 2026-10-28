-----------------------------------
-- Shantotto In Chains
-- A Shantotto Ascension M8
-----------------------------------
-- !addmission 11 7
-- Aldo             : !pos 19.7 3.9 -59 245
-- Ensorcelled Door : !pos -223.03 -7.8 -104 122
-----------------------------------
require('scripts/missions/asa/helpers')
-----------------------------------
local romaeveID = zones[xi.zone.ROMAEVE]
-----------------------------------

local mission = Mission:new(xi.mission.log_id.ASA, xi.mission.id.asa.SHANTOTTO_IN_CHAINS)

mission.reward =
{
    nextMission = { xi.mission.log_id.ASA, xi.mission.id.asa.FOUNTAIN_OF_TROUBLE },
}

local fragments =
{
    xi.keyItem.LUMINOUS_RED_FRAGMENT,
    xi.keyItem.LUMINOUS_BEIGE_FRAGMENT,
    xi.keyItem.LUMINOUS_GREEN_FRAGMENT,
    xi.keyItem.LUMINOUS_YELLOW_FRAGMENT,
    xi.keyItem.LUMINOUS_PURPLE_FRAGMENT,
    xi.keyItem.LUMINOUS_BLUE_FRAGMENT,
}

-- Observed on retail: 13 of 20 kills dropped it.
-- TODO: Capture needed, the rate is a small sample.
local fragmentChance = 65

-- The JP wiki says one kill gives the fragment to the whole party, so the roll is shared.
local function rollFragment(mob, player, keyItem)
    if player:hasKeyItem(keyItem) then
        return
    end

    if mob:getLocalVar('fragmentRoll') == 0 then
        mob:setLocalVar('fragmentRoll', math.randomInt(1, 100))
    end

    if mob:getLocalVar('fragmentRoll') <= fragmentChance then
        npcUtil.giveKeyItem(player, keyItem)
    end
end

mission.sections =
{
    {
        check = function(player, currentMission, missionStatus, vars)
            return currentMission == mission.missionId
        end,

        [xi.zone.LOWER_JEUNO] =
        {
            ['Aldo'] = mission:event(10102),
        },

        [xi.zone.ROMAEVE] =
        {
            ['Ensorcelled_Door'] =
            {
                onTrigger = function(player, npc)
                    if xi.asa.helpers.countKeyItems(player, fragments) == #fragments then
                        return mission:progressEvent(71, xi.zone.ROMAEVE)
                    end

                    -- The JP wiki says the fragment mobs give nothing until the door has been examined.
                    player:setMissionStatus(mission.areaId, 1)

                    return mission:sequence(
                        { text = romaeveID.text.DOOR_IS_LOCKED },
                        { text = romaeveID.text.HEXAGONAL_DEPRESSION })
                end,
            },

            onEventFinish =
            {
                [71] = function(player, csid, option, npc)
                    if mission:complete(player) then
                        xi.asa.helpers.delKeyItems(player, fragments)
                    end
                end,
            },
        },
    },

    {
        check = function(player, currentMission, missionStatus, vars)
            return currentMission == mission.missionId and missionStatus == 1
        end,

        [xi.zone.ROMAEVE] =
        {
            ['Steely_Weapon'] =
            {
                onMobDeath = function(mob, player, optParams)
                    rollFragment(mob, player, xi.keyItem.LUMINOUS_YELLOW_FRAGMENT)
                end,
            },

            ['Fired_Urn'] =
            {
                onMobDeath = function(mob, player, optParams)
                    rollFragment(mob, player, xi.keyItem.LUMINOUS_PURPLE_FRAGMENT)
                end,
            },

            ['Lode_Golem'] =
            {
                onMobDeath = function(mob, player, optParams)
                    rollFragment(mob, player, xi.keyItem.LUMINOUS_BLUE_FRAGMENT)
                end,
            },
        },

        [xi.zone.THE_SANCTUARY_OF_ZITAH] =
        {
            ['Holey_Horror'] =
            {
                onMobDeath = function(mob, player, optParams)
                    rollFragment(mob, player, xi.keyItem.LUMINOUS_GREEN_FRAGMENT)
                end,
            },

            ['Skeleton_Scuffler'] =
            {
                onMobDeath = function(mob, player, optParams)
                    rollFragment(mob, player, xi.keyItem.LUMINOUS_RED_FRAGMENT)
                end,
            },

            ['Blest_Bones'] =
            {
                onMobDeath = function(mob, player, optParams)
                    rollFragment(mob, player, xi.keyItem.LUMINOUS_BEIGE_FRAGMENT)
                end,
            },
        },
    },
}

return mission
