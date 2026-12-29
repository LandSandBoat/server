-----------------------------------
-- Quest: Fire in the Hole
-- https://ffxiclopedia.fandom.com/wiki/Fire_in_the_Hole
--
-- Adelheid walks to the siege turret once a player talks to her. The run is lost when she dies.
-- Quadav attack her at five places, and she walks on when all of them are dead.
-- Her route and the quadav at each place are the same in three captures.
-----------------------------------
local ID = zones[xi.zone.RUHOTZ_SILVERMINES]
-----------------------------------
local content = InstanceCrystalWar:new(
{
    entrance =
    {
        zone        = xi.zone.NORTH_GUSTABERG_S,
        npc         = 'Stonehoused_Adit',
        events      = { leader = 203, others = 201 },
        destination = 1,
        closed      = zones[xi.zone.NORTH_GUSTABERG_S].text.NOTHING_OUT_OF_ORDINARY,
    },

    keyItem      = xi.keyItem.SILVERMINE_KEY,
    quest        = xi.quest.id.crystalWar.FIRE_IN_THE_HOLE,
    requiredVars = { Prog = { 1 } },
    exitEvents   = { win = 10000, fail = 10000 },
})

-- When a step that waits is done, she walks to the next place. The quadav spawn at the positions in from.
content.steps =
{
    {
        name   = 'briefing',
        groups = {},
        waits  = true,
    },

    {
        name   = 'place_1',
        groups = { 'five' },
        waits  = true,
        from   = { { 287.0, -24.4, -62.0 } },
    },

    {
        name   = 'place_2',
        groups = { 'three' },
        waits  = true,
        from   = { { 340.0, -24.4, -81.0 }, { 330.5, -24.3, -98.2 } },
    },

    {
        name   = 'place_3',
        groups = { 'seven' },
        waits  = true,
        from   = { { 311.4, -24.2, -23.4 }, { 250.0, -24.8, -14.0 } },
    },

    {
        name   = 'place_4',
        groups = { 'four' },
        from   = { { 226.9, -15.3, -36.6 }, { 215.3, -14.6, -82.3 } },
    },

    {
        name   = 'place_4_more',
        groups = { 'more' },
        waits  = true,
        from   = { { 228.9, -15.5, -36.4 }, { 223.8, -14.6, -80.8 } },
    },

    {
        name   = 'place_5',
        groups = { 'three' },
        from   = { { 220.4, -16.2, -184.1 } },
    },

    {
        name   = 'place_5_more',
        groups = { 'more' },
        from   = { { 224.9, -16.2, -185.7 } },
    },

    {
        name   = 'place_5_last',
        groups = { 'last' },
        waits  = true,
        from   = { { 220.1, -16.4, -178.0 } },
    },
}

-- Her route to each place, and then to the turret.
local route =
{
    place_1 =
    {
        { 171.500, -0.700, -65.200 },
        { 178.200, -0.500, -69.100 },
        { 185.600, -0.600, -71.900 },
        { 191.900, -1.700, -67.600 },
        { 192.500, -5.500, -59.900 },
        { 195.700, -7.700, -67.200 },
        { 200.300, -11.300, -61.100 },
        { 200.400, -15.600, -53.400 },
        { 205.000, -18.600, -59.900 },
        { 212.600, -20.600, -62.500 },
        { 219.800, -20.300, -59.900 },
        { 227.900, -21.800, -59.300 },
        { 235.800, -23.800, -59.100 },
        { 245.000, -24.400, -59.300 },
    },

    place_2 =
    {
        { 251.400, -24.400, -57.200 },
        { 258.100, -24.600, -61.000 },
        { 265.700, -24.600, -61.600 },
        { 273.900, -24.400, -61.700 },
        { 281.800, -24.300, -61.400 },
        { 289.000, -24.600, -64.600 },
        { 294.600, -24.600, -69.700 },
        { 298.800, -24.400, -76.600 },
        { 299.300, -24.100, -84.200 },
        { 300.200, -24.000, -91.900 },
        { 306.400, -24.200, -96.300 },
        { 313.500, -24.400, -98.800 },
        { 321.100, -24.300, -99.200 },
        { 329.100, -24.300, -98.300 },
        { 335.400, -24.300, -93.700 },
        { 339.200, -24.400, -87.200 },
        { 339.500, -24.400, -79.000 },
        { 339.400, -24.400, -70.800 },
        { 339.200, -24.400, -65.300 },
    },

    place_3 =
    {
        { 339.200, -24.400, -63.100 },
        { 339.900, -24.400, -55.300 },
        { 339.700, -24.400, -47.000 },
        { 339.500, -24.000, -39.200 },
        { 339.100, -24.200, -31.000 },
        { 335.300, -24.200, -23.900 },
        { 328.600, -24.300, -19.900 },
        { 320.600, -24.400, -19.500 },
        { 312.800, -24.300, -21.200 },
        { 305.600, -24.300, -19.000 },
        { 304.600, -24.400, -10.500 },
        { 299.600, -24.500, -4.500 },
        { 298.400, -24.200, 3.500 },
        { 294.800, -24.700, 10.300 },
        { 284.300, -24.400, 20.600 },
        { 290.600, -24.400, 18.900 },
    },

    place_4 =
    {
        { 291.800, -24.300, 19.200 },
        { 284.100, -24.400, 20.700 },
        { 276.600, -24.400, 21.000 },
        { 269.200, -24.400, 18.400 },
        { 263.400, -24.200, 13.500 },
        { 257.700, -24.400, 7.900 },
        { 256.400, -24.200, -0.100 },
        { 253.900, -24.600, -7.600 },
        { 249.800, -24.700, -14.400 },
        { 243.500, -24.400, -18.700 },
        { 235.700, -23.200, -20.200 },
        { 230.400, -19.200, -26.100 },
        { 227.900, -16.000, -33.800 },
        { 221.900, -14.600, -38.600 },
        { 217.500, -14.600, -45.000 },
        { 214.300, -14.500, -52.500 },
        { 212.900, -14.400, -59.300 },
    },

    place_5 =
    {
        { 212.700, -14.400, -60.600 },
        { 209.600, -14.600, -67.800 },
        { 212.400, -14.400, -75.400 },
        { 219.700, -13.900, -79.200 },
        { 226.700, -15.100, -82.300 },
        { 229.300, -18.000, -89.500 },
        { 233.300, -22.100, -96.300 },
        { 240.600, -24.100, -98.700 },
        { 248.200, -24.400, -99.800 },
        { 255.000, -24.300, -104.400 },
        { 259.000, -24.300, -110.900 },
        { 259.400, -24.300, -118.800 },
        { 258.600, -22.100, -126.500 },
        { 254.500, -19.600, -133.500 },
        { 248.000, -17.900, -138.100 },
        { 240.300, -16.300, -138.900 },
        { 232.200, -16.300, -140.400 },
        { 220.100, -15.800, -144.900 },
    },

    turret =
    {
        { 219.600, -16.000, -149.200 },
        { 219.500, -16.200, -156.700 },
        { 219.300, -16.300, -164.700 },
        { 219.500, -16.200, -171.400 },
    },
}

