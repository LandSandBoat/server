-----------------------------------
-- Area: La Vaule [S]
--   NM: Galarhigg (17125681 or 17125682 or 17125683)
--     : Fight for WOTG07 - Purple, The New Black
-----------------------------------
---@type TMobEntity
local entity = {}

entity.onMobWeaponSkill = function(mob, target, skill, action)
    local id = skill:getID()

    if
        id == xi.mobSkill.VULTURE_1 or
        id == xi.mobSkill.VULTURE_2 or
        id == xi.mobSkill.VULTURE_3
    then
        mob:delMod(xi.mod.FIRE_ABSORB, 100)
        mob:delMod(xi.mod.WATER_ABSORB, 100)
        mob:delMod(xi.mod.WIND_ABSORB, 100)
    end

    if id == xi.mobSkill.VULTURE_1 then -- follow with Flame Breath, fire absorb
        mob:setMod(xi.mod.FIRE_ABSORB, 100)
        mob:useMobAbility(xi.mobSkill.FLAME_BREATH)
    elseif id == xi.mobSkill.VULTURE_2 then -- follow with Poison Breath, water absorb
        mob:setMod(xi.mod.WATER_ABSORB, 100)
        mob:useMobAbility(xi.mobSkill.POISON_BREATH_DRAGON_1)
    elseif id == xi.mobSkill.VULTURE_3 then -- follow with Wind Breath, wind absorb
        mob:setMod(xi.mod.WIND_ABSORB, 100)
        mob:useMobAbility(xi.mobSkill.WIND_BREATH)

    elseif id == xi.mobSkill.VULTURE_4 then -- follow with random dragon skills, no known absorb
            local choose = math.randomInt(1, 7)

            if choose == 1 then
                mob:useMobAbility(xi.mobSkill.BODY_SLAM)
            elseif choose == 2 then
                mob:useMobAbility(xi.mobSkill.HEAVY_STOMP)
            elseif choose == 3 then
                mob:useMobAbility(xi.mobSkill.CHAOS_BLADE)
            elseif choose == 4 then
                mob:useMobAbility(xi.mobSkill.PETRO_EYES)
            elseif choose == 5 then
                mob:useMobAbility(xi.mobSkill.VOIDSONG_1)
            elseif choose == 6 then
                mob:useMobAbility(xi.mobSkill.THORNSONG_1)
            elseif choose == 7 then
                mob:useMobAbility(xi.mobSkill.LODESONG_1)
            end
    end
end

return entity
