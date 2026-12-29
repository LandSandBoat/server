---@meta

-- luacheck: ignore 241
---@class CInstance : CZone
local CInstance = {}

---@nodiscard
---@return string
function CInstance:getName()
end

---@nodiscard
---@return CZone
function CInstance:getZone()
end

---@nodiscard
---@return integer
function CInstance:getEntranceZoneID()
end

---@nodiscard
---@return CBaseEntity[]
function CInstance:getChars()
end

---@nodiscard
---@return integer seconds
function CInstance:getTimeLimit()
end

---@nodiscard
---@return { x: number, y: number, z: number, rot: integer }
function CInstance:getEntryPos()
end

---Where players arrive from now on
---@param at TInstancePlace
---@return nil
function CInstance:setEntryPos(at)
end

---Where players arrive when they leave from now on.
---@param at TInstancePlace
---@return nil
function CInstance:setExitPos(at)
end

---@nodiscard
---@return integer
function CInstance:getLevelCap()
end

---@nodiscard
---@return integer seconds
function CInstance:getLastTimeUpdate()
end

---@nodiscard
---@return integer
function CInstance:getProgress()
end

---@nodiscard
---@return integer seconds
function CInstance:getWipeTime()
end

---@nodiscard
---@param targid integer
---@param filterObj integer?
---@return CBaseEntity?
function CInstance:getEntity(targid, filterObj)
end

---@nodiscard
---@return integer
function CInstance:getStage()
end

---@param cap integer
---@return nil
function CInstance:setLevelCap(cap)
end

---@param seconds integer
---@return nil
function CInstance:setLastTimeUpdate(seconds)
end

---@param seconds integer
---@return nil
function CInstance:setTimeLimit(seconds)
end

---@param progress integer
---@return nil
function CInstance:setProgress(progress)
end

---@param seconds integer
---@return nil
function CInstance:setWipeTime(seconds)
end

---@param stage integer
---@return nil
function CInstance:setStage(stage)
end

---@return nil
function CInstance:fail()
end

---@return boolean
function CInstance:failed()
end

---@return nil
function CInstance:complete()
end

---@return boolean
function CInstance:completed()
end

---Nobody can enter or come back after this
---@return nil
function CInstance:close()
end

---@param name string
---@return CBaseEntity?
function CInstance:insertAlly(name)
end

---A table for this run, for anything a local variable can not hold. It is gone when the run ends.
---@nodiscard
---@return TInstanceData
function CInstance:getData()
end
