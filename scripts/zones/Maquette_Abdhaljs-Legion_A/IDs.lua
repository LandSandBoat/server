-----------------------------------
-- Area: Maquette_Abdhaljs-Legion_A
-----------------------------------
zones = zones or {}

zones[xi.zone.MAQUETTE_ABDHALJS_LEGION_A] =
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
        LEGION_POINTS_OBTAINED        = 7070, -- <player> obtains <number> Legion point[/s]. (Total: <number>)
        ENTERING_HALL                 = 7078, -- Entering the Hall of [An/Ki/Im/Muru/Mul]...
        BATTLE_BEGINS                 = 7079, -- Your battle against the enemy legions shall now begin. This battle will test your powers of [destruction./adaptation./observation./] Ready yourselves,
        TIME_EXPIRED                  = 7085, -- Your time has expired for this Legion battle. Exiting the battlefield...
        TIME_TO_COMPLETE              = 7086, -- You have <number> [minute/minutes] (Earth time) to complete the battle.
        BATTLE_CONCLUDED              = 7097, -- The Legion battle has concluded. You will automatically exit the antechamber in <number> minute[/s].
    },
    mob =
    {
    },
    npc =
    {
        ANTECHAMBER_PORTAL = GetFirstID('Legion_Portal') + 1,
        HALL_PORTAL        = GetFirstID('Legion_Portal'),
        LEGION_TOME        = GetFirstID('Legion_Tome'),
    },
}

return zones[xi.zone.MAQUETTE_ABDHALJS_LEGION_A]
