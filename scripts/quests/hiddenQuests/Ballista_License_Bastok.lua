-----------------------------------
-- Ballista License (Bastok)
-----------------------------------
-- !setplayernation 1
-- !setrank <name> 3
-- Invincible_Shield : !pos -51.083 -10.000 2.126 237
-- President's door  : !pos 95.624 -21.702 0.006 237
-- Excenmille        : !pos -229.344 7.999 22.976 231
-- Great Hall door   : !pos 0.000 -3.151 17.000 233
-- Mhabi_Molkot      : !pos -3.767 0.499 23.920 242
-- Kupipi            : !pos 2.050 0.000 32.400 242
-----------------------------------
require('scripts/globals/conflict/license_quest')

local quest = HiddenQuest:new('BallistaLicenseBastok')

quest.reward =
{
    keyItem = xi.keyItem.BALLISTA_LICENSE,
}

xi.conflict.licenseQuest(quest,
{
    nation   = xi.nation.BASTOK,
    offer    = 813,
    reOffer  = 814,
    carrying = 815,
    reported = 819,
    received = 827,
    visits   =
    {
        {
            nation   = xi.nation.SANDORIA,
            letter   = xi.keyItem.LETTER_TO_THE_SAN_CONFLICT_CMD1,
            received = 71,
            handOver = 26,
        },
        {
            nation   = xi.nation.WINDURST,
            letter   = xi.keyItem.LETTER_TO_THE_WIN_CONFLICT_CMD2,
            received = 428,
            handOver = 422,
        },
    },
})

return quest
