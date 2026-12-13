-----------------------------------
-- Area: Abyssea - Altepa
--   NM: Rani
-----------------------------------
---@type TMobEntity
local entity = {}

entity.onMobFight = function(mob, target)
    if mob:getHPP() < 50 then
        mob:setMobMod(xi.mobMod.SPELL_LIST, xi.mobSpellList.RANI_HP_UNDER_50)
    elseif mob:getHPP() < 75 then
        mob:setMobMod(xi.mobMod.SPELL_LIST, xi.mobSpellList.RANI_HP_50TO75)
    else
        -- I'm assuming that if it heals up, it goes back to the its original spell list.
        mob:setMobMod(xi.mobMod.SPELL_LIST, xi.mobSpellList.RANI_HP_75TO100)
        -- This 'else' can be removed if that isn't the case, and a localVar added so it only execs once.
    end
end

return entity
