-----------------------------------
-- Area: Abyssea-Tahrongi
--   NM: Lachrymater
-----------------------------------
---@type TMobEntity
local entity = {}

local spellLists =
{
    [xi.day.FIRESDAY    ] = xi.mobSpellList.LACHRYMATER_FIREDAY,
    [xi.day.EARTHSDAY   ] = xi.mobSpellList.LACHRYMATER_EARTHDAY,
    [xi.day.WATERSDAY   ] = xi.mobSpellList.LACHRYMATER_WATERDAY,
    [xi.day.WINDSDAY    ] = xi.mobSpellList.LACHRYMATER_WINDDAY,
    [xi.day.ICEDAY      ] = xi.mobSpellList.LACHRYMATER_ICEDAY,
    [xi.day.LIGHTNINGDAY] = xi.mobSpellList.LACHRYMATER_THUNDERDAY,
    [xi.day.LIGHTSDAY   ] = xi.mobSpellList.LACHRYMATER_LIGHTDAY,
    [xi.day.DARKSDAY    ] = xi.mobSpellList.LACHRYMATER_DARKDAY,
}

entity.onMobSpawn = function(mob)
    mob:setSpellList(spellLists[VanadielDayOfTheWeek()])
end

return entity
