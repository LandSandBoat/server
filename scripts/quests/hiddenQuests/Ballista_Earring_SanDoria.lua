-----------------------------------
-- Ballista Earring (San d'Oria)
-----------------------------------
-- !setplayernation 0
-- !addkeyitem BALLISTA_LICENSE
-- Excenmille : !pos -229.344 7.999 22.976 231
-----------------------------------
-- Kept apart from the licence quest, whose sections all require no licence.
-----------------------------------
require('scripts/globals/conflict/license_quest')

local quest = HiddenQuest:new('BallistaEarringSanDoria')

xi.conflict.earringQuest(quest, xi.nation.SANDORIA)

return quest
