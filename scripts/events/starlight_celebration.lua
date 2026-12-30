-----------------------------------
-- Starlight Celebration
-- Source: https://www.playonline.com/pcd/topics/ff11/detail/2679/detail.html
-- Source: https://www.playonline.com/pcd/topics/ff11us/detail/2681/detail.html
-----------------------------------
xi = xi or {}
xi.events = xi.events or {}
xi.events.starlightCelebration = xi.events.starlightCelebration or {}
xi.events.starlightCelebration.data = xi.events.starlightCelebration.data or {}
xi.events.starlightCelebration.entities = xi.events.starlightCelebration.entities or {}
xi.events.starlightCelebration.generatedZones = xi.events.starlightCelebration.generatedZones or {}
xi.events.starlightCelebration.moogles = xi.events.starlightCelebration.moogles or {}
xi.events.starlightCelebration.moogleZones = xi.events.starlightCelebration.moogleZones or {}
xi.events.starlightCelebration.originalMusic = xi.events.starlightCelebration.originalMusic or {}
xi.events.starlightCelebration.nextCheck = xi.events.starlightCelebration.nextCheck or 0

local event = SeasonalEvent:new('StarlightCelebration')

xi.events.starlightCelebration.enabledCheck = function()
    if xi.settings.main.STARLIGHT_YEAR == 0 then
        return JstMonth() == 12
    end

    if xi.settings.main.STARLIGHT_YEAR ~= 2007 then
        return false
    end

    if xi.settings.main.STARLIGHT_YEAR_ROUND == 1 then
        return true
    end

    local day = JstDayOfTheMonth()
    return JstMonth() == 12 and (day > 19 or (day == 19 and JstHour() >= 17))
end

event:setEnableCheck(xi.events.starlightCelebration.enabledCheck)

local musicZones =
{
    xi.zone.UPPER_JEUNO,
    xi.zone.LOWER_JEUNO,
    xi.zone.PORT_JEUNO,
}

local starlightCelebrationMusic = 239

xi.events.starlightCelebration.setMusic = function(musicId, onlyZone)
    for _, zoneId in pairs(musicZones) do
        local zone = GetZone(zoneId)
        if zone and (not onlyZone or zone == onlyZone) then
            local original = xi.events.starlightCelebration.originalMusic[zoneId]
            if musicId and not original then
                original = { zone:getBackgroundMusicDay(), zone:getBackgroundMusicNight() }
                xi.events.starlightCelebration.originalMusic[zoneId] = original
            end

            if original then
                local dayMusic   = musicId or original[1]
                local nightMusic = musicId or original[2]

                -- Set the music of the zone, so that players zoning in will
                -- be sent it immediately
                zone:setBackgroundMusicDay(dayMusic)
                zone:setBackgroundMusicNight(nightMusic)

                -- Set the music for players already in the zone (this is wiped when
                -- they zone out)
                for _, player in pairs(zone:getPlayers()) do
                    player:changeMusic(xi.musicSlot.ZONE_DAY, dayMusic)
                    player:changeMusic(xi.musicSlot.ZONE_NIGHT, nightMusic)
                end

                if not musicId then
                    xi.events.starlightCelebration.originalMusic[zoneId] = nil
                end
            end
        end
    end
end

local verticalOffset = 1.75

