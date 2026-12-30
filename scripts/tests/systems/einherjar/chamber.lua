local ID = zones[xi.zone.HAZHALM_TESTING_GROUNDS]

describe('Einherjar chamber', function()
    ---@type CClientEntityPair
    local player

    ---@type integer
    local systemTime

    -- skipTime() does not move GetSystemTime()
    ---@param seconds integer
    local function skip(seconds)
        systemTime = systemTime + seconds
        xi.test.world:skipTime(seconds)
        xi.test.world:tick()
    end

    ---@param seconds integer
    local function run(seconds)
        for _ = 1, seconds do
            skip(1)
        end
    end

    ---@param chamberId xi.einherjar.chamber
    ---@param boss integer
    local function enterChamber(chamberId, boss)
        stub('xi.einherjar.makeChamberPlan', { boss = boss, waves = { {} }, waveCount = 1, maxHP = {} })

        local chamberData = xi.einherjar.createNewChamber(chamberId, player)
        assert(chamberData, 'precondition: the chamber should open')

        local center = xi.einherjar.chambers[chamberId].center
        player:setPos(center[1] + 3, center[2], center[3], 0)
        xi.einherjar.onChamberEnter(chamberData, player)

        return chamberData
    end

    ---@param chamberId xi.einherjar.chamber
    local function closeChamber(chamberId)
        local chamberData = xi.einherjar.getChamber(chamberId)
        if chamberData then
            chamberData.players = {}
            skip(xi.einherjar.settings.EINHERJAR_TIME_LIMIT * 60 + 1)
        end
    end

    before_each(function()
        systemTime = GetSystemTime()
        stub('GetSystemTime', function()
            return systemTime
        end)

        player = xi.test.world:spawnPlayer({ zone = xi.zone.HAZHALM_TESTING_GROUNDS, level = 75 })
        player:setUnkillable(true)
    end)

    after_each(function()
        for _, chamberId in ipairs({
            xi.einherjar.chamber.ROSSWEISSE,
            xi.einherjar.chamber.GRIMGERDE,
            xi.einherjar.chamber.SIEGRUNE,
            xi.einherjar.chamber.HELMWIGE,
            xi.einherjar.chamber.ORTLINDE,
            xi.einherjar.chamber.GERHILDE,
            xi.einherjar.chamber.BRUNNHILDE,
        }) do
            closeChamber(chamberId)
        end
    end)

    describe('mobs', function()
        it('are free again when their chamber closes, even if they never spawned', function()
            for attempt = 1, 30 do
                local chamberData = xi.einherjar.createNewChamber(xi.einherjar.chamber.ORTLINDE, player)
                assert(chamberData, string.format('chamber %d found no free mobs', attempt))
                skip(xi.einherjar.settings.EINHERJAR_RESERVATION_TIMEOUT * 60 + 1)
                assert(not xi.einherjar.getChamber(xi.einherjar.chamber.ORTLINDE), 'an unused chamber should close')
            end
        end)

        it('never belong to two chambers at once', function()
            local chamberIds =
            {
                xi.einherjar.chamber.ROSSWEISSE,
                xi.einherjar.chamber.GRIMGERDE,
                xi.einherjar.chamber.SIEGRUNE,
                xi.einherjar.chamber.ORTLINDE,
                xi.einherjar.chamber.GERHILDE,
                xi.einherjar.chamber.BRUNNHILDE,
            }

            for _ = 1, 25 do
                local owners = {}
                for _, chamberId in ipairs(chamberIds) do
                    local chamberData = xi.einherjar.createNewChamber(chamberId, player)
                    assert(chamberData, 'the chamber should open')
                    for _, wave in ipairs(chamberData.encounters.waves) do
                        for _, mobId in ipairs(wave) do
                            assert(not owners[mobId], string.format('chambers %d and %d share mob %d', owners[mobId] or 0, chamberId, mobId))
                            owners[mobId] = chamberId
                        end
                    end
                end

                skip(xi.einherjar.settings.EINHERJAR_RESERVATION_TIMEOUT * 60 + 1)
            end
        end)
    end)

    describe('near the time limit', function()
        it('closes on time, even during a wipe countdown', function()
            local chamberData = enterChamber(xi.einherjar.chamber.ROSSWEISSE, ID.mob.NIHHUS)
            player:setUnkillable(false)
            skip(chamberData.endTime - GetSystemTime() - 5)
            player:setHP(0)
            xi.test.world:tick()
            skip(6)

            assert(not xi.einherjar.getChamber(xi.einherjar.chamber.ROSSWEISSE), 'the chamber should close on time')
        end)

        it('forgets a player who leaves after a late win', function()
            local chamberData = enterChamber(xi.einherjar.chamber.ROSSWEISSE, ID.mob.NIHHUS)
            skip(chamberData.endTime - GetSystemTime() - 60)
            DespawnMob(ID.mob.NIHHUS)
            run(6)
            assert(chamberData.completed, 'precondition: the chamber should be won')

            player.actions:trigger(chamberData.lootCrate)
            skip(120)
            -- The variable expires at the time limit, but a win keeps the chamber open longer
            player:setCharVar('[ein]chamber', 0)
            assert(xi.einherjar.getChamber(chamberData.id) == chamberData, 'precondition: the chamber should stay open after a win')
            player:gotoZone(xi.zone.CAEDARVA_MIRE)

            assert(next(chamberData.players) == nil, 'the chamber should forget the player')
        end)
    end)

    describe('bosses', function()
        it('Freke attacks after he despawns partway through his Gates of Hades sequence', function()
            local boss = GetMobByID(ID.mob.FREKE)
            assert(boss, 'precondition: boss should exist')

            boss:spawn()
            boss:setAutoAttackEnabled(false)
            DespawnMob(ID.mob.FREKE)
            run(5)

            boss:spawn()
            boss:setMobAbilityEnabled(false)
            player:setPos(boss:getXPos() + 1, boss:getYPos(), boss:getZPos(), 0)
            boss:updateEnmity(player)
            run(30)

            assert(player:getHP() < player:getMaxHP(), 'Freke should hit the player')
            DespawnMob(ID.mob.FREKE)
            run(3)
        end)

        it('Vampyr Jarl is visible when he spawns, even if he despawned while hidden', function()
            local boss = GetMobByID(ID.mob.VAMPYR_JARL)
            assert(boss, 'precondition: boss should exist')

            boss:spawn()
            player:setPos(boss:getXPos(), boss:getYPos(), boss:getZPos(), 0)
            boss:updateEnmity(player)
            run(2)
            boss:setLocalVar('nextTransform', 1)
            boss:useMobAbility(xi.mobSkill.NOCTURNAL_SERVITUDE, player)
            run(4)
            assert(boss:getUntargetable(), 'precondition: Jarl should be hidden')

            DespawnMob(ID.mob.VAMPYR_JARL)
            run(5)
            boss:spawn()
            run(1)

            assert(not boss:getUntargetable(), 'Jarl should be visible')
            DespawnMob(ID.mob.VAMPYR_JARL)
            run(3)
        end)

        it('Vampyr Jarl hides while his adds are out, but not for good', function()
            local boss = GetMobByID(ID.mob.VAMPYR_JARL)
            assert(boss, 'precondition: boss should exist')

            boss:spawn()
            player:setPos(boss:getXPos(), boss:getYPos(), boss:getZPos(), 0)
            boss:updateEnmity(player)
            run(2)
            boss:setLocalVar('nextTransform', 1)
            boss:useMobAbility(xi.mobSkill.NOCTURNAL_SERVITUDE, player)
            run(5)
            assert(boss:getUntargetable(), 'precondition: Jarl should be hidden')

            local adds = boss:getLocalVar('addsFamily') == 1 and ID.mob.VAMPYR_BATS or ID.mob.VAMPYR_WOLF
            for second = 1, 205 do
                local addsOut = utils.any(adds, function(_, addId)
                    local add = GetMobByID(addId)
                    return add ~= nil and add:isSpawned()
                end)

                assert(second > 190 or not addsOut or boss:getUntargetable(), string.format('Jarl came back after %d seconds, before his adds left', second))

                for _, addId in ipairs(adds) do
                    local add = GetMobByID(addId)
                    if add and add:isAlive() and add:getLocalVar('invincible') == 1 then
                        add:addEnmity(player, 100, 100)
                    end
                end

                run(1)
            end

            assert(not boss:getUntargetable(), 'Jarl should be back')
            DespawnMob(ID.mob.VAMPYR_JARL)
            run(3)
        end)
    end)
end)
