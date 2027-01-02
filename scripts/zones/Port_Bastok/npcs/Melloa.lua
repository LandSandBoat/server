-----------------------------------
-- Area: Port Bastok
--  NPC: Melloa
-----------------------------------
---@type TNpcEntity
local entity = {}

local pathNodes =
{
    { x = -161.454, y = -7.482, z = -0.954, wait = 4500 },
    { rotation = 218, wait = 4500 },
    { x = -163.620, z = -0.737 },
    { x = -168.236, z = 4.670, wait = 4500 },
    { rotation = 245, wait = 4500 },
    { x = -163.620, z = -0.737 },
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
        { xi.item.BRETZEL,                     24, 2 },
        { xi.item.LOAF_OF_PUMPERNICKEL,       160, 1 },
        { xi.item.BAKED_POPOTO,               320, 3 },
        { xi.item.SAUSAGE,                    156, 2 },
        { xi.item.BOWL_OF_PEBBLE_SOUP,        200, 3 },
        { xi.item.BOWL_OF_EGG_SOUP,          3300, 1 },
        { xi.item.FLASK_OF_DISTILLED_WATER,    12, 3 },
        { xi.item.BOTTLE_OF_MELON_JUICE,     1100, 2 },
        { xi.item.BOTTLE_OF_PINEAPPLE_JUICE,  400, 1 },
        { xi.item.SLICE_OF_ROAST_MUTTON,      720, 2 },
    }

    player:showText(npc, zones[xi.zone.PORT_BASTOK].text.MELLOA_SHOP_DIALOG)
    xi.shop.nation(player, stock, xi.nation.BASTOK)
end

return entity
