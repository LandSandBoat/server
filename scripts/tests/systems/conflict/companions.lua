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

    local function startMatch(entrant, levelCap)
        local zone = entrant:getZone()
        assert(zone, 'setup: the player should be in a zone')

        zone:initializeConflict({
            team1    = xi.allegiance.SAN_DORIA,
            team2    = xi.allegiance.BASTOK,
            length   = xi.conflict.vanaTime.MINUTES_PER_DAY,
            levelCap = levelCap,
        })

        local conflict = zone:getConflict()
        assert(conflict, 'setup: the zone should be running a match')

        return conflict
    end

    -- An opponent on team 1, standing on the given player. A late entrant only takes a side once the match is Active.
    local function spawnOpponent(conflict, near)
        local opponent = xi.test.world:spawnPlayer({ zone = xi.zone.JUGNER_FOREST, job = xi.job.WAR, level = 75 })
        opponent:setPos(near:getXPos(), near:getYPos(), near:getZPos())
        conflict:addPlayer(opponent, 1)

        return opponent
    end

    local function trustOf(owner)
        for _, member in ipairs(owner:getPartyWithTrusts()) do
            if member:isTrust() then
                return member
            end
        end

        return nil
    end

    after_each(function()
        local zone = GetZone(xi.zone.JUGNER_FOREST)
        assert(zone, 'teardown: Jugner Forest should be loaded')

        -- Test characters reuse ids, and a later spawn would rejoin this case's match on zone-in.
        zone:initializeConflict({ length = xi.conflict.vanaTime.MINUTES_PER_DAY })
    end)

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

        it('leaves its master\'s side when the master is discharged', function()
            local conflict = startMatch(player)
            conflict:addPlayer(player, 0)
            conflict:setState(xi.conflictState.ACTIVE)
            conflict:setCombatEnabled(true)

            player:spawnPet(xi.petId.CARBUNCLE)
            local pet = player:getPet()
            assert(pet, 'setup: the avatar was not summoned')

            local entry = player:getConflictEntry()
            assert(entry, 'setup: the player should hold an entry')
            assert(entry:leave(), 'setup: the discharge should go through')

            assert(pet:getAllegiance() == xi.allegiance.PLAYER, 'the avatar kept its side after the discharge')
        end)

        it('damages an opposing participant with its melee', function()
            local conflict = startMatch(player)
            conflict:addPlayer(player, 0)
            conflict:setState(xi.conflictState.ACTIVE)
            conflict:setCombatEnabled(true)

            player:spawnPet(xi.petId.CARBUNCLE)
            assert(player:getPet(), 'setup: the avatar was not summoned')

            local opponent = spawnOpponent(conflict, player)
            local startHp  = opponent:getHP()

            player:petAttack(opponent)
            for _ = 1, 30 do
                if opponent:getHP() < startHp then
                    break
                end

                xi.test.world:skipTime(1)
            end

            assert(opponent:getHP() < startHp, 'the avatar did no damage to an opposing participant')
        end)

        it('credits its master with the kill', function()
            local conflict = startMatch(player)
            conflict:addPlayer(player, 0)
            conflict:setCombatEnabled(true)

            player:spawnPet(xi.petId.CARBUNCLE)
            local pet = player:getPet()
            assert(pet, 'setup: the avatar was not summoned')

            local entry = player:getConflictEntry()
            assert(entry, 'setup: the player should hold an entry')

            local pointsBefore = entry:getPoints()
            local opponent     = spawnOpponent(conflict, player)

            opponent:takeDamage(opponent:getHP(), pet)
            xi.test.world:tick(xi.tick.ZONE)

            assert(opponent:isDead(), 'setup: the opponent should have been killed')
            assert(entry:hasGateBreach(), 'a kill by the avatar should give its master Gate Breach')
            assert(entry:getPoints() > pointsBefore, 'a kill by the avatar should pay its master kill points')
        end)

        -- TODO: Capture needed. This asserts what the engine does: the avatar is re-levelled, not dismissed.
        it('caps an avatar already out when the level cap applies', function()
            player:spawnPet(xi.petId.CARBUNCLE)

            local conflict = startMatch(player, 50)
            conflict:addPlayer(player, 0)
            conflict:setLevelRestrictionEnabled(true)

            local pet = player:getPet()
            assert(pet, 'the avatar was dismissed by the level cap')
            assert(pet:getMainLvl() <= 50, string.format('the avatar stayed at level %d', pet:getMainLvl()))
        end)
    end)

    describe('other pet jobs', function()
        it('gives a wyvern called mid-match its master\'s side', function()
            player = xi.test.world:spawnPlayer({ zone = xi.zone.JUGNER_FOREST, job = xi.job.DRG, level = 75 })

            local conflict = startMatch(player)
            conflict:addPlayer(player, 1)
            conflict:setCombatEnabled(true)

            player.actions:useAbility(player, xi.jobAbility.CALL_WYVERN)
            xi.test.world:tickEntity(player)

            local pet = player:getPet()
            assert(pet, 'the wyvern could not be called mid-match')
            assert(pet:getAllegiance() == xi.allegiance.BASTOK, 'the wyvern did not join its master\'s side')
        end)

        it('gives an automaton activated mid-match its master\'s side', function()
            player = xi.test.world:spawnPlayer({ zone = xi.zone.JUGNER_FOREST, job = xi.job.PUP, level = 75 })
            player:unlockAttachment(xi.item.HARLEQUIN_FRAME)
            player:unlockAttachment(xi.item.HARLEQUIN_HEAD)

            local conflict = startMatch(player)
            conflict:addPlayer(player, 1)
            conflict:setCombatEnabled(true)

            player.actions:useAbility(player, xi.jobAbility.ACTIVATE)
            xi.test.world:tickEntity(player)

            local pet = player:getPet()
            assert(pet, 'the automaton could not be activated mid-match')
            assert(pet:getAllegiance() == xi.allegiance.BASTOK, 'the automaton did not join its master\'s side')
        end)

        -- Charm on a player binds or misses. It never charms.
        it('never charms an opposing player', function()
            player = xi.test.world:spawnPlayer({ zone = xi.zone.JUGNER_FOREST, job = xi.job.BST, level = 75 })

            local conflict = startMatch(player)
            conflict:addPlayer(player, 0)
            conflict:setState(xi.conflictState.ACTIVE)
            conflict:setCombatEnabled(true)

            local opponent = spawnOpponent(conflict, player)

            player.actions:useAbility(opponent, xi.jobAbility.CHARM)
            xi.test.world:tickEntity(player)

            assert(not player:getPet(), 'the beastmaster took an opposing player as a pet')
            assert(not opponent:isCharmed(), 'an opposing player was charmed')
            assert(opponent:getAllegiance() == xi.allegiance.BASTOK, 'the opposing player changed sides')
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

            local before = xi.trust.canCast(player, GetSpell(xi.magic.spell.SHANTOTTO))
            assert(before == 0, string.format('setup: an alter ego should be callable before combat, got %s', tostring(before)))

            conflict:setCombatEnabled(true)

            local result = xi.trust.canCast(player, GetSpell(xi.magic.spell.SHANTOTTO))

            assert(result == xi.msg.basic.TRUST_NO_CAST_TRUST, string.format('an alter ego could be called mid-match, got %s', tostring(result)))
        end)

        -- Outside a match, so the refusal comes from the duplicate and not from the match.
        it('still refuses the same alter ego twice', function()
            player:spawnTrust(xi.magic.spell.SHANTOTTO)

            -- Clear of the two minute wait after someone joins the party.
            xi.test.world:skipTime(121)
            assert(trustOf(player), 'setup: the alter ego was not called')

            local other = xi.trust.canCast(player, GetSpell(xi.magic.spell.NAJI))
            assert(other == 0, string.format('setup: a different alter ego should be callable, got %s', tostring(other)))

            local result = xi.trust.canCast(player, GetSpell(xi.magic.spell.SHANTOTTO))
            assert(result == -1, string.format('the same alter ego could be called twice, got %s', tostring(result)))
        end)
    end)

    describe('Monipulators', function()
        it('cannot take a seat', function()
            player = monstrosity.spawnMonipulator(xi.zone.JUGNER_FOREST)

            local conflict = startMatch(player)

            assert(not conflict:addPlayer(player, 0), 'a Monipulator was seated')
            assert(not player:getConflictEntry(), 'a Monipulator holds an entry')
        end)

        -- A Monipulator triggers nothing outside the Feretory, so the Herald doesn't answer at all.
        it('gets no answer from the Herald', function()
            player = monstrosity.spawnMonipulator(xi.zone.JUGNER_FOREST)

            -- Gestation would refuse the talk before the Herald could.
            player:delStatusEffect(xi.effect.GESTATION)
            player:addKeyItem(xi.keyItem.BALLISTA_LICENSE)

            local conflict = startMatch(player)
            xi.conflict.startSignup(conflict)
            conflict:setSignupState(xi.conflictSignupState.NATIONS)

            player.entities:gotoAndTrigger('Herald')

            assert(not player:isInEvent(), 'the Herald answered a Monipulator')
            assert(not player:getConflictEntry(), 'the Herald seated a Monipulator')
        end)

        it('neither hits nor is hit by a participant', function()
            local monipulator = monstrosity.spawnMonipulator(xi.zone.JUGNER_FOREST)
            monipulator:delStatusEffect(xi.effect.GESTATION)

            player = xi.test.world:spawnPlayer({ zone = xi.zone.JUGNER_FOREST, job = xi.job.WAR, level = 75 })
            player:setPos(monipulator:getXPos(), monipulator:getYPos(), monipulator:getZPos())

            local conflict = startMatch(player)
            conflict:addPlayer(player, 0)
            conflict:setCombatEnabled(true)

            local playerHp      = player:getHP()
            local monipulatorHp = monipulator:getHP()

            player.actions:engage(monipulator)
            monipulator.actions:engage(player)
            for _ = 1, 10 do
                xi.test.world:skipTime(1)
            end

            assert(monipulator:getHP() == monipulatorHp, 'a participant damaged a Monipulator')
            assert(player:getHP() == playerHp, 'a Monipulator damaged a participant')
        end)
    end)
end)
