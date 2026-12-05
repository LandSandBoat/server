-----------------------------------
-- Per-zone data for the Conflict (Ballista) system.
-- Event ids and message offsets are read from the client DAT. The Herald's post and each rook's
-- first spot are their npcs.yaml spawns. Each text table is filled from the zone's BALLISTA_OFFSET,
-- and stays empty in a zone whose IDs.lua has none, so a lookup there returns nil.
-----------------------------------
require('scripts/globals/conflict/constants')
-----------------------------------
xi = xi or {}
xi.conflict = xi.conflict or {}

-- Offsets from BALLISTA_OFFSET.
local textOffsets =
{
    -- Pre-game
    BALLISTA_ANNOUNCEMENT        = 0,
    TAKE_PART                    = 1,
    NEXT_MATCH_INFO              = 5,
    NEXT_MATCH_ENTRY             = 6,
    NEXT_MATCH_START             = 7,
    MINIMUM_NOT_MET              = 8,
    GLOBAL_MATCH_DRAW            = 9,
    GLOBAL_MATCH_WIN             = 10,
    NOW_ACCEPTING_OFFSET         = 11,
    ENTRY_INFLUX_OFFSET          = 14,
    NOW_ACCEPTING_TEMP           = 17,
    MAX_ENTRIES_OFFSET           = 18,
    NOW_ACCEPTING_GUEST_OFFSET   = 21,

    NO_LONGER_MEMBER             = 72,
    DISCHARGED                   = 73,
    ENTRY_CANCELLATION           = 74,
    DISCHARGE_DENIED             = 75,
    SECONDS_UNTIL_START          = 96,

    -- Line-up speech
    LINE_UP                      = 97,
    I_WILL_BE_SERVING            = 98,
    LEVEL_RESTRICTION            = 99,
    ALL_LINKSHELLS_UNEQUIPPED    = 100,
    TODAYS_MATCH_WILL_PIT        = 101,
    IF_IS_VICTORIOUS             = 102,
    RULES_OF_BALLISTA            = 105,
    DO_NOT_FORGET                = 106,
    OATH_OF_FAIR_PLAY            = 107,
    READ_NATION_OATH             = 108,
    REMEMBER_BALLISTA_EXERCISE   = 109,
    MAY_THE_BEST_SIDE_WIN        = 110,
    PLAYER_INVISIBLE_SNEAK       = 111,
    WE_HAVE_GATHERED             = 112,

    LET_THE_GAMES_BEGIN          = 113,
    MATCH_CANCELLED              = 114,
    MATCH_ENDS_AT                = 117,
    MATCH_X_BEGINS_AT            = 118,
    MATCH_X_ENDS_AT              = 119,

    -- Game
    END_MATCH_DRAW_HS            = 120,
    END_MATCH_DRAW_DOMINANT      = 121,
    IS_VICTORIOUS_OFFSET         = 125,
    FINAL_SCORE_WIN              = 130,
    FINAL_SCORE_WIN_DIO          = 131,
    FINAL_SCORE_LOSE             = 132,
    FINAL_SCORE_LOSE_DIO         = 133,
    FINAL_SCORE_DRAW             = 134,
    USE_QUARRY_FOR_PETRA         = 137,
    GET_GATE_BREACH              = 138,
    THROW_PETRAS_INTO_ROOK       = 139,
    ROOKS_MOVE_IN                = 140,
    ROOKS_MOVED                  = 141,
    SCORE_PETRA                  = 142,
    SCORE_PETRA_DIO              = 143,
    SCORE_PETRA_DIO_2            = 144,
    HIGHSCORER                   = 145,
    HIGHSCORER_DIO               = 146,
    CURRENT_SCORES_DIO           = 147,
    SCORE_PETRA_HANDICAP         = 148,
    DISENGAGING_GATE_BREACH      = 149,
    GATE_BREACH_WILL_LAST        = 150,
    DISENGAGE_GATE_BREACH_IN_X   = 151,
    MUST_WAIT_SCORE              = 152,
    CANNOT_THROW_PETRA           = 153,
    CANNOT_CARRY_PETRA           = 154,
    POSSESS_NO_PETRA             = 155,
    OBTAIN_PETRA                 = 156,
    FIND_AND_USE                 = 157,
    FIND_NOTHING                 = 158,
    CANNOT_QUARRY                = 159,
    ROOK_OPEN                    = 160,
    ROOK_CLOSE                   = 161,
    NEED_GATE_BREACH             = 162,
    ROOK_DESCRIPTION             = 163,
    UNABLE_TO_COMPLETE_THROW     = 164,
    TIME_HAS_EXPIRED             = 166,

    MEMBERS_LINE_UP              = 167,
    SALUTE                       = 168,
    VICTORY_CRY                  = 170,
    PONDER_DEFEAT                = 171,
    NO_VICTOR                    = 172,
    REFLECT_STRATEGY             = 173,
    BRING_US_TOGETHER            = 174,
    DISMISSED                    = 175,

    PARTING_GIFT_CANCELLED       = 176,
    PARTING_GIFT_DRAW            = 177,
    PARTING_GIFT_WIN             = 178,

    ENTRY_PERIOD_ENDS_SOON       = 183,
    YOUR_NATION_REWARD           = 186,
    CANCELLATION_REFUND          = 188,
    DRAW_REWARD                  = 190,
    TODAYS_HIGHSCORER            = 199,
    LET_GAME_X_BEGIN             = 205,
    END_MATCH_SCORE_1P           = 206,
    END_MATCH_SCORE_1P_DIO       = 207,
    END_MATCH_SCORE_2P           = 208,
    END_MATCH_SCORE_2P_DIO       = 209,
    END_MATCH_SCORE_0P           = 210,
    MATCH_TOTAL                  = 211,
    MATCH_TOTAL_DIO              = 212,
    FINAL_MATCH_TOTAL            = 213,
    GAIN_INVISIBLE               = 236,
    GAIN_SNEAK                   = 237,
    CANT_CARRY_MORE_TEMP_ITEMS   = 243,
    CAN_ONLY_CARRY_ONE_TEMP_ITEM = 244,
    THROW_AWAY_PETRA             = 246,
    OBTAIN_TEMP_ITEM             = 249,
    THROW_AWAY_ITEM              = 250,
    REPLACE_ITEM                 = 251,
    FIND_BUT_THROW               = 252,

    PRESENTED_WITH_TEMP_ITEMS    = 254,
    A_NEW_PARTICIPANT            = 258,
}