local stops = { 'place_1', 'place_2', 'place_3', 'place_4', 'place_5', 'turret' }

-- The turret does nothing and can not be hurt (captures IKYbarxkeUiK and kpHx63NDVKNX).
function content:onMobSpawn(instance, mob, data)
    if mob:getName() == 'Quadav_Turret' then
        mob:setAutoAttackEnabled(false)
        mob:setMobMod(xi.mobMod.NO_MOVE, 1)
        mob:setMod(xi.mod.UDMGPHYS, -10000)
        mob:setMod(xi.mod.UDMGRANGE, -10000)
        mob:setMod(xi.mod.UDMGMAGIC, -10000)
        mob:setMod(xi.mod.UDMGBREATH, -10000)
    elseif utils.contains(mob:getID(), data.stepMobs) then
        -- It was still lying dead when this step began.
        mob:updateEnmity(self:find(instance, 'Adelheid'))
    end
end

function content:onTrigger(instance, player, npc, data)
    if
        npc:getID() == ID.mob.ADELHEID and
        not data.leg
    then
        data.leg   = 1
        data.point = 1
        npc:showText(npc, ID.text.ADELHEID_BRIEFING)
    end
end

function content:onStep(instance, step, data)
    if not step.from then
        return
    end

    local adelheid = self:find(instance, 'Adelheid')
    for number, mobId in ipairs(data.stepMobs) do
        local mob = GetMobByID(mobId, instance)
        if mob then
            local from = step.from[number % #step.from + 1]
            mob:setSpawn(from)
            mob:setPos(from)
            mob:updateEnmity(adelheid)
        end
    end
end

function content:onStepDone(instance, step, data)
    if step.from and step.waits then
        local adelheid = self:find(instance, 'Adelheid')
        adelheid:showText(adelheid, ID.text.ADELHEID_ATTACKED + (data.leg - 1) * 2 + 1)
        data.isThere = false
        data.leg     = data.leg + 1
        data.point   = 1
    end
end

function content:onMobDefeated(instance, mob)
    if mob:getID() == ID.mob.ADELHEID then
        instance:fail()
    end
end

function content:onTick(instance, elapsed, data)
    local adelheid = self:find(instance, 'Adelheid')
    if not data.leg or data.isThere then
        return
    end

    local leg = route[stops[data.leg]]
    while leg[data.point] and adelheid:checkDistance(leg[data.point]) < 4 do
        data.point = data.point + 1
    end

    if data.point > #leg then
        data.isThere = true
        adelheid:clearPath()

        -- Without this, she walks back to where she spawned after the fight.
        adelheid:setSpawn(adelheid:getXPos(), adelheid:getYPos(), adelheid:getZPos(), adelheid:getRotPos())

        if data.leg == #stops then
            instance:complete()
        else
            -- At each place, she has a line for the attack and one for after it.
            adelheid:showText(adelheid, ID.text.ADELHEID_ATTACKED + (data.leg - 1) * 2)
            self:goToStep(instance, stops[data.leg])
        end
    elseif not adelheid:isFollowingPath() then
        adelheid:pathThrough(utils.slice(leg, data.point), bit.bor(xi.path.flag.COORDS, xi.path.flag.SCRIPT))
    end
end

return content
