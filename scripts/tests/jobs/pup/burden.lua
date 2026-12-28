describe('Automaton burden', function()
    ---@type CClientEntityPair
    local player

    local fire = xi.element.FIRE - 1
    local ice  = xi.element.ICE - 1

    before_each(function()
        player = xi.test.world:spawnPlayer(
            {
                job   = xi.job.PUP,
                level = 75,
                zone  = xi.zone.SOUTHERN_SAN_DORIA,
            })

        player:unlockAttachment(xi.item.HARLEQUIN_FRAME)
        player:unlockAttachment(xi.item.HARLEQUIN_HEAD)
        player:spawnPet(xi.petId.HARLEQUIN_FRAME)
        assert(player:getPet())

        player:reduceBurden(100, 0)
    end)

    local function assertOverloadChance(element, expected)
        local chance = player:getOverloadChance(element)

        assert(chance == expected, string.format('expected %d overload chance, got %d', expected, chance))
    end

    it('overloads past 30 burden', function()
        player:addBurden(fire, 60)
        assertOverloadChance(fire, 35)
    end)

    it('lowers only the given element with a negative amount', function()
        player:addBurden(fire, 60)
        player:addBurden(ice, 60)
        player:addBurden(fire, -10)

        assertOverloadChance(fire, 25)
        assertOverloadChance(ice, 35)
    end)

    it('does not drop below zero burden', function()
        player:addBurden(fire, -10)
        player:addBurden(fire, 40)

        assertOverloadChance(fire, 15)
    end)

    it('triples the threshold with Suppress Overload and keeps the full burden', function()
        player:addMod(xi.mod.SUPPRESS_OVERLOAD, 1)
        player:addBurden(fire, 100)

        assertOverloadChance(fire, 15)
    end)

    it('triples threshold bonuses from gear with Suppress Overload', function()
        player:addMod(xi.mod.SUPPRESS_OVERLOAD, 1)
        player:addMod(xi.mod.OVERLOAD_THRESH, 10)
        player:addBurden(fire, 120)

        assertOverloadChance(fire, 5)
    end)
end)
