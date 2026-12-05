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

-- Local var keys. The engine clears PETRA_OFFER itself, so its string must not change.
xi.conflict.localVar =
{
    DIORAMA_GREETED = '[Diorama]Greeted',
    GIVING_SPEECH   = 'GivingSpeech',
    HERALD_CHAT     = '[Conflict]HeraldChat',
    IN_EVENT        = '[Conflict]InEvent',
    NEXT_SCORE      = '[Conflict]NextScore',
    PETRA_OFFER     = '[Conflict]PetraOffer',
    POSITION_INDEX  = 'PositionIndex',
    QUARRY_ITEM_ID  = '[Conflict]QuarryItemId',
    REWARD          = '[Conflict]Reward',
    TELEPORTING     = '[Conflict]Teleporting',
}

-- Warping to or from a Ballista zone costs either the key item or this many Ballista Points.
-- Observed on retail: the Herald charges 100. BG Wiki and FFXIclopedia say the city Pursuivant charges 200.
-- TODO: Capture needed. The city Pursuivant's fare.
xi.conflict.teleportCost = 100

-- The lowest nation rank that may take part.
xi.conflict.minimumRank = 3

-- The largest side the Herald will seat.
-- TODO: Capture needed. The Herald's event carries 72, maybe both sides. Launch rules give 36 a side.
xi.conflict.maxTeamMembers = 36

-- Vana'diel calendar in Vana'diel minutes, the unit match timestamps are kept in.
xi.conflict.vanaTime =
{
    MINUTES_PER_DAY = 1440,
}

xi.conflict.currentVanaTimestamp = function()
    return VanadielUniqueDay() * xi.conflict.vanaTime.MINUTES_PER_DAY + VanadielHour() * 60 + VanadielMinute()
end

-- Rook setAnimation values.
xi.conflict.rookAnimation =
{
    CLOSED = 0,
    OPEN   = 34,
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
