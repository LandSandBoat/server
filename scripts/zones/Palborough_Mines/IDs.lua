-----------------------------------
-- Area: Palborough Mines (143)
-----------------------------------
zones = zones or {}

zones[xi.zone.PALBOROUGH_MINES] =
{
    text =
    {
        ITEM_CANNOT_BE_OBTAINED            = 6387, -- You cannot obtain the <item>. Come back after sorting your inventory.
        ITEM_OBTAINED                      = 6395, -- Obtained: <item>.
        GIL_OBTAINED                       = 6396, -- Obtained <number> gil.
        KEYITEM_OBTAINED                   = 6398, -- Obtained key item: <keyitem>.
        NOTHING_OUT_OF_ORDINARY            = 6409, -- There is nothing out of the ordinary here.
        SENSE_OF_FOREBODING                = 6410, -- You are suddenly overcome with a sense of foreboding...
        FELLOW_MESSAGE_OFFSET              = 6424, -- I'm ready. I suppose.
        CARRIED_OVER_POINTS                = 7006, -- You have carried over <number> login point[/s].
        LOGIN_CAMPAIGN_UNDERWAY            = 7007, -- The [/January/February/March/April/May/June/July/August/September/October/November/December] <number> Login Campaign is currently underway!
        LOGIN_NUMBER                       = 7008, -- In celebration of your most recent login (login no. <number>), we have provided you with <number> points! You currently have a total of <number> points.
        GEOMAGNETRON_ATTUNED               = 7017, -- Your <keyitem> has been attuned to a geomagnetic fount in the corresponding locale.
        MEMBERS_LEVELS_ARE_RESTRICTED      = 7028, -- Your party is unable to participate because certain members' levels are restricted.
        CONQUEST_BASE                      = 7073, -- Tallying conquest results...
        FISHING_MESSAGE_OFFSET             = 7232, -- You can't fish here.
        THE_MACHINE_SEEMS_TO_BE_WORKING    = 7393, -- The machine seems to be working, but you cannot discern its purpose.
        SOMETHING_FALLS_OUT_OF_THE_MACHINE = 7396, -- Something falls out of the machine!
        YOU_CANT_CARRY_ANY_MORE_ITEMS      = 7399, -- There seems to be more left in the machine, but you can't carry any more items.
        MINING_IS_POSSIBLE_HERE            = 7420, -- Mining is possible here if you have <item>.
        CHEST_UNLOCKED                     = 7435, -- You unlock the chest!
        HOMEPOINT_SET                      = 7482, -- Home point set!
    },
    mob =
    {
        BU_GHI_HOWLBLADE  = GetFirstID('BuGhi_Howlblade'),
        ZI_GHI_BONEEATER  = GetFirstID('ZiGhi_Boneeater'),
        BEHYA_HUNDREDWALL = GetFirstID('BeHya_Hundredwall'),
        NI_GHU_NESTFENDER = GetFirstID('NiGhu_Nestfender'),
    },
    npc =
    {
        RAFT_GATE_SOUTH   = GetFirstID('_3z1'),
        RAFT_GATE_NORTH   = GetFirstID('_3z0'),
        RAFT_LEVER_SOUTH  = GetFirstID('_3z2'),
        RAFT_LEVER_NORTH  = GetFirstID('_3z3'),
        RAFT_SOUTH        = GetFirstID('_3zc'),
        RAFT_NORTH        = GetFirstID('_3zb'),
        RAFT_TUNNEL_SOUTH = GetFirstID('_3zx'),
        RAFT_TUNNEL_NORTH = GetFirstID('_3zy'),
        TREASURE_CHEST    = GetFirstID('Treasure_Chest'),
        MINING            = GetTableOfIDs('Mining_Point'),
    },
}

return zones[xi.zone.PALBOROUGH_MINES]