xi.events.starlightCelebration.data =
{
    [xi.zone.SOUTHERN_SAN_DORIA] =
    {
        {  0, -277.910, -3.500,  78.470, '0x0000DD0400000000000000000000000000000000', },
        {  0, -268.574, -3.600,  82.015, '0x0000DD0400000000000000000000000000000000', },
        { 33, -259.108, -3.595,  77.425, '0x0000DD0400000000000000000000000000000000', },
        { 23, -279.120, -3.500, 115.110, '0x0000DD0400000000000000000000000000000000', },
        {  0, -268.681, -3.600, 117.314, '0x0000DD0400000000000000000000000000000000', },
        { 99, -199.327, -1.002,  45.192, '0x0000DD0400000000000000000000000000000000', },
        {  0, -166.937, -2.000,  55.714, '0x0000DD0400000000000000000000000000000000', },
        {  0, -150.206, -2.000,  53.012, '0x0000DD0400000000000000000000000000000000', },
        { 64,  -98.100, -2.074,  29.115, '0x0000DD0400000000000000000000000000000000', },
        { 99, -103.950,  2.000, -12.820, '0x0000DD0400000000000000000000000000000000', },
        {  0,  -80.605,  1.994,   7.681, '0x0000DD0400000000000000000000000000000000', },
        { 97,  -73.995,  2.000, -54.240, '0x0000DD0400000000000000000000000000000000', },
        {  0,  -26.506,  2.069, -99.088, '0x0000DD0400000000000000000000000000000000', },
        { 29,   21.210,  2.215, -93.820, '0x0000DD0400000000000000000000000000000000', },
        {  0,  -33.286,  1.988, -30.758, '0x0000DD0400000000000000000000000000000000', },
        {  0,  -24.230,  2.090,  -4.039, '0x0000DD0400000000000000000000000000000000', },
        { 61,  -12.050,  2.090,  -0.419, '0x0000DD0400000000000000000000000000000000', },
        {  0,  -15.542,  2.090,  13.174, '0x0000DD0400000000000000000000000000000000', },
        { 30,   15.009,  2.090,  13.172, '0x0000DD0400000000000000000000000000000000', },
        {  3,   13.030,  2.090,  -1.089, '0x0000DD0400000000000000000000000000000000', },
        { 25,   24.820,  2.090,  -4.169, '0x0000DD0400000000000000000000000000000000', },
        { 42,   34.944,  2.069, -30.738, '0x0000DD0400000000000000000000000000000000', },
        {  0,   77.994,  1.878,   5.711, '0x0000DD0400000000000000000000000000000000', },
        { 64,  103.950,  2.000, -14.320, '0x0000DD0400000000000000000000000000000000', },
        {  0,  103.665,  3.895,  18.656, '0x0000DD0400000000000000000000000000000000', },
        { 29,   94.510,  4.035,  70.780, '0x0000DD0400000000000000000000000000000000', },
        { 29,  127.710,  0.000,  70.280, '0x0000DD0400000000000000000000000000000000', },
        { 40,  152.600, -1.991, 157.099, '0x0000DD0400000000000000000000000000000000', },
        {  0,  173.410, -2.272, 201.179, '0x0000DD0400000000000000000000000000000000', },
    },

    [xi.zone.NORTHERN_SAN_DORIA] =
    {
        { 64,    0.000, -2.500, 29.000, '0x0000DB0400000000000000000000000000000000', },
        { 64,    0.000, -2.500, 40.000, '0x0000DB0400000000000000000000000000000000', },
        { 64,    0.000, -2.500, 51.000, '0x0000DB0400000000000000000000000000000000', },
        {  0, -142.900, -0.199, 79.700, '0x0000DC0400000000000000000000000000000000', },
        {  0, -114.601, -0.199, 73.632, '0x0000DC0400000000000000000000000000000000', },
        {  0, -117.600, -0.199, 56.650, '0x0000DC0400000000000000000000000000000000', },
        {  0,  -86.200, -0.199, 54.200, '0x0000DC0400000000000000000000000000000000', },
        {  0,  -53.000, -0.199, 68.000, '0x0000DC0400000000000000000000000000000000', },
        {  0,  -37.000, -0.199, 53.000, '0x0000DC0400000000000000000000000000000000', },
        {  0,  -34.100, -0.199, 24.000, '0x0000DC0400000000000000000000000000000000', },
        {  0,  -11.800, -0.199,  8.000, '0x0000DC0400000000000000000000000000000000', },
        {  0,  -11.000, -0.199, -8.000, '0x0000DC0400000000000000000000000000000000', },
        {  0,   11.000, -0.199, -8.000, '0x0000DC0400000000000000000000000000000000', },
        {  0,   13.300, -0.199,  7.500, '0x0000DC0400000000000000000000000000000000', },
        {  0,  -20.000, -0.199, 84.000, '0x0000DC0400000000000000000000000000000000', },
        {  0,   15.507, -0.199, 80.767, '0x0000DC0400000000000000000000000000000000', },
        {  0,   37.141, -0.199, 60.419, '0x0000DC0400000000000000000000000000000000', },
        {  0,   44.300, -0.199, 24.100, '0x0000DC0400000000000000000000000000000000', },
        {  0,   59.000, -0.199, 71.000, '0x0000DC0400000000000000000000000000000000', },
        {  0,   73.911, -0.199, 45.529, '0x0000DC0400000000000000000000000000000000', },
        {  0,   80.811, -0.199, 28.629, '0x0000DC0400000000000000000000000000000000', },
    },

    -- Note: These are slighly elevated, so a small vertical offset has been added
    [xi.zone.BASTOK_MINES] =
    {
        { 0, -20.979, -3.000 + verticalOffset, -61.813, '0x0000DA0400000000000000000000000000000000', },
        { 0, -12.124, -3.000 + verticalOffset, -64.650, '0x0000DA0400000000000000000000000000000000', },
        { 0,  -4.769, -3.000 + verticalOffset, -65.301, '0x0000DA0400000000000000000000000000000000', },
        { 0,   4.749, -3.000 + verticalOffset, -65.382, '0x0000DA0400000000000000000000000000000000', },
        { 0,  12.071, -3.000 + verticalOffset, -64.690, '0x0000DA0400000000000000000000000000000000', },
        { 0,  20.946, -3.000 + verticalOffset, -61.886, '0x0000DA0400000000000000000000000000000000', },
    },

    -- Note: These are slighly elevated, so a small vertical offset has been added
    [xi.zone.BASTOK_MARKETS] =
    {
        { 0, -343.894, -10.004 + verticalOffset, -158.219, '0x0000DA0400000000000000000000000000000000', },
        { 0, -333.456, -10.004 + verticalOffset, -147.542, '0x0000DA0400000000000000000000000000000000', },
        { 0, -327.166, -10.004 + verticalOffset, -141.216, '0x0000DA0400000000000000000000000000000000', },
        { 0, -316.577, -10.004 + verticalOffset, -130.499, '0x0000DA0400000000000000000000000000000000', },
        { 0, -310.195, -10.004 + verticalOffset, -124.245, '0x0000DA0400000000000000000000000000000000', },
        { 0, -320.630, -15.001 + verticalOffset,  -89.007, '0x0000DA0400000000000000000000000000000000', },
        { 0, -317.792, -15.001 + verticalOffset,  -80.152, '0x0000DA0400000000000000000000000000000000', },
        { 0, -317.142, -15.001 + verticalOffset,  -72.797, '0x0000DA0400000000000000000000000000000000', },
        { 0, -317.060, -15.001 + verticalOffset,  -63.279, '0x0000DA0400000000000000000000000000000000', },
        { 0, -317.752, -15.001 + verticalOffset,  -55.957, '0x0000DA0400000000000000000000000000000000', },
        { 0, -320.556, -15.001 + verticalOffset,  -47.081, '0x0000DA0400000000000000000000000000000000', },
        { 0, -224.074,  -2.000 + verticalOffset,   60.103, '0x0000DA0400000000000000000000000000000000', },
        { 0, -210.960,  -2.000 + verticalOffset,   59.878, '0x0000DA0400000000000000000000000000000000', },
        { 0, -200.678,  -6.000 + verticalOffset,  -78.527, '0x0000DA0400000000000000000000000000000000', },
        { 0, -163.338,  -4.000 + verticalOffset,  -84.524, '0x0000DA0400000000000000000000000000000000', },
        { 0, -155.791,  -4.000 + verticalOffset,  -88.348, '0x0000DA0400000000000000000000000000000000', },
        { 0, -147.569,  -4.000 + verticalOffset, -103.741, '0x0000DA0400000000000000000000000000000000', },
        { 0, -140.203,  -4.000 + verticalOffset, -107.486, '0x0000DA0400000000000000000000000000000000', },
        { 0,  -98.607,  -4.000 + verticalOffset, -102.536, '0x0000DA0400000000000000000000000000000000', },
        { 0,  -93.292,  -4.000 + verticalOffset, -102.557, '0x0000DA0400000000000000000000000000000000', },
        { 0,  -58.862,  -6.000 + verticalOffset,  -78.927, '0x0000DA0400000000000000000000000000000000', },
        { 0,  -50.816,  -6.000 + verticalOffset,  -87.027, '0x0000DA0400000000000000000000000000000000', },
    },

    -- Note: These are slighly elevated, so a small vertical offset has been added
    [xi.zone.PORT_BASTOK] =
    {
        { 0,  116.000,  8.510 + verticalOffset, -40.000, '0x0000D90400000000000000000000000000000000', },
        { 0, -170.000, -6.000 + verticalOffset, -16.078, '0x0000D90400000000000000000000000000000000', },
        { 0, -182.255, -6.000 + verticalOffset, -12.077, '0x0000DA0400000000000000000000000000000000', },
        { 0, -178.841, -6.000 + verticalOffset,  -7.457, '0x0000DA0400000000000000000000000000000000', },
        { 0, -171.058, -6.000 + verticalOffset,  -0.132, '0x0000DA0400000000000000000000000000000000', },
        { 0, -166.878, -6.000 + verticalOffset,  -4.330, '0x0000DA0400000000000000000000000000000000', },
        { 0, -162.578, -6.000 + verticalOffset,  -8.301, '0x0000DA0400000000000000000000000000000000', },
        { 0, -151.440, -6.000 + verticalOffset,  -2.889, '0x0000DA0400000000000000000000000000000000', },
        { 0, -145.322, -6.000 + verticalOffset,   3.497, '0x0000DA0400000000000000000000000000000000', },
        { 0, -159.493, -6.000 + verticalOffset, -29.817, '0x0000DA0400000000000000000000000000000000', },
        { 0, -130.833, -0.999 + verticalOffset, -41.166, '0x0000DA0400000000000000000000000000000000', },
        { 0, -122.667, -0.999 + verticalOffset, -33.000, '0x0000DA0400000000000000000000000000000000', },
        { 0,  -97.815, -2.100 + verticalOffset, -13.741, '0x0000DA0400000000000000000000000000000000', },
        { 0,  -97.815, -2.100 + verticalOffset,  -2.145, '0x0000DA0400000000000000000000000000000000', },
        { 0,  -84.600, -2.100 + verticalOffset,   6.669, '0x0000DA0400000000000000000000000000000000', },
        { 0,  -75.297, -2.100 + verticalOffset,   6.891, '0x0000DA0400000000000000000000000000000000', },
        { 0,  -57.900, -2.100 + verticalOffset,   8.916, '0x0000DA0400000000000000000000000000000000', },
        { 0,  -50.563, -2.100 + verticalOffset,   8.916, '0x0000DA0400000000000000000000000000000000', },
        { 0,  -27.870, -3.300 + verticalOffset,   3.520, '0x0000DA0400000000000000000000000000000000', },
        { 0,  -32.975, -3.300 + verticalOffset,  28.154, '0x0000DA0400000000000000000000000000000000', },
        { 0,  -22.845, -3.300 + verticalOffset,  27.941, '0x0000DA0400000000000000000000000000000000', },
        { 0,    1.973, -2.100 + verticalOffset,   9.159, '0x0000DA0400000000000000000000000000000000', },
        { 0,   17.973, -2.100 + verticalOffset,   9.159, '0x0000DA0400000000000000000000000000000000', },
        { 0,   40.550, -4.100 + verticalOffset,  25.986, '0x0000DA0400000000000000000000000000000000', },
        { 0,   41.467, -4.100 + verticalOffset,  29.382, '0x0000DA0400000000000000000000000000000000', },
        { 0,   43.265, -4.100 + verticalOffset,  32.067, '0x0000DA0400000000000000000000000000000000', },
        { 0,   39.040, -6.100 + verticalOffset,  54.006, '0x0000DA0400000000000000000000000000000000', },
    },

    [xi.zone.WINDURST_WATERS] =
    {
        { 255, -125.921, -1.194, -163.106, '0x0000E00400000000000000000000000000000000', },
        {   0,  -84.583, -1.178, -169.583, '0x0000E00400000000000000000000000000000000', },
        {   0,  -46.075, -1.000, -166.281, '0x0000E00400000000000000000000000000000000', },
        {  57,   -8.966, -4.000, -158.335, '0x0000E00400000000000000000000000000000000', },
        {   0,    4.539, -1.000,   37.044, '0x0000E00400000000000000000000000000000000', },
        { 188,  -35.741, -3.500,   58.036, '0x0000E00400000000000000000000000000000000', },
        { 176,  -43.700, -3.500,   57.953, '0x0000E00400000000000000000000000000000000', },
        { 243,  -61.945, -3.500,   74.746, '0x0000E00400000000000000000000000000000000', },
        {   0,  -85.583, -5.000,   89.591, '0x0000E00400000000000000000000000000000000', },
        { 111,  -18.078, -3.500,   74.383, '0x0000E00400000000000000000000000000000000', },
        {   0,    1.244, -5.000,   92.761, '0x0000E00400000000000000000000000000000000', },
        { 246,  -50.166, -5.000,  132.575, '0x0000E00400000000000000000000000000000000', },
        {  99,  -29.833, -5.000,  132.575, '0x0000E00400000000000000000000000000000000', },
        { 255,  116.985, -2.187,   62.020, '0x0000E00400000000000000000000000000000000', },
        {   8,  142.000,  0.000,  150.000, '0x0000E00400000000000000000000000000000000', },
        { 120,  154.000,  0.000,  150.000, '0x0000E00400000000000000000000000000000000', },
        {  50,  157.750, -2.500,  202.000, '0x0000E00400000000000000000000000000000000', },
        {  87,  134.000, -2.500,  222.000, '0x0000E00400000000000000000000000000000000', },
        { 199,  116.929, -2.500,  202.000, '0x0000E00400000000000000000000000000000000', },
        {   0,   98.761, -2.500,  205.072, '0x0000E00400000000000000000000000000000000', },
    },

    [xi.zone.PORT_WINDURST] =
    {
        {   0, -185.773, -4.000,  93.305, '0x0000E00400000000000000000000000000000000', },
        { 135, -130.000, -4.000, 134.000, '0x0000E00400000000000000000000000000000000', },
        {   0, -139.260, -5.500, 162.123, '0x0000E00400000000000000000000000000000000', },
        {  48, -129.664, -5.500, 173.436, '0x0000E00400000000000000000000000000000000', },
        {   0, -105.875, -5.125, 174.000, '0x0000E00400000000000000000000000000000000', },
        {  36,  -94.000, -4.000, 134.000, '0x0000E00400000000000000000000000000000000', },
        {  97,  -78.000, -5.000, 146.000, '0x0000E00400000000000000000000000000000000', },
        {   0,  -14.971, -4.000, 109.261, '0x0000E00400000000000000000000000000000000', },
        {   0,   11.126, -4.000, 106.207, '0x0000E00400000000000000000000000000000000', },
        {  88,   33.238, -5.000, 137.268, '0x0000E00400000000000000000000000000000000', },
        {   0,  147.005, -3.728, 130.679, '0x0000E00400000000000000000000000000000000', },
        {  28,  165.585, -5.000, 155.864, '0x0000E00400000000000000000000000000000000', },
        {  26,  177.722, -5.000, 159.157, '0x0000E00400000000000000000000000000000000', },
        {  77,  188.611, -4.784, 127.276, '0x0000E00400000000000000000000000000000000', },
        {   0,  201.785, -4.427, 140.265, '0x0000E00400000000000000000000000000000000', },
    },

    [xi.zone.WINDURST_WOODS] =
    {
        {  14, -16.000, -1.300,  -64.000, '0x0000DF0400000000000000000000000000000000', },
        {   0,   0.937, -3.883, -164.015, '0x0000E00400000000000000000000000000000000', },
        {   0, -58.062, -1.000, -110.219, '0x0000E00400000000000000000000000000000000', },
        {   0, -59.408,  1.000,  -55.905, '0x0000E00400000000000000000000000000000000', },
        {  45, -30.250,  1.098,  -38.000, '0x0000E00400000000000000000000000000000000', },
        {   0, -46.368,  0.531,  -20.585, '0x0000E00400000000000000000000000000000000', },
        {   0,  14.125, -2.500,    5.968, '0x0000E00400000000000000000000000000000000', },
        {  67,  27.170,  2.000,  -33.669, '0x0000E00400000000000000000000000000000000', },
        { 162,  26.674,  1.834,  -45.900, '0x0000E00400000000000000000000000000000000', },
        {   0,  53.110, -2.049, -102.427, '0x0000E00400000000000000000000000000000000', },
        { 177,  98.243, -5.000,  -60.322, '0x0000E00400000000000000000000000000000000', },
        {  44, 117.251, -5.000,  -99.301, '0x0000E00400000000000000000000000000000000', },
        {   0, 107.025, -5.000, -125.327, '0x0000E00400000000000000000000000000000000', },
    },
}

