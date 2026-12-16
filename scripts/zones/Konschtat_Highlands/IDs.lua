-----------------------------------
-- Area: Konschtat_Highlands
-----------------------------------
zones = zones or {}

zones[xi.zone.KONSCHTAT_HIGHLANDS] =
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
        DIG_THROW_AWAY                = 7249,  -- You dig up <item>, but your inventory is full. You regretfully throw the <item> away.
        FIND_NOTHING                  = 7251,  -- You dig and you dig, but find nothing.
        AMK_DIGGING_OFFSET            = 7317,  -- You spot some familiar footprints. You are convinced that your moogle friend has been digging in the immediate vicinity.
        FOUND_ITEM_WITH_EASE          = 7326,  -- It appears your chocobo found this item with ease.
        BEASTMEN_CACHE_OFFSET         = 7331,  -- You discover a cache of beastman resources and receive <number> conquest point[/s]!
        SIGNPOST                      = 7408,  -- North: Valkurm Dunes South: North Gustaberg East: Gusgen Mines, Pashhow Marshlands
        SIGNPOST2                     = 7409,  -- North: Pashhow Marshlands West: Valkurm Dunes, North Gustaberg Southeast: Gusgen Mines
        SIGNPOST3_DIALOG_1            = 7410,  -- North: Valkurm Dunes South: To Gustaberg
        SIGNPOST3_DIALOG_2            = 7411,  -- You see something stuck behind the signpost.
        SOMETHING_BURIED_HERE         = 7412,  -- Something has been buried here.
        THOUGHT_YOU_SAW_SOMETHING     = 7413,  -- You thought you saw something, but find nothing.
        BLACKENED_SPOT_ON_GROUND      = 7461,  -- There is a blackened spot on the ground...
        BLACKENED_SHOULD_PLACE        = 7462,  -- This is the blackened spot you were told about. You should place <item> here.
        PLACE_BLACKENED_SPOT          = 7463,  -- You place <item> on the blackened spot.
        BLACKENED_NOTHING_HAPPENS     = 7464,  -- You place <item> on the blackened spot, but nothing happens.
        BLACKENED_MUST_BE_CLOSER      = 7465,  -- You have to be closer to place anything on the blackened spot.
        NOT_THE_TIME_FOR_THAT         = 7474,  -- This is not the time for that!
        GIMME_EVERYTHING_YA_GOT       = 7475,  -- Gimme everything ya got in your bag.
        TELEPOINT_HAS_BEEN_SHATTERED  = 7501,  -- The telepoint has been shattered into a thousand pieces...
        TIME_ELAPSED                  = 7557,  -- Time elapsed: <number> [hour/hours] (Vana'diel time) <number> [minute/minutes] and <number> [second/seconds] (Earth time)
        MEMORIES_SEALED_OFF           = 7614,  -- A portion of your memories has been sealed off.
        PLAYER_OBTAINS_ITEM           = 7619,  -- <name> obtains <item>!
        UNABLE_TO_OBTAIN_ITEM         = 7620,  -- You were unable to obtain the item.
        PLAYER_OBTAINS_TEMP_ITEM      = 7621,  -- <name> obtains the temporary item: <item>!
        ALREADY_POSSESS_TEMP          = 7622,  -- You already possess that temporary item.
        NO_COMBINATION                = 7627,  -- You were unable to enter a combination.
        VOIDWALKER_DESPAWN            = 7658,  -- The monster fades before your eyes, a look of disappointment on its face.
        UNITY_WANTED_BATTLE_INTERACT  = 7689,  -- Those who have accepted % must pay # Unity accolades to participate. The content for this Wanted battle is #. [Ready to begin?/You do not have the appropriate object set, so your rewards will be limited.]
        REGIME_REGISTERED             = 9805,  -- New training regime registered!
        VOIDWALKER_NO_MOB             = 10978, -- The <keyitem> quivers ever so slightly, but emits no light. There seem to be no monsters in the area.
        VOIDWALKER_MOB_TOO_FAR        = 10979, -- The <keyitem> quivers ever so slightly and emits a faint light. There seem to be no monsters in the immediate vicinity.
        VOIDWALKER_MOB_HINT           = 10980, -- The <keyitem> resonates [feebly/softly/solidly/strongly/very strongly/furiously], sending a radiant beam of light lancing towards a spot roughly <number> [yalm/yalms] [east/southeast/south/southwest/west/northwest/north/northeast] of here.
        VOIDWALKER_SPAWN_MOB          = 10981, -- A monster materializes out of nowhere!
        VOIDWALKER_UPGRADE_KI_1       = 10983, -- The <keyitem> takes on a slightly deeper hue and becomes <keyitem>!
        VOIDWALKER_UPGRADE_KI_2       = 10984, -- The <keyitem> takes on a deeper, richer hue and becomes <keyitem>!
        VOIDWALKER_BREAK_KI           = 10985, -- The <keyitem> shatters into tiny fragments.
        VOIDWALKER_OBTAIN_KI          = 10986, -- Obtained key item: <keyitem>!
        FOUNT_PALPABLE_FORCE          = 11912, -- A palpable force wells up slowly from beneath the surface...
        FOUNT_ALREADY_RECORDED        = 11913, -- This geomagnetic fount has already been recorded.
        FOUNT_ATTUNED                 = 11917, -- Your <keyitem> has been attuned to a geomagnetic fount[ in West Ronfaure/ in North Gustaberg/ in West Sarutabaruta/ in La Theine Plateau/ in the Konschtat Highlands/ in Tahrongi Canyon/ in Jugner Forest/ in the Pashhow Marshlands/ in the Meriphataud Mountains/ in Attohwa Chasm/ in Uleguerand Range]!
        MAY_NOW_TRAVEL                = 11920, -- You may now travel to [West Ronfaure/North Gustaberg/West Sarutabaruta/La Theine Plateau/the Konschtat Highlands/Tahrongi Canyon/Jugner Forest/the Pashhow Marshlands/the Meriphataud Mountains/Attohwa Chasm/Uleguerand Range] via waypoints!
        LEARNS_SPELL                  = 11922, -- <name> learns <spell>!
        UNCANNY_SENSATION             = 11924, -- You are assaulted by an uncanny sensation.
        COMMON_SENSE_SURVIVAL         = 11931, -- It appears that you have arrived at a new survival guide provided by the Adventurers' Mutual Aid Network. Common sense dictates that you should now be able to teleport here from similar tomes throughout the world.
    },
    mob =
    {
        BENDIGEIT_VRAN = GetFirstID('Bendigeit_Vran'),
        FORGER         = GetFirstID('Forger'),
        HATY           = GetFirstID('Haty'),
        RAMPAGING_RAM  = GetFirstID('Rampaging_Ram'),
        STEELFLEECE    = GetFirstID('Steelfleece_Baldarich'),
        STRAY_MARY     = GetTableOfIDs('Stray_Mary'), -- 2 NMs
        TREMOR_RAM     = GetTableOfIDs('Tremor_Ram'),

        VOIDWALKER =
        {
            [xi.keyItem.CLEAR_ABYSSITE] =
            {
                17220019, -- Prickly Sheep
                17220018, -- Prickly Sheep
                17220017, -- Prickly Sheep
                17220016, -- Prickly Sheep
                17220015, -- Void Hare
                17220014, -- Void Hare
                17220013, -- Void Hare
                17220012, -- Void Hare
            },

            [xi.keyItem.COLORFUL_ABYSSITE] =
            {
                17220011, -- Chesma
                17220010, -- Tammuz
            },

            [xi.keyItem.GREY_ABYSSITE] =
            {
                17220009, -- Dawon
            },

            [xi.keyItem.BLACK_ABYSSITE] =
            {
                17220008, -- Yilbegan
            }
        }
    },

    npc =
    {
    },
}

return zones[xi.zone.KONSCHTAT_HIGHLANDS]
