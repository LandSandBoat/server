-----------------------------------
-- Conflict (Ballista) shared helpers: messages and animations for a match or zone, teleports,
-- and the pre-match Invisible and Sneak.
-----------------------------------
require('scripts/globals/conflict/constants')
-----------------------------------
xi = xi or {}
xi.conflict = xi.conflict or {}

xi.conflict.messageSpecial = function(conflict, ...)
    for _, player in pairs(conflict:getPlayers()) do
        player:messageSpecial(...)
    end
end

xi.conflict.messageText = function(conflict, ...)
    for _, player in pairs(conflict:getPlayers()) do
        player:messageText(...)
    end
end

xi.conflict.showText = function(conflict, entity, ...)
    for _, player in pairs(conflict:getPlayers()) do
        player:showText(entity, ...)
    end
end

xi.conflict.animation = function(conflict, ...)
    for _, player in pairs(conflict:getPlayers()) do
        player:independentAnimation(player, ...)
    end
end

-- A Herald line for everyone in the zone, whether they are in the match or not. The engine has no
-- zone-wide message binding, so this walks the zone's players.
xi.conflict.zoneAnnouncement = function(zone, herald, messageId)
    if not herald then
        return
    end

    for _, player in pairs(zone:getPlayers()) do
        -- Mode 1 is the TALKNUM type the client prints zone-wide announcements in.
        player:messageText(herald, messageId, { showName = false, mode = 1 })
    end
end

-- Spends the key item if the player holds it, otherwise the Ballista Points. False when neither.
xi.conflict.payFare = function(player, keyItem)
    local ID = zones[player:getZoneID()]

    if player:hasKeyItem(keyItem) then
        player:delKeyItem(keyItem)
        player:messageSpecial(ID.text.HAND_OVER_KEYITEM, keyItem)

        return true
    end

    if player:getCurrency('ballista_point') >= xi.conflict.teleportCost then
        player:delCurrency('ballista_point', xi.conflict.teleportCost)
        player:messageSpecial(ID.text.USE_BALLISTA_POINTS, xi.conflict.teleportCost)

        return true
    end

    return false
end

-- TODO: Capture needed. Where an Instaport sets you down in each zone.
local teleportZonePositions =
{
    [xi.zone.JUGNER_FOREST        ] = {   33.832,   0.365,  -31.150, 214 },
    [xi.zone.PASHHOW_MARSHLANDS   ] = {  130.876,  24.542,  134.895, 167 },
    [xi.zone.MERIPHATAUD_MOUNTAINS] = {  -45.430, -15.147,  174.604, 190 },
}

xi.conflict.teleportToZone = function(player, zoneId)
    local target = teleportZonePositions[zoneId]
    if
        not target or
        not xi.conflict.payFare(player, xi.keyItem.BALLISTA_INSTAPORT)
    then
        return false
    end

    player:timer(500, function(timedPlayer)
        timedPlayer:setPos(target[1], target[2], target[3], target[4], zoneId)
    end)

    return true
end

-- The engine has already revived the player.
xi.conflict.onReturnToCamp = function(player)
    local entry    = player:getConflictEntry()
    local zoneInfo = xi.conflict.getZoneInfo(player:getZoneID())
    if
        not entry or
        not zoneInfo
    then
        return
    end

    -- Retail rezones the player into camp, which drops any petras they held.
    -- TODO: Capture needed. The rezone has only been seen in the Diorama.
    local camp = zoneInfo.camps[entry:getTeamIndex() + 1]
    player:setPos(camp[1], camp[2], camp[3], 0, player:getZoneID())
end

xi.conflict.giveInvisibleSneak = function(conflict)
    local zoneInfo = xi.conflict.getZoneInfo(conflict:getZoneID())
    if not zoneInfo then
        return
    end

    for _, player in pairs(conflict:getPlayers()) do
        player:messageText(player, zoneInfo.text.GAIN_INVISIBLE)
        player:addStatusEffect(xi.effect.INVISIBLE, { tick = 10, duration = 300, origin = player })
        player:messageText(player, zoneInfo.text.GAIN_SNEAK)
        player:addStatusEffect(xi.effect.SNEAK, { tick = 10, duration = 300, origin = player })
    end
end

xi.conflict.removeInvisibleSneak = function(conflict)
    for _, player in pairs(conflict:getPlayers()) do
        player:delStatusEffect(xi.effect.INVISIBLE)
        player:delStatusEffect(xi.effect.SNEAK)
    end
end
