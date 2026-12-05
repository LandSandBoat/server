-----------------------------------
-- Conflict (Ballista) Rook: throwing petras to score, and the rooks moving every three hours.
-----------------------------------
require('scripts/globals/conflict/constants')
require('scripts/globals/conflict/utils')
require('scripts/globals/conflict/zoneinfo')
-----------------------------------
xi = xi or {}
xi.conflict = xi.conflict or {}
xi.conflict.rook = xi.conflict.rook or {}

-- The JP wiki puts a throw at about 5 yalms, inside the engine's 6 yalm trigger range.
local rookThrowRange = 5

-- TODO: Capture needed. How long a rook takes to rise or sink.
local riseMilliseconds = 8000

-- Rook setAnimationSub values.
-- TODO: Capture needed. Not checked against retail.
local rookAnimationSub =
{
    EMERGING   = 69,
    RAISED     = 70,
    SUBMERGING = 71,
    LOWERED    = 72,
}

-- Rook models, which fly the flags of the two sides.
-- TODO: Capture needed. Not checked against retail.
local rookModel =
{
    SAN_DORIA_WINDURST = 322,
    SAN_DORIA_BASTOK   = 323,
    BASTOK_WINDURST    = 324,
    BLANK              = 325,
}

xi.conflict.rook.onTrigger = function(player, npc)
    local zoneInfo = xi.conflict.getZoneInfo(player:getZoneID())
    if not zoneInfo then
        return
    end

    local entry = player:getConflictEntry()
    if not entry then
        player:messageText(npc, zoneInfo.text.ROOK_DESCRIPTION, { showName = false })
        return
    end

    if entry:getHeldPetras() < 1 then
        player:messageText(npc, zoneInfo.text.POSSESS_NO_PETRA, { showName = false })
        return
    end

    if not entry:canScore() then
        player:messageText(npc, zoneInfo.text.NEED_GATE_BREACH, { showName = false })
        return
    end

    if player:checkDistance(npc) > rookThrowRange then
        player:messageBasic(xi.msg.basic.TOO_FAR_AWAY, 0, 0, npc)
        return
    end

    -- The JP wiki: no shooting while invisible.
    -- TODO: Capture needed for the refusal text.
    if player:hasStatusEffect(xi.effect.INVISIBLE) then
        player:messageText(npc, zoneInfo.text.UNABLE_TO_COMPLETE_THROW, { showName = false })
        return
    end

    local currentTime = GetSystemTime()
    if player:getLocalVar(xi.conflict.localVar.NEXT_SCORE) > currentTime then
        player:messageText(npc, zoneInfo.text.MUST_WAIT_SCORE, { showName = false })
        return
    end

    player:setLocalVar(xi.conflict.localVar.NEXT_SCORE, currentTime + 5)

    -- The event plays only for the rook whose index it is given. Retail sends 2 in param 1.
    -- TODO: Capture needed. Retail also sends params 2, 3, 6 and 7.
    local rookIndex = 0
    for index, rook in ipairs(xi.conflict.getRookEntities(player:getZone())) do
        if rook:getID() == npc:getID() then
            rookIndex = index - 1
            break
        end
    end

    player:startEvent(zoneInfo.events.ROOK_THROW,
    {
        [0]            = rookIndex,
        [1]            = 2,
        interrupt_text = zoneInfo.text.UNABLE_TO_COMPLETE_THROW,
    })
end

xi.conflict.rook.onEventFinish = function(player, csid, option, npc)
    local zoneInfo = xi.conflict.getZoneInfo(player:getZoneID())
    local entry    = player:getConflictEntry()
    if
        not zoneInfo or
        csid ~= zoneInfo.events.ROOK_THROW or
        not entry
    then
        return
    end

    -- The client decides when the event closes, so a throw opened while legal is checked again.
    local conflict = entry:getConflict()
    if
        not conflict:isCombatEnabled() or
        entry:getHeldPetras() < 1 or
        not entry:canScore() or
        player:isDead() or
        npc:getStatus() ~= xi.status.NORMAL or
        player:checkDistance(npc) > rookThrowRange
    then
        return
    end

    npc:entityAnimationPacket('clos')
    npc:entityAnimationPacket('goal')

    local petrasScored = entry:scorePetras()
    if petrasScored == 0 then
        return
    end

    -- The string reads "you have scored $2 Petras today", so both figures cover the whole match.
    local highScorer = conflict:getHighScorer()
    local highScore  = highScorer and highScorer:getTotalScoredPetras() or 0

    if xi.conflict.hasNationTeams(conflict) then
        player:showText(npc, zoneInfo.text.SCORE_PETRA, petrasScored, entry:getTeamNation(), entry:getTotalScoredPetras(), highScore)
    else
        player:showText(npc, zoneInfo.text.SCORE_PETRA_DIO, petrasScored, entry:getTeamIndex(), entry:getTotalScoredPetras(), highScore)
    end

    local hooks = xi.conflict.getHooks(conflict)
    if hooks.onScore then
        hooks.onScore(conflict)
    end
end

-- The rooks in play, by spawn index. Unless a hook picks them, the first rookCount are in play. The
-- engine passes its own count before the match has one.
xi.conflict.getActiveRookIndices = function(conflict, rookCount)
    local hooks    = xi.conflict.getHooks(conflict)
    local rookMask = hooks.getRookMask and hooks.getRookMask(conflict) or 0
    if rookMask == 0 then
        rookMask = bit.lshift(1, rookCount or conflict:getRookCount()) - 1
    end

    local indices = {}
    -- Eight covers every zone's rooks.
    for index = 1, 8 do
        if bit.band(rookMask, bit.lshift(1, index - 1)) ~= 0 then
            table.insert(indices, index)
        end
    end

    return indices
