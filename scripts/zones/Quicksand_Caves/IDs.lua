-----------------------------------
-- Area: Quicksand_Caves
-----------------------------------
zones = zones or {}

zones[xi.zone.QUICKSAND_CAVES] =
{
    text =
    {
        ITEM_CANNOT_BE_OBTAINED       = 6387,  -- You cannot obtain the <item>. Come back after sorting your inventory.
        ITEM_OBTAINED                 = 6395,  -- Obtained: <item>.
        GIL_OBTAINED                  = 6396,  -- Obtained <number> gil.
        KEYITEM_OBTAINED              = 6398,  -- Obtained key item: <keyitem>.
        NOTHING_OUT_OF_ORDINARY       = 6409,  -- There is nothing out of the ordinary here.
        SENSE_OF_FOREBODING           = 6410,  -- You are suddenly overcome with a sense of foreboding...
        NOW_IS_NOT_THE_TIME           = 6411,  -- Now is not the time for that!
        FELLOW_MESSAGE_OFFSET         = 6424,  -- I'm ready. I suppose.
        CARRIED_OVER_POINTS           = 7006,  -- You have carried over <number> login point[/s].
        LOGIN_CAMPAIGN_UNDERWAY       = 7007,  -- The [/January/February/March/April/May/June/July/August/September/October/November/December] <number> Login Campaign is currently underway!
        LOGIN_NUMBER                  = 7008,  -- In celebration of your most recent login (login no. <number>), we have provided you with <number> points! You currently have a total of <number> points.
        MEMBERS_LEVELS_ARE_RESTRICTED = 7028,  -- Your party is unable to participate because certain members' levels are restricted.
        CONQUEST_BASE                 = 7073,  -- Tallying conquest results...
        REGION_POINTS_SANDORIA        = 7138,  -- San d'Oria's region points have increased!
        FISHING_MESSAGE_OFFSET        = 7232,  -- You can't fish here.
        CHEST_UNLOCKED                = 7341,  -- You unlock the chest!
        DOOR_FIRMLY_SHUT              = 7349,  -- The door is firmly shut.
        ANCIENT_LETTERS_UNREAD        = 7358,  -- Ancient letters are carved here, but you are unable to read them.
        POOL_OF_WATER                 = 7381,  -- It is a pool of water.
        SENSE_SOMETHING_EVIL          = 7382,  -- You sense something evil.
        YOU_FIND_NOTHING_OUT          = 7383,  -- You find nothing out of the ordinary.
        YOU_FIND_NOTHING              = 7384,  -- You find nothing.
        MUST_MOVE_CLOSER              = 7385,  -- You must move closer to pick it up.
        THIS_IS_NOT_THE_TIME          = 7386,  -- This is not the time for that!
        FAINT_TRACES_OF_MAGIC         = 7387,  -- You sense faint traces of magic force.
        SOMETHING_ATTACKING_YOU       = 7388,  -- Something is attacking from behind you!
        SOMETHING_IS_BURIED           = 7389,  -- Something is buried in this fallen pillar.
        SENSE_OMINOUS_PRESENCE        = 7393,  -- You sense an ominous presence...
        GRANT_YOU_EASY_ENTRANCE       = 7424,  -- This <keyitem> should grant you easy entrance to your destination. I haven't a clue what you plan to do there, but...good luck! I'd accompany you, but I'm kind of...stuck here, you see. Oh ho...
        PLAYER_OBTAINS_ITEM           = 8301,  -- <name> obtains <item>!
        UNABLE_TO_OBTAIN_ITEM         = 8302,  -- You were unable to obtain the item.
        PLAYER_OBTAINS_TEMP_ITEM      = 8303,  -- <name> obtains the temporary item: <item>!
        ALREADY_POSSESS_TEMP          = 8304,  -- You already possess that temporary item.
        NO_COMBINATION                = 8309,  -- You were unable to enter a combination.
        REGIME_REGISTERED             = 10387, -- New training regime registered!
        FOUNT_PALPABLE_FORCE          = 11437, -- A palpable force wells up slowly from beneath the surface...
        FOUNT_ALREADY_RECORDED        = 11438, -- This geomagnetic fount has already been recorded.
        FOUNT_ATTUNED                 = 11443, -- Your <keyitem> has been attuned to a geomagnetic fount[ in Davoi/ in Beadeaux/ in Castle Oztroja/ in the Quicksand Caves/ in Sea Serpent Grotto/ in the Temple of Uggalepih/ in the Boyahda Tree/ in Oldton Movalpolos/ in Riverne - Site #B01/ in Castle Zvahl Keep]!
        MAY_NOW_TRAVEL                = 11446, -- You may now travel to [Davoi/Beadeaux/Castle Oztroja/the Quicksand Caves/Sea Serpent Grotto/the Temple of Uggalepih/the Boyahda Tree/Oldton Movalpolos/Riverne - Site #B01/Castle Zvahl Keep] via waypoints!
        HOMEPOINT_SET                 = 11449, -- Home point set!
        UNITY_WANTED_BATTLE_INTERACT  = 11507, -- Those who have accepted % must pay # Unity accolades to participate. The content for this Wanted battle is #. [Ready to begin?/You do not have the appropriate object set, so your rewards will be limited.]
    },
    mob =
    {
        SAGITTARIUS_X_XIII    = GetFirstID('Sagittarius_X-XIII'),
        NUSSKNACKER           = GetFirstID('Nussknacker'),
        CENTURIO_X_I          = GetFirstID('Centurio_X-I'),
        ANTICAN_MAGISTER      = GetFirstID('Antican_Magister'),
        ANTICAN_PRAEFECTUS    = GetFirstID('Antican_Praefectus'),
        ANTICAN_PROCONSUL     = GetFirstID('Antican_Proconsul'),
        DIAMOND_DAIG          = GetFirstID('Diamond_Daig'),
        ANTICAN_TRIBUNUS      = GetFirstID('Antican_Tribunus'),
        TRIARIUS_X_XV         = GetFirstID('Triarius_X-XV'),
        HASTATUS_XI_XII       = GetFirstID('Hastatus_XI-XII'),
        SABOTENDER_BAILARIN   = GetFirstID('Sabotender_Bailarin'),
        SABOTENDER_BAILARINA  = GetFirstID('Sabotender_Bailarina'),
        VALOR                 = GetFirstID('Valor'),
        HONOR                 = GetFirstID('Honor'),
        CENTURIO_IV_VII       = GetFirstID('Centurio_IV-VII'),
        TRIARIUS_IV_XIV       = GetFirstID('Triarius_IV-XIV'),
        PRINCEPS_IV_XLV       = GetFirstID('Princeps_IV-XLV'),
        MIMIC                 = GetFirstID('Mimic'),
        ANCIENT_VESSEL        = GetFirstID('Ancient_Vessel'),
        TRIBUNUS_VII_I        = GetFirstID('Tribunus_VII-I'),
        GIRTABLULU            = GetFirstID('Girtablulu'),
    },
    npc =
    {
        ANTICAN_TAG_POSITIONS =
        {
            [1] = { 590.000,  -6.600, -663.000 },
            [2] = { 748.000,   2.000, -570.000 },
            [3] = { 479.000, -14.000, -815.000 },
            [4] = { 814.000, -14.000, -761.000 },
        },

        ORNATE_DOOR_OFFSET     = GetFirstID('_5s0'),
        CHAINS_THAT_BIND_US_QM = GetFirstID('qm6'),
        TREASURE_COFFER        = GetFirstID('Treasure_Coffer'),
        ANTICAN_TAG_QM         = GetFirstID('qm25'),
        QM_AMK                 = GetTableOfIDs('qm_amk'),
    },
}

return zones[xi.zone.QUICKSAND_CAVES]
