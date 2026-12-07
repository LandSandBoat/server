---@meta

-- luacheck: ignore 241
---@class CConflictEntry
local CConflictEntry = {}

---@nodiscard
---@return integer
function CConflictEntry:getHeldPetras()
end

---@nodiscard
---@return integer
function CConflictEntry:getScoredPetras()
end

-- Petras scored across every round of the match, not just the round in progress.
---@nodiscard
---@return integer
function CConflictEntry:getTotalScoredPetras()
end

---@nodiscard
---@return integer
function CConflictEntry:getPoints()
end

---@param petras integer
---@return integer
function CConflictEntry:addPetras(petras)
end

---@return integer
function CConflictEntry:scorePetras()
end

---@nodiscard
---@return boolean
function CConflictEntry:hasGateBreach()
end

function CConflictEntry:addGateBreach()
end

---@return boolean
function CConflictEntry:removeGateBreach()
end

---@nodiscard
---@return CConflict
function CConflictEntry:getConflict()
end

---@nodiscard
---@return CBaseEntity?
function CConflictEntry:getPlayer()
end

---@nodiscard
---@return string?
function CConflictEntry:getName()
end

---@nodiscard
---@return xi.job
function CConflictEntry:getJob()
end

---@nodiscard
---@return boolean
function CConflictEntry:canLeave()
end

-- Returns the gil the Herald hands back, or nil when nothing is owed.
---@return integer?
function CConflictEntry:leave()
end

-- The zero-based place in the team, or nil when the team does not hold this entry.
---@nodiscard
---@return integer?
function CConflictEntry:getIndex()
end

---@nodiscard
---@return integer
function CConflictEntry:getTeamIndex()
end

---@nodiscard
---@return xi.nation
function CConflictEntry:getTeamNation()
end

---@nodiscard
---@return boolean
function CConflictEntry:isTempEntry()
end

---@nodiscard
---@return boolean
function CConflictEntry:canScore()
end

-- Nil when the player is out of the zone, or no rooks are placed yet.
---@nodiscard
---@return number?
function CConflictEntry:closestRookDistance()
end

-- Swaps to the other team when no index is given.
---@param teamIdx integer?
function CConflictEntry:changeTeam(teamIdx)
end
