-----------------------------------
-- Area: Xarcabard
--  Mob: Shadow Dragon
-----------------------------------
---@type TMobEntity
local entity = {}

entity.onMobInitialize = function(mob)
    mob:setMobMod(xi.mobMod.GIL_MIN, 1000)
    mob:setMobMod(xi.mobMod.GIL_MAX, 3000)
end

entity.onMobDespawn = function(mob)
    -- Only a killed Shadow Dragon rolls Biast.
    if mob:getHP() > 0 then
        return
    end

    local biastTimeOfDeath = GetServerVariable('[POP]Biast')
    local xPos = mob:getXPos()
    local yPos = mob:getYPos()
    local zPos = mob:getZPos()

    -- Check if Biast window is open, and there is not an Biast popped already
    if
        biastTimeOfDeath <= GetSystemTime() and
        not GetMobByID(mob:getID() + 1):isSpawned()
    then
        if math.randomInt(1, 20) == 5 then
            SpawnMob(mob:getID() + 1)
            GetMobByID(mob:getID() + 1):setPos(xPos, yPos, zPos)
            GetMobByID(mob:getID() + 1):setSpawn(xPos, yPos, zPos)
            DisallowRespawn(mob:getID(), true)
        end
    end
end

return entity
