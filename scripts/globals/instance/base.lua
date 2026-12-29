-----------------------------------
-- Instances
--
-- An instance script (scripts/instances/<zone>/<name>.lua) says what happens in a run:
--
-- local content = Instance:new(
-- {
--     entrance   = { zone = xi.zone.PASHHOW_MARSHLANDS_S, npc = 'Corroded_Door', events = { leader = 3, others = 4 } },
--     needs      = { level = 75 },
--     exitEvents = { win = 10000 },
-- })
--
-- content.steps =
-- {
--     { name = 'quadav' },
-- }
--
-- return content
--
-- data/zones/<zone>/instances.yaml has what the server needs to build it: mobs, NPCs, doors, the time limit, and where players arrive.
-- Instances of the same system share a class, in scripts/globals/instance/classes/.
-- docs/wiki/How-to-write-an-Instance.md explains all of it.
--
-- self is the instance as its script describes it, and is the same for every run. instance is one run.
--
-- Hooks. The one of Instance runs first, then the one of the class, then the one of the script. Do not call the hook of your class.
-- Each gets the run as its first argument, and the data of the run (instance:getData()) after the ones listed here:
-- function content:onTick(instance, elapsed, data)
--
-- onLoad()                                            The zone loads. There is no run yet. After a failed assert(), nobody can enter
-- onCreated(instance, leader)                         Right after the run is created. No mob has spawned yet
-- onConfirmed(instance, leader)                       The leader can not back out any more. Take what only the leader pays here
-- onFirstEnter(instance, player)                      A player arrives for the first time
-- onStep(instance, step)                              A step begins
-- onStepDone(instance, step)                          A step is done
-- onMobSpawn(instance, mob)                           A mob spawns or respawns. Runs before the script of the mob
-- onMobDefeated(instance, mob)                        A mob dies
-- onGroupDefeated(instance, name)                     The last mob of a group dies
-- onTick(instance, elapsed)                           Once for every second since the first player arrived. None is skipped
-- onProgress(instance, progress)                      After instance:setProgress()
-- onComplete(instance)                                The run is won
-- onFail(instance)                                    The run is lost
-- onTimeUp(instance)                                  A run that was won ends because time is up or everyone is down. Runs before the exit event
-- onLeave(instance, player)                           A player leaves for another zone. Does not run when they log out
-- onTrigger(instance, player, npc)                    A player uses an NPC or a door. Return 0 to stop the script of the NPC
-- onEventUpdate(instance, player, csid, option, npc)  Return 1 to accept the position that the client asks for
-- onEventFinish(instance, player, csid, option, npc)
-- onTriggerAreaEnter(instance, player, triggerArea)
-- onTriggerAreaLeave(instance, player, triggerArea)
--
-- Questions. The class and the script both have to return true.
--
-- canJoin(player)                                     Whether this player can enter. Asked for everyone in the party
-- canRegister(player)                                 Whether this player can lead. The key item they lack can be a second value
-- prepare(player, registration)                       The last check before the run is created. Before it returns false, it sends the
--                                                     player a message. What it adds to registration.settings is in data.settings later
--
-- Entrance:
--
-- eventParams(player)                                 Parameters of the entrance event, by position
-- readTrade(player, trade)                            With this, only a trade opens the instance. Returns the settings of the run when
--                                                     the items are right, or nil. Can return a list of parameters for the event too.
--                                                     The NPC keeps the items that npcUtil.tradeHasExactly() confirms
--
-- A run is won when its last step is done or a script calls instance:complete(). It is lost when time is up, when everyone is down, or
-- when a script calls instance:fail().
--
-- Missions and quests move on in their own file, with onInstanceEnter and onInstanceWin.
-----------------------------------
xi = xi or {}
xi.instance = xi.instance or {}
-----------------------------------

-- In milliseconds. A player whose client never ends the event that takes them in or out is moved after this.
xi.instance.maxEventTime = 35000

local settings =
{
    -- In seconds
    wipeTimeout  = 180, -- Once everyone is dead or gone
    timeWarnings = { 600, 300, 60, 30, 10 },

    -- For the enemies of an experimental instance, on top of twice their level
    experimentalMods =
    {
        [xi.mod.HPP]   = 400,
        [xi.mod.ATTP]  = 200,
        [xi.mod.RATTP] = 200,
        [xi.mod.MATT]  = 100,
    },
}