end

xi.conflict.forEachRook = function(conflict, rookFn)
    local zoneInfo = xi.conflict.getZoneInfo(conflict:getZoneID())
    if
        not zoneInfo or
        not zoneInfo.rooks
    then
        return
    end

    -- Both lists are in spawn order, so index i is the same rook in each.
    local rooks = xi.conflict.getRookEntities(conflict:getZone())

    for _, index in ipairs(xi.conflict.getActiveRookIndices(conflict)) do
        local rook     = rooks[index]
        local rookInfo = zoneInfo.rooks[index]
        if
            rook and
            rookInfo
        then
            rookFn(rook, rookInfo)
        end
    end
end

xi.conflict.rook.emerge = function(rook, rookInfo)
    rook:clearActionQueue()

    local currentPosIdx = rook:getLocalVar(xi.conflict.localVar.POSITION_INDEX)
    local newPosIdx     = currentPosIdx

    if currentPosIdx == 0 then
        newPosIdx = math.randomInt(1, #rookInfo.pos)
    elseif #rookInfo.pos > 1 then
        -- Draw from the other spots, then step over the one in use.
        newPosIdx = math.randomInt(1, #rookInfo.pos - 1)
        if newPosIdx >= currentPosIdx then
            newPosIdx = newPosIdx + 1
        end
    end

    rook:setLocalVar(xi.conflict.localVar.POSITION_INDEX, newPosIdx)

    local newPos = rookInfo.pos[newPosIdx]
    rook:setPos(newPos[1], newPos[2], newPos[3], newPos[4])
    rook:setUntargetable(true)
    rook:setAnimationSub(rookAnimationSub.EMERGING)
    rook:queue(riseMilliseconds, function(queuedRook)
        queuedRook:setUntargetable(false)
        queuedRook:setAnimationSub(rookAnimationSub.RAISED)
    end)
end

xi.conflict.rook.submerge = function(rook)
    rook:clearActionQueue()
    rook:setUntargetable(true)
    rook:setAnimationSub(rookAnimationSub.SUBMERGING)
    rook:queue(riseMilliseconds, function(queuedRook)
        queuedRook:setAnimationSub(rookAnimationSub.LOWERED)
    end)
end

-- Keyed by the sum of the two sides' allegiances.
local rookModelMap =
{
    [5] = rookModel.SAN_DORIA_BASTOK,
    [6] = rookModel.SAN_DORIA_WINDURST,
    [7] = rookModel.BASTOK_WINDURST,
}

xi.conflict.rook.setup = function(conflict)
    -- The move warnings are zone text, so an ad-hoc match outside a Ballista zone has none.
    local zoneInfo = xi.conflict.getZoneInfo(conflict:getZoneID())
    if not zoneInfo then
        return
    end

    local allegiance1, allegiance2 = conflict:getTeamAllegiances()
    local modelId = rookModelMap[allegiance1 + allegiance2] or rookModel.BLANK

    local startTime = conflict:getStartTime()
    local endTime   = conflict:getEndTime()
    local timeline  = conflict:getTimelineAt(startTime)

    timeline:addImportantEvent(function()
        local animation = conflict:areRooksOpen() and xi.conflict.rookAnimation.OPEN or xi.conflict.rookAnimation.CLOSED

        xi.conflict.forEachRook(conflict, function(rook)
            rook:resetLocalVars()
            rook:setModelId(modelId)
            rook:setAnimation(animation)
            rook:setStatus(xi.status.NORMAL)
            rook:setUntargetable(false)
        end)
    end)

    timeline:addEvent(function()
        xi.conflict.forEachRook(conflict, xi.conflict.rook.emerge)
    end)

    -- Rooks move every three game hours, on the hour: 3:00, 6:00, 9:00 and so on.
    local rookMoveInterval = 180
    timeline:setTimestamp(startTime + rookMoveInterval - startTime % rookMoveInterval)

    while timeline:getTimestamp() < endTime do
        timeline:offsetSeconds(-30):addSkippableEvent(function()
            if conflict:isCombatEnabled() then
                xi.conflict.messageSpecial(conflict, zoneInfo.text.ROOKS_MOVE_IN, 30)
            end
        end)

        timeline:offsetSeconds(15):addSkippableEvent(function()
            if conflict:isCombatEnabled() then
                xi.conflict.messageSpecial(conflict, zoneInfo.text.ROOKS_MOVE_IN, 15)
            end
        end)

        timeline:offsetSeconds(7):addEvent(function()
            if conflict:isCombatEnabled() then
                xi.conflict.forEachRook(conflict, xi.conflict.rook.submerge)
            end
        end)

        timeline:resetOffset()
        timeline:addEvent(function()
            if conflict:isCombatEnabled() then
                xi.conflict.messageSpecial(conflict, zoneInfo.text.ROOKS_MOVED)
                xi.conflict.forEachRook(conflict, xi.conflict.rook.emerge)
            end
        end)

        timeline:addVanaMinutes(rookMoveInterval)
    end
end

xi.conflict.setRookVisibility = function(conflict, visible)
    local statusToSet  = visible and xi.status.NORMAL or xi.status.DISAPPEAR
    local animationSub = visible and rookAnimationSub.RAISED or rookAnimationSub.LOWERED

    xi.conflict.forEachRook(conflict, function(rook)
        rook:setStatus(statusToSet)
        rook:setUntargetable(not visible)
        rook:setAnimationSub(animationSub)
    end)
end
