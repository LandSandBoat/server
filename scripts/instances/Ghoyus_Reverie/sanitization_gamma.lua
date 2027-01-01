-----------------------------------
-- Moblin Maze Mongers: Sanitization Team Gamma
--
-- The voucher on the tabula picks the maze, and its runes change it.
-- The mobs on the floors are made up. Capture needed.
-- TODO: The Rickety Ladder, and the other runes
-----------------------------------
local content = Instance:new(
{
    entrance =
    {
        zone   = xi.zone.LOWER_JEUNO,
        npc    = 'Maze_Mongers_Shopfront',
        events = { leader = 20001, others = 20002 },
        closed = zones[xi.zone.LOWER_JEUNO].text.NOTHING_OUT_OF_ORDINARY,
    },

    experimental = true,
    exitEvents   = { win = 10000, fail = 10000 },
    needs        = { level = 10 },
})

-- Capture needed
content.warps =
{
    floor_2 = { -320.000, 0.000, -405.000 },
    floor_3 = { -361.000, 0.000, -405.000 },
}

local voucher        = 3
local trialByNumbers = xi.item.MAZE_RUNE_102 - xi.item.MAZE_RUNE_001 + 1

local tabulas =
set{
    xi.item.MAZE_TABULA_M01,
    xi.item.MAZE_TABULA_M02,
    xi.item.MAZE_TABULA_M03,
    xi.item.MAZE_TABULA_R01,
    xi.item.MAZE_TABULA_R02,
    xi.item.MAZE_TABULA_R03,
}

content.steps =
{
    {
        name = 'floor_1',
    },

    {
        name = 'floor_2',
        warp = 'floor_2',
    },

    {
        name   = 'floor_3',
        groups = { 'floor_1' },
        warp   = 'floor_3',
    },
}

-- The player keeps the tabula.
function content:readTrade(player, trade)
    local tabula = trade:getItem(0)
    if
        not tabula or
        trade:getItemCount() ~= 1 or
        not tabulas[tabula:getID()]
    then
        return nil
    end

    local data = tabula:getExData()
    if data.voucher ~= voucher then
        return nil
    end

    local hasTrial = utils.any(data.runes, function(_, rune)
        return rune.id == trialByNumbers
    end)

    return { hasTrial = hasTrial }, { voucher }
end

-- Only a maze with Trial by Numbers has the last floor.
function content:pickSteps(instance)
    if instance:getData().settings.hasTrial then
        return self.steps
    end

    return { self.steps[1], self.steps[2] }
end

return content
