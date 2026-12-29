-----------------------------------
-- Assault: Troll Fugitives
-- !instance 63 troll_fugitives
-- Objective: Destroy the Troll fugitives
-----------------------------------
local content = InstanceAssault:new(
{
    suggestedLevel = 70,
    points         = 1000,
    releaseGrid    = 'H-9',
    runeOfRelease  = { -381.000, -10.000, 86.000, 192 },
    ancientLockbox = { -379.000, -10.000, 86.000, 192 },
})

content.loot =
{
    appraisalReward =
    {
        {
            { itemId = xi.item.UNAPPRAISED_BOX,       weight = 4000 },
            { itemId = xi.item.UNAPPRAISED_AXE,       weight = 3000 },
            { itemId = xi.item.UNAPPRAISED_POLEARM,   weight = 2000 },
            { itemId = xi.item.UNAPPRAISED_HEADPIECE, weight = 1000 },
        },
    },

    bonusLoot =
    {
        {
            { itemId = xi.item.HI_POTION_P3, weight = 10000 },
        },

        {
            { itemId = xi.item.HI_POTION_TANK, weight = 3000 },
            { itemId = xi.item.NONE,           weight = 7000 },
        },

        {
            { itemId = xi.item.HI_ETHER_TANK, weight = 3000 },
            { itemId = xi.item.NONE,          weight = 7000 },
        },

        {
            { itemId = xi.item.HI_RERAISER, weight = 1500 },
            { itemId = xi.item.NONE,        weight = 8500 },
        },
    },
}

content.steps =
{
    { name = 'trolls' },
}

return content
