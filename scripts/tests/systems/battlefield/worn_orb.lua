-----------------------------------
-- A worn orb traded to a battlefield entrance is refused with a message and no event.
-- The trade must not keep the orb claimed, so it can be thrown away at once.
-----------------------------------
describe('A worn orb traded to the Burning Circle', function()
    it('can be thrown away right after the refusal', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.HORLAIS_PEAK })
        player:addItem(xi.item.STAR_ORB)
        assert(player:incrementItemWear(xi.item.STAR_ORB) == 1, 'the orb did not wear')

        player.actions:tradeNpc('BC_Entrance', { xi.item.STAR_ORB })
        assert(not player:getBattlefield(), 'a worn orb should not enter the battlefield')

        local slot = assert(player:getItemInvSlot(xi.item.STAR_ORB, 1))
        player.actions:dropItem(xi.inv.INVENTORY, slot, 1)

        -- thrown away from the inventory, it goes to the recycle bin
        assert(not player:hasItem(xi.item.STAR_ORB, xi.inv.INVENTORY), 'the refused trade kept the orb claimed, so it could not be thrown away')
        assert(player:hasItem(xi.item.STAR_ORB, xi.inv.RECYCLE_BIN), 'the thrown away orb is not in the recycle bin')
    end)
end)