-- Diorama's block counts down in Earth time and adds three walkover lines, so from 117 its
-- offsets run three past the scheduled zones'.
local dioramaTextOffsets = {}
for name, offset in pairs(textOffsets) do
    dioramaTextOffsets[name] = offset < 117 and offset or offset + 3
end

dioramaTextOffsets.MATCH_ENDS_AT             = nil
dioramaTextOffsets.MATCH_X_BEGINS_AT         = nil
dioramaTextOffsets.MATCH_X_ENDS_AT           = nil
dioramaTextOffsets.MATCH_ENDS_IN             = 117
dioramaTextOffsets.MATCH_ENDS_IN_SECONDS     = 118
dioramaTextOffsets.MATCH_X_BEGINS_IN         = 119
dioramaTextOffsets.MATCH_X_BEGINS_IN_SECONDS = 120
dioramaTextOffsets.MATCH_X_ENDS_IN           = 121
dioramaTextOffsets.MATCH_X_ENDS_IN_SECONDS   = 122
dioramaTextOffsets.NO_MEMBERS_OFFSET         = 125 -- Griffons, then Wyverns, have nobody.
dioramaTextOffsets.NO_MEMBERS_EITHER_SIDE    = 127
dioramaTextOffsets.IS_VICTORIOUS_DIO         = 131 -- Wyverns, then Griffons.

-- Each nation's Pursuivant, by the nation index the scripts use.
local pursuivantNames =
{
    [xi.nation.SANDORIA] = 'San_dOrian_Pursuivant',
    [xi.nation.BASTOK  ] = 'Bastokan_Pursuivant',
    [xi.nation.WINDURST] = 'Windurstian_Pursuivant',
}

local nationByPursuivantName = {}
for nation, name in pairs(pursuivantNames) do
    nationByPursuivantName[name] = nation
end

