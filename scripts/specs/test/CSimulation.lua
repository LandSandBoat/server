---@meta

-- luacheck: ignore 241
---@class CSimulation
local CSimulation = {}

---@class SpawnPlayerParams
---@field zone? xi.zone
---@field job? xi.job
---@field level? integer
---@field race? xi.race
---@field new? boolean If true, spawn as a new player with zero playtime (for testing first login scenarios)

---Spawn a test player with specified configuration
---@param params? SpawnPlayerParams
---@nodiscard
---@return CClientEntityPair player The test player (combined client and entity)
function CSimulation:spawnPlayer(params)
end

---@param ... xi.tick? Task boundary types to advance to. Defaults to xi.tick.ZONE if none provided.
---@return nil
function CSimulation:tick(...)
end

---@param entity CBaseEntity
---@return nil
function CSimulation:tickEntity(entity)
end

---@param regionId xi.region
---@param nationId xi.nation
---@return nil
function CSimulation:setRegionOwner(regionId, nationId)
end

---Puts everyone in a voyage zone ashore.
---The ship handler doesn't tick in tests.
---@param zoneId xi.zone
---@param transport string Run name passed to onTransportEvent
---@return nil
function CSimulation:disembarkAll(zoneId, transport)
end

---Collects everyone in a port's boarding area as the ship leaves.
---The ship handler doesn't tick in tests.
---@param zoneId xi.zone
---@param boundary integer Boarding trigger area id
---@param prevZoneId xi.zone
---@param transport string Run name passed to onTransportEvent
---@return nil
function CSimulation:transportDepart(zoneId, boundary, prevZoneId, transport)
end

---Set the random seed for the simulation's RNG
---@param seed integer
---@return nil
function CSimulation:setSeed(seed)
end

---Sets a new random seed
---@return nil
function CSimulation:seed()
end

---Read a server setting by its fully qualified key
---@param key string Setting key, e.g. 'map.EXP_RETAIN'
---@return boolean|number|string
function CSimulation:getSetting(key)
end

---Override a server setting for the duration of the test, restored automatically afterwards
---@param key string Setting key, e.g. 'map.EXP_RETAIN'
---@param value boolean|number|string
---@return nil
function CSimulation:setSetting(key, value)
end

---Advances the steady clock.
---@param seconds integer
---@return nil
function CSimulation:skipTime(seconds)
end

---Returns the simulated steady clock in seconds.
---@return number
function CSimulation:getSteadyTime()
end

---Returns every log line written since the test started.
---@return string[]
function CSimulation:getLogs()
end

---@param hour integer
---@param minute integer
---@return nil
function CSimulation:setVanaTime(hour, minute)
end

---@param day xi.day
---@return nil
function CSimulation:setVanaDay(day)
end

---Skip to midnight (00:00) of the next Vana'diel day
---@return nil
function CSimulation:skipToNextVanaDay()
end

---Advance Vana'diel time forward by whole days (does not tick).
---@param days integer
---@return nil
function CSimulation:skipVanaDays(days)
end

---Returns mobs in a spawn slot as a table
---@param zoneId xi.zone
---@param slotId integer
---@return CTestEntity[]
function CSimulation:getSpawnSlot(zoneId, slotId)
end

---Sets the percent chance a slotted mob wins its slot's roll
---@param entity CBaseEntity
---@param chance integer
---@return nil
function CSimulation:setSlotChance(entity, chance)
end
