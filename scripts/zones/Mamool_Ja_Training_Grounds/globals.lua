-- Zone: Mamool Ja Training Grounds (66)
-- Desc: this file contains functions that are shared by multiple luas in this zone's directory
-----------------------------------
local ID = zones[xi.zone.MAMOOL_JA_TRAINING_GROUNDS]
-----------------------------------

local trainingGroundsGlobal = {}

-- The gate a Warder faces and can break down with a skill.
---@param mob CBaseEntity
---@return CBaseEntity?
trainingGroundsGlobal.findGate = function(mob)
    local instance = mob:getInstance()

    for gateId = ID.mob.DILAPIDATED_GATE, ID.mob.DILAPIDATED_GATE + 2 do
        local gate = GetMobByID(gateId, instance)

        if
            gate and
            gate:isAlive() and
            mob:checkDistance(gate) <= 10 and
            mob:isFacing(gate)
        then
            return gate
        end
    end

    return nil
end

return trainingGroundsGlobal
