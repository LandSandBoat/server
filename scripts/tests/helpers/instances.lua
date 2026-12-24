-----------------------------------
-- Shared by the instance tests.
-----------------------------------
local instances = {}

-- The server creates a requested instance on the next time tick.
function instances.awaitCreation(player, zoneId, name)
    xi.test.world:tick(xi.tick.TIME)

    local instance = player:getInstance()
    assert(instance, 'The instance was not created')
    assert(instance:getZone():getID() == zoneId and instance:getName() == name, string.format('Got %s', instance:getName()))

    return instance
end

function instances.create(player, zoneId, name)
    player:createInstance(zoneId, name)

    return instances.awaitCreation(player, zoneId, name)
end

-- Finishes the zone change. The instance script hands out effects and key items a few ticks later.
function instances.arrive(player, zoneId)
    xi.test.world:tick()
    player.assert:inZone(zoneId)

    for _ = 1, 3 do
        xi.test.world:tick()
    end

    return player:getInstance()
end

function instances.countAlive(instance)
    local alive = 0
    for _, mob in pairs(instance:getMobs()) do
        if mob:isAlive() then
            alive = alive + 1
        end
    end

    return alive
end

return instances
