-----------------------------------
-- Area: Windurst Walls
--  NPC: Suhie-Kaihie
-----------------------------------
---@type TNpcEntity
local entity = {}

local paths =
{
    { { x = -151.199, y = -2.500, z = 149.671, wait = 3100 } },
    { { x = -156.332, y = -2.500, z = 149.692, wait = 3100 }, { rotation = 209, wait = 1300 } },
    { { x = -166.101, y = -2.500, z = 149.860, wait = 2700 }, { rotation = 162 } },
}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:setPos(xi.path.first(paths[1]))
    npc:setLocalVar('point', 1)
    npc:pathThrough(paths[1], xi.path.flag.PATROL)
end

-- Walks to a random point. If it picks the point it is already at, it stays there for another wait.
entity.onPathComplete = function(npc)
    local index = math.randomInt(1, #paths)
    if index == npc:getLocalVar('point') then
        -- Already at this point: turn to heading 0 and wait again.
        npc:pathThrough({ { rotation = 0, wait = paths[index][1].wait }, paths[index][2] }, xi.path.flag.PATROL)
        return
    end

    npc:setLocalVar('point', index)
    npc:pathThrough(paths[index], xi.path.flag.PATROL)
end

return entity
