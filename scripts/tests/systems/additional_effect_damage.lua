describe('Additional effect damage', function()
    local cap = 20

    ---@type CClientEntityPair
    local player
    ---@type CTestEntity
    local mob

    before_each(function()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.ROLANBERRY_FIELDS, job = xi.job.WAR, level = 75 })
        mob    = player.entities:moveTo('Goblin_Pathfinder')
        if not mob:isSpawned() then
            mob:spawn()
        end

        mob:setUnkillable(true)
        mob:setMod(xi.mod.RECEIVED_DAMAGE_CAP, 0)
    end)

    it('stops at the damage cap of a mob', function()
        mob:setMod(xi.mod.RECEIVED_DAMAGE_CAP, cap)
        local damage = xi.additionalEffect.calcDamage(player, xi.element.FIRE, mob, 500)
        assert(damage > 0 and damage <= cap, string.format('%d damage', damage))
    end)

    it('has no limit when the mob has no cap', function()
        local damage = xi.additionalEffect.calcDamage(player, xi.element.FIRE, mob, 500)
        assert(damage > cap, string.format('%d damage', damage))
    end)

    -- Attacks until an enspell does damage, and returns how much.
    local function getEnspellDamage()
        local damage = 0
        mob:addListener('TAKE_DAMAGE', 'ENSPELL_DAMAGE', function(mobArg, amount, attacker, attackType)
            if attackType == xi.attackType.MAGICAL then
                damage = amount
            end
        end)

        player:setUnkillable(true)
        player:setMod(xi.mod.ACC, 1000)
        player:addStatusEffect(xi.effect.ENFIRE, { power = 500, duration = 180, origin = player })
        player:setPos(mob:getXPos() + 1, mob:getYPos(), mob:getZPos())
        player:lookAt(mob:getPos())
        player.actions:engage(mob)

        for _ = 1, 180 do
            if damage == 0 then
                player:setPos(mob:getXPos() + 1, mob:getYPos(), mob:getZPos())
                player:lookAt(mob:getPos())
                xi.test.world:skipTime(1)
            end
        end

        mob:removeListener('ENSPELL_DAMAGE')
        assert(damage > 0, 'No enspell damage')

        return damage
    end

    -- Of 41 captured enspell hits on Metal Crabs, 39 did 1 damage, which is their cap. The other two did 0.
    it('stops at the cap for enspells too', function()
        mob:setMod(xi.mod.RECEIVED_DAMAGE_CAP, cap)
        local damage = getEnspellDamage()
        assert(damage <= cap, string.format('%d damage', damage))
    end)

    it('has no limit for enspells when the mob has no cap', function()
        local damage = getEnspellDamage()
        assert(damage > cap, string.format('%d damage', damage))
    end)
end)
