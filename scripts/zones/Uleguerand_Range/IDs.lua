-----------------------------------
-- Area: Uleguerand_Range
-----------------------------------
zones = zones or {}

zones[xi.zone.ULEGUERAND_RANGE] =
{
    text =
    {
        NOTHING_HAPPENS                = 119,  -- Nothing happens...
        ITEM_CANNOT_BE_OBTAINED        = 6400, -- You cannot obtain the <item>. Come back after sorting your inventory.
        ITEM_OBTAINED                  = 6408, -- Obtained: <item>.
        GIL_OBTAINED                   = 6409, -- Obtained <number> gil.
        KEYITEM_OBTAINED               = 6411, -- Obtained key item: <keyitem>.
        NOTHING_OUT_OF_ORDINARY        = 6422, -- There is nothing out of the ordinary here.
        FELLOW_MESSAGE_OFFSET          = 6437, -- I'm ready. I suppose.
        CARRIED_OVER_POINTS            = 7019, -- You have carried over <number> login point[/s].
        LOGIN_CAMPAIGN_UNDERWAY        = 7020, -- The [/January/February/March/April/May/June/July/August/September/October/November/December] <number> Login Campaign is currently underway!
        LOGIN_NUMBER                   = 7021, -- In celebration of your most recent login (login no. <number>), we have provided you with <number> points! You currently have a total of <number> points.
        ENTERED_BELLIGERENCY_CAP       = 7038, -- You have entered belligerency and your level has been restricted to <number>.
        ENTERED_BELLIGERENCY_GLADIATOR = 7039, -- You have entered belligerency. Your level has been restricted to <number> and the attributes of applicable equipment you may be wearing have been appropriately reduced.
        MEMBERS_LEVELS_ARE_RESTRICTED  = 7041, -- Your party is unable to participate because certain members' levels are restricted.
        CONQUEST_BASE                  = 7086, -- Tallying conquest results...
        FOUND_ITEM_WITH_EASE           = 7335, -- It appears your chocobo found this item with ease.
        SOMETHING_GLITTERING           = 7358, -- You see something glittering beneath the surface of the ice.
        WHAT_LIES_BENEATH              = 7359, -- There are many cold <item> scattered around the area. Could someone be trying to melt the ice to retrieve what lies beneath?
        SOMETHING_GLITTERING_BUT       = 7360, -- You see something glittering below the surface here, but the ice encases it completely.
        GEUSH_COUNTER                  = 7415, -- Geush Urvan uses Counterstance!
        FRESH_RABBIT_TRACKS            = 7417, -- There are fresh rabbit tracks here. The creature must still be in the vicinity.
        FOUNT_PALPABLE_FORCE           = 8340,  -- A palpable force wells up slowly from beneath the surface...
        FOUNT_ALREADY_RECORDED         = 8341,  -- This geomagnetic fount has already been recorded.
        FOUNT_ATTUNED                  = 8345,  -- Your <keyitem> has been attuned to a geomagnetic fount[ in West Ronfaure/ in North Gustaberg/ in West Sarutabaruta/ in La Theine Plateau/ in the Konschtat Highlands/ in Tahrongi Canyon/ in Jugner Forest/ in the Pashhow Marshlands/ in the Meriphataud Mountains/ in Attohwa Chasm/ in Uleguerand Range]!
        MAY_NOW_TRAVEL                 = 8348,  -- You may now travel to [West Ronfaure/North Gustaberg/West Sarutabaruta/La Theine Plateau/the Konschtat Highlands/Tahrongi Canyon/Jugner Forest/the Pashhow Marshlands/the Meriphataud Mountains/Attohwa Chasm/Uleguerand Range] via waypoints!
        HOMEPOINT_SET                  = 8352, -- Home point set!
        UNITY_WANTED_BATTLE_INTERACT   = 8410, -- Those who have accepted % must pay # Unity accolades to participate. The content for this Wanted battle is #. [Ready to begin?/You do not have the appropriate object set, so your rewards will be limited.]
    },
    mob =
    {
        BLACK_CONEY  = GetFirstID('Black_Coney'),
        BONNACON     = GetFirstID('Bonnacon'),
        FATHER_FROST = GetFirstID('Father_Frost'),
        GEUSH_URVAN  = GetFirstID('Geush_Urvan'),
        JORMUNGAND   = GetFirstID('Jormungand'),
        MAGNOTAUR    = GetFirstID('Magnotaur'),
        SKVADER      = GetFirstID('Skvader'),
        SNOW_MAIDEN  = GetFirstID('Snow_Maiden'),
        WHITE_CONEY  = GetFirstID('White_Coney'),
    },
    npc =
    {
        RABBIT_FOOTPRINT = GetFirstID('Rabbit_Footprint'),
        WATERFALL        = GetFirstID('_058'),
    },
}

return zones[xi.zone.ULEGUERAND_RANGE]
