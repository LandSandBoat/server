-----------------------------------
-- Assault: Leujaoam Cleansing
-- !instance 69 leujaoam_cleansing
-- Objective: Eliminate the worms
-----------------------------------
local content = InstanceAssault:new(
{
    suggestedLevel = 50,
    points         = 1000,
    releaseGrid    = 'I-8',
    runeOfRelease  = { 476.000, 8.479, 40.000, 49 },
    ancientLockbox = { 476.000, 8.479, 39.000, 49 },
})

content.loot =
{
    appraisalReward =
    {
        {
            { itemId = xi.item.UNAPPRAISED_RING, weight =  7000 },
            { itemId = xi.item.UNAPPRAISED_BOX,  weight =  3000 },
        },
    },

    bonusLoot =
    {
        {
            { itemId = xi.item.REMEDY,           weight = 10000 },
        },

        {
            { itemId = xi.item.HI_POTION_P3,     weight =  5000 },
            { itemId = xi.item.REMEDY,           weight =  5000 },
        },

        {
            { itemId = xi.item.HI_POTION_P3,     weight =  1000 },
            { itemId = xi.item.NONE,             weight =  9000 },
        },
    },
}

content.steps =
{
    { name = 'worms' },
}

return content
