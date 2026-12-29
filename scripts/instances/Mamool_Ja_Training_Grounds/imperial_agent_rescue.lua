-----------------------------------
-- Assault: Imperial Agent Rescue
-- !instance 66 imperial_agent_rescue
-- Objective: Rescue the agent
-----------------------------------
local ID = zones[xi.zone.MAMOOL_JA_TRAINING_GROUNDS]
-----------------------------------
local content = InstanceAssault:new(
{
    suggestedLevel = 60,
    points         = 1100,
    releaseGrid    = 'J-8',
    runeOfRelease  = { 220.000, 1.465, -504.999, 0 },
    ancientLockbox = { 220.000, 1.619, -502.999, 0 },
})

content.loot =
{
    appraisalReward =
    {
        {
            { itemId = xi.item.UNAPPRAISED_RING, weight =  7000 },
            { itemId = xi.item.UNAPPRAISED_BOX,  weight =  3000 },
        },
    },

    bonusLoot =
    {
        {
            { itemId = xi.item.HI_POTION_P2,     weight = 10000 },
        },

        {
            { itemId = xi.item.HI_POTION_TANK,   weight =  5000 },
            { itemId = xi.item.NONE,             weight =  5000 },
        },
    },
}

-- Each is behind a gate that only the Mamool Ja can break.
local agentRooms =
{
    { gate = ID.mob.DILAPIDATED_GATE + 1, hatch = ID.npc._JUL, at = { 183.865,  0.682, -583.247, 187 } },
    { gate = ID.mob.DILAPIDATED_GATE + 2, hatch = ID.npc._JUM, at = { 268.967,  0.884, -582.156, 124 } },
    { gate = ID.mob.DILAPIDATED_GATE,     hatch = ID.npc._JUN, at = { 219.108, -0.174, -414.769,  11 } },
}

---@param instance CInstance
---@param npc CBaseEntity
local function openHatch(instance, npc)
    npc:setAnimation(xi.animation.OPEN_DOOR)
    npc:setUntargetable(true)

    if npc:getID() ~= instance:getLocalVar('brujeelHatch') then
        return
    end

    instance:setLocalVar('brujeelHatch', 0)

    local brujeel = GetNPCByID(ID.npc.BRUJEEL, instance)

    if not brujeel then
        return
    end

    brujeel:entityAnimationPacket(xi.animationString.STATUS_VISIBLE)

    brujeel:timer(2000, function(brujeelArg)
        brujeelArg:setStatus(xi.status.NORMAL)
    end)

    brujeel:timer(7000, function(brujeelArg)
        brujeelArg:messageText(brujeelArg, ID.text.BRUJEEL_TEXT)
    end)

    brujeel:timer(8000, function(brujeelArg)
        brujeelArg:setAnimation(xi.animation.NONE)
    end)

    brujeel:timer(10000, function(brujeelArg)
        brujeelArg:messageText(brujeelArg, ID.text.BRUJEEL_TEXT + 1)
    end)

    brujeel:timer(15000, function(brujeelArg)
        brujeelArg:messageText(brujeelArg, ID.text.BRUJEEL_TEXT + 2)
    end)

    brujeel:timer(18000, function(brujeelArg)
        brujeelArg:messageText(brujeelArg, ID.text.BRUJEEL_TEXT + 3)
    end)

    brujeel:timer(20000, function(brujeelArg)
        brujeelArg:independentAnimation(brujeelArg, xi.magic.spell.WARP, 0)
    end)

    brujeel:timer(24000, function(brujeelArg)
        brujeelArg:messageText(brujeelArg, ID.text.BRUJEEL_TEXT + 4)
    end)

    brujeel:timer(25000, function(brujeelArg)
        brujeelArg:messageText(brujeelArg, ID.text.BRUJEEL_TEXT + 5)
    end)

    brujeel:timer(31000, function(brujeelArg)
        brujeelArg:setStatus(xi.status.CUTSCENE_ONLY)
        instance:complete()
    end)
end

-- Brujeel is behind one of the three hatches.
function content:onCreated(instance, leader)
    local agentRoom = utils.randomEntry(agentRooms)
    instance:setLocalVar('brujeelHatch', agentRoom.hatch)

    local brujeel = GetNPCByID(ID.npc.BRUJEEL, instance)
    if brujeel then
        brujeel:setPos(agentRoom.at)
    end
end

function content:onTrigger(instance, player, npc)
    local isHatch = utils.any(agentRooms, function(_, room)
        return npc:getID() == room.hatch and not self:isAnyAlive(instance, { room.gate })
    end)

    if isHatch then
        openHatch(instance, npc)
    end
end

return content