local games = require('scripts/events/starlight_celebration_games')

local shopStock =
{
    { xi.item.SAN_DORIAN_HOLIDAY_TREE,  10000 },
    { xi.item.BASTOKAN_HOLIDAY_TREE,    10000 },
    { xi.item.WINDURSTIAN_HOLIDAY_TREE, 10000 },
    { xi.item.KADOMATSU,                10000 },
    { xi.item.DREAM_HAT,                10000 },
    { xi.item.DREAM_ROBE,               10000 },
    { xi.item.POPSTAR,                    440 },
    { xi.item.BRILLIANT_SNOW,             252 },
    { xi.item.SPARKLING_HAND,             252 },
    { xi.item.AIR_RIDER,                  672 },
    { xi.item.CRACKER,                    231 },
    { xi.item.TWINKLE_SHOWER,             275 },
    { xi.item.LITTLE_COMET,               275 },
}

-- Each position matches a Moogle entity in the client data.
local mooglePositions =
{
    [xi.zone.SOUTHERN_SAN_DORIA] = {   59.002,   1.999, -25.885, 198 },
    [xi.zone.NORTHERN_SAN_DORIA] = { -224.934,   7.999,  49.008, 131 },
    [xi.zone.BASTOK_MARKETS]     = { -259.330, -12.021, -78.102,  17 },
    [xi.zone.BASTOK_MINES]       = {   21.893,   0.000, -88.895, 144 },
    [xi.zone.WINDURST_WATERS]    = {  -53.708,  -5.368, 214.584, 209 },
    [xi.zone.WINDURST_WOODS]     = {  105.558,  -4.999, -54.148, 140 },
}