-- How many arguments each hook gets before the data of the run.
local hooks =
{
    onLoad             = 0,
    onCreated          = 2,
    onConfirmed        = 2,
    onFirstEnter       = 2,
    onStep             = 2,
    onStepDone         = 2,
    onMobSpawn         = 2,
    onMobDefeated      = 2,
    onGroupDefeated    = 2,
    onTick             = 2,
    onProgress         = 2,
    onComplete         = 1,
    onFail             = 1,
    onTimeUp           = 1,
    onLeave            = 2,
    onTrigger          = 3,
    onEventUpdate      = 5,
    onEventFinish      = 5,
    onTriggerAreaEnter = 3,
    onTriggerAreaLeave = 3,
}

-- The settings a class or a script can change.
---@class TInstance
Instance =
{
    staysAfterWin = false, -- Players stay after a win until something calls release()
    experimental  = false, -- It is not finished. Its enemies are far too strong, so that nobody can farm it
    alliance      = false, -- The whole alliance goes in
    needs         = nil,   -- { keyItem, leaderOnly, level, players }. For anything else, there is canJoin()
    exitEvents    = {},    -- { win, fail, isCutscene }. Without an event, players are sent out at once
    entrance      = nil,   -- The NPC that leads to it, see scripts/globals/instance/entrance/init.lua
    menuOption    = 0,     -- Its option in the menu of the NPC
    clientId      = 0,     -- Its id, for a client that answers with one
}

Instance.hooks = {}

-- Hooks go in a table of their own, so that a script can not call the hook of its class and run it twice.
---@param class TInstance
---@param key string
---@param value any
local function addField(class, key, value)
    if string.find(key, '^on%u') then
        class.hooks[key] = value
    else
        rawset(class, key, value)
    end
end

setmetatable(Instance, { __newindex = addField })

-- Makes a new class from this one. The fields are the settings it changes.
---@generic T : TInstance
---@param self T
---@param fields table?
---@return T
function Instance:extend(fields)
    local class = setmetatable({ parent = self, hooks = {} }, { __index = self, __newindex = addField })
    for key, value in pairs(fields or {}) do
        class[key] = value
    end

    return class
end

-- Makes the instance that a script returns. The class decides which fields it needs, such as the points of an assault.
---@generic T : TInstance
---@param self T
---@param fields table?
---@return T
function Instance:new(fields)
    return self:extend(fields)
end

-----------------------------------
-- Running the hooks
-----------------------------------

-- Instance first, the script last.
---@param content TInstance
---@return TInstance[]
local function getLevels(content)
    local levels = {}
    local level  = content
    while level do
        table.insert(levels, 1, level)
        level = level.parent
    end

    return levels
end

-- Runs a hook on every level. Returns the last value that is not nil.
---@param hook string
---@param instance CInstance? Only onLoad has none
---@param ... any
---@return any
function Instance:run(hook, instance, ...)
    local args  = { instance, ... }
    local count = hooks[hook]
    if instance then
        count       = count + 1
        args[count] = instance:getData()
    end

    local result
    for _, level in ipairs(getLevels(self)) do
        local func = level.hooks[hook]
        if func then
            local returned = func(self, unpack(args, 1, count))
            if returned ~= nil then
                result = returned
            end
        end
    end

    return result
end

-- The NPC that leads to it.
---@return TInstanceEntrance?
function Instance:findEntrance()
    return self.getEntrance and self:getEntrance() or self.entrance
end

-- Whether every level that has this function returns true.
---@param question 'canJoin'|'canRegister'|'prepare'
---@param ... any
---@return boolean isAllowed
---@return xi.keyItem? missingKeyItem
function Instance:allows(question, ...)
    for _, level in ipairs(getLevels(self)) do
        local func = rawget(level, question)
        if func then
            local isAllowed, missingKeyItem = func(self, ...)
            if not isAllowed then
                return false, missingKeyItem
            end
        end
    end

    return true
end

---@param content TInstance
---@return boolean
local function saysWhoMayEnter(content)
    return content.canJoin ~= nil or content.needs ~= nil
end

-- Whether this player may enter. When nothing says who may, nobody can.
---@param player CBaseEntity
---@param isLeader boolean
---@return boolean
function Instance:admits(player, isLeader)
    if not saysWhoMayEnter(self) then
        return false
    end

    local needs = self.needs or {}
    if player:getMainLvl() < (needs.level or 0) then
        return false
    end

    if
        needs.keyItem and
        (isLeader or not needs.leaderOnly) and
        not player:hasKeyItem(needs.keyItem)
    then
        return false
    end

    local isAllowed = self:allows('canJoin', player)

    return isAllowed
