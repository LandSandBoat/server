-----------------------------------
-- func: !instance <zone id> <name>
-- desc: Load an instance and take you there
-----------------------------------
---@type TCommand
local commandObj = {}

commandObj.cmdprops =
{
    permission = 1,
    parameters = 'is'
}

local function error(player, msg)
    player:printToPlayer(fmt('{}\n!instance <zone id> <name>', msg))
end

commandObj.onTrigger = function(player, zoneID, name)
    if not zoneID or not name then
        error(player, 'You must provide a zone id and an instance name')
        return
    end

    local currentInstance = player:getInstance()
    if currentInstance then
        player:printToPlayer('It is not safe to use this command while inside an instance, try again after exiting.')
        currentInstance:fail()
    else
        player:printToPlayer(fmt('Creating instance: {}', name))
        player:createInstance(zoneID, name)
    end
end

return commandObj
