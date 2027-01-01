local instances = require('scripts.tests.helpers.instances')

describe('Moblin Maze Mongers', function()
    ---@type CClientEntityPair
    local player

    local shop   = 'Maze_Mongers_Shopfront'
    local event  = 20001
    local tabula = xi.item.MAZE_TABULA_M01

    before_each(function()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.LOWER_JEUNO, job = xi.job.WAR, level = 99 })
        player:setUnkillable(true)
    end)

    local function trade(voucher, runes)
        player:addItem({ id = tabula, exdata = { voucher = voucher, runes = runes } })
        player.actions:tradeNpc(shop, { tabula })
    end

    local function enter(runes)
        trade(3, runes)
        player.events:update(event, 0)
        xi.test.world:tick(xi.tick.TIME)
        player.events:finish(event, 4)

        return assert(instances.arrive(player, xi.zone.GHOYUS_REVERIE))
    end

    local function clearFloor(instance)
        for _, mob in pairs(instance:getMobs()) do
            if mob:isAlive() then
                mob:setHP(0)
            end
        end

        instances.wait(2)
    end

    it('has the floors of the voucher, one after the other', function()
        local instance = enter({})
        player.assert:hasItem(tabula)
        assert(instances.countAlive(instance) == 2, 'Not the first floor')

        clearFloor(instance)
        assert(player:getXPos() == -320, 'Not on the second floor')
        clearFloor(instance)
        assert(instance:completed(), 'Not won')
    end)

    it('has one more with Trial by Numbers', function()
        local instance = enter({ { id = 102, rotation = 0, position = 0 } })
        clearFloor(instance)

        -- The third has the mobs of the first, which spawn once their bodies are gone.
        clearFloor(instance)
        instances.wait(25)
        assert(not instance:completed(), 'Won too early')
        assert(instances.countAlive(instance) == 2, 'Nobody on the third floor')
        clearFloor(instance)
        assert(instance:completed(), 'Not won')
    end)

    it('opens for no other voucher, and not without a tabula', function()
        trade(5, {})
        player.events:expectNotInEvent()
        player.entities:gotoAndTrigger(shop)
        player.events:expectNotInEvent()
    end)
end)