end

-- Sends one of the messages that every run has. Does nothing when IDs.lua of the zone does not have it.
---@param content TInstance
---@param instance CInstance
---@param name string
---@param ... integer
local function announce(content, instance, name, ...)
    local message = zones[content.zone].text[name]
    if message then
        content:broadcast(instance, message, ...)
    end
end

-----------------------------------
-- A run, from the start to the end. The engine calls these.
-- An error in a hook is raised only after the players are on their way out, or they would be stuck inside.
-----------------------------------

---@param leader CBaseEntity
---@param instance CInstance
function Instance:start(leader, instance)
    assert(not self.isBroken, 'it was not set up correctly when the zone loaded')

    local data = instance:getData()
    data.settings = xi.instance.entrance.getSettings(leader, self)
    data.leaderId = leader:getID()
    data.elapsed  = 0
    data.groupsUp = {}
    data.leaving  = {}
    data.toSpawn  = {}
    data.stepMobs = {}

    self:run('onCreated', instance, leader)
    self:startSteps(instance)

    xi.instance.entrance.onReady(leader, instance)
end

-- TODO: Let the engine run the hook itself, once no instance uses the old scripts.
---@param player CBaseEntity
function Instance:enter(player)
    local instance = player:getInstance()

    InteractionGlobal.lookup:onInstanceEnter(player, instance)
    self:run('onFirstEnter', instance, player)
end

---@param content TInstance
---@param instance CInstance
---@param elapsed integer
---@return boolean
local function isWipedOut(content, instance, elapsed)
    local data       = instance:getData()
    local isAnyoneUp = utils.any(instance:getChars(), function(_, player)
        return player:isAlive()
    end)

    if isAnyoneUp then
        data.wipedAt = nil
        return false
    end

    if not data.wipedAt then
        data.wipedAt = elapsed
        announce(content, instance, 'PARTY_FALLEN', settings.wipeTimeout / 60)
    end

    return elapsed - data.wipedAt > settings.wipeTimeout
end

---@param content TInstance
---@param instance CInstance
---@param timeLeft integer
local function warnOfTime(content, instance, timeLeft)
    if not utils.contains(timeLeft, settings.timeWarnings) then
        return
    end

    if timeLeft >= 60 then
        announce(content, instance, 'TIME_REMAINING_MINUTES', timeLeft / 60)
    else
        announce(content, instance, 'TIME_REMAINING_SECONDS', timeLeft)
    end
end

-- A mob does not spawn while its old body is still there, so those are tried again every second.
---@param instance CInstance
local function spawnWaiting(instance)
    local data    = instance:getData()
    local waiting = data.toSpawn
    data.toSpawn  = {}

    for _, mobId in ipairs(waiting) do
        local mob = GetMobByID(mobId, instance)
        if mob and mob:isSpawned() then
            table.insert(data.toSpawn, mobId)
        else
            data.leaving[mobId] = nil
            SpawnMob(mobId, instance)
        end
    end
end

-- Once a second.
---@param instance CInstance
---@param elapsed integer
function Instance:tick(instance, elapsed)
    local data = instance:getData()
    if data.isReleased then
        return
    end

    data.elapsed = elapsed

    local timeLeft = instance:getTimeLimit() - elapsed
    if timeLeft < 0 or isWipedOut(self, instance, elapsed) then
        if instance:completed() then
            local isFine, problem = pcall(self.run, self, 'onTimeUp', instance)
            self:release(instance)
            assert(isFine, problem)
        else
            instance:fail()
        end

        return
    end

    warnOfTime(self, instance, timeLeft)
    spawnWaiting(instance)

    self:run('onTick', instance, elapsed)
    self:checkStep(instance)
end

-- TODO: Let the engine run the hook itself, once no instance uses the old scripts.
---@param instance CInstance
---@param progress integer
function Instance:progress(instance, progress)
    self:run('onProgress', instance, progress)
end

---@param instance CInstance
function Instance:win(instance)
    local isFine, problem = pcall(self.run, self, 'onComplete', instance)

    for _, player in pairs(instance:getChars()) do
        InteractionGlobal.lookup:onInstanceWin(player, instance)
    end

    if not self.staysAfterWin then
        self:release(instance)
    end

    assert(isFine, problem)
end

