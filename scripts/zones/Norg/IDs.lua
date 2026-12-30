-----------------------------------
-- Area: Norg
-----------------------------------
zones = zones or {}

zones[xi.zone.NORG] =
{
    text =
    {
        HOMEPOINT_SET                 = 2,     -- Home point set!
        ASSIST_CHANNEL                = 6402,  -- You will be able to use the Assist Channel until #/#/# at #:# (JST).
        ITEM_CANNOT_BE_OBTAINED       = 6409,  -- You cannot obtain the <item>. Come back after sorting your inventory.
        ITEM_OBTAINED                 = 6417,  -- Obtained: <item>.
        GIL_OBTAINED                  = 6418,  -- Obtained <number> gil.
        KEYITEM_OBTAINED              = 6420,  -- Obtained key item: <keyitem>.
        YOU_OBTAIN                    = 6426,  -- You obtain <number> <item>!
        CARRIED_OVER_POINTS           = 6456,  -- You have carried over <number> login point[/s].
        LOGIN_CAMPAIGN_UNDERWAY       = 6457,  -- The [/January/February/March/April/May/June/July/August/September/October/November/December] <number> Login Campaign is currently underway!
        LOGIN_NUMBER                  = 6458,  -- In celebration of your most recent login (login no. <number>), we have provided you with <number> points! You currently have a total of <number> points.
        MEMBERS_LEVELS_ARE_RESTRICTED = 6478,  -- Your party is unable to participate because certain members' levels are restricted.
        UNABLE_TO_PROGRESS_MISSION    = 6502,  -- You are unable to make further progress in Rhapsodies of Vana'diel due to an event occurring in the [Chains of Promathia/Treasures of Aht Urhgan/Wings of the Goddess/Seekers of Adoulin/Rise of the Zilart] missions.
        CONQUEST_BASE                 = 6523,  -- Tallying conquest results...
        FISHING_MESSAGE_OFFSET        = 6682,  -- You can't fish here.
        TITLE_CHANGE_SONG             = 6810,  -- <title>, a hero of our time! The name of <player> throughout the world will chime.
        REGIME_CANCELED               = 6844,  -- Current training regime canceled.
        HUNT_ACCEPTED                 = 6862,  -- Hunt accepted!
        USE_SCYLDS                    = 6863,  -- You use <number> [scyld/scylds]. Scyld balance: <number>.
        HUNT_RECORDED                 = 6874,  -- You record your hunt.
        OBTAIN_SCYLDS                 = 6876,  -- You obtain <number> [scyld/scylds]! Current balance: <number> [scyld/scylds].
        HUNT_CANCELED                 = 6880,  -- Hunt canceled.
        OVERBURDENED_REORGANIZE       = 9973,  -- Hm? It appears you are overburdened. Speak with me again after you've reorganized your belongings.
        YOU_CAN_NOW_BECOME_A_SAMURAI  = 10223, -- You accept the <item> from Gilgamesh. You can now become a samurai.
        CARRYING_TOO_MUCH_ALREADY     = 10224, -- I wish to give you your reward, but you seem to be carrying too much already. Come back when you have more room in your pack.
        JIROKICHI_SHOP_DIALOG         = 10370, -- Heh-heh-heh. Feast your eyes on these beauties. You won't find stuff like this anywhere!
        VULIAIE_SHOP_DIALOG           = 10371, -- Please, stay and have a look. You may find something you can only buy here.
        ACHIKA_SHOP_DIALOG            = 10372, -- Can I interest you in some armor forged in the surrounding regions?
        CHIYO_SHOP_DIALOG             = 10373, -- Magic scrolls! Magic scrolls! We've got parchment hot off the sheep!
        SPASIJA_DELIVERY_DIALOG       = 10374, -- Hiya! I can deliver packages to anybody, anywhere, anytime. What do you say?
        PALEILLE_DELIVERY_DIALOG      = 10375, -- We can deliver parcels to any residence in Vana'diel.
        DOOR_IS_LOCKED                = 10380, -- The door is locked tight.
        AVATAR_UNLOCKED               = 10498, -- You are now able to summon [Ifrit/Titan/Leviathan/Garuda/Shiva/Ramuh].
        NOMAD_MOOGLE_DIALOG           = 10569, -- I'm a traveling moogle, kupo. I help adventurers in the Outlands access items they have stored in a Mog House elsewhere, kupo.
        FOUIVA_DIALOG                 = 10593, -- Oi 'av naw business wi' de likes av you.
        SOLBYMAHOLBY_SHOP_DIALOG      = 10607, -- Hiya! My name's Solby-Maholby! I'm new here, so they put me on tooty-fruity shop duty. I'll give you a super-duper deal on unwanted items!
        LUCKY_ROLL_EXACT              = 10782, -- And because your roll put the running total at exactly 400, you receive a bonus prize!
        LUCKY_ROLL_CLOSE              = 10783, -- And for bringing the total so close to 400, here is your extra prize!
        LUCKY_ROLL_GAMEOVER           = 10784, -- I'm sorry, but that's it for today's game of Lucky Roll. Come by tomorrow, and maybe Lady Luck will be waiting for you!
        TACHI_KASHA_LEARNED           = 10830, -- You have learned the weapon skill Tachi: Kasha!
        BLADE_KU_LEARNED              = 10855, -- You have learned the weapon skill Blade: Ku!
        RETRIEVE_DIALOG_ID            = 11308, -- You retrieve <item> from the porter moogle's care.
        WAYPOINT_EXAMINE              = 12291, -- An enigmatic contrivance hovers in silence...
        EXPENDED_KINETIC_UNITS        = 12294, -- You have expended <number> kinetic unit[/s] and will be transported to another locale.
        INSUFFICIENT_UNITS            = 12295, -- Your stock of kinetic units is insufficient.
        REACHED_KINETIC_UNIT_LIMIT    = 12296, -- You have reached your limit of kinetic units and cannot charge your artifact any further.
        CANNOT_RECEIVE_KINETIC        = 12297, -- There is no response. You apparently cannot receive kinetic units from this item.
        ARTIFACT_HAS_BEEN_CHARGED     = 12298, -- Your artifact has been charged with <number> kinetic unit[/s]. Your current stock of kinetic units totals <number>.
        ARTIFACT_TERMINAL_VOLUME      = 12299, -- Your artifact has been charged to its terminal volume of kinetic units.
        SURPLUS_LOST_TO_AETHER        = 12300, -- A surplus of <number> kinetic unit[/s] has been lost to the aether.
        MAY_NOW_TRAVEL                = 12315, -- You may now travel to [Selbina/Mhaura/Rabao/Norg] via waypoints!
        COMMON_SENSE_SURVIVAL         = 12318, -- It appears that you have arrived at a new survival guide provided by the Adventurers' Mutual Aid Network. Common sense dictates that you should now be able to teleport here from similar tomes throughout the world.
        DIDYA_GET_BUMPED              = 12346, -- Didya get bumped about by the waves on yer way here, <name>? No matter. The boss be waitin' inside fer ya.
    },
    mob =
    {
    },
    npc =
    {
        TALES_BEGINNING = GetFirstID('Tales_Beginning'), -- ZM1 mission script uses this
    },
}

return zones[xi.zone.NORG]
