-----------------------------------
-- Quest: A Manifest Problem
-- https://ffxiclopedia.fandom.com/wiki/A_Manifest_Problem
--
-- Yagudo respawn until Laa Yaku the Austere dies. The run is won when the others are dead too.
-- BG Wiki and FFXIclopedia. The JP wiki says it is won when he dies. None of them mentions the mines. Capture needed.
-- TODO: The quest
-----------------------------------
local content = InstanceCrystalWar:new(
{
    entrance =
    {
        zone   = xi.zone.FORT_KARUGO_NARUGO_S,
        npc    = 'Colorful_Door',
        events = { leader = 235, others = 229 },
        closed = zones[xi.zone.FORT_KARUGO_NARUGO_S].text.NOTHING_OUT_OF_ORDINARY,
    },

    experimental = true,
    keyItem      = xi.keyItem.FORT_KEY,
    quest        = xi.quest.id.crystalWar.A_MANIFEST_PROBLEM,
    exitEvents   = { win = 10000, fail = 10000 },
})

content.steps =
{
    {
        name      = 'yagudo',
        timeLimit = 300,
    },

    {
        name = 'austere',
        keep = true,
    },
}

-- They do not have to be destroyed.
function content:onStep(instance, step)
    if step.name == 'yagudo' then
        self:spawnGroup(instance, 'mines')
    end
end

function content:onMobDefeated(instance, mob, data)
    if mob:getName() ~= 'Laa_Yaku_the_Austere' then
        return
    end

    for _, mobId in ipairs(data.stepMobs) do
        local other = GetMobByID(mobId, instance)
        if other then
            other:setRespawnTime(0)
        end
    end
end

return content
