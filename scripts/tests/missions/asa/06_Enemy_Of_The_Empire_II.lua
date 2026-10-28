local packetReader = require('scripts.tests.helpers.packet_reader')
local gustavID     = zones[xi.zone.GUSTAV_TUNNEL]

describe('ASA M6 - Enemy of the Empire II', function()
    ---@type CClientEntityPair
    local player

    -- Mob ticks run on the steady clock, the fight schedule on Earth time, which moves in 2.4 second steps.
    -- Step both a second at a time so each stage of the fight gets its own tick.
    local elapsed = 0
    local function advance(seconds)
        for _ = 1, seconds do
            local minutes = math.floor((elapsed + 1) / 2.4 + 0.5) - math.floor(elapsed / 2.4 + 0.5)
            elapsed = elapsed + 1
            if minutes > 0 then
                local total = VanadielHour() * 60 + VanadielMinute() + minutes
                xi.test.world:setVanaTime(math.floor(total / 60) % 24, total % 60)
            end

            xi.test.world:skipTime(1)
        end
    end

    local function agents()
        return
        {
            player.entities:get(gustavID.mob.RENFRED),
            player.entities:get(gustavID.mob.GORATTZ),
            player.entities:get(gustavID.mob.BOMPUPU),
        }
    end

    before_each(function()
        elapsed = 0
        player = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 99, zone = xi.zone.GUSTAV_TUNNEL })
        player:addMission(xi.mission.log_id.ASA, xi.mission.id.asa.ENEMY_OF_THE_EMPIRE_II)
        player:addKeyItem(xi.keyItem.BLACK_BOOK)
    end)

    after_each(function()
        -- A fight left running would refuse the next case's Outcropping.
        local outcropping = player.entities:get(gustavID.npc.OUTCROPPING)
        xi.confrontation.lookup[xi.confrontation.getKey(gustavID.npc.OUTCROPPING)] = nil
        for _, agent in ipairs(agents()) do
            for offset = 0, 3 do
                DespawnMob(agent:getID() + offset)
            end
        end

        outcropping:setLocalVar('agentFightOwner', 0)

        -- A despawn fades out over three seconds.
        xi.test.world:skipTime(4)
    end)

    it('takes the black book and calls the agents in, out of reach', function()
        player.entities:gotoAndTrigger('Outcropping', { eventId = 15, finishOption = 1 })

        player.assert.no:hasKI(xi.keyItem.BLACK_BOOK)
        player.assert:hasEffect(xi.effect.CONFRONTATION)
        player.assert:hasEffect(xi.effect.LEVEL_RESTRICTION)
        for _, agent in ipairs(agents()) do
            assert(agent:isSpawned(), string.format('Expected %s to be up', agent:getName()))
            assert(agent:getUntargetable(), string.format('Expected %s to be out of reach', agent:getName()))
        end
    end)

    it('shadows the agents out of reach as Utsusemi: Ni would', function()
        player.entities:gotoAndTrigger('Outcropping', { eventId = 15, finishOption = 1 })
        -- The agents act on their three second roam tick.
        advance(7)

        -- Renfred is a samurai, so he gets one shadow fewer than the ninjas.
        local expected =
        {
            [gustavID.mob.RENFRED] = 3,
            [gustavID.mob.GORATTZ] = 4,
            [gustavID.mob.BOMPUPU] = 4,
        }

        for _, agent in ipairs(agents()) do
            local shadows = agent:getMod(xi.mod.UTSUSEMI)
            assert(shadows == expected[agent:getID()], string.format('Expected %s to have %d shadows, got %d', agent:getName(), expected[agent:getID()], shadows))
        end
    end)

    it('refuses the Outcropping while the fight is on', function()
        player.entities:gotoAndTrigger('Outcropping', { eventId = 15, finishOption = 1 })
        player.packets:clear()

        player.entities:gotoAndTrigger('Outcropping')
        player.events:expectNotInEvent()
        assert(packetReader.saidMessage(player, gustavID.text.NOT_THE_TIME_FOR_THAT), 'Expected the Outcropping to refuse')
    end)

    it('activates the agents once eight shadows have gone down', function()
        player.entities:gotoAndTrigger('Outcropping', { eventId = 15, finishOption = 1 })
        local renfred = player.entities:get(gustavID.mob.RENFRED)
        local clone   = player.entities:get(gustavID.mob.RENFRED + 1)

        advance(22)
        assert(clone:isSpawned(), 'Expected the first shadow within twenty-two seconds')
        assert(clone:getUnkillable(), 'Expected the shadow to be unkillable')

        -- One second pinned, then a three second fade out, with room for the Earth clock's 2.4 second steps.
        player.entities:get(gustavID.npc.OUTCROPPING):setLocalVar('agentCloneDowns', 7)
        clone:setHP(1)
        advance(8)

        assert(not clone:isSpawned(), 'Expected the pinned shadow to vanish')
        assert(not renfred:getUntargetable(), 'Expected the agents to join the fight')
    end)

    it('brings the three shadows of each agent in together after its third Utsusemi', function()
        player.entities:gotoAndTrigger('Outcropping', { eventId = 15, finishOption = 1 })

        advance(16)
        for _, agent in ipairs(agents()) do
            for slot = 1, 3 do
                assert(not player.entities:get(agent:getID() + slot):isSpawned(), string.format('Expected no shadows for %s yet', agent:getName()))
            end
        end

        advance(6)
        for _, agent in ipairs(agents()) do
            for slot = 1, 3 do
                assert(player.entities:get(agent:getID() + slot):isSpawned(), string.format('Expected shadow %d of %s', slot, agent:getName()))
            end
        end
    end)

    it('does not replace a shadow downed after activation', function()
        player.entities:gotoAndTrigger('Outcropping', { eventId = 15, finishOption = 1 })
        local clone = player.entities:get(gustavID.mob.GORATTZ + 1)

        advance(22)
        player.entities:get(gustavID.npc.OUTCROPPING):setLocalVar('agentCloneDowns', 8)
        clone:setHP(1)
        advance(8)
        assert(not clone:isSpawned(), 'Expected the pinned shadow to vanish')

        advance(10)
        assert(not clone:isSpawned(), 'Expected the shadow to stay down after activation')
    end)

    it('keeps the shadows up through a wipe', function()
        player.entities:gotoAndTrigger('Outcropping', { eventId = 15, finishOption = 1 })
        advance(22)

        player:setHP(0)
        xi.test.world:tickEntity(player)
        advance(3)
        assert(player.entities:get(gustavID.mob.BOMPUPU + 1):isSpawned(), 'Expected the shadows to stay up')
    end)

    it('takes back a fighter raised inside the wipe grace', function()
        player.entities:gotoAndTrigger('Outcropping', { eventId = 15, finishOption = 1 })

        player:setHP(0)
        xi.test.world:tickEntity(player)
        advance(3)
        player.assert.no:hasEffect(xi.effect.CONFRONTATION)

        player:sendRaise(1)
        player.actions:acceptRaise()

        -- The next fight check gives the tag back, before the clones can put the raised fighter down again.
        local waited = 0
        while not player:hasStatusEffect(xi.effect.CONFRONTATION) and waited < 10 do
            advance(1)
            waited = waited + 1
        end

        player.assert:hasEffect(xi.effect.CONFRONTATION)
    end)

    it('does not take back a fighter who zoned out', function()
        player.entities:gotoAndTrigger('Outcropping', { eventId = 15, finishOption = 1 })

        player:gotoZone(xi.zone.GUSTAV_TUNNEL)
        advance(3)
        player.assert.no:hasEffect(xi.effect.CONFRONTATION)
    end)

    it('rewards the killers and completes at the Outcropping', function()
        player.entities:gotoAndTrigger('Outcropping', { eventId = 15, finishOption = 1 })
        for _, agent in ipairs(agents()) do
            agent:setUntargetable(false)
            player:claimAndKillMob(agent)
        end

        player.assert:hasKI(xi.keyItem.CACTUAR_KEY)
        player.assert.no:hasEffect(xi.effect.CONFRONTATION)
        player.assert.no:hasEffect(xi.effect.LEVEL_RESTRICTION)

        player.entities:gotoAndTrigger('Outcropping', { eventId = 14 })
        player.assert:hasMission(xi.mission.log_id.ASA, xi.mission.id.asa.SUGAR_COATED_SUBTERFUGE)
    end)

    it('sends the agents away when time runs out', function()
        player.entities:gotoAndTrigger('Outcropping', { eventId = 15, finishOption = 1 })

        -- The agents' own tick notices the time, then they fade out over three seconds.
        xi.test.world:skipVanaDays(1)
        xi.test.world:skipTime(5)
        xi.test.world:skipTime(4)

        for _, agent in ipairs(agents()) do
            assert(not agent:isSpawned(), string.format('Expected %s to leave', agent:getName()))
        end

        player.assert.no:hasEffect(xi.effect.CONFRONTATION)
    end)

    it('hints at the footprints after the mission without a black book', function()
        player:addMission(xi.mission.log_id.ASA, xi.mission.id.asa.SUGAR_COATED_SUBTERFUGE)
        player:delKeyItem(xi.keyItem.BLACK_BOOK)
        player.packets:clear()

        player.entities:gotoAndTrigger('Outcropping')
        player.events:expectNotInEvent()
        assert(packetReader.saidMessage(player, gustavID.text.RESTLESS_FOOTPRINTS), 'Expected the footprints message')
    end)

    it('repeats the fight after the mission for another black book', function()
        player:addMission(xi.mission.log_id.ASA, xi.mission.id.asa.SUGAR_COATED_SUBTERFUGE)

        player.entities:gotoAndTrigger('Outcropping', { eventId = 15, finishOption = 1 })
        player.assert.no:hasKI(xi.keyItem.BLACK_BOOK)
        assert(player.entities:get(gustavID.mob.RENFRED):isSpawned(), 'Expected the agents to come back')
    end)
end)
