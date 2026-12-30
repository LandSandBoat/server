-----------------------------------
-- Ballista License (Windurst)
-----------------------------------
-- !setplayernation 2
-- !setrank <name> 3
-- Mhabi_Molkot      : !pos -3.767 0.499 23.920 242
-- Kupipi            : !pos 2.050 0.000 32.400 242
-- Excenmille        : !pos -229.344 7.999 22.976 231
-- Great Hall door   : !pos 0.000 -3.151 17.000 233
-- Invincible_Shield : !pos -51.083 -10.000 2.126 237
-- President's door  : !pos 95.624 -21.702 0.006 237
-----------------------------------
require('scripts/globals/conflict/license_quest')

local quest = HiddenQuest:new('BallistaLicenseWindurst')

quest.reward =
{
    keyItem = xi.keyItem.BALLISTA_LICENSE,
}

xi.conflict.licenseQuest(quest,
{
    nation   = xi.nation.WINDURST,
    offer    = 413,
    reOffer  = 414,
    carrying = 415,
    reported = 419,
    received = 426,
    visits   =
    {
        {
            nation   = xi.nation.SANDORIA,
            letter   = xi.keyItem.LETTER_TO_THE_SAN_CONFLICT_CMD2,
            received = 72,
            handOver = 28,
        },
        {
            nation   = xi.nation.BASTOK,
            letter   = xi.keyItem.LETTER_TO_THE_BAS_CONFLICT_CMD2,
            received = 829,
            handOver = 823,
        },
    },
})

return quest