-- The Port Bastok Moogle is a pick among three, and the client data gives no rotation in Windurst Waters.
local merchantPositions =
{
    [xi.zone.NORTHERN_SAN_DORIA] = { -223.038,  7.999,  51.033, 122 },
    [xi.zone.PORT_BASTOK]        = {  122.139,  8.455, -36.424, 232 }, -- Capture needed
    [xi.zone.WINDURST_WATERS]    = {  -10.500, -1.000,  27.000, 128 }, -- Capture needed
}

local smilebringers =
{
    [xi.zone.NORTHERN_SAN_DORIA] = 'CHARMEALAUT',
    [xi.zone.BASTOK_MINES]       = 'CHRISTINA',
    [xi.zone.WINDURST_WATERS]    = 'ATAGEI_PORTAGEI',
}

local function updateSmilebringers()
    for zoneId, npcKey in pairs(smilebringers) do
        local npc = GetZone(zoneId) and GetNPCByID(zones[zoneId].npc[npcKey])
        if npc then
            if xi.events.starlightCelebration.activeMode == 2007 then
                npc:setStatus(xi.status.NORMAL)
            else
                npc:setStatus(xi.status.DISAPPEAR)
            end
        end
    end
end

local function insertMoogle(zone, name, pos, onTrigger, onTrade)
    local npc = zone:insertDynamicEntity({
        objtype    = xi.objType.NPC,
        name       = name,
        packetName = 'Moogle',
        look       = 82,
        x          = pos[1],
        y          = pos[2],
        z          = pos[3],
        rotation   = pos[4],
        widescan   = 1,
        onTrigger  = onTrigger,
        onTrade    = onTrade,
    })

    if npc then
        table.insert(xi.events.starlightCelebration.moogles, npc:getID())
    end
