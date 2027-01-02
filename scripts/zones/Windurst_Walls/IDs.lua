-----------------------------------
-- Area: Windurst_Walls
-----------------------------------
zones = zones or {}

zones[xi.zone.WINDURST_WALLS] =
{
    text =
    {
        CONQUEST_BASE                  = 0,     -- Tallying conquest results...
        ASSIST_CHANNEL                 = 6539,  -- You will be able to use the Assist Channel until #/#/# at #:# (JST).
        ITEM_CANNOT_BE_OBTAINED        = 6546,  -- You cannot obtain the <item>. Come back after sorting your inventory.
        FULL_INVENTORY_AFTER_TRADE     = 6550,  -- You cannot obtain the <item>. Try trading again after sorting your inventory.
        ITEM_OBTAINED                  = 6554,  -- Obtained: <item>.
        GIL_OBTAINED                   = 6555,  -- Obtained <number> gil.
        KEYITEM_OBTAINED               = 6557,  -- Obtained key item: <keyitem>.
        KEYITEM_LOST                   = 6558,  -- Lost key item: <keyitem>.
        NOT_HAVE_ENOUGH_GIL            = 6559,  -- You do not have enough gil.
        ITEMS_OBTAINED                 = 6563,  -- You obtain <number> <item>!
        ITEM_RETURNED                  = 6566,  -- The <item> is returned to you.
        YOU_MUST_WAIT_ANOTHER_N_DAYS   = 6590,  -- You must wait another <number> [day/days] to perform that action.
        CARRIED_OVER_POINTS            = 6593,  -- You have carried over <number> login point[/s].
        LOGIN_CAMPAIGN_UNDERWAY        = 6594,  -- The [/January/February/March/April/May/June/July/August/September/October/November/December] <number> Login Campaign is currently underway!
        LOGIN_NUMBER                   = 6595,  -- In celebration of your most recent login (login no. <number>), we have provided you with <number> points! You currently have a total of <number> points.
        MEMBERS_LEVELS_ARE_RESTRICTED  = 6615,  -- Your party is unable to participate because certain members' levels are restricted.
        YOU_LEARNED_TRUST              = 6617,  -- You learned Trust: <name>!
        HOMEPOINT_SET                  = 6662,  -- Home point set!
        YOU_ACCEPT_THE_MISSION         = 6755,  -- You have accepted the mission.
        MOG_LOCKER_OFFSET              = 6836,  -- Your Mog Locker lease is valid until <timestamp>, kupo.
        ITEM_DELIVERY_DIALOG           = 7003,  -- We can deliver goods to your residence or to the residences of your friends.
        FISHING_MESSAGE_OFFSET         = 7099,  -- You can't fish here.
        RECEIVE_BAYLD                  = 7197,  -- You receive <number> bayld!
        TITLE_CHANGE_SONG              = 7210,  -- <title>, a hero of our time! The name of <player> throughout the world will chime.
        DOORS_SEALED_SHUT              = 7775,  -- The doors are firmly sealed shut.
        DOOR_UNLOCKED                  = 7998,  -- The door is unlocked.
        MOGHOUSE_EXIT                  = 8232,  -- You have learned your way through the back alleys of Windurst! Now you can exit to any area from your residence.
        RECEIVED_CONQUEST_POINTS       = 8460,  -- You received <number> conquest points!
        SCAVNIX_SHOP_DIALOG            = 8716,  -- <Pshoooooowaaaaa> I'm goood Goblin from underwooorld. I find lotshhh of gooodieshhh. You want try shhhome chipshhh? Cheap for yooou.
        RETRIBUTION_LEARNED            = 9104,  -- You have learned the weapon skill Retribution!
        YOU_CANNOT_ENTER_DYNAMIS       = 9127,  -- You cannot enter Dynamis - [Dummy/San d'Oria/Bastok/Windurst/Jeuno/Beaucedine/Xarcabard/Valkurm/Buburimu/Qufim/Tavnazia] for <number> [day/days] (Vana'diel time).
        PLAYERS_HAVE_NOT_REACHED_LEVEL = 9129,  -- Players who have not reached level <number> are prohibited from entering Dynamis.
        DYNA_NPC_DEFAULT_MESSAGE       = 9141,  -- The strands of grass here have been tied together.
        IMPERIAL_STANDING_INCREASED    = 9662,  -- Your Imperial Standing has increased!
        EARNED_ALLIED_NOTES            = 9663,  -- You have earned <number> Allied Note[/s]!
        OBTAINED_GUILD_POINTS          = 9664,  -- Obtained: <number> guild points.
        MOG_HOUSE_NOT_OPEN             = 9702,  -- That Mog House is not currently open for visits.
        TEAR_IN_FABRIC_OF_SPACE        = 10877, -- There appears to be a tear in the fabric of space...
        UNABLE_RACE_CHANGE             = 11514, -- You were unable to use the specified appearance for your character.
        LINK_CONCIERGE_GOODBYE         = 11257, -- It was my pleasure to meet with you this fine day. May you encounter many friendly faces throughout your travels.
        LINK_CONCIERGE_ONE_PER_DAY     = 11261, -- In the interest of fairness, I am unable to distribute multiple linkpearls to someone on the same day. Please come back tomorrow.
        LINK_CONCIERGE_REGISTERED      = 11318, -- Your registration is officially complete.
        LINK_CONCIERGE_REGISTERED_2    = 11319, -- May your journeys lead you to many as-yet-unmet friends, and may the bonds you forge last a lifetime.
        LINK_CONCIERGE_LS_TAKEN        = 11320, -- Another member of that linkshell currently has an active registration. Please wait until that registration expires and try again.
    },
    mob =
    {
    },
    npc =
    {
        JUNA_MOSHAL = GetFirstID('Juna_Moshal'),
    },
}

return zones[xi.zone.WINDURST_WALLS]
