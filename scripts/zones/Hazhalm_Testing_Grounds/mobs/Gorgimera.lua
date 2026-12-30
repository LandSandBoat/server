-----------------------------------
-- Area: Hazhalm Testing Grounds
--   NM: Gorgimera (Einherjar)
-- Notes: Khimaira regular moves. Folded wings come back up after about 3 minutes.
-----------------------------------
mixins =
{
    require('scripts/mixins/families/khimaira'),
    require('scripts/mixins/draw_in'),
}
-----------------------------------
---@type TMobEntity
local entity = {}

entity.onMobInitialize = function(mob)
    xi.einherjar.onBossInitialize(mob)
end

entity.onMobFight = function(mob, target)
    if mob:getAnimationSub() == 0 then
        mob:setLocalVar('wingsUpAt', 0)
        return
    end

    -- 163, 193, 201 and 212 seconds in four retail fights
    if mob:getLocalVar('wingsUpAt') == 0 then
        mob:setLocalVar('wingsUpAt', GetSystemTime() + math.randomInt(160, 215))
    elseif GetSystemTime() >= mob:getLocalVar('wingsUpAt') then
        mob:setAnimationSub(0)
    end
end

return entity
