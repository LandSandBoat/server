-----------------------------------
-- Assault: Excavation Duty
-- !instance 63 excavation_duty
-- Objective: Break through the rocks
-----------------------------------
local content = InstanceAssault:new(
{
    suggestedLevel = 50,
    points         = 1100,
    releaseGrid    = 'F-10',
    runeOfRelease  = { 49.999, -40.837, 96.999, 0 },
    ancientLockbox = { 50.000, -40.070, 99.999, 0 },
})

content.loot =
{
    appraisalReward = -- TODO: More data on loot. Box is 9/20 on current data.
    {
        {
            { itemId = xi.item.UNAPPRAISED_BOX,     weight = 3000 },
            { itemId = xi.item.UNAPPRAISED_EARRING, weight = 7000 },
        },
    },

    bonusLoot =
    {
        {
            { itemId = xi.item.REMEDY, weight = 9000 },
            { itemId = xi.item.NONE,   weight = 1000 },
        },

        {
            { itemId = xi.item.REMEDY, weight = 2000 },
            { itemId = xi.item.NONE,   weight = 8000 },
        },

        {
            { itemId = xi.item.HI_POTION_P3, weight = 4000 },
            { itemId = xi.item.NONE,         weight = 6000 },
        },

        {
            { itemId = xi.item.HI_POTION_P3, weight = 2000 },
            { itemId = xi.item.NONE,         weight = 8000 },
        },
    },
}

content.steps =
{
    { name = 'rocks' },
}

return content
