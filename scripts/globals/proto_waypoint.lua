-----------------------------------
-- Proto-Waypoints and Geomagnetic Founts (Anastase's research, Seekers of Adoulin)
-- https://www.bg-wiki.com/ffxi/Proto-Waypoint
--
-- Researchers from the West records the Proto-Waypoints in Selbina, Mhaura, Rabao and Norg.
-- Middle Lands Investigation and Further Founts record 21 Geomagnetic Founts. Each recorded
-- spot unlocks a warp destination. The records are bitmasks in char vars, one bit per spot, in
-- the order the client lists the spots (for example [Selbina/Mhaura/Rabao/Norg]), so the bit is
-- also the index sent with the "attuned" and "you may now travel" messages.
-----------------------------------
require('scripts/globals/quests')
-----------------------------------
xi = xi or {}
xi.protoWaypoint = xi.protoWaypoint or {}

xi.protoWaypoint.category =
{
    TOWN    = 1,
    MIDDLE  = 2,
    FURTHER = 3,
}

local category = xi.protoWaypoint.category

xi.protoWaypoint.recordVar =
{
    [category.TOWN   ] = '[ProtoWaypoint]Towns',
    [category.MIDDLE ] = '[ProtoWaypoint]MiddleLands',
    [category.FURTHER] = '[ProtoWaypoint]FurtherFounts',
}

xi.protoWaypoint.recordCount =
{
    [category.TOWN   ] = 4,
    [category.MIDDLE ] = 11,
    [category.FURTHER] = 10,
}

-- The quest that pays a fount's experience while it is active.
local fountQuest =
{
    [category.MIDDLE ] = xi.quest.id.jeuno.MIDDLE_LANDS_INVESTIGATION,
    [category.FURTHER] = xi.quest.id.jeuno.FURTHER_FOUNTS,
}

-- Recordable spots by zone. exp: experience for recording the fount while its quest is active (BG-Wiki).
xi.protoWaypoint.spot =
{
    [xi.zone.SELBINA              ] = { category = category.TOWN,    index = 0 },
    [xi.zone.MHAURA               ] = { category = category.TOWN,    index = 1 },
    [xi.zone.RABAO                ] = { category = category.TOWN,    index = 2 },
    [xi.zone.NORG                 ] = { category = category.TOWN,    index = 3 },

    [xi.zone.WEST_RONFAURE        ] = { category = category.MIDDLE,  index = 0,  exp = 900  },
    [xi.zone.NORTH_GUSTABERG      ] = { category = category.MIDDLE,  index = 1,  exp = 750  },
    [xi.zone.WEST_SARUTABARUTA    ] = { category = category.MIDDLE,  index = 2,  exp = 320  },
    [xi.zone.LA_THEINE_PLATEAU    ] = { category = category.MIDDLE,  index = 3,  exp = 600  },
    [xi.zone.KONSCHTAT_HIGHLANDS  ] = { category = category.MIDDLE,  index = 4,  exp = 500  },
    [xi.zone.TAHRONGI_CANYON      ] = { category = category.MIDDLE,  index = 5,  exp = 500  },
    [xi.zone.JUGNER_FOREST        ] = { category = category.MIDDLE,  index = 6,  exp = 750  },
    [xi.zone.PASHHOW_MARSHLANDS   ] = { category = category.MIDDLE,  index = 7,  exp = 500  },
    [xi.zone.MERIPHATAUD_MOUNTAINS] = { category = category.MIDDLE,  index = 8,  exp = 500  },
    [xi.zone.ATTOHWA_CHASM        ] = { category = category.MIDDLE,  index = 9,  exp = 900  },
    [xi.zone.ULEGUERAND_RANGE     ] = { category = category.MIDDLE,  index = 10, exp = 2000 },

    [xi.zone.DAVOI                ] = { category = category.FURTHER, index = 0,  exp = 600  },
    [xi.zone.BEADEAUX             ] = { category = category.FURTHER, index = 1,  exp = 600  },
    [xi.zone.CASTLE_OZTROJA       ] = { category = category.FURTHER, index = 2,  exp = 600  },
    [xi.zone.QUICKSAND_CAVES      ] = { category = category.FURTHER, index = 3,  exp = 750  },
    [xi.zone.SEA_SERPENT_GROTTO   ] = { category = category.FURTHER, index = 4,  exp = 750  },
    [xi.zone.TEMPLE_OF_UGGALEPIH  ] = { category = category.FURTHER, index = 5,  exp = 750  },
    [xi.zone.THE_BOYAHDA_TREE     ] = { category = category.FURTHER, index = 6,  exp = 900  },
    [xi.zone.OLDTON_MOVALPOLOS    ] = { category = category.FURTHER, index = 7,  exp = 750  },
    [xi.zone.RIVERNE_SITE_B01     ] = { category = category.FURTHER, index = 8,  exp = 900  },
    [xi.zone.CASTLE_ZVAHL_KEEP    ] = { category = category.FURTHER, index = 9,  exp = 900  },
}

---@param player CBaseEntity
---@param recordCategory integer
---@return boolean
xi.protoWaypoint.allRecorded = function(player, recordCategory)
    return utils.mask.isFull(player:getCharVar(xi.protoWaypoint.recordVar[recordCategory]), xi.protoWaypoint.recordCount[recordCategory])
end

-----------------------------------
-- Geomagnetic Founts
-----------------------------------

xi.protoWaypoint.onFountTrigger = function(player, npc)
    local zoneId = player:getZoneID()
    local ID     = zones[zoneId]
    local spot   = xi.protoWaypoint.spot[zoneId]

    if not player:hasKeyItem(xi.keyItem.PROTOTYPE_ATTUNER) then
        player:messageSpecial(ID.text.FOUNT_PALPABLE_FORCE)
        return
    end

    local recordVar = xi.protoWaypoint.recordVar[spot.category]
    local records   = player:getCharVar(recordVar)

    if utils.mask.getBit(records, spot.index) then
        player:messageSpecial(ID.text.FOUNT_ALREADY_RECORDED)
        return
    end

    player:setCharVar(recordVar, utils.mask.setBit(records, spot.index, true))
    player:messageSpecial(ID.text.FOUNT_ATTUNED, spot.index, xi.keyItem.PROTOTYPE_ATTUNER)
    player:messageSpecial(ID.text.MAY_NOW_TRAVEL, spot.index)

    -- Retail gives the fount's experience right after the messages above while its quest is active.
    if player:getQuestStatus(xi.questLog.JEUNO, fountQuest[spot.category]) == xi.questStatus.QUEST_ACCEPTED then
        player:addExp(spot.exp * xi.settings.main.EXP_RATE)
    end
end

-----------------------------------
-- Proto-Waypoint warp menu
--
-- The menu event is the same in all five towns. Its parameters, from the client's event code
-- and the retail capture below:
--   0: bitmask of the destinations shown, bit (option - firstDestination) per destination
--   2: the current zone, whose own entry the menu hides
--   3: the player's kinetic units
--   4: simpleModeParam skips the "Warp to your destination?" question
-- The event sends the chosen destination's option to onEventUpdate. Answering with 0 plays the
-- warp, anything else cancels it. It finishes with 2 (turn simple mode on), 3 (turn it off) or
-- the destination.
-----------------------------------

local menuEvent =
{
    [xi.zone.RULUDE_GARDENS] = 10209,
    [xi.zone.SELBINA       ] = 10012,
    [xi.zone.MHAURA        ] = 345,
    [xi.zone.RABAO         ] = 141,
    [xi.zone.NORG          ] = 266,
}

local firstDestination = 4
local simpleModeParam  = 30
local simpleModeOn     = 2
local simpleModeOff    = 3
local simpleModeVar    = '[ProtoWaypoint]SimpleMode'
local paidVar          = 'ProtoWaypointPaid'

-- Menu option -> destination: cost in kinetic units, then x, y, z, rotation and zone. The landing
-- spots are retail's zone-in positions from Mogsafe capture 0uRPBDBQLBQC, each one checked again
-- on retail in game. Mhaura is not in the capture and comes from that check alone.
local destination =
{
    [ 4] = { cost =  30, pos = {  -35.000,    0.000,  -41.000, 143, xi.zone.RULUDE_GARDENS        } },
    [ 5] = { cost =  30, pos = {  -30.644,   -0.970,  -27.942,  80, xi.zone.SELBINA               } },
    [ 6] = { cost =  30, pos = {   42.831,  -16.000,   82.823, 181, xi.zone.MHAURA                } },
    [ 7] = { cost =  30, pos = {   15.449,    8.000,    5.143, 189, xi.zone.RABAO                 } },
    [ 8] = { cost =  30, pos = {  -74.947,   -1.202,   41.352, 143, xi.zone.NORG                  } },

    [ 9] = { cost = 100, pos = { -701.035,  -38.951,   20.081, 254, xi.zone.WEST_RONFAURE         } },
    [10] = { cost = 100, pos = { -668.626,   99.567,  327.762, 191, xi.zone.NORTH_GUSTABERG       } },
    [11] = { cost = 100, pos = { -245.520,  -20.641,  660.013,   0, xi.zone.WEST_SARUTABARUTA     } },
    [12] = { cost = 100, pos = {   55.610,   37.702, -334.804, 112, xi.zone.LA_THEINE_PLATEAU     } },
    [13] = { cost = 100, pos = {  581.157,   16.620,  464.692, 148, xi.zone.KONSCHTAT_HIGHLANDS   } },
    [14] = { cost = 100, pos = {  131.085,  -17.306, -171.515, 191, xi.zone.TAHRONGI_CANYON       } },
    [15] = { cost = 100, pos = { -212.686,   -0.985,  450.118, 241, xi.zone.JUGNER_FOREST         } },
    [16] = { cost = 100, pos = {  221.570,   25.055,  143.086,   0, xi.zone.PASHHOW_MARSHLANDS    } },
    [17] = { cost = 100, pos = {   36.891,  -16.786,   86.745, 100, xi.zone.MERIPHATAUD_MOUNTAINS } },
    [18] = { cost = 100, pos = {  287.551,  -20.172,   38.239,  37, xi.zone.ATTOHWA_CHASM         } },
    [19] = { cost = 100, pos = {   68.014, -196.341,  179.498, 253, xi.zone.ULEGUERAND_RANGE      } },

    [20] = { cost = 300, pos = {  100.850,   -6.300, -102.555, 104, xi.zone.DAVOI                 } },
    [21] = { cost = 300, pos = {  -99.936,   24.200,   95.655, 191, xi.zone.BEADEAUX              } },
    [22] = { cost = 300, pos = { -146.255,   -1.627,  -20.148,   0, xi.zone.CASTLE_OZTROJA        } },
    [23] = { cost = 300, pos = { -893.200,   -0.749, -392.300,   0, xi.zone.QUICKSAND_CAVES       } },
    [24] = { cost = 300, pos = {  -59.950,   19.555,   89.068, 153, xi.zone.SEA_SERPENT_GROTTO    } },
    [25] = { cost = 300, pos = { -100.000,    0.000,  -20.000,   0, xi.zone.TEMPLE_OF_UGGALEPIH   } },
    [26] = { cost = 300, pos = {   24.343,   -6.535,  129.846,  70, xi.zone.THE_BOYAHDA_TREE      } },
    [27] = { cost = 300, pos = {  170.064,    7.980,  -78.138, 194, xi.zone.OLDTON_MOVALPOLOS     } },
    [28] = { cost = 300, pos = { -799.014,  -41.889,  170.941,  97, xi.zone.RIVERNE_SITE_B01      } },
    [29] = { cost = 300, pos = {  -61.232,  -29.554,  -20.000, 255, xi.zone.CASTLE_ZVAHL_KEEP     } },
}

-- Ru'Lude Gardens is always open. Every other destination needs its spot recorded.
local function isUnlocked(player, option)
    local spot = xi.protoWaypoint.spot[destination[option].pos[5]]

    return spot == nil or utils.mask.getBit(player:getCharVar(xi.protoWaypoint.recordVar[spot.category]), spot.index)
end

xi.protoWaypoint.onTrade = function(player, npc, trade)
    xi.waypoint.onTrade(player, npc, trade)
end

xi.protoWaypoint.onTrigger = function(player, npc)
    local zoneId = player:getZoneID()

    -- On retail the menu opens as soon as Researchers from the West is accepted, with only the
    -- spots recorded so far (Ru'Lude Gardens at first).
    if player:getQuestStatus(xi.questLog.JEUNO, xi.quest.id.jeuno.RESEARCHERS_FROM_THE_WEST) == xi.questStatus.QUEST_AVAILABLE then
        player:messageSpecial(zones[zoneId].text.WAYPOINT_EXAMINE)
        return
    end

    local shown = 0
    for option in pairs(destination) do
        if isUnlocked(player, option) then
            shown = utils.mask.setBit(shown, option - firstDestination, true)
        end
    end

    local simpleMode = player:getCharVar(simpleModeVar) == 1 and simpleModeParam or 0

    player:setLocalVar(paidVar, 0)
    player:startEvent(menuEvent[zoneId], shown, 0, zoneId, player:getCurrency('kinetic_unit'), simpleMode)
end

xi.protoWaypoint.onEventUpdate = function(player, csid, option, npc)
    local dest = destination[option]

    if
        dest == nil or
        not isUnlocked(player, option)
    then
        player:updateEvent(1)
        return
    end

    if player:getCurrency('kinetic_unit') < dest.cost then
        player:messageSpecial(zones[player:getZoneID()].text.INSUFFICIENT_UNITS)
        player:updateEvent(1)
        return
    end

    player:delCurrency('kinetic_unit', dest.cost)
    player:setLocalVar(paidVar, option)
    player:messageSpecial(zones[player:getZoneID()].text.EXPENDED_KINETIC_UNITS, dest.cost)
    player:updateEvent(0)
end

xi.protoWaypoint.onEventFinish = function(player, csid, option, npc)
    if option == simpleModeOn then
        player:setCharVar(simpleModeVar, 1)
        return
    end

    if option == simpleModeOff then
        player:setCharVar(simpleModeVar, 0)
        return
    end

    -- Only warp to the destination paid for in onEventUpdate.
    local dest = destination[player:getLocalVar(paidVar)]
    player:setLocalVar(paidVar, 0)

    if dest then
        player:setPos(unpack(dest.pos))
    end
end
