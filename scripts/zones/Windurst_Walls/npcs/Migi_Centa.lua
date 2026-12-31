-----------------------------------
-- Area: Windurst Walls
--  NPC: Migi Centa
-----------------------------------
---@type TNpcEntity
local entity = {}

local paths =
{
    { { x = 47.213, y = -10.022, z = 20.012, wait = 3100 } },
    { { x = 52.357, y = -9.726, z = 31.661, wait = 3100 } },
    { { x = 59.035, y = -9.492, z = 32.812, wait = 3100 }, { rotation = 125, wait = 1300 } },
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
