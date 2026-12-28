-----------------------------------
-- Area: Hazhalm Testing Grounds
--   Mob: Flames of Muspelheim (Einherjar)
-----------------------------------
mixins = { require('scripts/mixins/families/bomb_cluster') }
-----------------------------------
---@type TMobEntity
local entity = {}

entity.onMobMobskillChoose = function(mob, target, skillId)
    return xi.mix.clusters.onMobMobskillChoose(mob, target)
end

return entity