---@param instance CInstance
function Instance:lose(instance)
    local isFine, problem = pcall(self.run, self, 'onFail', instance)
    self:release(instance)
    assert(isFine, problem)
end

-- Plays the exit event for everyone. Each player leaves when theirs ends or takes too long, and nobody can come back.
---@param instance CInstance
function Instance:release(instance)
    local data = instance:getData()
    if data.isReleased then
        return
    end

    data.isReleased = true
    instance:close()

    local event = self.exitEvents[instance:completed() and 'win' or 'fail']
    if not event then
        for _, player in pairs(instance:getChars()) do
            player:leaveInstance()
        end

        return
    end

    for _, player in pairs(instance:getChars()) do
        if self.exitEvents.isCutscene then
            player:startCutscene(event)
        else
            player:startEvent(event)
        end

        player:timer(xi.instance.maxEventTime, function(playerArg)
            local current = playerArg:getInstance()
            if current and current:getData() == data then
                playerArg:leaveInstance()
            end
        end)
    end
end

-----------------------------------
-- Checks when the zone loads
-----------------------------------

function Instance:onLoad()
    assert(saysWhoMayEnter(self), 'nobody can enter, as it has no canJoin and no needs')
    assert(not self.needs or not self.needs.keyItem or zones[self.zone].text.KEYITEM_LOST, 'its zone has no KEYITEM_LOST in IDs.lua, for the key item it needs')

    for name in pairs(self.needs or {}) do
        assert(utils.contains(name, { 'keyItem', 'leaderOnly', 'level', 'players' }), string.format('its needs have the unknown field \'%s\'', name))
    end

    for _, level in ipairs(getLevels(self)) do
        for hook in pairs(level.hooks) do
            assert(hooks[hook], string.format('there is no hook \'%s\'', hook))
        end

        -- A script that sets one of these by accident would replace what the framework does.
        for name in pairs(level) do
            local isTaken = level ~= Instance and type(rawget(Instance, name)) == 'function' and name ~= 'pickSteps'
            assert(not isTaken, string.format('\'%s\' is the name of a function of Instance', name))
        end
    end

    self:checkSteps()
end

-----------------------------------
-- What every run does
-----------------------------------

function Instance:onConfirmed(instance, leader)
    local needs = self.needs
    if needs and needs.keyItem and needs.leaderOnly then
        leader:delKeyItem(needs.keyItem)
    end
end

-- The level comes first, as it resets the mods. The mods come after the script of the mob, which can set the same ones.
function Instance:onMobSpawn(instance, mob)
    if not self.experimental or mob:isAlly() then
        return
    end

    mob:setMobLevel(math.min(mob:getMainLvl() * 2, 255))

    mob:addListener('SPAWN', 'EXPERIMENTAL_INSTANCE', function(mobArg)
        for mod, amount in pairs(settings.experimentalMods) do
            mobArg:addMod(mod, amount)
        end

        mobArg:updateHealth()
        mobArg:setHP(mobArg:getMaxHP())
    end)
end

function Instance:onFirstEnter(instance, player, data)
    if self.experimental then
        player:printToPlayer('This instance is unfinished. Enemies are much stronger than normal.', xi.msg.channel.NS_SHOUT)
    end

    local needs = self.needs
    if
        needs and
        needs.keyItem and
        (not needs.leaderOnly or player:getID() == data.leaderId)
    then
        -- What only the leader needs was taken when they confirmed.
        if not needs.leaderOnly then
            player:delKeyItem(needs.keyItem)
        end

        player:messageSpecial(zones[self.zone].text.KEYITEM_LOST, needs.keyItem)
    end
end

function Instance:onTrigger(instance, player, npc)
    if self.doors[npc:getName()] ~= nil then
        return 0
    end
end

function Instance:onEventUpdate(instance, player, csid, option, npc)
    return 0
end

function Instance:onEventFinish(instance, player, csid, option, npc)
    if csid == self.exitEvents.win or csid == self.exitEvents.fail then
        player:leaveInstance()
    end
end

function Instance:onMobDefeated(instance, mob, data)
    -- Groups can share mobs, so one death can be the last of several.
    for name, mobIds in pairs(self.groups) do
        if
            data.groupsUp[name] and
            utils.contains(mob:getID(), mobIds) and
            not self:isAnyAlive(instance, mobIds)
        then
            data.groupsUp[name] = false
            self:run('onGroupDefeated', instance, name)
        end
    end
end

function Instance:onFail(instance)
    announce(self, instance, 'MISSION_FAILED', 10, 10)