end

xi.events.starlightCelebration.generateEntities = function(onlyZone)
    for zoneId, data in pairs(xi.events.starlightCelebration.data) do
        local zone = GetZone(zoneId)
        if
            zone and
            not xi.events.starlightCelebration.generatedZones[zoneId] and
            (not onlyZone or zoneId == onlyZone:getID())
        then
            for _, entry in pairs(data) do
                local rot  = entry[1]
                local x    = entry[2]
                local y    = entry[3]
                local z    = entry[4]
                local look = entry[5]

                local npc = zone:insertDynamicEntity({
                    objtype = xi.objType.NPC,
                    name = '     ',
                    look = look,
                    x = x,
                    y = y,
                    z = z,
                    rotation = rot,
                    widescan = 0,
                    entityFlags = 2075,
                    namevis = 64,
                    releaseIdOnDisappear = true,
                })

                if npc then
                    table.insert(xi.events.starlightCelebration.entities, npc:getID())
                end
            end

            xi.events.starlightCelebration.generatedZones[zoneId] = true
        end

        if
            zone and
            not xi.events.starlightCelebration.moogleZones[zoneId] and
            (not onlyZone or zoneId == onlyZone:getID()) and
            xi.settings.main.STARLIGHT_YEAR == 2007
        then
            xi.events.starlightCelebration.moogleZones[zoneId] = true

            if mooglePositions[zoneId] then
                insertMoogle(zone, 'Starlight_Moogle', mooglePositions[zoneId], games.onTrigger, games.onTrade)
            end

            if merchantPositions[zoneId] then
                insertMoogle(zone, 'Starlight_Merchant', merchantPositions[zoneId], function(player, npc)
                    -- A player in a Mog House can still reach a hidden Moogle.
                    if xi.events.starlightCelebration.activeMode == 2007 then
                        xi.shop.general(player, shopStock)
                    end
                end)
            end
        end
    end
