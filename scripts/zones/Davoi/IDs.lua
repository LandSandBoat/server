-----------------------------------
-- Area: Davoi
-----------------------------------
zones = zones or {}

zones[xi.zone.DAVOI] =
{
    text =
    {
        ITEM_CANNOT_BE_OBTAINED       = 6387, -- You cannot obtain the <item>. Come back after sorting your inventory.
        ITEM_OBTAINED                 = 6395, -- Obtained: <item>.
        GIL_OBTAINED                  = 6396, -- Obtained <number> gil.
        KEYITEM_OBTAINED              = 6398, -- Obtained key item: <keyitem>.
        NOT_ENOUGH_GIL                = 6400, -- You do not have enough gil.
        ITEMS_OBTAINED                = 6404, -- You obtain <number> <item>!
        NOTHING_OUT_OF_ORDINARY       = 6409, -- There is nothing out of the ordinary here.
        FELLOW_MESSAGE_OFFSET         = 6424, -- I'm ready. I suppose.
        CARRIED_OVER_POINTS           = 7006, -- You have carried over <number> login point[/s].
        LOGIN_CAMPAIGN_UNDERWAY       = 7007, -- The [/January/February/March/April/May/June/July/August/September/October/November/December] <number> Login Campaign is currently underway!
        LOGIN_NUMBER                  = 7008, -- In celebration of your most recent login (login no. <number>), we have provided you with <number> points! You currently have a total of <number> points.
        MEMBERS_LEVELS_ARE_RESTRICTED = 7028, -- Your party is unable to participate because certain members' levels are restricted.
        CONQUEST_BASE                 = 7073, -- Tallying conquest results...
        REGION_POINTS_SANDORIA        = 7138, -- San d'Oria's region points have increased!
        FISHING_MESSAGE_OFFSET        = 7232, -- You can't fish here.
        CAVE_HAS_BEEN_SEALED_OFF      = 7377, -- The cave has been sealed off by some sort of barrier.
        MAY_BE_SOME_WAY_TO_BREAK      = 7378, -- There may be some way to break through.
        POWER_OF_THE_ORB_ALLOW_PASS   = 7380, -- The disruptive power of the orb allows passage through the barrier.
        COLOR_OF_BLOOD                = 7381, -- This pool is the color of blood.
        ORB_QUEST_OFFSET              = 7383, -- You carefully dip the orb into the pool.
        QUEMARICOND_CAME_THIS_WAY     = 7397, -- I'm sure I came in through this way...
        QUEMARICOND_OVER_THERE        = 7398, -- Oh, wait. Maybe it was over there...
        QUEMARICOND_LOST              = 7399, -- I can't believe I've lost my way! They must have used an Orcish spell to change the terrain! Yes, that must be it!
        QUEMARICOND_DIALOG            = 7400, -- Er, sorry, no time to chat. I'm rather busy.
        YOU_SEE_NOTHING               = 7433, -- There is nothing here.
        YOU_FIND_NOTHING              = 7452, -- You find nothing.
        FIND_ORC_TENT                 = 7470, -- You find an Orcish tent.
        CLOSER_TO_SEARCH              = 7474, -- You must get closer to search the tent.
        AN_ORCISH_STORAGE_HOLE        = 7475, -- An Orcish storage hole. There is something inside, but you cannot open it without a key.
        A_WELL                        = 7477, -- A well, presumably dug by Orcs.
        CHEST_UNLOCKED                = 7496, -- You unlock the chest!
        WHERE_THE_TONBERRY_TOLD_YOU   = 7945, -- This is where the Tonberry from Carpenters' Landing told you to bring the <item>...
        NOTHING_TO_DO                 = 7946, -- You have nothing left to do here.
        UNDER_ATTACK                  = 7948, -- You are under attack!
        FOUNT_PALPABLE_FORCE          = 7978,  -- A palpable force wells up slowly from beneath the surface...
        FOUNT_ALREADY_RECORDED        = 7979,  -- This geomagnetic fount has already been recorded.
        FOUNT_ATTUNED                 = 7984,  -- Your <keyitem> has been attuned to a geomagnetic fount[ in Davoi/ in Beadeaux/ in Castle Oztroja/ in the Quicksand Caves/ in Sea Serpent Grotto/ in the Temple of Uggalepih/ in the Boyahda Tree/ in Oldton Movalpolos/ in Riverne - Site #B01/ in Castle Zvahl Keep]!
        MAY_NOW_TRAVEL                = 7987,  -- You may now travel to [Davoi/Beadeaux/Castle Oztroja/the Quicksand Caves/Sea Serpent Grotto/the Temple of Uggalepih/the Boyahda Tree/Oldton Movalpolos/Riverne - Site #B01/Castle Zvahl Keep] via waypoints!
        LEARNS_SPELL                  = 7988, -- <name> learns <spell>!
        UNCANNY_SENSATION             = 7990, -- You are assaulted by an uncanny sensation.
        COMMON_SENSE_SURVIVAL         = 7997, -- It appears that you have arrived at a new survival guide provided by the Adventurers' Mutual Aid Network. Common sense dictates that you should now be able to teleport here from similar tomes throughout the world.
    },
    mob =
    {
        HAWKEYED_DNATBAT    = GetFirstID('Hawkeyed_Dnatbat'),
        STEELBITER_GUDRUD   = GetFirstID('Steelbiter_Gudrud'),
        TIGERBANE_BAKDAK    = GetFirstID('Tigerbane_Bakdak'),
        POISONHAND_GNADGAD  = GetFirstID('Poisonhand_Gnadgad'),
        BLUBBERY_BULGE      = GetFirstID('Blubbery_Bulge'),
        GAVOTVUT            = GetFirstID('Gavotvut'),
        BARAKBOK            = GetFirstID('Barakbok'),
        BILOPDOP            = GetFirstID('Bilopdop'),
        DELOKNOK            = GetFirstID('Deloknok'),
        PURPLEFLASH_BRUKDOK = GetFirstID('Purpleflash_Brukdok'),
        ONE_EYED_GWAJBOJ    = GetFirstID('One-eyed_Gwajboj'),
        THREE_EYED_PROZPUZ  = GetFirstID('Three-eyed_Prozpuz'),
        HEMATIC_CYST        = GetFirstID('Hematic_Cyst'),
    },
    npc =
    {
        JAR              = GetFirstID('Jar'),
        HIDE_FLAP_OFFSET = GetFirstID('Hide_Flap_1'),
        STORAGE_HOLE     = GetFirstID('Storage_Hole'),
        TREASURE_CHEST   = GetFirstID('Treasure_Chest'),
    },
}

return zones[xi.zone.DAVOI]