-- camps, pursuivants.pos and rookAlternates are per team or per rook, in that order.
-- rookAlternates holds the spots a rook moves to besides its spawn.
local zoneInfos =
{
    [xi.zone.JUGNER_FOREST] =
    {
        events =
        {
            ROOK_THROW       = 21,
            HERALD           = 22,
            PURSUIVANT       = 23,
            LINE_UP          = 24,
            KEEP_TEMP_ITEM   = 25,
            KEEP_FIRST_PETRA = 28,
        },
        text  = {},
        -- TODO: Capture needed
        camps =
        {
            {   74.783,   -0.685, -149.189 },
            {   86.707,    0.527,  143.952 },
        },
        pursuivants =
        {
            -- TODO: Capture needed
            pos =
            {
                {   74.883,   -0.250, -153.554, 184 },
                {   84.071,    0.555,  146.283, 254 },
            },
        },
        -- TODO: Capture needed. Retail has only shown the first rook moving, to its third spot here.
        rookAlternates =
        {
            {
                {   85.240,   -0.438,  -80.676, 192 },
                {  134.478,    0.180,   42.012,  96 },
                {  152.689,   -0.104,    6.770, 128 },
                {  149.503,   -1.000,  -42.807, 192 },
                {  120.310,   -0.425, -114.185, 192 },
            },
            {
                {  -88.046,   -0.940,   72.148,   0 },
                {   41.459,   -0.131,   53.602,  64 },
                {  -45.412,   -0.732,   72.284,   0 },
                {  -35.989,   -0.568,  127.975,  64 },
                {  -15.477,    0.248,   36.693, 192 },
            },
        },
    },

    [xi.zone.MERIPHATAUD_MOUNTAINS] =
    {
        events =
        {
            ROOK_THROW       = 36,
            HERALD           = 37,
            PURSUIVANT       = 38,
            LINE_UP          = 39,
            KEEP_TEMP_ITEM   = 40,
            KEEP_FIRST_PETRA = 43,
        },
        text  = {},
        -- TODO: Capture needed
        camps =
        {
            -- North
            {   97.159,  -15.789,  329.944 },
            -- South
            { -305.091,    7.118,  -57.820 },
        },
        pursuivants =
        {
            -- TODO: Capture needed
            pos =
            {
                {   94.924,  -15.708,  322.449, 209 },
                { -301.189,    6.967,  -60.096, 157 },
            },
        },
        -- TODO: Capture needed
        rookAlternates =
        {
            {
                { -180.720,  -15.877,  127.210, 110 },
                {  -83.010,  -15.270,  175.370, 105 },
                { -158.900,    8.000,   39.370, 239 },
                { -244.640,    4.630,   57.790, 131 },
                {  -38.700,   -9.230,  129.620, 167 },
            },
            {
                {  -83.621,    0.940,   18.827, 149 },
                {   39.817,   -7.999,  116.800, 153 },
                {  -98.124,    3.062,   91.283, 214 },
                { -151.541,    7.615,  -11.380, 174 },
            },
        },
    },

    [xi.zone.PASHHOW_MARSHLANDS] =
    {
        events =
        {
            ROOK_THROW       = 17,
            HERALD           = 18,
            PURSUIVANT       = 19,
            LINE_UP          = 20,
            KEEP_TEMP_ITEM   = 23,
            KEEP_FIRST_PETRA = 26,
        },
        text  = {},
        -- TODO: Capture needed
        camps =
        {
            -- North
            {  103.760,   25.000,  402.110 },
            -- South
            {  266.888,   25.200,  -48.260 },
        },
        pursuivants =
        {
            -- TODO: Capture needed
            pos =
            {
                {  104.622,   24.999,  406.586,  69 },
                {  270.282,   24.208,  -54.678, 184 },
            },
        },
        -- TODO: Capture needed
        rookAlternates =
        {
            {
                {  187.257,   24.835,  114.832, 119 },
                {  208.230,   24.338,   51.774, 127 },
                {  140.041,   25.189,  159.466,  67 },
                {   87.994,   24.999,  282.090, 123 },
                {  218.889,   24.000,  193.066,   0 },
            },
            {
                {  105.248,   24.999,  100.926, 113 },
                {   23.655,   24.999,  286.098,  62 },
                {   44.866,   24.999,  163.547, 201 },
                {   11.898,   24.999,   59.330, 242 },
                {  147.801,   24.648,   31.942, 249 },
            },
        },
    },
    [xi.zone.DIORAMA_ABDHALJS_GHELSBA] =
    {
        -- The MC calls on him between matches.
        keepsHerald = true,
        textOffsets = dioramaTextOffsets,
        events      =
        {
            ROOK_THROW       = 0,
            HERALD           = 7,
            LINE_UP          = 3,
            KEEP_TEMP_ITEM   = 4,
            KEEP_FIRST_PETRA = 5,
        },
        text  = {},
        -- TODO: The MC places each camp at one of eight spots, whose heights aren't known. Until then
        -- the camps are by the north and south Pursuivants.
        camps =
        {
            { -127.200, -20.530, 337.000 },
            { -155.861, -10.000,  70.000 },
        },
        -- TODO: Capture needed. Only Rook B has been seen moving.
        rookAlternates =
        {
            {},
            {
                { -127.896, -10.060, 245.216,   0 },
                { -137.329,  -0.092, 212.577,   0 },
            },
            {},
            {},
        },
    },
}

