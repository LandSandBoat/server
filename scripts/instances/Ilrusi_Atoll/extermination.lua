-----------------------------------
-- Assault: Extermination
-- !instance 55 extermination
-- Objective: Exterminate all monsters
--
-- WIKI (JP, BG):
-- - One of the 20 carrion comes back as undead shortly after it dies. Which one is random.
-- - The undead has to die as well.
-----------------------------------
local ID = zones[xi.zone.ILRUSI_ATOLL]
-----------------------------------
local content = InstanceAssault:new(
{
    suggestedLevel = 70,
    points         = 1100,
    releaseGrid    = 'H-8',
    runeOfRelease  = { 296.000, -3.694, 132.000, 192 },
    ancientLockbox = { 294.000, -3.609, 132.000, 192 },
})

content.loot =
{
    appraisalReward =
    {
        {
            { itemId = xi.item.UNAPPRAISED_BOX,      weight = 5000 },
            { itemId = xi.item.UNAPPRAISED_FOOTWEAR, weight = 2500 },
            { itemId = xi.item.UNAPPRAISED_POLEARM,  weight = 2500 },
        },
    },

    bonusLoot =
    {
        {
            { itemId = xi.item.HI_POTION_P3, weight = 10000 },
        },

        {
            { itemId = xi.item.HI_POTION_TANK, weight = 4000 },
            { itemId = xi.item.NONE,           weight = 6000 },
        },

        {
            { itemId = xi.item.HI_ETHER_TANK, weight = 1000 },
            { itemId = xi.item.NONE,          weight = 9000 },
        },

        {
            { itemId = xi.item.HI_RERAISER, weight = 1500 },
            { itemId = xi.item.NONE,        weight = 8500 },
        },
    },
}

local undeadByCarrion =
{
    ['Carrion_Crab']  = ID.mob.UNDEAD_CRAB,
    ['Carrion_Leech'] = ID.mob.UNDEAD_LEECH,
    ['Carrion_Slime'] = ID.mob.UNDEAD_SLIME,
    ['Carrion_Toad']  = ID.mob.UNDEAD_TOAD,
}

function content:onCreated(instance, leader)
    local carrion = GetMobByID(ID.mob.CARRION_OFFSET + math.randomInt(0, 19), instance)
    if not carrion then
        return
    end

    carrion:addListener('DESPAWN', 'EXTERMINATION_UNDEAD', function(mob)
        SpawnMob(undeadByCarrion[mob:getName()], instance)
    end)
end

-- Twenty carrion and one undead.
function content:onMobDefeated(instance, mob)
    instance:setProgress(instance:getProgress() + 1)
    if instance:getProgress() == 21 then
        instance:complete()
    end
end

return content
