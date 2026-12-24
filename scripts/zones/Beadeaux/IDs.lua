-----------------------------------
-- Area: Beadeaux
-----------------------------------
zones = zones or {}

zones[xi.zone.BEADEAUX] =
{
    text =
    {
        ITEM_CANNOT_BE_OBTAINED            = 6387, -- You cannot obtain the <item>. Come back after sorting your inventory.
        ITEM_OBTAINED                      = 6395, -- Obtained: <item>.
        GIL_OBTAINED                       = 6396, -- Obtained <number> gil.
        KEYITEM_OBTAINED                   = 6398, -- Obtained key item: <keyitem>.
        NOT_ENOUGH_GIL                     = 6400, -- You do not have enough gil.
        ITEMS_OBTAINED                     = 6404, -- You obtain <number> <item>!
        NOTHING_OUT_OF_ORDINARY            = 6409, -- There is nothing out of the ordinary here.
        FELLOW_MESSAGE_OFFSET              = 6424, -- I'm ready. I suppose.
        CARRIED_OVER_POINTS                = 7006, -- You have carried over <number> login point[/s].
        LOGIN_CAMPAIGN_UNDERWAY            = 7007, -- The [/January/February/March/April/May/June/July/August/September/October/November/December] <number> Login Campaign is currently underway!
        LOGIN_NUMBER                       = 7008, -- In celebration of your most recent login (login no. <number>), we have provided you with <number> points! You currently have a total of <number> points.
        MEMBERS_LEVELS_ARE_RESTRICTED      = 7028, -- Your party is unable to participate because certain members' levels are restricted.
        CONQUEST_BASE                      = 7073, -- Tallying conquest results...
        REGION_POINTS_SANDORIA             = 7138, -- San d'Oria's region points have increased!
        LOCKED_DOOR_QUADAV_HAS_KEY         = 7236, -- It is locked tight, but has what looks like a keyhole. Maybe one of the Quadav here has the key.
        FEEL_COLD                          = 7358, -- You feel cold...
        FEEL_NUMB                          = 7359, -- You feel extremely numb...
        TOO_HEAVY                          = 7360, -- Your body feels almost too heavy to move...
        LIGHT_HEADED                       = 7361, -- You feel a little light-headed...but only briefly.
        NORMAL_AGAIN                       = 7362, -- You feel normal again.
        YOU_CAN_NOW_BECOME_A_DARK_KNIGHT   = 7373, -- You can now become a dark knight!
        FOUL_SMELLING_SOIL_IS_SPILLING_OUT = 7374, -- Foul-smelling soil is spilling out.
        CHEST_UNLOCKED                     = 7384, -- You unlock the chest!
        HUURR                              = 7780, -- Hu-urr...!
        TAKEN_FROM_YOU                     = 7782, -- The <keyitem> is taken from you!
        QUADAV_ARE_ATTACKING               = 7783, -- The Quadav are attacking!
        FOUNT_PALPABLE_FORCE               = 7792,  -- A palpable force wells up slowly from beneath the surface...
        FOUNT_ALREADY_RECORDED             = 7793,  -- This geomagnetic fount has already been recorded.
        FOUNT_ATTUNED                      = 7798,  -- Your <keyitem> has been attuned to a geomagnetic fount[ in Davoi/ in Beadeaux/ in Castle Oztroja/ in the Quicksand Caves/ in Sea Serpent Grotto/ in the Temple of Uggalepih/ in the Boyahda Tree/ in Oldton Movalpolos/ in Riverne - Site #B01/ in Castle Zvahl Keep]!
        MAY_NOW_TRAVEL                     = 7801,  -- You may now travel to [Davoi/Beadeaux/Castle Oztroja/the Quicksand Caves/Sea Serpent Grotto/the Temple of Uggalepih/the Boyahda Tree/Oldton Movalpolos/Riverne - Site #B01/Castle Zvahl Keep] via waypoints!
        LEARNS_SPELL                       = 7802, -- <name> learns <spell>!
        UNCANNY_SENSATION                  = 7804, -- You are assaulted by an uncanny sensation.
        COMMON_SENSE_SURVIVAL              = 7811, -- It appears that you have arrived at a new survival guide provided by the Adventurers' Mutual Aid Network. Common sense dictates that you should now be able to teleport here from similar tomes throughout the world.
    },
    mob =
    {
        BI_GHO_HEADTAKER    = GetFirstID('BiGho_Headtaker'),
        DA_DHA_HUNDREDMASK  = GetFirstID('DaDha_Hundredmask'),
        GA_BHU_UNVANQUISHED = GetFirstID('GaBhu_Unvanquished'),
        GE_DHA_EVILEYE      = GetFirstID('GeDha_Evileye'),
        MAGNES_QUADAV_NM    = GetFirstID('Magnes_Quadav_NM'),
        NICKEL_QUADAV_NM    = GetFirstID('Nickel_Quadav_NM'),
        MIMIC               = GetFirstID('Mimic'),
        ZO_KHU_BLACKCLOUD   = GetFirstID('ZoKhu_Blackcloud'),
    },
    npc =
    {
        AFFLICTOR_BASE  = GetFirstID('The_Afflictor'),
        TREASURE_CHEST  = GetFirstID('Treasure_Chest'),
        TREASURE_COFFER = GetFirstID('Treasure_Coffer'),
        QM1             = GetFirstID('qm1'),
    },
}

return zones[xi.zone.BEADEAUX]
