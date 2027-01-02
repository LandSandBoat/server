describe('Sea monsters', function()
    local altaieuMob = zones[xi.zone.ALTAIEU].mob

    -- Speeds are sent as a single byte, so 255 is the most.
    local chasers =
    {
        { name = 'Jailer of Hope',                  zone = xi.zone.ALTAIEU,                id = altaieuMob.JAILER_OF_HOPE,                                      speed = 255 },
        { name = 'Jailer of Justice',               zone = xi.zone.ALTAIEU,                id = altaieuMob.JAILER_OF_JUSTICE,                                   speed = 255 },
        { name = 'Jailer of Justice\'s Qn\'xzomit', zone = xi.zone.ALTAIEU,                id = altaieuMob.JAILER_OF_JUSTICE + 1,                               speed = 255 },
        { name = 'Jailer of Love\'s Ru\'phuabo',    zone = xi.zone.ALTAIEU,                id = altaieuMob.JAILER_OF_LOVE + 1,                                  speed = 255 },
        { name = 'Jailer of Love\'s Qn\'xzomit',    zone = xi.zone.ALTAIEU,                id = altaieuMob.JAILER_OF_LOVE + 10,                                 speed = 255 },
        { name = 'Jailer of Love\'s Qn\'hpemde',    zone = xi.zone.ALTAIEU,                id = altaieuMob.JAILER_OF_LOVE + 19,                                 speed = 148 },
        { name = 'Jailer of Temperance',            zone = xi.zone.GRAND_PALACE_OF_HUXZOI, id = zones[xi.zone.GRAND_PALACE_OF_HUXZOI].mob.JAILER_OF_TEMPERANCE, speed = 148 },
        { name = 'Jailer of Faith',                 zone = xi.zone.THE_GARDEN_OF_RUHMET,   id = zones[xi.zone.THE_GARDEN_OF_RUHMET].mob.JAILER_OF_FAITH,        speed = 148 },
    }

    for _, row in ipairs(chasers) do
        it(string.format('%s chases at speed %d', row.name, row.speed), function()
            local player = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 75 })
            player:gotoZone(row.zone)
            player:setUnkillable(true)
            local mob = player.entities:get(row.id)
            SpawnMob(row.id)
            player.entities:moveTo(mob)
            mob:setMobAbilityEnabled(false)
            mob:setMagicCastingEnabled(false)
            mob:updateEnmity(player)
            xi.test.world:tick()

            player.actions:move(mob:getXPos() + 18, mob:getYPos(), mob:getZPos())
            local speed = 0
            for _ = 1, 10 do
                xi.test.world:tick()
                speed = math.max(speed, mob:getSpeed())
            end

            mob:setMobAbilityEnabled(true)
            mob:setMagicCastingEnabled(true)
            DespawnMob(row.id)
            for _ = 1, 15 do
                xi.test.world:tick()
            end

            assert(speed == row.speed, string.format('chased at %d', speed))
        end)
    end
end)
