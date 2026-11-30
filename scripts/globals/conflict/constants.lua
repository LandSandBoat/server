-----------------------------------
-- Conflict (Ballista) values shared across the system.
-----------------------------------
xi = xi or {}
xi.conflict = xi.conflict or {}

-- Rules a zone's match adds to Ballista, keyed by zone id. Any of:
--   onScore(conflict)                       after a team scores
--   getQuarryMissChance(conflict, chance)   returns the chance a dig finds nothing
--   getRookMask(conflict)                   returns the rooks in play as a bit mask, 0 for the default
xi.conflict.hooks = xi.conflict.hooks or {}

xi.conflict.getHooks = function(conflict)
    return xi.conflict.hooks[conflict:getZoneID()] or {}
end

-- Wyverns and Griffons sides have lines of their own, which name a side by team index.
xi.conflict.hasNationTeams = function(conflict)
    return conflict:getTeamAllegiances() < xi.allegiance.WYVERNS
end

-- Warping to or from a Ballista zone costs either the key item or this many Ballista Points.
xi.conflict.teleportCost = 100

-- The JP wiki puts a throw at about 5 yalms, inside the engine's 6 yalm trigger range.
xi.conflict.rookThrowRange = 5

-- The largest side the Herald will seat. Event 22 carries the same number.
xi.conflict.maxTeamMembers = 72

-- Maps the sum of the two competing nations to the offset of the nation-pair Herald line from
-- BALLISTA_ANNOUNCEMENT.
xi.conflict.teamsOffsetLookup =
{
    [1] = 2, -- San d'Oria and Bastok
    [2] = 4, -- San d'Oria and Windurst
    [3] = 3, -- Bastok and Windurst
}

-- Vana'diel calendar in Vana'diel minutes, the unit match timestamps are kept in.
xi.conflict.vanaTime =
{
    MINUTES_PER_DAY = 1440,
}

-- The lowest nation rank that may take part.
xi.conflict.minimumRank = 3

xi.conflict.currentVanaTimestamp = function()
    return VanadielUniqueDay() * xi.conflict.vanaTime.MINUTES_PER_DAY + VanadielHour() * 60 + VanadielMinute()
end

-- Vana'diel timestamp to the in-game epoch seconds the client renders match times from.
xi.conflict.toGameEpoch = function(vanaTimestamp)
    return math.floor(vanaTimestamp * 2.4)
end

-- Rook setAnimation values.
xi.conflict.rookAnimation =
{
    CLOSED = 0,
    OPEN   = 34,
}

-- Rook setAnimationSub values.
xi.conflict.rookAnimationSub =
{
    EMERGING   = 69,
    RAISED     = 70,
    SUBMERGING = 71,
    LOWERED    = 72,
}

-- Rook models, which fly the flags of the two sides.
xi.conflict.rookModel =
{
    SAN_DORIA_WINDURST = 322,
    SAN_DORIA_BASTOK   = 323,
    BASTOK_WINDURST    = 324,
    BLANK              = 325,
}

-- independentAnimation ids played on everyone in a match.
xi.conflict.playerAnimation =
{
    MATCH_START = 315,
    VICTORY     = 316,
    DEFEAT      = 317,
}

-- The player's setAnimation while digging at a quarry.
xi.conflict.quarryAnimation = 48
