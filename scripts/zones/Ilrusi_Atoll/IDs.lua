-----------------------------------
-- Area: Ilrusi_Atoll
-----------------------------------
zones = zones or {}

zones[xi.zone.ILRUSI_ATOLL] =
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
        PLAYER_OBTAINS_ITEM           = 7332, -- <name> obtains <item>!
        ASSAULT_START_OFFSET          = 7467, -- Max MP Down removed for <name>.
        ASSAULT_41_START              = 7478, -- Commencing <assault>! Objective: Rescue the agent
        ASSAULT_42_START              = 7479, -- Commencing <assault>! Objective: Destroy the assassins
        ASSAULT_43_START              = 7480, -- Commencing <assault>! Objective: Defeat Sagelord Molaal Ja
        ASSAULT_44_START              = 7481, -- Commencing <assault>! Objective: Steal the supplies
        ASSAULT_45_START              = 7482, -- Commencing <assault>! Objective: Apprehend the spy
        ASSAULT_46_START              = 7483, -- Commencing <assault>! Objective: Recover the treasure
        ASSAULT_47_START              = 7484, -- Commencing <assault>! Objective: Annihilate the enemy
        ASSAULT_48_START              = 7485, -- Commencing <assault>! Objective: Neutralize the marids
        ASSAULT_49_START              = 7486, -- Commencing <assault>! Objective: Gather pathological data
        ASSAULT_50_START              = 7487, -- Commencing <assault>! Objective: Defeat Orochi
        TIME_TO_COMPLETE              = 7528, -- You have <number> [minute/minutes] (Earth time) to complete this mission.
        MISSION_FAILED                = 7529, -- The mission has failed. Leaving area.
        RUNE_UNLOCKED_POS             = 7530, -- Mission objective completed. Unlocking Rune of Release ([A/B/C/D/E/F/G/H/I/J/K/L/M/N/O/P/Q/R/S/T/U/V/W/X/Y/Z]-<number>).
        RUNE_UNLOCKED                 = 7531, -- Mission objective completed. Unlocking Rune of Release.
        ASSAULT_POINTS_OBTAINED       = 7532, -- You gain <number> [Assault point/Assault points]!
        TIME_REMAINING_MINUTES        = 7533, -- Time remaining: <number> [minute/minutes] (Earth time).
        TIME_REMAINING_SECONDS        = 7534, -- Time remaining: <number> [second/seconds] (Earth time).
        PARTY_FALLEN                  = 7536, -- All party members have fallen in battle. Mission failure in <number> [minute/minutes].
        MUST_BE_CLOSER_TO_OPEN_CHEST  = 7545, -- You must be closer to the chest to open it.
        CHEST                         = 7546, -- The chest contains...
        GOLDEN                        = 7547, -- ...a golden figurehead!
    },
    mob =
    {
        -- Golden Salvage.
        CURSED_CHEST    = GetFirstID('Cursed_Chest'),

        -- Extermination.
        CARRION_OFFSET  = GetFirstID('Carrion_Crab'),
        UNDEAD_CRAB     = GetFirstID('Undead_Crab'),
        UNDEAD_LEECH    = GetFirstID('Undead_Leech'),
        UNDEAD_SLIME    = GetFirstID('Undead_Slime'),
        UNDEAD_TOAD     = GetFirstID('Undead_Toad'),
    },

    npc =
    {
        ANCIENT_LOCKBOX            = GetFirstID('Ancient_Lockbox'),
        CURSED_CHEST_OFFSET        = GetFirstID('Cursed_Chest'),
        RUNE_OF_RELEASE            = GetFirstID('Rune_of_Release'),
    },
}

return zones[xi.zone.ILRUSI_ATOLL]
