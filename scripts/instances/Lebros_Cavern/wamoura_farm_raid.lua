-----------------------------------
-- Assault: Wamoura Farm Raid
-- !instance 63 wamoura_farm_raid
-- Objective: Exterminate the wamouracampas
-- TODO: Some should turn into a Ranch Wamoura after 10 to 20 minutes, and killing those should pay extra points.
-----------------------------------
local content = InstanceAssault:new(
{
    suggestedLevel = 70,
    points         = 1000,
    releaseGrid    = 'H-8',
    runeOfRelease  = { 410.415, -41.128, 300.743, 243 },
    ancientLockbox = { 414.297, -40.642, 301.524, 247 },
})

content.loot =
{
    appraisalReward =
    {
        {
            { itemId = xi.item.UNAPPRAISED_POLEARM, weight = 4500 },
            { itemId = xi.item.UNAPPRAISED_BOX,     weight = 3000 },
            { itemId = xi.item.UNAPPRAISED_AXE,     weight = 1500 },
            { itemId = xi.item.UNAPPRAISED_SWORD,   weight = 1000 },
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
            { itemId = xi.item.HI_ETHER_TANK, weight = 1500 },
            { itemId = xi.item.NONE,          weight = 8500 },
        },
    },
}

content.steps =
{
    { name = 'wamouracampas' },
}

return content
