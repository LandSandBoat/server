-----------------------------------
-- Area: Abyssea - Tahrongi
--   NM: Iratham
-----------------------------------
---@type TMobEntity
local entity = {}

entity.onMobFight = function(mob, target)
    if mob:getHPP() < 20 then
        mob:setMobMod(xi.mobMod.SPELL_LIST, xi.mobSpellList.IRATHAM_HP_UNDER_20)
    elseif mob:getHPP() < 50 then
        mob:setMobMod(xi.mobMod.SPELL_LIST, xi.mobSpellList.IRATHAM_HP_UNDER_50)
    else
        -- I'm assuming that if it heals up, it goes back to the its original spell list.
        mob:setMobMod(xi.mobMod.SPELL_LIST, xi.mobSpellList.IRATHAM_HP_50TO100)
        -- This 'else' can be removed if that isn't the case, and a localVar added so it only execs once.
    end
end

return entity
