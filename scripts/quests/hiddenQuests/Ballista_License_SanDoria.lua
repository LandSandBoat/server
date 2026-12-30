-----------------------------------
-- Ballista License (San d'Oria)
-----------------------------------
-- !setplayernation 0
-- !setrank <name> 3
-- Excenmille        : !pos -229.344 7.999 22.976 231
-- Invincible_Shield : !pos -51.083 -10.000 2.126 237
-- President's door  : !pos 95.624 -21.702 0.006 237
-- Mhabi_Molkot      : !pos -3.767 0.499 23.920 242
-- Kupipi            : !pos 2.050 0.000 32.400 242
-- Great Hall door   : !pos 0.000 -3.151 17.000 233
-----------------------------------
require('scripts/globals/conflict/license_quest')

local quest = HiddenQuest:new('BallistaLicenseSanDoria')

quest.reward =
{
    keyItem = xi.keyItem.BALLISTA_LICENSE,
}

xi.conflict.licenseQuest(quest,
{
    nation   = xi.nation.SANDORIA,
    offer    = 36,
    reOffer  = 31,
    carrying = 34,
    reported = 33,
    received = 70,
    visits   =
    {
        {
            nation   = xi.nation.BASTOK,
            letter   = xi.keyItem.LETTER_TO_THE_BAS_CONFLICT_CMD1,
            received = 828,
            handOver = 821,
        },
        {
            nation   = xi.nation.WINDURST,
            letter   = xi.keyItem.LETTER_TO_THE_WIN_CONFLICT_CMD1,
            received = 427,
            handOver = 421,
        },
    },
})

return quest
