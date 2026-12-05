-----------------------------------
-- Conflict (Ballista): pets, alter egos and Monipulators.
--
-- A pet fights on its master's side. Alter egos and Monipulators have no side in a match, so they
-- are kept out of it.
-----------------------------------
local monstrosity = require('scripts.tests.systems.monstrosity.helpers')
-----------------------------------

describe('Conflict (Ballista) companions', function()
    ---@type CClientEntityPair
    local player

    local function startMatch(entrant)
        local zone = entrant:getZone()
        assert(zone, 'setup: the player should be in a zone')

        zone:initializeConflict({
            team1  = xi.allegiance.SAN_DORIA,
            team2  = xi.allegiance.BASTOK,
            length = xi.conflict.vanaTime.MINUTES_PER_DAY,
        })

        local conflict = zone:getConflict()
        assert(conflict, 'setup: the zone should be running a match')

        return conflict
    end

    local function trustOf(owner)
        for _, member in ipairs(owner:getPartyWithTrusts()) do
            if member:isTrust() then
                return member
            end
        end

        return nil
    end

    describe('pets', function()
        before_each(function()
            player = xi.test.world:spawnPlayer({ zone = xi.zone.JUGNER_FOREST, job = xi.job.SMN, level = 75 })
        end)

        it('takes its master\'s side for the match, and leaves it after', function()
            player:spawnPet(xi.petId.CARBUNCLE)
            local pet = player:getPet()
            assert(pet, 'setup: the avatar was not summoned')

            local conflict = startMatch(player)
            conflict:addPlayer(player, 0)
            conflict:setCombatEnabled(true)

            assert(pet:getAllegiance() == xi.allegiance.SAN_DORIA, 'the avatar did not join its master\'s side')

            conflict:setCombatEnabled(false)

            assert(pet:getAllegiance() == xi.allegiance.PLAYER, 'the avatar kept its side after the match')
        end)

        it('takes its master\'s side when called mid-match', function()
            local conflict = startMatch(player)
            conflict:addPlayer(player, 1)
            conflict:setCombatEnabled(true)

            player:spawnPet(xi.petId.CARBUNCLE)
            local pet = player:getPet()
            assert(pet, 'the avatar could not be summoned mid-match')

            assert(pet:getAllegiance() == xi.allegiance.BASTOK, 'the avatar did not join its master\'s side')
        end)
    end)

    describe('alter egos', function()
        before_each(function()
            player = xi.test.world:spawnPlayer({ zone = xi.zone.JUGNER_FOREST, job = xi.job.WAR, level = 75 })
        end)

        it('are released when the match starts', function()
            player:spawnTrust(xi.magic.spell.SHANTOTTO)
            xi.test.world:skipTime(1)
            assert(trustOf(player), 'setup: the alter ego was not called')

            local conflict = startMatch(player)
            conflict:addPlayer(player, 0)
            conflict:setCombatEnabled(true)
            xi.test.world:skipTime(1)

            assert(not trustOf(player), 'the alter ego stayed for the match')
        end)

        it('cannot be called during the match', function()
            local conflict = startMatch(player)
            conflict:addPlayer(player, 0)
            conflict:setCombatEnabled(true)

            local result = xi.trust.canCast(player, GetSpell(xi.magic.spell.SHANTOTTO))

            assert(result == xi.msg.basic.TRUST_NO_CAST_TRUST, string.format('an alter ego could be called mid-match, got %s', tostring(result)))
        end)
    end)

    describe('Monipulators', function()
        it('cannot take a seat', function()
            player = monstrosity.spawnMonipulator(xi.zone.JUGNER_FOREST)

            local conflict = startMatch(player)

            assert(not conflict:addPlayer(player, 0), 'a Monipulator was seated')
            assert(not player:getConflictEntry(), 'a Monipulator holds an entry')
        end)
    end)
end)
