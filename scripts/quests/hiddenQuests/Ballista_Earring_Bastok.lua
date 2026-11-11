-----------------------------------
-- Ballista Earring (Bastok)
-----------------------------------
-- !setplayernation 1
-- !addkeyitem BALLISTA_LICENSE
-- Invincible_Shield : !pos -51.083 -10.000 2.126 237
-----------------------------------
-- Kept apart from the licence quest, whose sections all require no licence.
-----------------------------------
require('scripts/globals/conflict/license_quest')

local quest = HiddenQuest:new('BallistaEarringBastok')

xi.conflict.earringQuest(quest, xi.nation.BASTOK)

return quest
