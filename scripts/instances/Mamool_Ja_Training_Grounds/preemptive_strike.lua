-----------------------------------
-- Assault: Preemptive Strike
-- !instance 66 preemptive_strike
-- Objective: Destroy the assassins
-----------------------------------
local content = InstanceAssault:new(
{
    suggestedLevel = 60,
    points         = 1000,
    releaseGrid    = 'I-8',
    runeOfRelease  = { -55.000, 1.300, -103.000, 128 },
    ancientLockbox = { -58.000, 1.500, -103.000, 128 },
})

content.loot =
{
    appraisalReward =
    {
        {
            { itemId = xi.item.UNAPPRAISED_NECKLACE, weight = 7000 },
            { itemId = xi.item.UNAPPRAISED_BOX,      weight = 3000 },
        },
    },

    bonusLoot =
    {
        {
            { itemId = xi.item.HI_POTION_P2, weight = 10000 },
        },

        {
            { itemId = xi.item.HI_POTION_TANK, weight = 4000 },
            { itemId = xi.item.NONE,           weight = 6000 },
        },

        {
            { itemId = xi.item.HI_POTION_TANK, weight = 4000 },
            { itemId = xi.item.NONE,           weight = 6000 },
        },

        {
            { itemId = xi.item.RERAISER, weight = 3500 },
            { itemId = xi.item.NONE,     weight = 6500 },
        },
    },
}

content.steps =
{
    { name = 'assassins' },
}

return content
