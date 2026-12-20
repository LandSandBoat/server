-----------------------------------
-- Area: Jugner Forest
--  Mob: Knight Crab
-----------------------------------
local ID = zones[xi.zone.JUGNER_FOREST]
mixins = { require('scripts/mixins/rage') }
-----------------------------------
---@type TMobEntity
local entity = {}

entity.onMobInitialize = function(mob)
    mob:setMobMod(xi.mobMod.ALWAYS_AGGRO, 1)
end

entity.onMobSpawn = function(mob)
    -- A crab that is back up no longer counts toward King Arthro.
    local kingArthro = GetMobByID(ID.mob.KING_ARTHRO)
    if kingArthro then
        kingArthro:setLocalVar(string.format('[POP]Knight_Crab_%d', ID.mob.KING_ARTHRO - mob:getID()), 0)
    end

    -- 5 minute rage timer (ffxiah says 5, ffxiclopedia says 5-10, bg doesn't say at all)
    mob:setLocalVar('[rage]timer', 300)
end

entity.onMobDespawn = function(mob)
    -- Only a crab that was killed counts toward King Arthro.
    if mob:getHP() > 0 then
        return
    end

    local kingArthro = GetMobByID(ID.mob.KING_ARTHRO)
    if not kingArthro then
        return
    end

    kingArthro:setLocalVar(string.format('[POP]Knight_Crab_%d', ID.mob.KING_ARTHRO - mob:getID()), 1)

    for offset = 1, 10 do
        if kingArthro:getLocalVar(string.format('[POP]Knight_Crab_%d', offset)) == 0 then
            return
        end
    end

    SpawnMob(ID.mob.KING_ARTHRO) -- Pop King Arthro !
end

return entity
