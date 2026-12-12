-----------------------------------
-- Area: Everbloom_Hollow
-- !zone 86
-----------------------------------
zones = zones or {}

zones[xi.zone.EVERBLOOM_HOLLOW] =
{
    text =
    {
        ITEM_CANNOT_BE_OBTAINED       = 6387, -- You cannot obtain the <item>. Come back after sorting your inventory.
        ITEM_OBTAINED                 = 6395, -- Obtained: <item>.
        GIL_OBTAINED                  = 6396, -- Obtained <number> gil.
        KEYITEM_OBTAINED              = 6398, -- Obtained key item: <keyitem>.
        CARRIED_OVER_POINTS           = 7006, -- You have carried over <number> login point[/s].
        LOGIN_CAMPAIGN_UNDERWAY       = 7007, -- The [/January/February/March/April/May/June/July/August/September/October/November/December] <number> Login Campaign is currently underway!
        LOGIN_NUMBER                  = 7008, -- In celebration of your most recent login (login no. <number>), we have provided you with <number> points! You currently have a total of <number> points.
        MEMBERS_LEVELS_ARE_RESTRICTED = 7028, -- Your party is unable to participate because certain members' levels are restricted.
        YOU_HAVE_X_MINUTES_LEFT       = 7170, -- You have <number> [minute/minutes] (Earth time) to complete your objectives.
        TIME_REMAINING_MINUTES        = 7171, -- Time remaining: <number> [minute/minutes] (Earth time).
        TIME_REMAINING_SECONDS        = 7172, -- Time remaining: <number> [second/seconds] (Earth time).
        PARTY_FALLEN                  = 7173, -- All party members have fallen in battle. Exiting in <number> [minute/minutes].
        RONGELOUTS_MARCH              = 7370, -- Steel yourselves, beastman scum!
        RONGELOUTS_DEFEATED           = 7373, -- C-confound it... I mustn't fall yet... The Kingdom needs me...
        RONGELOUTS_GWAJBOJ_APPEARS    = 7374, -- Stay sharp, maggots!
        RONGELOUTS_SUPPLIES           = 7375, -- Hold your positions, maggots! We have supplies!
        ZAZARG_MARCH                  = 7376, -- Come now, don't be shy! Zazarg here is gonna personally discipline each and every one of you!
        ZAZARG_ORBITAL_EARTHREND      = 7377, -- Gahahahaha!
        ZAZARG_DEFEATED               = 7379, -- Ugh... These guys know how to play rough...
        ZAZARG_GWAJBOJ_APPEARS        = 7380, -- Gahaha, looks like the main course has finally arrived!
        ZAZARG_SUPPLIES               = 7381, -- Soldiers can't fight on an empty stomach! Here ya go!
        ROMAA_MIHGO_MARCH             = 7382, -- Keep your guarrrds up, Cobras!
        ROMAA_MIHGO_COBRA_CLAMP       = 7383, -- Feel the Cobra's wrrrath!
        ROMAA_MIHGO_PERFECT_DODGE     = 7384, -- Is that all you got!? Come on, hit me!
        ROMAA_MIHGO_DEFEATED          = 7385, -- D-damn it... I'm all out of lives... Take carrre of the rest...will you?
        ROMAA_MIHGO_GWAJBOJ_APPEARS   = 7386, -- So the big boss finally rears his ugly head! Time to barrre our fangs in earnest, Cobras!
        ROMAA_MIHGO_SUPPLIES          = 7387, -- Herrre's a little something from me. Use it wisely!
        GWAJBOJ_APPEARS               = 7388, -- You fight well. You defeat my underlings. But now you fight me!
        GWAJBOJ_BATTLE_DANCE          = 7389, -- You are on way to destruction!
        GWAJBOJ_INVINCIBLE            = 7390, -- Gwajboj show you how true soldier fight!
        GWAJBOJ_DEFEATED              = 7391, -- Ugh... I am finished... L-long live the Beastman Confederate!
        SUPPLIES_OBTAINED             = 7392, -- You obtain <item>!
        RONGELOUTS_HAS_FALLEN         = 7393, -- Rongelouts has fallen.
        ZAZARG_HAS_FALLEN             = 7394, -- Zazarg has fallen.
        ROMAA_MIHGO_HAS_FALLEN        = 7395, -- Romaa Mihgo has fallen.
        OPERATION_FAILED              = 7396, -- Operation failed.
    },
    mob =
    {
        ANOTB =
        {
            ALLIES        = 17129561, -- Rongelouts, Zazarg, Romaa Mihgo, 2x Iron Ram Knight, 2x 7th Cohors Legionnaire, 2x Cobra Mercenary
            GWAJBOJ       = 17129570,
            ORCS_WEST     = 17129571, -- 4x Orcish Gladiator, 1x Orcish Hexspinner
            QUADAVS_NORTH = 17129576, -- 4x Nickel Quadav, 1x Ruby Quadav
            YAGUDO_SOUTH  = 17129581, -- 4x Yagudo Missionary, 1x Yagudo Abbot
            ORCS_EAST     = 17129586, -- 3x Orcish Gladiator, 2x Orcish Hexspinner
            QUADAVS_SOUTH = 17129591, -- 3x Nickel Quadav, 2x Ruby Quadav
            YAGUDO_WEST   = 17129596, -- 3x Yagudo Missionary, 2x Yagudo Abbot
        },
    },
    npc =
    {
    },
}

return zones[xi.zone.EVERBLOOM_HOLLOW]
