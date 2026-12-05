-----------------------------------
-- Conflict (Ballista) notification about the next match, given in its zone.
-----------------------------------
require('scripts/globals/conflict/constants')
require('scripts/globals/conflict/zoneinfo')
-----------------------------------
xi = xi or {}
xi.conflict = xi.conflict or {}

xi.conflict.nextBallistaMatchNotification = function(player)
    local zoneId   = player:getZoneID()
    local zoneInfo = xi.conflict.getZoneInfo(zoneId)
    if not zoneInfo then
        return
    end

    local info = xi.conflict.getNextBallistaInfo()
    if info.zoneId ~= zoneId then
        return
    end

    -- Observed on retail: only while sign-ups are open, from twelve Vana'diel hours before the
    -- start until the line-up two hours before it, and never the match details.
    local currentTime = xi.conflict.currentVanaTimestamp()
    if
        currentTime < info.startTime - 12 * 60 or
        currentTime >= info.startTime - 2 * 60
    then
        return
    end

    player:messageSpecial(zoneInfo.text.TAKE_PART)
end
