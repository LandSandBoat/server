-----------------------------------
-- Everything the server calls for an instance
--
-- Scripts in scripts/instances/ return an Instance.
-- TODO: Those in scripts/zones/ return a table of functions with the old names. Remove them here once all are converted.
-----------------------------------
xi = xi or {}
xi.instance = xi.instance or {}
-----------------------------------

-- What the script of an instance returned. Works before its zone is loaded.
---@param zoneId xi.zone
---@param name string
---@return table
xi.instance.getScript = function(zoneId, name)
    local script = GetCachedInstanceScript(zoneId, name)
    if script and script.run then
        script.zone = zoneId
        script.name = name
    end

    return script
end

-- Runs when the zone loads, for each script in scripts/instances/. After a mistake, nobody can enter the instance.
---@param zoneId xi.zone
---@param name string
---@param cameFrom xi.zone The entrance in the YAML
---@param groups table<string, integer[]> Ids of the mobs of each group in the YAML
---@param doors table<string, boolean> The doors in the YAML, and whether each is open at the start
xi.instance.onLoad = function(zoneId, name, cameFrom, groups, doors)
    local script = xi.instance.getScript(zoneId, name)
    if not script.run then
        LogCritical(string.format('scripts/instances: %s does not return an Instance, so nobody can enter', name))
        return
    end

    script.groups = groups
    script.doors  = doors

    local isFine, problem = pcall(function()
        local entrance = script:findEntrance()
        assert(entrance and entrance.zone == cameFrom, 'the zone of its entrance is not the one in the YAML')
        script:run('onLoad')
    end)

    if not isFine then
        script.isBroken = true
        LogCritical(string.format('The instance %s is not set up correctly, so nobody can enter: %s', name, problem))
    end
end

---@param instance CInstance
---@return table
local function getScriptOf(instance)
    return xi.instance.getScript(instance:getID(), instance:getName())
end

---@param instance CInstance
---@param method string The function of Instance
---@param oldName string The function of an old script
---@param ... any
local function callScript(instance, method, oldName, ...)
    local script = getScriptOf(instance)
    if script.run then
        script[method](script, ...)
    elseif script[oldName] then
        script[oldName](...)
    end
end

---@param instance CInstance
---@param leader CBaseEntity
xi.instance.onCreated = function(instance, leader)
    local script = getScriptOf(instance)
    if not script.run then
        assert(script.onInstanceCreatedCallback, 'no onInstanceCreatedCallback, so nobody can enter')(leader, instance)
        if script.onInstanceCreated then
            script.onInstanceCreated(instance)
        end

        return
    end

    local isStarted, problem = pcall(script.start, script, leader, instance)
    if not isStarted then
        instance:fail()
        xi.instance.entrance.onReady(leader, nil)
        error(problem, 0)
    end
end

---@param instance CInstance
---@param player CBaseEntity
xi.instance.onEnter = function(instance, player)
    callScript(instance, 'enter', 'afterInstanceRegister', player)
end

---@param instance CInstance
---@param elapsed integer
xi.instance.onTick = function(instance, elapsed)
    callScript(instance, 'tick', 'onInstanceTimeUpdate', instance, elapsed)
end

---@param instance CInstance
---@param progress integer
xi.instance.onProgress = function(instance, progress)
    callScript(instance, 'progress', 'onInstanceProgressUpdate', instance, progress)
end

---@param instance CInstance
xi.instance.onWin = function(instance)
    callScript(instance, 'win', 'onInstanceComplete', instance)
end

---@param instance CInstance
xi.instance.onLose = function(instance)
    callScript(instance, 'lose', 'onInstanceFailure', instance)
end

-- The instance a player is inside. player:getInstance() also returns one that they are about to enter.
---@param player CBaseEntity
---@return CInstance?
xi.instance.findInside = function(player)
    local instance = player:getInstance()

    return instance and instance:getID() == player:getZoneID() and instance or nil
end

-- Runs a hook of the instance. Nil without an instance, or with an old script.
-- Once players are being sent out, deaths no longer count.
---@param instance CInstance?
---@param hook string
---@param ... any
---@return any
xi.instance.runHook = function(instance, hook, ...)
    if not instance then
        return nil
    end

    local script = getScriptOf(instance)
    if
        not script.run or
        (hook == 'onMobDefeated' and instance:getData().isReleased)
    then
        return nil
    end

    return script:run(hook, instance, ...)
end

-----------------------------------
-- For InteractionGlobal
-- Both return the fallback for the quests and missions.
-----------------------------------

---@param name string
---@param instance CInstance? The one the player is inside
---@param fallbackFn function?
---@return function?
xi.instance.getAreaHandler = function(name, instance, fallbackFn)
    if not instance or not getScriptOf(instance).run then
        return fallbackFn
    end

    return function(...)
        return xi.instance.runHook(instance, name, ...)
    end
end

---@param name string
---@param player CBaseEntity
---@param csid integer
---@param npc CBaseEntity?
---@param fallbackFn function?
---@return function?
xi.instance.getEventHandler = function(name, player, csid, npc, fallbackFn)
    local entranceFn = xi.instance.entrance.getHandler(name, npc)
    if entranceFn then
        return entranceFn
    end

    local instance = xi.instance.findInside(player)
    local script   = instance and getScriptOf(instance)
    if not script or not script.run then
        return fallbackFn
    end

    return function(...)
        local answer = xi.instance.runHook(instance, name, ...)
        local isExit = csid == script.exitEvents.win or csid == script.exitEvents.fail
        if isExit or not fallbackFn then
            return answer
        end

        return fallbackFn(...) or answer
    end
end
