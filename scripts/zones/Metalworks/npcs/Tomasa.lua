-----------------------------------
-- Area: Metalworks
--  NPC: Tomasa
-----------------------------------
---@type TNpcEntity
local entity = {}

local pathNodes =
{
    { x = -13.796, y = -10.000, z = -19.127, wait = 1500 },
    { rotation = 126, wait = 5500 },
    { x = -12.339, z = -29.710, wait = 1500 },
    { rotation = 3, wait = 5500 },
}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:setPos(xi.path.first(pathNodes))
    npc:pathThrough(pathNodes, xi.path.flag.PATROL)
end

entity.onTrigger = function(player, npc)
    local stock =
    {
        { xi.item.LOAF_OF_IRON_BREAD,         100, 3 },
        { xi.item.BRETZEL,                     25, 2 },
        { xi.item.SAUSAGE_ROLL,               278, 1 },
        { xi.item.BAKED_POPOTO,               320, 3 },
        { xi.item.SAUSAGE,                    156, 2 },
        { xi.item.HARD_BOILED_EGG,             80, 1 },
        { xi.item.BOWL_OF_PEBBLE_SOUP,        200, 3 },
        { xi.item.BOWL_OF_EGG_SOUP,          3269, 1 },
        { xi.item.FLASK_OF_DISTILLED_WATER,    12, 3 },
        { xi.item.BOTTLE_OF_MELON_JUICE,     1100, 2 },
        { xi.item.BOTTLE_OF_PINEAPPLE_JUICE,  397, 1 },
    }

    player:showText(npc, zones[xi.zone.METALWORKS].text.TOMASA_SHOP_DIALOG)
    xi.shop.nation(player, stock, xi.nation.BASTOK)
end

return entity
