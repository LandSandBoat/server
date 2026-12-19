-----------------------------------
-- Area: Rabao
-----------------------------------
zones = zones or {}

zones[xi.zone.RABAO] =
{
    text =
    {
        HOMEPOINT_SET                 = 2,     -- Home point set!
        ASSIST_CHANNEL                = 6402,  -- You will be able to use the Assist Channel until #/#/# at #:# (JST).
        ITEM_CANNOT_BE_OBTAINED       = 6409,  -- You cannot obtain the <item>. Come back after sorting your inventory.
        ITEM_OBTAINED                 = 6417,  -- Obtained: <item>.
        GIL_OBTAINED                  = 6418,  -- Obtained <number> gil.
        KEYITEM_OBTAINED              = 6420,  -- Obtained key item: <keyitem>.
        NOT_HAVE_ENOUGH_GIL           = 6422,  -- You do not have enough gil.
        CARRIED_OVER_POINTS           = 6456,  -- You have carried over <number> login point[/s].
        LOGIN_CAMPAIGN_UNDERWAY       = 6457,  -- The [/January/February/March/April/May/June/July/August/September/October/November/December] <number> Login Campaign is currently underway!
        LOGIN_NUMBER                  = 6458,  -- In celebration of your most recent login (login no. <number>), we have provided you with <number> points! You currently have a total of <number> points.
        MEMBERS_LEVELS_ARE_RESTRICTED = 6478,  -- Your party is unable to participate because certain members' levels are restricted.
        CONQUEST_BASE                 = 6523,  -- Tallying conquest results...
        FISHING_MESSAGE_OFFSET        = 6682,  -- You can't fish here.
        TITLE_CHANGE_SONG             = 6848,  -- <title>, a hero of our time! The name of <player> throughout the world will chime.
        REGIME_CANCELED               = 6883,  -- Current training regime canceled.
        HUNT_ACCEPTED                 = 6901,  -- Hunt accepted!
        USE_SCYLDS                    = 6902,  -- You use <number> [scyld/scylds]. Scyld balance: <number>.
        HUNT_RECORDED                 = 6913,  -- You record your hunt.
        OBTAIN_SCYLDS                 = 6915,  -- You obtain <number> [scyld/scylds]! Current balance: <number> [scyld/scylds].
        HUNT_CANCELED                 = 6919,  -- Hunt canceled.
        ACCEPTED_KEYITEM              = 10009, -- Accepted Key Items: <keyitem> and <keyitem>.
        PAKHI_DELIVERY_DIALOG         = 10051, -- When your pack is fit to burrrst, send your non-essential items to your delivery box and bam, prrroblem solved!
        SPIRIT_DELIVERY_DIALOG        = 10052, -- We can deliver goods to your residence or to the residences of your friends.
        SHINY_TEETH_SHOP_DIALOG       = 10056, -- Well met, adventurer. If you're looking for a weapon to carve through those desert beasts, you've come to the right place.
        BRAVEWOLF_SHOP_DIALOG         = 10057, -- For rainy days and windy days, or for days when someone tries to thrust a spear in your guts, having a good set of armor can set your mind at ease.
        BRAVEOX_SHOP_DIALOG           = 10058, -- These days, you can get weapons and armor cheap at the auction houses. But magic is expensive no matter where you go.
        SCAMPLIX_SHOP_DIALOG          = 10059, -- No problem, Scamplix not bad guy. Scamplix is good guy, sells stuff to adventurers. Scamplix got lots of good stuff for you.
        GARUDA_UNLOCKED               = 10139, -- You are now able to summon [Ifrit/Titan/Leviathan/Garuda/Shiva/Ramuh].
        NOMAD_MOOGLE_DIALOG           = 10210, -- I'm a traveling moogle, kupo. I help adventurers in the Outlands access items they have stored in a Mog House elsewhere, kupo.
        GENEROIT_SHOP_DIALOG          = 10328, -- Ho there! I am called Generoit. I have everything here for the chocobo enthusiast, and other rare items galore.
        LUCKY_ROLL_EXACT              = 10342, -- And because your roll put the running total at exactly 400, you receive a bonus prize!
        LUCKY_ROLL_CLOSE              = 10343, -- And for bringing the total so close to 400, here is your extra prize!
        LUCKY_ROLL_GAMEOVER           = 10344, -- I'm sorry, but that's it for today's game of Lucky Roll. Come by tomorrow, and maybe Lady Luck will be waiting for you!
        RETRIEVE_DIALOG_ID            = 10786, -- You retrieve <item> from the porter moogle's care.
        WAYPOINT_EXAMINE              = 11689, -- An enigmatic contrivance hovers in silence...
        EXPENDED_KINETIC_UNITS        = 11692, -- You have expended <number> kinetic unit[/s] and will be transported to another locale.
        INSUFFICIENT_UNITS            = 11693, -- Your stock of kinetic units is insufficient.
        REACHED_KINETIC_UNIT_LIMIT    = 11694, -- You have reached your limit of kinetic units and cannot charge your artifact any further.
        CANNOT_RECEIVE_KINETIC        = 11695, -- There is no response. You apparently cannot receive kinetic units from this item.
        ARTIFACT_HAS_BEEN_CHARGED     = 11696, -- Your artifact has been charged with <number> kinetic unit[/s]. Your current stock of kinetic units totals <number>.
        ARTIFACT_TERMINAL_VOLUME      = 11697, -- Your artifact has been charged to its terminal volume of kinetic units.
        SURPLUS_LOST_TO_AETHER        = 11698, -- A surplus of <number> kinetic unit[/s] has been lost to the aether.
        MAY_NOW_TRAVEL                = 11713, -- You may now travel to [Selbina/Mhaura/Rabao/Norg] via waypoints!
        COMMON_SENSE_SURVIVAL         = 11864, -- It appears that you have arrived at a new survival guide provided by the Adventurers' Mutual Aid Network. Common sense dictates that you should now be able to teleport here from similar tomes throughout the world.
    },
    mob =
    {
    },
    npc =
    {
    },
}

return zones[xi.zone.RABAO]