xi.conflict.zoneInfo = xi.conflict.zoneInfo or {}

xi.conflict.getZoneInfo = function(zoneId)
    local zoneInfo = xi.conflict.zoneInfo[zoneId]
    if not zoneInfo then
        zoneInfo = zoneInfos[zoneId]
        if not zoneInfo then
            return nil
        end

        local zoneIDs = zones[zoneId]
        if
            zoneIDs and
            zoneIDs.text and
            zoneIDs.text.BALLISTA_OFFSET
        then
            for name, offset in pairs(zoneInfo.textOffsets or textOffsets) do
                zoneInfo.text[name] = zoneIDs.text.BALLISTA_OFFSET + offset
            end
        end

        xi.conflict.zoneInfo[zoneId] = zoneInfo
    end

    if zoneInfo.herald and zoneInfo.rooks then
        return zoneInfo
    end

    -- The Herald's post and the rooks' first spots are read off the entities before anything moves
    -- them, since every script that does reads this table first. Retried until the zone is loaded.
    local zone = GetZone(zoneId)

    local herald = xi.conflict.getHeraldEntity(zone)
    if herald and not zoneInfo.herald then
        zoneInfo.herald = { pos = herald:getPos() }
    end

    local rooks = xi.conflict.getRookEntities(zone)
    if #rooks > 0 and not zoneInfo.rooks then
        zoneInfo.rooks = {}
        for i, rook in ipairs(rooks) do
            local spawn = rook:getPos()
            local pos   = { { spawn.x, spawn.y, spawn.z, spawn.rot } }
            for _, alternate in ipairs(zoneInfo.rookAlternates[i] or {}) do
                table.insert(pos, alternate)
            end

            zoneInfo.rooks[i] = { pos = pos }
        end
    end

    return zoneInfo
end

-- The Ballista NPCs are found by name, since npc_list order is no contract. The announcer has no
-- name, so its id is in the zone's IDs.lua. The rooks share a name and come back in spawn order,
-- so the index is the rook's identity.
xi.conflict.getRookEntities = function(zone)
    if not zone then
        return {}
    end

    return zone:queryEntitiesByName('Rook')
end

xi.conflict.getHeraldEntity = function(zone)
    if not zone then
        return nil
    end

    return zone:queryEntitiesByName('Herald')[1]
end

-- The unnamed NPC listed just before the Herald in Jugner, Pashhow and Meriphataud. Observed on
-- retail: it calls the match start, time up, the victor and a cancelled match. In the Diorama that
-- id is the Pursuivant, so the Diorama has no announcer.
xi.conflict.getAnnouncerEntity = function(zone)
    if not zone then
        return nil
    end

    local announcerId = zones[zone:getID()].npc.BALLISTA_ANNOUNCER
    if not announcerId then
        return nil
    end

    return GetNPCByID(announcerId)
end

-- The Pursuivant for one nation: 0 San d'Oria, 1 Bastok, 2 Windurst.
xi.conflict.getPursuivantEntity = function(zone, nationIndex)
    local zoneInfo = xi.conflict.getZoneInfo(zone:getID())
    if not zoneInfo then
        return nil
    end

    local name = pursuivantNames[nationIndex]
    if not name then
        return nil
    end

    return zone:queryEntitiesByName(name)[1]
end

-- Which of the three Pursuivants this is, counted the way the scripts count nations.
xi.conflict.getPursuivantIndex = function(npc)
    return nationByPursuivantName[npc:getName()] or xi.nation.SANDORIA
end
