-----------------------------------
-- Area: La_Theine_Plateau
-----------------------------------
zones = zones or {}

zones[xi.zone.LA_THEINE_PLATEAU] =
{
    text =
    {
        NOTHING_HAPPENS               = 119,   -- Nothing happens...
        ITEM_CANNOT_BE_OBTAINED       = 6387,  -- You cannot obtain the <item>. Come back after sorting your inventory.
        ITEM_OBTAINED                 = 6395,  -- Obtained: <item>.
        GIL_OBTAINED                  = 6396,  -- Obtained <number> gil.
        KEYITEM_OBTAINED              = 6398,  -- Obtained key item: <keyitem>.
        NOTHING_OUT_OF_ORDINARY       = 6409,  -- There is nothing out of the ordinary here.
        FELLOW_MESSAGE_OFFSET         = 6424,  -- I'm ready. I suppose.
        CARRIED_OVER_POINTS           = 7006,  -- You have carried over <number> login point[/s].
        LOGIN_CAMPAIGN_UNDERWAY       = 7007,  -- The [/January/February/March/April/May/June/July/August/September/October/November/December] <number> Login Campaign is currently underway!
        LOGIN_NUMBER                  = 7008,  -- In celebration of your most recent login (login no. <number>), we have provided you with <number> points! You currently have a total of <number> points.
        MEMBERS_LEVELS_ARE_RESTRICTED = 7028,  -- Your party is unable to participate because certain members' levels are restricted.
        CONQUEST_BASE                 = 7073,  -- Tallying conquest results...
        ALREADY_OBTAINED_TELE         = 7232,  -- You already possess the gate crystal for this telepoint.
        FISHING_MESSAGE_OFFSET        = 7236,  -- You can't fish here.
        DIG_THROW_AWAY                = 7249,  -- You dig up <item>, but your inventory is full. You regretfully throw the <item> away.
        FIND_NOTHING                  = 7251,  -- You dig and you dig, but find nothing.
        FOUND_ITEM_WITH_EASE          = 7326,  -- It appears your chocobo found this item with ease.
        BEASTMEN_CACHE_OFFSET         = 7331,  -- You discover a cache of beastman resources and receive <number> conquest point[/s]!
        RESCUE_DRILL                  = 7409,  -- Rescue drills in progress. Try to stay out of the way.
        FAURBELLANT_1                 = 7449,  -- Greetings. traveler. Sorry, I've little time to chat. I must focus on my prayer.
        FAURBELLANT_2                 = 7450,  -- Ah, the <item>! Thank you for making such a long journey to bring this! May the Gates of Paradise open to all.
        FAURBELLANT_3                 = 7451,  -- Please deliver that <item> to the high priest in the San d'Oria Cathedral.
        FAURBELLANT_4                 = 7452,  -- My thanks again for your services. May the Gates of Paradise open to all.
        STRANGE_ENERGY                = 7590,  -- Surrounded by these pillars, you feel a strange energy.
        UNLOCK_SUMMONER               = 7593,  -- You can now become a summoner.
        UNLOCK_CARBUNCLE              = 7594,  -- You can now summon Carbuncle.
        CANNOT_REMOVE_FRAG            = 7608,  -- It is an oddly shaped stone monument. A shining stone is embedded in it, but cannot be removed...
        ALREADY_OBTAINED_FRAG         = 7609,  -- You have already obtained this monument's <keyitem>. Try searching for another.
        ALREADY_HAVE_ALL_FRAGS        = 7610,  -- You have obtained all of the fragments. You must hurry to the ruins of the ancient shrine!
        FOUND_ALL_FRAGS               = 7611,  -- You have obtained <keyitem>! You now have all 8 fragments of light!
        ZILART_MONUMENT               = 7612,  -- It is an ancient Zilart monument.
        MUST_MOVE_CLOSER              = 7626,  -- You will have to move closer to remove the <keyitem>.
        ITEMS_ITEMS_LA_LA             = 7757,  -- You can hear a strange voice... Items, items, la la la la la
        GOBLIN_SLIPPED_AWAY           = 7763,  -- The Goblin slipped away when you were not looking...
        TELEPOINT_HAS_BEEN_SHATTERED  = 7773,  -- The telepoint has been shattered into a thousand pieces...
        BROKEN_EGG                    = 7844,  -- There is a broken egg on the ground here. Perhaps there is a nest in the boughs of this tree.
        TIME_ELAPSED                  = 7861,  -- Time elapsed: <number> [hour/hours] (Vana'diel time) <number> [minute/minutes] and <number> [second/seconds] (Earth time)
        CHOCOBO_TRACKS                = 7905,  -- There are chocobo tracks on the ground here.
        PLAYER_OBTAINS_ITEM           = 7924,  -- <name> obtains <item>!
        UNABLE_TO_OBTAIN_ITEM         = 7925,  -- You were unable to obtain the item.
        PLAYER_OBTAINS_TEMP_ITEM      = 7926,  -- <name> obtains the temporary item: <item>!
        ALREADY_POSSESS_TEMP          = 7927,  -- You already possess that temporary item.
        NO_COMBINATION                = 7932,  -- You were unable to enter a combination.
        VOIDWALKER_DESPAWN            = 7963,  -- The monster fades before your eyes, a look of disappointment on its face.
        UNITY_WANTED_BATTLE_INTERACT  = 7994,  -- Those who have accepted % must pay # Unity accolades to participate. The content for this Wanted battle is #. [Ready to begin?/You do not have the appropriate object set, so your rewards will be limited.]
        MEMORIES_SEALED_OFF           = 8088,  -- A portion of your memories has been sealed off.
        REGIME_REGISTERED             = 10143, -- New training regime registered!
        VOIDWALKER_NO_MOB             = 11316, -- The <keyitem> quivers ever so slightly, but emits no light. There seem to be no monsters in the area.
        VOIDWALKER_MOB_TOO_FAR        = 11317, -- The <keyitem> quivers ever so slightly and emits a faint light. There seem to be no monsters in the immediate vicinity.
        VOIDWALKER_MOB_HINT           = 11318, -- The <keyitem> resonates [feebly/softly/solidly/strongly/very strongly/furiously], sending a radiant beam of light lancing towards a spot roughly <number> [yalm/yalms] [east/southeast/south/southwest/west/northwest/north/northeast] of here.
        VOIDWALKER_SPAWN_MOB          = 11319, -- A monster materializes out of nowhere!
        VOIDWALKER_UPGRADE_KI_1       = 11321, -- The <keyitem> takes on a slightly deeper hue and becomes <keyitem>!
        VOIDWALKER_UPGRADE_KI_2       = 11322, -- The <keyitem> takes on a deeper, richer hue and becomes <keyitem>!
        VOIDWALKER_BREAK_KI           = 11323, -- The <keyitem> shatters into tiny fragments.
        VOIDWALKER_OBTAIN_KI          = 11324, -- Obtained key item: <keyitem>!
        FOUNT_PALPABLE_FORCE          = 12332, -- A palpable force wells up slowly from beneath the surface...
        FOUNT_ALREADY_RECORDED        = 12333, -- This geomagnetic fount has already been recorded.
        FOUNT_ATTUNED                 = 12337, -- Your <keyitem> has been attuned to a geomagnetic fount[ in West Ronfaure/ in North Gustaberg/ in West Sarutabaruta/ in La Theine Plateau/ in the Konschtat Highlands/ in Tahrongi Canyon/ in Jugner Forest/ in the Pashhow Marshlands/ in the Meriphataud Mountains/ in Attohwa Chasm/ in Uleguerand Range]!
        MAY_NOW_TRAVEL                = 12340, -- You may now travel to [West Ronfaure/North Gustaberg/West Sarutabaruta/La Theine Plateau/the Konschtat Highlands/Tahrongi Canyon/Jugner Forest/the Pashhow Marshlands/the Meriphataud Mountains/Attohwa Chasm/Uleguerand Range] via waypoints!
        LEARNS_SPELL                  = 12342, -- <name> learns <spell>!
        UNCANNY_SENSATION             = 12344, -- You are assaulted by an uncanny sensation.
        COMMON_SENSE_SURVIVAL         = 12351, -- It appears that you have arrived at a new survival guide provided by the Adventurers' Mutual Aid Network. Common sense dictates that you should now be able to teleport here from similar tomes throughout the world.
    },
    mob =
    {
        TUMBLING_TRUFFLE  = GetFirstID('Tumbling_Truffle'),
        LUMBERING_LAMBERT = GetFirstID('Lumbering_Lambert'),
        BLOODTEAR         = GetFirstID('Bloodtear_Baldurf'),
        BATTERING_RAM     = GetTableOfIDs('Battering_Ram'),
        NIHNIKNOOVI       = GetFirstID('Nihniknoovi'),

        VOIDWALKER =
        {
            [xi.keyItem.CLEAR_ABYSSITE] =
            {
                17195493, -- Prickly Sheep
                17195492, -- Prickly Sheep
                17195491, -- Prickly Sheep
                17195490, -- Prickly Sheep
                17195489,  -- Void Hare
                17195488,  -- Void Hare
                17195487,  -- Void Hare
                17195486,  -- Void Hare
            },

            [xi.keyItem.COLORFUL_ABYSSITE] =
            {
                17195485,  -- Chesma
                17195484, -- Tammuz
            },

            [xi.keyItem.GREY_ABYSSITE] =
            {
                17195483  -- Dawon
            },

            [xi.keyItem.BLACK_ABYSSITE] =
            {
                17195482  -- Yilbegan
            }
        }
    },

    npc =
    {
        FALLEN_EGG  = GetFirstID('FallenEgg'),
        RAINBOW     = GetFirstID('_2u0'),
    },
}

return zones[xi.zone.LA_THEINE_PLATEAU]
