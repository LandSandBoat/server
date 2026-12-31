describe('Synergy furnace', function()
    ---@type CClientEntityPair
    local player

    before_each(function()
        xi.test.world:setSetting('main.ENABLE_SYNERGY', true)
        player = xi.test.world:spawnPlayer()
        player:gotoZone(xi.zone.BASTOK_MARKETS)
        player.events:expect({ eventId = 22 }) -- Rumors from the West
    end)

    it('finds the recipe whatever order the ingredients are traded in', function()
        local furnace = player.entities:moveTo('Synergy_Furnace')
        local items   = { xi.item.KITCHEN_PLATE, xi.item.KITCHEN_BRICK, xi.item.KITCHEN_STOVE }

        for _, itemId in ipairs(items) do
            player:addItem(itemId)
        end

        xi.synergy.attachToSynergyFurnace(player, furnace)
        player.actions:tradeNpc(furnace, items, { eventId = 4521 })

        local recipe = GetSynergyRecipeByID(furnace:getLocalVar('synergyFurnaceCurrentRecipe'))
        assert(recipe and recipe.result == xi.item.GALLEY_KITCHEN, 'wrong recipe')
    end)
end)
