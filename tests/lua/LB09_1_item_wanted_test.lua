-----------------------------------
-- Regression test: Dormant Powers Dislodged, wanted item must not change between visits.
-- Run from the repository root: lua5.1 tests/lua/LB09_1_item_wanted_test.lua
-----------------------------------

-- Minimal stand-ins for the server globals used by the quest script.
-- Any enum path resolves to a table, and leaf names are returned as strings.
local function enumProxy(path)
    return setmetatable({}, { __index = function(t, key)
        t[key] = enumProxy(path .. '.' .. key)
        return t[key]
    end })
end

xi = enumProxy('xi')
xi.settings = { main = { MAX_LEVEL = 99 } }

zones = setmetatable({}, { __index = function() return { text = {} } end })

local vars = {}
local lastCall = nil

Quest =
{
    new = function(_, log, id)
        local quest = {}

        quest.getVar = function(_, player, name)
            return vars[name] or 0
        end

        quest.setVar = function(_, player, name, value)
            vars[name] = value
        end

        quest.progressEvent = function(_, ...)
            lastCall = { ... }
            return lastCall
        end

        quest.event = quest.progressEvent

        return quest
    end,
}

-- Fixed roll: the first visit picks index 3 (the 4th item in itemWantedTable).
math.randomInt = function(low, high)
    return 3
end

local quest = dofile('scripts/quests/jeuno/LB09_1_Dormant_Powers_Dislodged.lua')

local player =
{
    getMainLvl     = function() return 50 end,
    hasKeyItem     = function() return false end,
}

local moogle = quest.sections[1][xi.zone.RULUDE_GARDENS]['Nomad_Moogle']
local itemArgIndex = 7

-- First visit, quest available: the script picks and stores the item.
moogle.onTrigger(player, {})
local firstVisitItem = lastCall[itemArgIndex]

-- Accept the quest so the accepted-section dialog is used.
vars.Prog = 0
quest.sections[2][xi.zone.RULUDE_GARDENS]['Nomad_Moogle'].onTrigger(player, {})
local secondVisitItem = lastCall[itemArgIndex]

if firstVisitItem ~= secondVisitItem then
    error(string.format('item index mismatch: expected %d, got %d', firstVisitItem, secondVisitItem))
end
