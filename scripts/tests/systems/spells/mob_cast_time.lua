describe('Mob cast times', function()
    local player
    local mob
    local mpModifier

    local playerCastTime = 5
    local mobCastTime    = 8.5

    -- Test time moves in steps of just over a second, so a cast can end up to one step late.
    local tolerance = 1.5

    local keepAlive = xi.test.helpers.useUnkillableMob(function(target)
        target:setMobMod(xi.mobMod.NO_SPELL_COST, 0)
        target:setMod(xi.mod.MP, mpModifier)
        target:setAutoAttackEnabled(true)
        target:removeListener('TEST_CAST_START')
        target:removeListener('TEST_CAST_END')
        target:updateHealth()
    end)

    before_each(function()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.WEST_RONFAURE, job = xi.job.BLM, level = 75 })
        mob    = player.entities:get('Wild_Rabbit')
        mob:respawn()
        mpModifier = mob:getMod(xi.mod.MP)
        keepAlive(mob)
        mob:clearPath()
        mob:setAutoAttackEnabled(false)
        player.entities:moveTo(mob:getID())
        stub('xi.spells.damage.useDamageSpell', 0)
    end)

    local function assertCastTakes(baseSeconds, caster, startCast)
        local startedAt
        local finishedAt

        caster:addListener('MAGIC_START', 'TEST_CAST_START', function(_, _, spell)
            if spell:getID() == xi.magic.spell.THUNDER_IV then
                startedAt = xi.test.world:getSteadyTime()
            end
        end)

        caster:addListener('MAGIC_USE', 'TEST_CAST_END', function(_, _, spell)
            if spell:getID() == xi.magic.spell.THUNDER_IV then
                finishedAt = finishedAt or xi.test.world:getSteadyTime()
            end
        end)

        startCast()
        for _ = 1, 15 do
            if not finishedAt then
                xi.test.world:skipTime(1)
                xi.test.world:tickEntity(caster)
            end
        end

        assert(startedAt and finishedAt, 'precondition: Thunder IV was cast')

        local reduction = caster:getMod(xi.mod.FASTCAST) + caster:getMod(xi.mod.ELEMENTAL_CELERITY)
        local expected  = baseSeconds * (100 - reduction) / 100
        local elapsed   = finishedAt - startedAt
        assert(elapsed >= expected and elapsed <= expected + tolerance, string.format('expected %.2f seconds, took %.2f', expected, elapsed))
    end

    it('apply to mobs', function()
        mob:setMobMod(xi.mobMod.NO_SPELL_COST, 1)
        assertCastTakes(mobCastTime, mob, function()
            mob:castSpell(xi.magic.spell.THUNDER_IV, player)
        end)
    end)

    it('apply to the elemental spirits of players', function()
        player:changeJob(xi.job.SMN)
        player:spawnPet(xi.petId.THUNDER_SPIRIT)
        local spirit = player:getPet()
        assert(spirit, 'precondition: the spirit was summoned')
        spirit:setMobMod(xi.mobMod.NO_SPELL_COST, 1)
        assertCastTakes(mobCastTime, spirit, function()
            spirit:castSpell(xi.magic.spell.THUNDER_IV, mob)
        end)
    end)

    it('do not apply to players', function()
        player:addSpell(xi.magic.spell.THUNDER_IV)
        assertCastTakes(playerCastTime, player, function()
            player.actions:useSpell(mob, xi.magic.spell.THUNDER_IV)
        end)
    end)

    it('do not apply to trusts', function()
        player:spawnTrust(xi.magic.spell.SHANTOTTO)
        xi.test.world:skipTime(1)
        local trust = player:getPartyWithTrusts()[2]
        assert(trust and trust:isTrust(), 'precondition: Shantotto was summoned')
        trust:setMobMod(xi.mobMod.NO_SPELL_COST, 1)
        assertCastTakes(playerCastTime, trust, function()
            trust:castSpell(xi.magic.spell.THUNDER_IV, mob)
        end)
    end)
end)
