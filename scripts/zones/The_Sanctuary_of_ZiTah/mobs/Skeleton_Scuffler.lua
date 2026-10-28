-----------------------------------
-- Area: The Sanctuary of Zi'Tah
--  Mob: Skeleton Scuffler
-- Note: A Shantotto Ascension M8 fragment mob. The fragment is handled by the mission script.
-----------------------------------
---@type TMobEntity
local entity = {}

entity.onMobInitialize = function(mob)
    -- The JP wiki says it only takes blunt damage. Observed on retail: hand-to-hand kills dropped the fragment.
    mob:setMod(xi.mod.SLASH_SDT,  -10000)
    mob:setMod(xi.mod.PIERCE_SDT, -10000)
    mob:setMod(xi.mod.UDMGMAGIC,  -10000)
    mob:setMod(xi.mod.UDMGBREATH, -10000)
end

entity.onMobSpawnCheck = function(mob)
    -- The JP wiki gives a 17:00 to 7:00 window. Captures show them up by day, so it gates the spawn only.
    local hour = VanadielHour()

    return (hour >= 17 or hour < 7) and 0 or 1
end

return entity
