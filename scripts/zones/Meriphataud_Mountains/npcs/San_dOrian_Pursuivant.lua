-----------------------------------
-- Area: Meriphataud Mountains (119)
--  NPC: San d'Orian Pursuivant
-- Lends and takes back the Ballista Earring during a Conflict (Ballista) match.
-----------------------------------
require('scripts/globals/conflict/field_pursuivant')
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrigger = function(player, npc)
    xi.conflict.pursuivant.field.onTrigger(player, npc)
end

entity.onEventFinish = function(player, csid, option, npc)
    xi.conflict.pursuivant.field.onEventFinish(player, csid, option, npc)
end

return entity
