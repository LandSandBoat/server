-----------------------------------
-- A Nation on the Brink
-- Wings of the Goddess Mission 14
-----------------------------------
-- !addmission 5 13
-- Underpass_Hatch : !pos 314.083 -1.160 -181.455 84
-----------------------------------
local pastSauromugueID = zones[xi.zone.SAUROMUGUE_CHAMPAIGN_S]
-----------------------------------

local mission = Mission:new(xi.mission.log_id.WOTG, xi.mission.id.wotg.A_NATION_ON_THE_BRINK)

mission.reward =
{
    title       = xi.title.BATTLE_OF_JEUNO_VETERAN,
    nextMission = { xi.mission.log_id.WOTG, xi.mission.id.wotg.CROSSROADS_OF_TIME },
}

mission.sections =
{
    -- 0. Go to Batallia Downs (S) and check the Underpass Hatch in the top right corner of (J-9), in one of the towers, for a cutscene.
    -- The staircase is to the south of your arrival point if you teleported via Campaign Arbiter.
    {
        check = function(player, currentMission, missionStatus, vars)
            return currentMission == mission.missionId
        end,

        [xi.zone.SAUROMUGUE_CHAMPAIGN_S] =
        {
            ['Bulwark_Gate'] =
            {
                onTrigger = function(player, npc)
                    if not player:hasKeyItem(xi.keyItem.UNDERPASS_HATCH_KEY) then
                        return mission:progressEvent(6, 98, 23, 1756)
                    else
                        return mission:messageSpecial(pastSauromugueID.text.SURRENDER_CEREMONY_HASTE):oncePerZone()
                    end
                end,
            },

            onEventFinish =
            {
                [6] = function(player, csid, option, npc)
                    npcUtil.giveKeyItem(player, xi.keyItem.UNDERPASS_HATCH_KEY)
                end,
            },
        },

        [xi.zone.BATALLIA_DOWNS_S] =
        {
            -- From status 1 the hatch's own script registers the instance.
            ['Underpass_Hatch'] =
            {
                onTrigger = function(player, npc)
                    if player:getMissionStatus(mission.areaId) == 0 then
                        -- Alternate Args Observed: 24, 23, 1756, -1397785, -821297285, 3, 4095
                        return mission:progressEvent(3, 24, 5, 0, 120, 0, 0, 0, 0)
                    end
                end,
            },

            onZoneIn = function(player, prevZone)
                local missionStatus = player:getMissionStatus(mission.areaId)

                if missionStatus == 2 then
                    return 4
                elseif missionStatus == 3 then
                    return 20
                elseif missionStatus == 4 then
                    return 21
                end
            end,

            onEventUpdate =
            {
                [4] = function(player, csid, option, npc)
                    if option == 1 then
                        -- Alternate Args Observed: 2, 0, 2963

                        player:updateEvent(player:getCampaignAllegiance(), 0, 1756, 0, 0, 0, 0, 0)
                    end
                end,
            },

            onEventFinish =
            {
                [3] = function(player, csid, option, npc)
                    player:setMissionStatus(mission.areaId, 1)
                end,

                [4] = function(player, csid, option, npc)
                    player:setMissionStatus(mission.areaId, 3)
                    player:setPos(399.999, 8.3, -269.999, 159, xi.zone.BATALLIA_DOWNS_S)
                end,

                [20] = function(player, csid, option, npc)
                    player:setMissionStatus(mission.areaId, 4)
                    player:setPos(399.999, 8.3, -269.999, 159, xi.zone.BATALLIA_DOWNS_S)
                end,

                -- Retail completes the mission before the last cutscene, and gives the flag after it.
                [21] = function(player, csid, option, npc)
                    mission:complete(player)
                    mission:setVar(player, 'Epilogue', 1)
                    player:setPos(399.999, 8.3, -269.999, 159, xi.zone.BATALLIA_DOWNS_S)
                end,
            },
        },

        [xi.zone.EVERBLOOM_HOLLOW] =
        {
            onEventFinish =
            {
                [10000] = function(player, csid, option, npc)
                    local instance = player:getInstance()

                    if
                        instance and
                        instance:completed() and
                        player:getMissionStatus(mission.areaId) == 1
                    then
                        player:setMissionStatus(mission.areaId, 2)
                    end
                end,
            },
        },
    },

    {
        check = function(player, currentMission, missionStatus, vars)
            return player:hasCompletedMission(mission.areaId, mission.missionId)
        end,

        [xi.zone.BATALLIA_DOWNS_S] =
        {
            onZoneIn = function(player, prevZone)
                if mission:getVar(player, 'Epilogue') == 1 then
                    return 22
                end
            end,

            ['_qm5'] =
            {
                onTrigger = function(player, npc)
                    if mission:getVar(player, 'Unclaimed') == 1 then
                        return mission:progressEvent(5, 84)
                    end
                end,
            },

            onEventFinish =
            {
                [5] = function(player, csid, option, npc)
                    if
                        option == 1 and
                        npcUtil.giveItem(player, xi.item.JEUNOAN_FLAG)
                    then
                        mission:setVar(player, 'Unclaimed', 0)
                    end
                end,

                [22] = function(player, csid, option, npc)
                    mission:setVar(player, 'Epilogue', 0)

                    if not npcUtil.giveItem(player, xi.item.JEUNOAN_FLAG) then
                        mission:setVar(player, 'Unclaimed', 1)
                    end
                end,
            },
        },
    },
}

return mission
