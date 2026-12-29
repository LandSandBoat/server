-----------------------------------
-- Shared by the instance tests.
-----------------------------------
local instances = {}

-- The server creates a requested instance on the next time tick.
---@param player CClientEntityPair
---@param zoneId xi.zone
---@param name string
---@return CInstance
function instances.awaitCreation(player, zoneId, name)
    xi.test.world:tick(xi.tick.TIME)

    local instance = player:getInstance()
    assert(instance, 'The instance was not created')
    assert(instance:getZone():getID() == zoneId and instance:getName() == name, string.format('Got %s', instance:getName()))

    return instance
end

---@param player CClientEntityPair
---@param zoneId xi.zone
---@param name string
---@return CInstance
function instances.create(player, zoneId, name)
    player:createInstance(zoneId, name)

    return instances.awaitCreation(player, zoneId, name)
end

-- Finishes the zone change. The instance script hands out effects and key items a few ticks later.
---@param player CClientEntityPair
---@param zoneId xi.zone
---@return CInstance?
function instances.arrive(player, zoneId)
    xi.test.world:tick()
    player.assert:inZone(zoneId)

    for _ = 1, 3 do
        xi.test.world:tick()
    end

    return player:getInstance()
end

-- The framework tests run on Light in the Darkness: ten quadav, one entrance and no slots.
instances.light =
{
    zone     = xi.zone.RUHOTZ_SILVERMINES,
    name     = 'light_in_the_darkness',
    keyItem  = xi.keyItem.MINE_SHAFT_KEY,
    entrance = { zone = xi.zone.PASHHOW_MARSHLANDS_S, npc = 'Corroded_Door', event = 3, member = 4 },
}

-- A player at its entrance who may enter.
---@return CClientEntityPair
function instances.spawnForLight()
    local log     = xi.questLog.CRYSTAL_WAR
    local questId = xi.quest.id.crystalWar.LIGHT_IN_THE_DARKNESS
    local player  = xi.test.world:spawnPlayer({ zone = instances.light.entrance.zone, level = 75 })
    player:addQuest(log, questId)
    xi.quest.setVar(player, log, questId, 'Prog', 4)
    player:addKeyItem(instances.light.keyItem)
    player.entities:moveTo(instances.light.entrance.npc)

    return player
end

-- Takes one player in, past the cutscene.
---@return CClientEntityPair player
---@return CInstance instance
---@return TInstance content
function instances.enterLight()
    local light  = instances.light
    local player = instances.spawnForLight()
    player:setUnkillable(true)
    player.entities:gotoAndTrigger(light.entrance.npc)
    player.events:update(light.entrance.event, 0)
    instances.awaitCreation(player, light.zone, light.name)
    player.events:finish(light.entrance.event, 4)

    local instance = assert(instances.arrive(player, light.zone))
    player.events:expect({ eventId = 4 })

    return player, instance, GetCachedInstanceScript(light.zone, light.name)
end

-- A tick takes time too.
---@param seconds number
function instances.wait(seconds)
    local finish = xi.test.world:getSteadyTime() + seconds
    while xi.test.world:getSteadyTime() < finish do
        xi.test.world:skipTime(1)
    end

    xi.test.world:tick(xi.tick.TIME)
end

---@param instance CInstance
---@return integer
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