end

xi.events.starlightCelebration.showEntities = function(enabled)
    if enabled then
        xi.events.starlightCelebration.generateEntities()
    end

    for _, entityID in pairs(xi.events.starlightCelebration.entities) do
        local entity = GetNPCByID(entityID)
        if entity then
            if enabled then
                entity:setStatus(xi.status.NORMAL)
            else
                -- TODO: Why doesn't DISAPPEAR work here?
                -- entity:setStatus(xi.status.DISAPPEAR)

                entity:setStatus(xi.status.INVISIBLE)
            end
        end
    end

    for _, entityID in pairs(xi.events.starlightCelebration.moogles) do
        local entity = GetNPCByID(entityID)
        if entity then
            if xi.events.starlightCelebration.activeMode == 2007 then
                entity:setStatus(xi.status.NORMAL)
            else
                entity:setStatus(xi.status.DISAPPEAR)
            end
        end
    end
end

xi.events.starlightCelebration.update = function()
    local mode = xi.events.starlightCelebration.enabledCheck() and xi.settings.main.STARLIGHT_YEAR or -1
    if xi.events.starlightCelebration.activeMode == mode then
        return
    end

    xi.events.starlightCelebration.activeMode = mode
    updateSmilebringers()
    xi.events.starlightCelebration.showEntities(mode >= 0)

    if mode >= 0 then
        xi.events.starlightCelebration.setMusic(starlightCelebrationMusic)
    else
        xi.events.starlightCelebration.setMusic(nil)
    end
end

xi.events.starlightCelebration.onTimeServerTick = function()
    local now = GetSystemTime()
    if now < xi.events.starlightCelebration.nextCheck then
        return
    end

    xi.events.starlightCelebration.nextCheck = now + 60
    xi.events.starlightCelebration.update()
end

xi.events.starlightCelebration.onZoneInitialize = function(zone)
    xi.events.starlightCelebration.update()
    updateSmilebringers()
    if xi.events.starlightCelebration.enabledCheck() then
        xi.events.starlightCelebration.generateEntities(zone)
        xi.events.starlightCelebration.setMusic(starlightCelebrationMusic, zone)
    end
end

event:setStartFunction(xi.events.starlightCelebration.update)
event:setEndFunction(xi.events.starlightCelebration.update)

return event
