-----------------------------------
-- Area: Castle_Zvahl_Keep
-----------------------------------
zones = zones or {}

zones[xi.zone.CASTLE_ZVAHL_KEEP] =
{
    text =
    {
        CONQUEST_BASE                 = 0,    -- Tallying conquest results...
        REGION_POINTS_SANDORIA        = 65,   -- San d'Oria's region points have increased!
        ITEM_CANNOT_BE_OBTAINED       = 6546, -- You cannot obtain the <item>. Come back after sorting your inventory.
        ITEM_OBTAINED                 = 6554, -- Obtained: <item>.
        GIL_OBTAINED                  = 6555, -- Obtained <number> gil.
        KEYITEM_OBTAINED              = 6557, -- Obtained key item: <keyitem>.
        NOTHING_OUT_OF_ORDINARY       = 6568, -- There is nothing out of the ordinary here.
        FELLOW_MESSAGE_OFFSET         = 6583, -- I'm ready. I suppose.
        CARRIED_OVER_POINTS           = 7165, -- You have carried over <number> login point[/s].
        LOGIN_CAMPAIGN_UNDERWAY       = 7166, -- The [/January/February/March/April/May/June/July/August/September/October/November/December] <number> Login Campaign is currently underway!
        LOGIN_NUMBER                  = 7167, -- In celebration of your most recent login (login no. <number>), we have provided you with <number> points! You currently have a total of <number> points.
        MEMBERS_LEVELS_ARE_RESTRICTED = 7187, -- Your party is unable to participate because certain members' levels are restricted.
        CHEST_UNLOCKED                = 7247, -- You unlock the chest!
        ITEMS_ITEMS_LA_LA             = 7256, -- You can hear a strange voice... Items, items, la la la la la
        GOBLIN_SLIPPED_AWAY           = 7262, -- The Goblin slipped away when you were not looking...
        FOUNT_PALPABLE_FORCE          = 7293,  -- A palpable force wells up slowly from beneath the surface...
        FOUNT_ALREADY_RECORDED        = 7294,  -- This geomagnetic fount has already been recorded.
        FOUNT_ATTUNED                 = 7299,  -- Your <keyitem> has been attuned to a geomagnetic fount[ in Davoi/ in Beadeaux/ in Castle Oztroja/ in the Quicksand Caves/ in Sea Serpent Grotto/ in the Temple of Uggalepih/ in the Boyahda Tree/ in Oldton Movalpolos/ in Riverne - Site #B01/ in Castle Zvahl Keep]!
        MAY_NOW_TRAVEL                = 7302,  -- You may now travel to [Davoi/Beadeaux/Castle Oztroja/the Quicksand Caves/Sea Serpent Grotto/the Temple of Uggalepih/the Boyahda Tree/Oldton Movalpolos/Riverne - Site #B01/Castle Zvahl Keep] via waypoints!
        HOMEPOINT_SET                 = 7305, -- Home point set!
    },
    mob =
    {
        BARON_VAPULA   = GetFirstID('Baron_Vapula'),
        BARONET_ROMWE  = GetFirstID('Baronet_Romwe'),
        COUNT_BIFRONS  = GetFirstID('Count_Bifrons'),
        VISCOUNT_MORAX = GetFirstID('Viscount_Morax'),
    },
    npc =
    {
        TREASURE_CHEST = GetFirstID('Treasure_Chest'),
        CRAGGY_PILLAR  = GetTableOfIDs('Craggy_Pillar'),
        TELE_CENTER    = GetFirstID('_4iy'),
        TELE_NW        = GetFirstID('_4iu'),
        TELE_SW        = GetFirstID('_4iv'),
        TELE_NE        = GetFirstID('_4iw'),
        TELE_SE        = GetFirstID('_4ix'),
        TELE_N         = GetFirstID('_4is'),
        TELE_S         = GetFirstID('_4ir'),
        TELE_HIDDEN    = GetFirstID('_4it'),
    },
}

return zones[xi.zone.CASTLE_ZVAHL_KEEP]
