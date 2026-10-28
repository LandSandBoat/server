local packetReader = require('scripts.tests.helpers.packet_reader')
local romaeveID    = zones[xi.zone.ROMAEVE]

describe('ASA M8 - Shantotto in Chains', function()
    ---@type CClientEntityPair
    local player

    local fragments =
    {
        xi.keyItem.LUMINOUS_RED_FRAGMENT,
        xi.keyItem.LUMINOUS_BEIGE_FRAGMENT,
        xi.keyItem.LUMINOUS_GREEN_FRAGMENT,
        xi.keyItem.LUMINOUS_YELLOW_FRAGMENT,
        xi.keyItem.LUMINOUS_PURPLE_FRAGMENT,
        xi.keyItem.LUMINOUS_BLUE_FRAGMENT,
    }

    -- Damage left from a 1000 point hit after the multipliers the damage pipeline applies.
    -- Magic takes an element in place of the damage type.
    local function damageTaken(mob, attackType, damageType)
        if attackType == xi.attackType.MAGICAL then
            return 1000 * xi.combat.damage.calculateDamageAdjustment(mob, false, true, false, false) * xi.combat.damage.magicalElementSDT(mob, damageType)
        end

        if attackType == xi.attackType.RANGED then
            return mob:rangedDmgTaken(1000, damageType) * xi.combat.damage.physicalElementSDT(mob, damageType)
        end

        return mob:physicalDmgTaken(1000, damageType) * xi.combat.damage.physicalElementSDT(mob, damageType)
    end

    before_each(function()
        player = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 99 })

        -- Skips the Rhapsodies of Vana'diel cutscene on entering a city.
        player:addMission(xi.mission.log_id.ROV, xi.mission.id.rov.RESONANCE)
        player:addMission(xi.mission.log_id.ASA, xi.mission.id.asa.SHANTOTTO_IN_CHAINS)
    end)

    it('has Aldo repeat the task', function()
        player:gotoZone(xi.zone.LOWER_JEUNO)
        if player:isInEvent() then
            player.events:finish()
        end

        player.entities:gotoAndTrigger('Aldo', { eventId = 10102 })

        player.assert:hasMission(xi.mission.log_id.ASA, xi.mission.id.asa.SHANTOTTO_IN_CHAINS)
    end)

    describe('the Ensorcelled Door', function()
        before_each(function()
            player:gotoZone(xi.zone.ROMAEVE)
        end)

        it('stays locked without the six fragments', function()
            for i = 1, 5 do
                player:addKeyItem(fragments[i])
            end

            player.packets:clear()
            player.entities:gotoAndTrigger('Ensorcelled_Door')
            player.events:expectNotInEvent()
            assert(packetReader.saidMessage(player, romaeveID.text.DOOR_IS_LOCKED), 'Expected the locked message')
            assert(packetReader.saidMessage(player, romaeveID.text.HEXAGONAL_DEPRESSION), 'Expected the depression message')
            assert(player:getMissionStatus(xi.mission.log_id.ASA) == 1, 'Expected the door to be marked as examined')
        end)

        it('opens for the six fragments and takes them', function()
            for _, fragment in ipairs(fragments) do
                player:addKeyItem(fragment)
            end

            player.entities:gotoAndTrigger('Ensorcelled_Door', { eventId = 71 })
            player.assert:hasMission(xi.mission.log_id.ASA, xi.mission.id.asa.FOUNTAIN_OF_TROUBLE)
            for _, fragment in ipairs(fragments) do
                player.assert.no:hasKI(fragment)
            end
        end)

        it('is only locked once the mission is done', function()
            player:addMission(xi.mission.log_id.ASA, xi.mission.id.asa.FOUNTAIN_OF_TROUBLE)

            player.packets:clear()
            player.entities:gotoAndTrigger('Ensorcelled_Door')
            player.events:expectNotInEvent()
            assert(packetReader.saidMessage(player, romaeveID.text.DOOR_IS_LOCKED), 'Expected the locked message')
            assert(not packetReader.saidMessage(player, romaeveID.text.HEXAGONAL_DEPRESSION), 'Expected no depression message')
        end)
    end)

    describe("Ro'Maeve fragment mobs", function()
        before_each(function()
            player:gotoZone(xi.zone.ROMAEVE)
        end)

        -- The JP wiki says kills give nothing until the door has been examined.
        local function examineDoor(member)
            member.entities:gotoAndTrigger('Ensorcelled_Door')
            member.events:expectNotInEvent()
        end

        it('drop the fragment on a kill that wins the roll', function()
            stub('math.randomInt', 1)
            examineDoor(player)
            local weapon = player.entities:get(romaeveID.mob.STEELY_WEAPON[1])
            weapon.assert:isSpawned()

            player:claimAndKillMob(weapon)
            player.assert:hasKI(xi.keyItem.LUMINOUS_YELLOW_FRAGMENT)
        end)

        it('drop nothing on a kill that loses the roll', function()
            stub('math.randomInt', function(low, high)
                return high
            end)

            examineDoor(player)
            local urn = player.entities:get(romaeveID.mob.FIRED_URN[1])
            urn.assert:isSpawned()

            player:claimAndKillMob(urn)
            player.assert.no:hasKI(xi.keyItem.LUMINOUS_PURPLE_FRAGMENT)
        end)

        it('drop nothing before the door is examined', function()
            stub('math.randomInt', 1)
            local golem = player.entities:get(romaeveID.mob.LODE_GOLEM[1])
            golem.assert:isSpawned()

            player:claimAndKillMob(golem)
            player.assert.no:hasKI(xi.keyItem.LUMINOUS_BLUE_FRAGMENT)
        end)

        it('drop nothing once the mission has moved on', function()
            stub('math.randomInt', 1)
            examineDoor(player)
            player:addMission(xi.mission.log_id.ASA, xi.mission.id.asa.FOUNTAIN_OF_TROUBLE)
            local urn = player.entities:get(romaeveID.mob.FIRED_URN[2])
            urn.assert:isSpawned()

            player:claimAndKillMob(urn)
            player.assert.no:hasKI(xi.keyItem.LUMINOUS_PURPLE_FRAGMENT)
        end)

        it('give the fragment to a party member on the mission', function()
            stub('math.randomInt', 1)
            local member = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 99, zone = xi.zone.ROMAEVE })
            member:addMission(xi.mission.log_id.ASA, xi.mission.id.asa.SHANTOTTO_IN_CHAINS)
            player.actions:inviteToParty(member)
            member.actions:acceptPartyInvite()
            examineDoor(player)
            examineDoor(member)
            local golem = player.entities:get(romaeveID.mob.LODE_GOLEM[2])
            golem.assert:isSpawned()

            player:claimAndKillMob(golem)
            player.assert:hasKI(xi.keyItem.LUMINOUS_BLUE_FRAGMENT)
            member.assert:hasKI(xi.keyItem.LUMINOUS_BLUE_FRAGMENT)
        end)

        it('take damage from ranged attacks only on a Steely Weapon', function()
            local weapon = player.entities:get(romaeveID.mob.STEELY_WEAPON[2])

            assert(damageTaken(weapon, xi.attackType.RANGED, xi.damageType.PIERCING) > 0, 'Expected ranged damage')
            assert(damageTaken(weapon, xi.attackType.PHYSICAL, xi.damageType.PIERCING) == 0, 'Expected no melee damage')
            assert(damageTaken(weapon, xi.attackType.MAGICAL, xi.element.FIRE) == 0, 'Expected no magic damage')
        end)

        it('take damage from slashing only on a Fired Urn', function()
            local urn = player.entities:get(romaeveID.mob.FIRED_URN[3])

            assert(damageTaken(urn, xi.attackType.PHYSICAL, xi.damageType.SLASHING) > 0, 'Expected slashing damage')
            assert(damageTaken(urn, xi.attackType.PHYSICAL, xi.damageType.HAND_TO_HAND) == 0, 'Expected no hand-to-hand damage')
            assert(damageTaken(urn, xi.attackType.RANGED, xi.damageType.PIERCING) == 0, 'Expected no piercing damage')
            assert(damageTaken(urn, xi.attackType.MAGICAL, xi.element.ICE) == 0, 'Expected no magic damage')
        end)

        it('take damage from ice, earth, water and dark magic only on a Lode Golem', function()
            local golem = player.entities:get(romaeveID.mob.LODE_GOLEM[3])

            assert(damageTaken(golem, xi.attackType.MAGICAL, xi.element.ICE) > 0, 'Expected ice damage')
            assert(damageTaken(golem, xi.attackType.MAGICAL, xi.element.FIRE) == 0, 'Expected no fire damage')
            assert(damageTaken(golem, xi.attackType.PHYSICAL, xi.damageType.BLUNT) == 0, 'Expected no melee damage')
            assert(damageTaken(golem, xi.attackType.RANGED, xi.damageType.PIERCING) == 0, 'Expected no ranged damage')
        end)
    end)

    describe("Zi'Tah fragment mobs", function()
        -- They only spawn from 17:00. The respawn is cut short so the next spawn wave brings the mob up.
        local function nightfall(mob)
            xi.test.world:setVanaTime(17, 0)
            mob:setRespawnTime(1)
            xi.test.world:tick(xi.tick.SPAWN)
        end

        before_each(function()
            player:gotoZone(xi.zone.THE_SANCTUARY_OF_ZITAH)
        end)

        it('stay up by day but only spawn at night', function()
            local horror = player.entities:get('Holey_Horror')

            nightfall(horror)
            horror.assert:isSpawned()

            xi.test.world:setVanaTime(7, 0)
            xi.test.world:tick(xi.tick.VANA_HOUR)
            for _ = 1, 5 do
                xi.test.world:skipTime(1)
                xi.test.world:tickEntity(horror)
            end

            horror.assert:isSpawned()

            player:claimAndKillMob(horror)
            horror:setRespawnTime(1)
            xi.test.world:tick(xi.tick.SPAWN)
            horror.assert.no:isSpawned()

            nightfall(horror)
            horror.assert:isSpawned()
        end)

        it('drop the fragment on a kill that wins the roll', function()
            stub('math.randomInt', 1)
            player:setMissionStatus(xi.mission.log_id.ASA, 1)
            local scuffler = player.entities:get('Skeleton_Scuffler')
            nightfall(scuffler)
            scuffler.assert:isSpawned()

            player:claimAndKillMob(scuffler)
            player.assert:hasKI(xi.keyItem.LUMINOUS_RED_FRAGMENT)
        end)

        it('take damage from blunt and hand-to-hand only on a Skeleton Scuffler', function()
            local scuffler = player.entities:get('Skeleton_Scuffler')
            nightfall(scuffler)

            assert(damageTaken(scuffler, xi.attackType.PHYSICAL, xi.damageType.BLUNT) > 0, 'Expected blunt damage')
            assert(damageTaken(scuffler, xi.attackType.PHYSICAL, xi.damageType.HAND_TO_HAND) > 0, 'Expected hand-to-hand damage')
            assert(damageTaken(scuffler, xi.attackType.PHYSICAL, xi.damageType.SLASHING) == 0, 'Expected no slashing damage')
            assert(damageTaken(scuffler, xi.attackType.MAGICAL, xi.element.FIRE) == 0, 'Expected no magic damage')
        end)

        it('take damage from piercing only on a Holey Horror', function()
            local horror = player.entities:get('Holey_Horror')
            nightfall(horror)

            assert(damageTaken(horror, xi.attackType.PHYSICAL, xi.damageType.PIERCING) > 0, 'Expected piercing damage')
            assert(damageTaken(horror, xi.attackType.PHYSICAL, xi.damageType.BLUNT) == 0, 'Expected no blunt damage')
            assert(damageTaken(horror, xi.attackType.MAGICAL, xi.element.ICE) == 0, 'Expected no magic damage')
        end)

        it('take damage from fire, wind, thunder and light magic only on Blest Bones', function()
            local bones = player.entities:get('Blest_Bones')
            nightfall(bones)

            assert(damageTaken(bones, xi.attackType.MAGICAL, xi.element.FIRE) > 0, 'Expected fire damage')
            assert(damageTaken(bones, xi.attackType.MAGICAL, xi.element.WATER) == 0, 'Expected no water damage')
            assert(damageTaken(bones, xi.attackType.PHYSICAL, xi.damageType.SLASHING) == 0, 'Expected no melee damage')
        end)
    end)
end)
