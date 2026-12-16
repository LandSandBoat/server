-----------------------------------
-- Area: Selbina
-----------------------------------
zones = zones or {}

zones[xi.zone.SELBINA] =
{
    text =
    {
        ASSIST_CHANNEL                = 6380, -- You will be able to use the Assist Channel until #/#/# at #:# (JST).
        ITEM_CANNOT_BE_OBTAINED       = 6387, -- You cannot obtain the <item>. Come back after sorting your inventory.
        ITEM_OBTAINED                 = 6395, -- Obtained: <item>.
        GIL_OBTAINED                  = 6396, -- Obtained <number> gil.
        KEYITEM_OBTAINED              = 6398, -- Obtained key item: <keyitem>.
        NOT_HAVE_ENOUGH_GIL           = 6400, -- You do not have enough gil.
        CARRIED_OVER_POINTS           = 6434, -- You have carried over <number> login point[/s].
        LOGIN_CAMPAIGN_UNDERWAY       = 6435, -- The [/January/February/March/April/May/June/July/August/September/October/November/December] <number> Login Campaign is currently underway!
        LOGIN_NUMBER                  = 6436, -- In celebration of your most recent login (login no. <number>), we have provided you with <number> points! You currently have a total of <number> points.
        MEMBERS_LEVELS_ARE_RESTRICTED = 6456, -- Your party is unable to participate because certain members' levels are restricted.
        HOMEPOINT_SET                 = 6503, -- Home point set!
        FISHING_MESSAGE_OFFSET        = 6578, -- You can't fish here.
        NOMAD_MOOGLE_DIALOG           = 6679, -- I'm a traveling moogle, kupo. I help adventurers in the Outlands access items they have stored in a Mog House elsewhere, kupo.
        SUBJOB_UNLOCKED               = 6882, -- You can now designate a support job.
        DONT_HAVE_ENOUGH_GIL          = 6905, -- You don't have enough gil.
        FERRY_ARRIVING                = 7031, -- Attention, passengers! The ship to Mhaura is here and ready to board!
        FERRY_DEPARTING               = 7033, -- All aboard!
        HERMINIA_SHOP_DIALOG          = 7056, -- Hello there. What can I do for you?
        TORAPIONT_SHOP_DIALOG         = 7057, -- Arm yourself before you step outside.
        DOHDJUMA_SHOP_DIALOG          = 7058, -- I'm Dohdjuma, and I sell all kinds of things.
        CLOTHCRAFT_SHOP_DIALOG        = 7059, -- Welcome to the Weavers' Guild salesroom.
        FISHING_SHOP_DIALOG           = 7060, -- Welcome to the Fishermen's Guild salesroom.
        QUELPIA_SHOP_DIALOG           = 7061, -- In need of otherworldly protection?
        CHUTARMIRE_SHOP_DIALOG        = 7062, -- I have items for those who delve in the black arts!
        FALGIMA_SHOP_DIALOG           = 7063, -- In the market for spells, hexes, and incantations? Well, you've come to the right place!
        TITLE_CHANGE_SONG             = 7100, -- <title>, a hero of our time! The name of <player> throughout the world will chime.
        CONQUEST_BASE                 = 7127, -- Tallying conquest results...
        ABELARD_DIALOG                = 7387, -- I'm Abelard, mayor of this village.
        WENZEL_DELIVERY_DIALOG        = 7610, -- My independent survey confirms the town entrance as the preferred location from which adventurers send parcels.
        BORIS_DELIVERY_DIALOG         = 7611, -- My independent survey confirms the inn as the preferred location from which adventurers send parcels.
        INSUFFICIENT_GIL              = 7644, -- You don't seem to have enough gil...
        RETRIEVE_DIALOG_ID            = 7771, -- You retrieve <item> from the porter moogle's care.
        WAYPOINT_EXAMINE              = 7833,  -- An enigmatic contrivance hovers in silence...
        EXPENDED_KINETIC_UNITS        = 7836,  -- You have expended <number> kinetic unit[/s] and will be transported to another locale.
        INSUFFICIENT_UNITS            = 7837,  -- Your stock of kinetic units is insufficient.
        REACHED_KINETIC_UNIT_LIMIT    = 7838,  -- You have reached your limit of kinetic units and cannot charge your artifact any further.
        CANNOT_RECEIVE_KINETIC        = 7839,  -- There is no response. You apparently cannot receive kinetic units from this item.
        ARTIFACT_HAS_BEEN_CHARGED     = 7840,  -- Your artifact has been charged with <number> kinetic unit[/s]. Your current stock of kinetic units totals <number>.
        ARTIFACT_TERMINAL_VOLUME      = 7841,  -- Your artifact has been charged to its terminal volume of kinetic units.
        SURPLUS_LOST_TO_AETHER        = 7842,  -- A surplus of <number> kinetic unit[/s] has been lost to the aether.
        MAY_NOW_TRAVEL                = 7857,  -- You may now travel to [Selbina/Mhaura/Rabao/Norg] via waypoints!
    },
    mob =
    {
    },
    npc =
    {
        EXPLORER_MOOGLE = GetFirstID('Explorer_Moogle'),
    },
}

return zones[xi.zone.SELBINA]
