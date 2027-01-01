-----------------------------------
-- Assault: Requiem
-- !instance 56 requiem
-- Objective: Destroy the undead
-----------------------------------
local content = InstanceAssault:new(
{
    suggestedLevel = 70,
    points         = 1000,
    releaseGrid    = 'F-9',
    runeOfRelease  = { -490.000, -9.695, -329.000, 0 },
    ancientLockbox = { -490.000, -9.985, -326.000, 0 },
})

content.loot =
{
    appraisalReward =
    {
        {
            { itemId = xi.item.UNAPPRAISED_BOX,     weight = 4000 },
            { itemId = xi.item.UNAPPRAISED_GLOVES,  weight = 2000 },
            { itemId = xi.item.UNAPPRAISED_POLEARM, weight = 2000 },
            { itemId = xi.item.UNAPPRAISED_AXE,     weight = 2000 },
        },
    },

    bonusLoot =
    {
        {
            { itemId = xi.item.HI_POTION_P3,        weight = 5000 },
            { itemId = xi.item.NONE,                weight = 5000 },
        },

        {
            { itemId = xi.item.HI_ETHER_TANK,       weight = 1000 },
            { itemId = xi.item.NONE,                weight = 9000 },
        },

        {
            { itemId = xi.item.HI_RERAISER,         weight = 5000 },
            { itemId = xi.item.NONE,                weight = 5000 },
        },
    },
}

content.steps =
{
    { name = 'undead' },
}

return content