end

-----------------------------------
-- For scripts
-----------------------------------

-- Sends a message to everyone in the run.
---@param instance CInstance
---@param messageId integer
---@param ... integer
function Instance:broadcast(instance, messageId, ...)
    for _, player in pairs(instance:getChars()) do
        player:messageSpecial(messageId, ...)
    end
end

---@param instance CInstance
---@return integer seconds
function Instance:getTimeLeft(instance)
    return instance:getTimeLimit() - instance:getData().elapsed
end

---@param instance CInstance
---@param seconds integer
function Instance:setTimeLeft(instance, seconds)
    instance:setTimeLimit(instance:getData().elapsed + seconds)
end

-- Spawns the mobs of a group in the YAML. Those that are dead or despawning spawn again as soon as they are gone.
-- Those with a respawn time come back when they die. Returns their ids.
---@param instance CInstance
---@param name string
---@return integer[]
function Instance:spawnGroup(instance, name)
    local data = instance:getData()
    data.groupsUp[name] = true

    for _, mobId in ipairs(self.groups[name]) do
        local mob = assert(GetMobByID(mobId, instance))
        mob:allowRespawn(true)

        if not mob:isSpawned() then
            data.leaving[mobId] = nil
            SpawnMob(mobId, instance)
        elseif
            (mob:isDead() or data.leaving[mobId]) and
            not utils.contains(mobId, data.toSpawn)
        then
            table.insert(data.toSpawn, mobId)
        end
    end

    return self.groups[name]
end

-- Despawns every group.
---@param instance CInstance
function Instance:despawnGroups(instance)
    local data     = instance:getData()
    local groupsUp = data.groupsUp
    data.groupsUp  = {}
    data.toSpawn   = {}

    for name in pairs(groupsUp) do
        for _, mobId in ipairs(self.groups[name]) do
            local mob = assert(GetMobByID(mobId, instance))
            mob:allowRespawn(false)

            if mob:isAlive() then
                data.leaving[mobId] = true
                DespawnMob(mobId, instance)
            end
        end
    end
end

-- Also true for mobs that are about to spawn.
---@param instance CInstance
---@param mobIds integer[]
---@return boolean
function Instance:isAnyAlive(instance, mobIds)
    local toSpawn = instance:getData().toSpawn

    return utils.any(mobIds, function(_, mobId)
        local mob = GetMobByID(mobId, instance)

        return utils.contains(mobId, toSpawn) or (mob ~= nil and mob:isAlive())
    end)
end

-- The mob or NPC with this name. With several, the one with the lowest id. Raises an error when there is none.
---@param instance CInstance
---@param name string
---@return CBaseEntity
function Instance:find(instance, name)
    return assert(self:findAll(instance, name)[1], string.format('%s has no \'%s\'', self.name, name))
end

-- All mobs and NPCs with this name, sorted by id.
---@param instance CInstance
---@param name string
---@return CBaseEntity[]
function Instance:findAll(instance, name)
    local found = {}
    for _, entities in ipairs({ instance:getMobs(), instance:getNPCs() }) do
        for _, entity in pairs(entities) do
            if entity:getName() == name then
                table.insert(found, entity)
            end
        end
    end

    table.sort(found, function(first, second)
        return first:getID() < second:getID()
    end)

    return found
end

-- Makes a mob or an NPC follow a player until it is this close. Call it in onTick(). An NPC needs initNpcAi() first.
---@param walker CBaseEntity
---@param player CBaseEntity
---@param distance number
function Instance:walkAfter(walker, player, distance)
    if walker:checkDistance(player) > distance then
        walker:pathTo(player:getXPos(), player:getYPos(), player:getZPos(), xi.path.flag.SCRIPT)
    end
end

---@param instance CInstance
---@param name string
function Instance:openDoor(instance, name)
    for _, door in ipairs(self:findAll(instance, name)) do
        door:setAnimation(xi.animation.OPEN_DOOR)
    end
end

-- Moves each mob or NPC with this name to a different one of the places. Those without a place disappear.
---@param instance CInstance
---@param name string
---@param places TInstancePlace[]
function Instance:scatter(instance, name, places)
    local shuffled = utils.shuffle(places)
    for index, entity in ipairs(self:findAll(instance, name)) do
        if shuffled[index] then
            entity:setPos(shuffled[index])
        else
            entity:setStatus(xi.status.DISAPPEAR)
        end
    end
end
