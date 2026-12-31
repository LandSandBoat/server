-----------------------------------
-- Area: Windurst Walls
--  NPC: Naih Arihmepp
-- !pos -64.578 -13.465 202.147 239
-----------------------------------
---@type TNpcEntity
local entity = {}

local paths =
{
    { { x = -63.660, y = -12.499, z = 204.874, wait = 3100 } },
    { { x = -67.755, y = -12.348, z = 192.724, wait = 3100 }, { rotation = 93, wait = 1300 } },
    { { x = -69.092, y = -12.273, z = 184.991, wait = 3100 } },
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

entity.onTrigger = function(player, npc)
    player:startEvent(326)
end

return entity
