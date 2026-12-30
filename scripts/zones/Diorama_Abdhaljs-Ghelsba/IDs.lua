-----------------------------------
-- Area: Diorama_Abdhaljs-Ghelsba
-----------------------------------
zones = zones or {}

zones[xi.zone.DIORAMA_ABDHALJS_GHELSBA] =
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
        BALLISTA_OFFSET               = 7174, -- The IRNC welcomes all adventurers to participate in "Ballista"! If you think you've got what it takes, report immediately to the Herald in sector XXX!
        ENTRY_ACCEPTED                = 7819, -- Your[ / temporary ]application for entry into the [Wyverns/Griffons] has been accepted.
        NOT_ACCEPTING_ENTRIES         = 7825, -- I am not accepting entries for either team at this time.
        MINIMUM_LEVEL_DENIED          = 7827, -- The minimum level requirement is currently set at <number>. I'm sorry, but your entry is denied.
        NO_LONGER_MEMBER              = 7832, -- You are no longer a member of the [Wyverns/Griffons].
        DISCHARGE_DENIED              = 7833, -- Your request for a discharge was denied.
    },
    mob =
    {
    },
    npc =
    {
    },
}

return zones[xi.zone.DIORAMA_ABDHALJS_GHELSBA]
