-----------------------------------
-- Area: Tahrongi_Canyon
-----------------------------------
zones = zones or {}

zones[xi.zone.TAHRONGI_CANYON] =
{
    text =
    {
        CONQUEST_BASE                 = 0,     -- Tallying conquest results...
        ITEM_CANNOT_BE_OBTAINED       = 6568,  -- You cannot obtain the <item>. Come back after sorting your inventory.
        ITEM_OBTAINED                 = 6576,  -- Obtained: <item>.
        GIL_OBTAINED                  = 6577,  -- Obtained <number> gil.
        KEYITEM_OBTAINED              = 6579,  -- Obtained key item: <keyitem>.
        NOTHING_OUT_OF_ORDINARY       = 6590,  -- There is nothing out of the ordinary here.
        FELLOW_MESSAGE_OFFSET         = 6605,  -- I'm ready. I suppose.
        CRUOR_TOTAL                   = 7174,  -- Obtained <number> cruor. (Total: <number>)
        CARRIED_OVER_POINTS           = 7187,  -- You have carried over <number> login point[/s].
        LOGIN_CAMPAIGN_UNDERWAY       = 7188,  -- The [/January/February/March/April/May/June/July/August/September/October/November/December] <number> Login Campaign is currently underway!
        LOGIN_NUMBER                  = 7189,  -- In celebration of your most recent login (login no. <number>), we have provided you with <number> points! You currently have a total of <number> points.
        MEMBERS_LEVELS_ARE_RESTRICTED = 7209,  -- Your party is unable to participate because certain members' levels are restricted.
        FISHING_MESSAGE_OFFSET        = 7254,  -- You can't fish here.
        DIG_THROW_AWAY                = 7267,  -- You dig up <item>, but your inventory is full. You regretfully throw the <item> away.
        FIND_NOTHING                  = 7269,  -- You dig and you dig, but find nothing.
        AMK_DIGGING_OFFSET            = 7335,  -- You spot some familiar footprints. You are convinced that your moogle friend has been digging in the immediate vicinity.
        FOUND_ITEM_WITH_EASE          = 7344,  -- It appears your chocobo found this item with ease.
        BEASTMEN_CACHE_OFFSET         = 7349,  -- You discover a cache of beastman resources and receive <number> conquest point[/s]!
        ALREADY_OBTAINED_TELE         = 7355,  -- You already possess the gate crystal for this telepoint.
        TELEPOINT_DISAPPEARED         = 7356,  -- The telepoint has disappeared...
        SIGN_1                        = 7430,  -- North: Meriphataud Mountains Northeast: Crag of Mea South: East Sarutabaruta
        SIGN_3                        = 7431,  -- North: Meriphataud Mountains East: Crag of Mea South: East Sarutabaruta
        SIGN_5                        = 7432,  -- North: Meriphataud Mountains East: Buburimu Peninsula South: East Sarutabaruta
        SIGN_7                        = 7433,  -- East: Buburimu Peninsula West: East Sarutabaruta
        BUD_BREAKS_OFF                = 7434,  -- The bud breaks off. You obtain <item>.
        POISONOUS_LOOKING_BUDS        = 7435,  -- The flowers have poisonous-looking buds.
        CANT_TAKE_ANY_MORE            = 7436,  -- You can't take any more.
        MINING_IS_POSSIBLE_HERE       = 7457,  -- Mining is possible here if you have <item>.
        TELEPOINT_HAS_BEEN_SHATTERED  = 7531,  -- The telepoint has been shattered into a thousand pieces...
        SPROUT_LOOKS_WITHERED         = 7574,  -- There is something sprouting from the ground here. It looks a little withered.
        REPULSIVE_CREATURE_EMERGES    = 7575,  -- A repulsive creature emerges from the ground!
        SPROUT_DOES_NOT_NEED_WATER    = 7576,  -- The sprout does not need any more water now.
        NOTHING_HAPPENS               = 7577,  -- Nothing happens.
        SPROUT_LOOKING_BETTER         = 7578,  -- The sprout is looking better.
        PLAYER_OBTAINS_ITEM           = 7583,  -- <name> obtains <item>!
        UNABLE_TO_OBTAIN_ITEM         = 7584,  -- You were unable to obtain the item.
        PLAYER_OBTAINS_TEMP_ITEM      = 7585,  -- <name> obtains the temporary item: <item>!
        ALREADY_POSSESS_TEMP          = 7586,  -- You already possess that temporary item.
        NO_COMBINATION                = 7591,  -- You were unable to enter a combination.
        VOIDWALKER_DESPAWN            = 7622,  -- The monster fades before your eyes, a look of disappointment on its face.
        UNITY_WANTED_BATTLE_INTERACT  = 7653,  -- Those who have accepted % must pay # Unity accolades to participate. The content for this Wanted battle is #. [Ready to begin?/You do not have the appropriate object set, so your rewards will be limited.]
        TIME_ELAPSED                  = 7731,  -- Time elapsed: <number> [hour/hours] (Vana'diel time) <number> [minute/minutes] and <number> [second/seconds] (Earth time)
        REGIME_REGISTERED             = 9843,  -- New training regime registered!
        VOIDWALKER_NO_MOB             = 11016, -- The <keyitem> quivers ever so slightly, but emits no light. There seem to be no monsters in the area.
        VOIDWALKER_MOB_TOO_FAR        = 11017, -- The <keyitem> quivers ever so slightly and emits a faint light. There seem to be no monsters in the immediate vicinity.
        VOIDWALKER_MOB_HINT           = 11018, -- The <keyitem> resonates [feebly/softly/solidly/strongly/very strongly/furiously], sending a radiant beam of light lancing towards a spot roughly <number> [yalm/yalms] [east/southeast/south/southwest/west/northwest/north/northeast] of here.
        VOIDWALKER_SPAWN_MOB          = 11019, -- A monster materializes out of nowhere!
        VOIDWALKER_UPGRADE_KI_1       = 11021, -- The <keyitem> takes on a slightly deeper hue and becomes <keyitem>!
        VOIDWALKER_UPGRADE_KI_2       = 11022, -- The <keyitem> takes on a deeper, richer hue and becomes <keyitem>!
        VOIDWALKER_BREAK_KI           = 11023, -- The <keyitem> shatters into tiny fragments.
        VOIDWALKER_OBTAIN_KI          = 11024, -- Obtained key item: <keyitem>!
        FOUNT_PALPABLE_FORCE          = 11941, -- A palpable force wells up slowly from beneath the surface...
        FOUNT_ALREADY_RECORDED        = 11942, -- This geomagnetic fount has already been recorded.
        FOUNT_ATTUNED                 = 11946, -- Your <keyitem> has been attuned to a geomagnetic fount[ in West Ronfaure/ in North Gustaberg/ in West Sarutabaruta/ in La Theine Plateau/ in the Konschtat Highlands/ in Tahrongi Canyon/ in Jugner Forest/ in the Pashhow Marshlands/ in the Meriphataud Mountains/ in Attohwa Chasm/ in Uleguerand Range]!
        MAY_NOW_TRAVEL                = 11949, -- You may now travel to [West Ronfaure/North Gustaberg/West Sarutabaruta/La Theine Plateau/the Konschtat Highlands/Tahrongi Canyon/Jugner Forest/the Pashhow Marshlands/the Meriphataud Mountains/Attohwa Chasm/Uleguerand Range] via waypoints!
        LEARNS_SPELL                  = 11951, -- <name> learns <spell>!
        UNCANNY_SENSATION             = 11953, -- You are assaulted by an uncanny sensation.
        COMMON_SENSE_SURVIVAL         = 11960, -- It appears that you have arrived at a new survival guide provided by the Adventurers' Mutual Aid Network. Common sense dictates that you should now be able to teleport here from similar tomes throughout the world.
    },
    mob =
    {
        SERPOPARD_ISHTAR = GetTableOfIDs('Serpopard_Ishtar'),
        HERBAGE_HUNTER   = GetFirstID('Herbage_Hunter'),
        HABROK           = GetFirstID('Habrok'),
        YARA_MA_YHA_WHO  = GetFirstID('Yara_Ma_Yha_Who'),

        VOIDWALKER =
        {
            [xi.keyItem.CLEAR_ABYSSITE] =
            {
                17256918, -- Prickly Sheep
                17256917, -- Prickly Sheep
                17256916, -- Prickly Sheep
                17256915, -- Prickly Sheep
                17256914,  -- Void Hare
                17256913,  -- Void Hare
                17256912,  -- Void Hare
                17256911,  -- Void Hare
            },

            [xi.keyItem.COLORFUL_ABYSSITE] =
            {
                17256910, -- Chesma
                17256909, -- Tammuz
            },

            [xi.keyItem.GREY_ABYSSITE] =
            {
                17256908, -- Dawon
            },

            [xi.keyItem.BLACK_ABYSSITE] =
            {
                17256907, -- Yilbegan
            }
        }
    },

    npc =
    {
        SIGNPOST_OFFSET = GetFirstID('Signpost'),
        EXCAVATION      = GetTableOfIDs('Excavation_Point'),
    },
}

return zones[xi.zone.TAHRONGI_CANYON]
