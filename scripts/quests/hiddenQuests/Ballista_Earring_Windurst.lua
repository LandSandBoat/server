-----------------------------------
-- Ballista Earring (Windurst)
-----------------------------------
-- !setplayernation 2
-- !addkeyitem BALLISTA_LICENSE
-- Mhabi_Molkot : !pos -3.767 0.499 23.920 242
-----------------------------------
-- Kept apart from the licence quest, whose sections all require no licence.
-----------------------------------
require('scripts/globals/conflict/license_quest')

local quest = HiddenQuest:new('BallistaEarringWindurst')

xi.conflict.earringQuest(quest, xi.nation.WINDURST)

return quest
