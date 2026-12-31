local woodworking = 1
local level       = 10

describe('Recipe list', function()
    ---@type CClientEntityPair
    local player

    before_each(function()
        player = xi.test.world:spawnPlayer()
    end)

    it('pages in the same order the recipe details are indexed', function()
        local firstPage = player.actions:recipeList(woodworking, level, 0)
        assert(#firstPage.items == 16, string.format('first page lists %d recipes, expected 16', #firstPage.items))
        assert(firstPage.nextItem ~= 0, 'first page does not point at a second page')

        local listed = firstPage.items
        table.insert(listed, firstPage.nextItem)

        for position, itemId in ipairs(listed) do
            local details = player.actions:recipeDetails(woodworking, level, position - 1)
            assert(details.itemId == itemId, string.format('recipe %d details are for %s, list shows %d', position, tostring(details.itemId), itemId))
        end

        local secondPage = player.actions:recipeList(woodworking, level, 16)
        assert(secondPage.items[1] == firstPage.nextItem, 'second page does not start where the first page pointed')
    end)

    it('sends empty details past the last recipe', function()
        local details = player.actions:recipeDetails(woodworking, level, 1000)
        assert(details.itemId == 0, 'details sent for a recipe past the end of the list')
    end)

    it('sends a random recipe', function()
        local recipe = player.actions:recipeRandom(woodworking, level)
        assert(recipe.itemId and recipe.itemId ~= 0, 'no recipe was picked')
    end)
end)
