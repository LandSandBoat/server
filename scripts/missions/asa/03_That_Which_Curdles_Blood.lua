-----------------------------------
-- A Shantotto Ascension
-- A Shantotto Ascension M3
-----------------------------------
-- !addmission 11 2
-- Kuroido-Moido : !pos -113.78 -3.25 105.40 240
-- Faulpie       : !pos -178.88 -1 9.89 230
-- Abd-al-Raziq  : !pos 126.7 2.0 -0.23 234
-- Trodden Snow  : !pos -19.7 -17.3 104.4 126
-----------------------------------
local qufimID = zones[xi.zone.QUFIM_ISLAND]
-----------------------------------

local mission = Mission:new(xi.mission.log_id.ASA, xi.mission.id.asa.THAT_WHICH_CURDLES_BLOOD)

mission.reward =
{
    keyItem =
    {
        xi.keyItem.DOMINAS_SCARLET_SEAL,
        xi.keyItem.DOMINAS_CERULEAN_SEAL,
        xi.keyItem.DOMINAS_EMERALD_SEAL,
        xi.keyItem.DOMINAS_AMBER_SEAL,
        xi.keyItem.DOMINAS_VIOLET_SEAL,
        xi.keyItem.DOMINAS_AZURE_SEAL
    },
    nextMission = { xi.mission.log_id.ASA, xi.mission.id.asa.SUGAR_COATED_DIRECTIVE },
}

mission.sections =
{
    {
        check = function(player, currentMission, missionStatus, vars)
            return currentMission == mission.missionId
        end,

        [xi.zone.PORT_WINDURST] =
        {
            ['Kuroido-Moido'] =
            {
                onTrigger = function(player, npc)
                    local potionInfo =
                    {
                        { xi.item.ENFEEBLEMENT_KIT_OF_POISON,    xi.item.FLASK_OF_POISON_POTION    },
                        { xi.item.ENFEEBLEMENT_KIT_OF_BLINDNESS, xi.item.FLASK_OF_BLINDING_POTION  },
                        { xi.item.ENFEEBLEMENT_KIT_OF_SLEEP,     xi.item.FLASK_OF_SLEEPING_POTION  },
                        { xi.item.ENFEEBLEMENT_KIT_OF_SILENCE,   xi.item.FLASK_OF_SILENCING_POTION }
                    }

                    local kit = mission:getVar(player, 'Option')

                    for _, potionData in ipairs(potionInfo) do
                        if kit == potionData[1] then
                            return mission:progressEvent(858, kit, xi.item.SHEET_OF_BAST_PARCHMENT, 0, xi.item.INFERIOR_COCOON, potionData[2], xi.item.EARTH_CRYSTAL)
                        end
                    end
                end,
            },
        },

        [xi.zone.SOUTHERN_SAN_DORIA] =
        {
            ['Faulpie'] =
            {
                onTrigger = function(player, npc)
                    local kit = mission:getVar(player, 'Option')

                    return mission:progressEvent(944, kit, xi.item.SHEET_OF_FINE_PARCHMENT, xi.item.SHEET_OF_PARCHMENT, xi.item.SHEET_OF_PARCHMENT, xi.item.PUMICE_STONE, xi.item.DARK_CRYSTAL)
                end,
            },
        },

        [xi.zone.BASTOK_MINES] =
        {
            ['Abd-al-Raziq'] =
            {
                onTrigger = function(player, npc)
                    local kit = mission:getVar(player, 'Option')

                    return mission:progressEvent(590, kit, xi.item.JAR_OF_ENCHANTED_INK, xi.item.JAR_OF_BLACK_INK, xi.item.DARK_CRYSTAL, xi.item.VIAL_OF_MAGICKED_BLOOD, xi.item.DARK_CRYSTAL)
                end,
            },
        },

        [xi.zone.QUFIM_ISLAND] =
        {
            ['Trodden_Snow'] =
            {
                onTrade = function(player, npc, trade)
                    local asaKit = mission:getVar(player, 'Option')
                    if npcUtil.tradeMatches(trade, { { asaKit, 1 } }) then
                        return mission:progressEvent(44, asaKit - xi.item.ENFEEBLEMENT_KIT_OF_POISON)
                    end
                end,

                onTrigger = mission:messageText(qufimID.text.ASA_SNOW),
            },

            onEventFinish =
            {
                [44] = function(player, csid, option, npc)
                    if mission:complete(player) then
                        player:tradeComplete()
                    end
                end,
            },
        },
    },
}

return mission
