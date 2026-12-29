-----------------------------------
-- The steps of a run, such as waves or floors
--
-- Each step spawns mobs, and is done when they are dead. Then the next one begins. After the last one, the run is won.
-- The three areas of Delve:
--
-- content.steps =
-- {
--     {
--         name      = 'first',
--         groups    = { 'twitherym', 'chapuli', 'scorpion' },
--         timeLimit = utils.minutes(15),
--     },
--
--     {
--         name   = 'second',
--         groups = { 'mastop', 'taxet' },
--         keep   = true,
--         opens  = { '_pi6' },
--     },
--
--     {
--         name   = 'boss',
--         groups = { 'muyingwa' },
--         opens  = { '_pi5' },
--     },
-- }
--
-- name         Also the group in the YAML that spawns, when there are no groups
-- groups       The groups that spawn. Can be empty
-- count        How many of the mobs have to be dead at the same time. Without it, all of them
-- keep         The mobs of earlier steps stay, and have to die too. Without it, they despawn
-- timeLimit    Seconds until the step is done, even with mobs alive
-- delay        Seconds between the end of the step before and this one
-- warp         Where everyone is moved to, by its name in content.warps. Players who come back later arrive there too
-- opens        Doors in the YAML
-- waits        The next step does not begin by itself. The script calls goToStep() or ends the run
-- exits        For more than one way on. A floor of Salvage goes by the door that a player opens:
--              { [205] = 'fourth_south', [206] = 'fourth_north' }. The script calls takeExit() with the key
--
-- Steps can have other fields for the hooks of the script. instance:getStage() is the number of the step in the list.
-----------------------------------
require('scripts/globals/instance/base')
-----------------------------------

-- The steps of this run. A class or a script can replace this when runs do not all have the same steps.
---@param instance CInstance
---@return TInstanceStep[]
function Instance:pickSteps(instance)
    return self.steps or {}
end

---@param content TInstance
---@param instance CInstance
---@return TInstanceStep[]
local function getSteps(content, instance)
    local data = instance:getData()
    data.steps = data.steps or content:pickSteps(instance)

    return data.steps
end

-- The current step.
---@param instance CInstance
---@return TInstanceStep?
function Instance:getStep(instance)
    return getSteps(self, instance)[instance:getData().step]
end

-- Changes what it takes to finish the step. Call it in onStep(). The goal is checked every second.
---@param instance CInstance
---@param goal fun(instance: CInstance): boolean
function Instance:setGoal(instance, goal)
    instance:getData().goal = goal
end

---@param instance CInstance
---@param index integer
function Instance:beginStep(instance, index)
    local step = getSteps(self, instance)[index]
    local data = instance:getData()

    if not step.keep then
        self:despawnGroups(instance)
        data.stepMobs = {}
    end

    data.step       = index
    data.stepBegan  = data.elapsed
    data.isStepDone = false
    data.nextStepAt = nil
    data.goal       = nil

    instance:setStage(index)

    for _, door in ipairs(step.opens or {}) do
        self:openDoor(instance, door)
    end

    -- Collects the mobs that have to die.
    for _, group in ipairs(step.groups or { step.name }) do
        for _, mobId in ipairs(self:spawnGroup(instance, group)) do
            -- Groups can share mobs.
            if not utils.contains(mobId, data.stepMobs) then
                table.insert(data.stepMobs, mobId)
            end
        end
    end

    if step.warp then
        instance:setEntryPos(self.warps[step.warp])

        for _, player in pairs(instance:getChars()) do
            player:setPos(self.warps[step.warp])
        end
    end

    self:run('onStep', instance, step)
end

---@param instance CInstance
function Instance:startSteps(instance)
    if #getSteps(self, instance) > 0 then
        self:beginStep(instance, 1)
    end
end

---@param content TInstance
---@param instance CInstance
---@param step TInstanceStep
---@return boolean
local function isGoalMet(content, instance, step)
    local data = instance:getData()
    if step.timeLimit and data.elapsed - data.stepBegan >= step.timeLimit then
        return true
    end

    if data.goal then
        return data.goal(instance)
    end

    -- Without mobs, there is something else to wait for.
    if #data.stepMobs == 0 then
        return false
    end

    local fallen = utils.sum(data.stepMobs, function(_, mobId)
        return content:isAnyAlive(instance, { mobId }) and 0 or 1
    end)

    return fallen >= (step.count or #data.stepMobs)
end

---@param instance CInstance
function Instance:checkStep(instance)
    if instance:completed() or instance:failed() then
        return
    end

    local data = instance:getData()
    if data.nextStepAt then
        if data.elapsed >= data.nextStepAt then
            self:beginStep(instance, data.step + 1)
        end

        return
    end

    local step = self:getStep(instance)
    if
        not step or
        data.isStepDone or
        not isGoalMet(self, instance, step)
    then
        return
    end

    data.isStepDone = true

    self:run('onStepDone', instance, step)

    -- The hook may have begun another step or ended the run.
    if
        step.exits or
        step.waits or
        not data.isStepDone or
        instance:completed() or
        instance:failed()
    then
        return
    end

    local following = getSteps(self, instance)[data.step + 1]
    if not following then
        instance:complete()
    elseif following.delay then
        data.nextStepAt = data.elapsed + following.delay
    else
        self:beginStep(instance, data.step + 1)
    end
end

-- Begins a step at once, even when the current one is not done.
---@param instance CInstance
---@param name string
function Instance:goToStep(instance, name)
    for index, step in ipairs(getSteps(self, instance)) do
        if step.name == name then
            self:beginStep(instance, index)
            return
        end
    end

    error(string.format('%s has no step \'%s\'', self.name, name))
end

-- Begins the step that an exit leads to. Returns false when the current step has no such exit.
---@param instance CInstance
---@param key any
---@return boolean
function Instance:takeExit(instance, key)
    local step = self:getStep(instance)
    local name = step and step.exits and step.exits[key]
    if not name then
        return false
    end

    self:goToStep(instance, name)

    return true
end

function Instance:checkSteps()
    -- Exits can lead to any step, so all names have to be known first.
    local steps = self.steps or {}
    local names = {}
    for index, step in ipairs(steps) do
        assert(step.name, string.format('step %d has no name', index))
        assert(not names[step.name], string.format('two steps are named \'%s\'', step.name))
        names[step.name] = true
    end

    -- Everything a step names has to exist.
    for _, step in ipairs(steps) do
        local groups = step.groups or { step.name }
        assert(#groups > 0 or step.exits or step.waits or step.timeLimit, string.format('step \'%s\' has nothing to wait for: no groups, exits, waits or timeLimit', step.name))
        assert(not step.exits or next(step.exits), string.format('step \'%s\' has no exits in its list. Use waits', step.name))
        assert(not step.warp or self.warps and self.warps[step.warp], string.format('step \'%s\' has the warp \'%s\', which is not in its warps', step.name, step.warp))

        for _, group in ipairs(groups) do
            assert(self.groups[group], string.format('step \'%s\' spawns the group \'%s\', which is not in the YAML', step.name, group))
        end

        for _, door in ipairs(step.opens or {}) do
            assert(self.doors[door] ~= nil, string.format('step \'%s\' opens \'%s\', which is not in the doors of the YAML', step.name, door))
        end

        for _, name in pairs(step.exits or {}) do
            assert(names[name], string.format('step \'%s\' has an exit to \'%s\', which is not a step', step.name, name))
        end
    end
end
