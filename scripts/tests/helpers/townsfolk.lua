-----------------------------------
-- Checks for townsfolk that walk a route.
-----------------------------------
local townsfolk = {}

-- Runs the server tick by tick, so NPCs walk at their real pace.
function townsfolk.runFor(seconds, onTick)
    local finish = xi.test.world:getSteadyTime() + seconds
    while xi.test.world:getSteadyTime() < finish do
        xi.test.world:tick()

        if onTick then
            onTick(xi.test.world:getSteadyTime())
        end
    end
end

-- Follows a walker and checks the order of the points, the headings and the time stood at each.
-- Route is the order the points are visited in. Seconds is at least one lap plus the longest stop.
function townsfolk.checkRoute(walker)
    local player  = xi.test.world:spawnPlayer({ zone = walker.zone })
    local npc     = player.entities:get(walker.name)
    local visits  = {}
    local arrived = {}
    local turned  = {}
    local longest = {}

    townsfolk.runFor(walker.seconds, function(now)
        local pos = npc:getPos()
        for index, point in ipairs(walker.points) do
            -- An NPC that does not stop can walk 0.3 yalms past the point within a tick.
            local range = (point.wait or point.rotation) and 0.1 or 0.35
            if utils.distance(pos, point, true) < range then
                if not arrived[index] then
                    arrived[index] = now
                    table.insert(visits, index)
                end

                turned[index] = turned[index] or npc:getRotPos() == point.rotation
            elseif arrived[index] then
                longest[index] = math.max(longest[index] or 0, now - arrived[index])
                arrived[index] = nil
            end
        end
    end)

    local order = table.concat(visits)
    assert(#visits >= #walker.route, string.format('Only visited %s', order))
    assert(string.find(string.rep(walker.route, #visits), order, 1, true), string.format('Visited the points in the order %s', order))

    for index, point in ipairs(walker.points) do
        if point.rotation then
            assert(turned[index], string.format('Never faced %d at point %d', point.rotation, index))
        end

        if point.wait then
            assert(math.abs((longest[index] or 0) - point.wait) <= 1, string.format('Stood %.1f seconds at point %d, expected about %.1f', longest[index] or 0, index, point.wait))
        end
    end
end

return townsfolk
