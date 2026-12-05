-----------------------------------
-- Engine to Lua bridge for the Conflict (Ballista) system.
-- luautils resolves each entry point by name off xi.conflict and treats a missing one as a no-op.
-- The rest live with their implementations: setupConflict in timeline.lua, cleanupConflict,
-- showGameHint and onConflictGateBreach in core.lua, onConflictQuarry and distributeInitialItems in
-- quarry.lua and onReturnToCamp in utils.lua.
-----------------------------------
require('scripts/globals/conflict/constants')
require('scripts/globals/conflict/core')
require('scripts/globals/conflict/diorama')
require('scripts/globals/conflict/pursuivant')
require('scripts/globals/conflict/quarry')
require('scripts/globals/conflict/rook')
require('scripts/globals/conflict/timeline')
require('scripts/globals/conflict/utils')
require('scripts/globals/conflict/zoneinfo')
-----------------------------------
xi = xi or {}
xi.conflict = xi.conflict or {}

xi.conflict.getRookIds = function(conflict, count)
    local rooks = xi.conflict.getRookEntities(conflict:getZone())

    local ids = {}
    for _, index in ipairs(xi.conflict.getActiveRookIndices(conflict, count)) do
        if #ids >= count then
            break
        end

        if rooks[index] then
            table.insert(ids, rooks[index]:getID())
        end
    end

    return ids
end

-- The rook gate stands open while only one side has players present, so nobody contests a throw.
xi.conflict.updateRookState = function(conflict, shouldBeOpen)
    local animation = shouldBeOpen and xi.conflict.rookAnimation.OPEN or xi.conflict.rookAnimation.CLOSED

    xi.conflict.forEachRook(conflict, function(rook)
        rook:setAnimation(animation)
    end)
end
