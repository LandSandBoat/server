-----------------------------------
-- Conflict (Ballista) quarry: digging up petras and temporary items.
-----------------------------------
require('scripts/globals/conflict/constants')
require('scripts/globals/conflict/zoneinfo')
-----------------------------------
xi = xi or {}
xi.conflict = xi.conflict or {}

-- The dig and its dialog both take time, and the match can end or the player discharge meanwhile.
xi.conflict.canKeepFind = function(player)
    local entry = player:getConflictEntry()
    if
        not entry or
        not player:isInConflict()
    then
        return false
    end

    return entry:getConflict():isCombatEnabled()
end

local jobsWithMP =
{
    [xi.job.WHM] = true,
    [xi.job.BLM] = true,
    [xi.job.RDM] = true,
    [xi.job.PLD] = true,
    [xi.job.DRK] = true,
    [xi.job.SMN] = true,
    [xi.job.BLU] = true,
    [xi.job.SCH] = true,
    [xi.job.GEO] = true,
    [xi.job.RUN] = true,
}

-- The quarry event's own item lists, in the client's order: the event params carry an item's
-- position, from 0. Caps of 10 to 40 read the low list. Caps of 50 and 60, and no cap, read the
-- high one, which grades each item up and adds the two giant's drinks.
-- Weights are finds across 730 retail digs on the low list.
-- TODO: Capture needed. The high list's 107 digs are too few to weigh alone, so each of its items
-- borrows the weight of the low item it replaces. That is an inference.
-- TODO: Capture needed. Weight 0 drops Blinding Potion, Sleeping Potion, Silent Oil, Drachenessence,
-- Panacea, Smelling Salts, Giant's Drink and Wizard's Drink, none of which turned up. BG Wiki and
-- FFXIclopedia list the first six as quarry finds.
local quarryItems =
{
    low =
    {
        { itemId = xi.item.POTION,                         weight = 24 },
        { itemId = xi.item.HI_POTION,                      weight = 16 },
        { itemId = xi.item.X_POTION,                       weight =  5 },
        { itemId = xi.item.ETHER,                          weight = 35 },
        { itemId = xi.item.HI_ETHER,                       weight = 18 },
        { itemId = xi.item.SUPER_ETHER,                    weight = 19 },
        { itemId = xi.item.ELIXIR,                         weight = 21 },
        { itemId = xi.item.ANTIDOTE,                       weight = 30 },
        { itemId = xi.item.FLASK_OF_EYE_DROPS,             weight = 26 },
        { itemId = xi.item.FLASK_OF_ECHO_DROPS,            weight = 32 },
        { itemId = xi.item.REMEDY,                         weight = 26 },
        { itemId = xi.item.FLASK_OF_POISON_POTION,         weight = 40 },
        { itemId = xi.item.FLASK_OF_BLINDING_POTION,       weight =  0 },
        { itemId = xi.item.PINCH_OF_PRISM_POWDER,          weight = 10 },
        { itemId = xi.item.POT_OF_SILENT_OIL,              weight =  0 },
        { itemId = xi.item.REVITALIZER,                    weight = 10 },
        { itemId = xi.item.BOTTLE_OF_BODY_BOOST,           weight = 24 },
        { itemId = xi.item.BOTTLE_OF_MANA_BOOST,           weight = 10 },
        { itemId = xi.item.DAEDALUS_WING,                  weight = 17 },
        { itemId = xi.item.VIAL_OF_DRACHENESSENCE,         weight =  0 },
        { itemId = xi.item.DOSE_OF_BARFIRE_OINTMENT,       weight = 15 },
        { itemId = xi.item.DOSE_OF_BARBLIZZARD_OINTMENT,   weight = 15 },
        { itemId = xi.item.DOSE_OF_BARAERO_OINTMENT,       weight = 18 },
        { itemId = xi.item.DOSE_OF_BARSTONE_OINTMENT,      weight = 19 },
        { itemId = xi.item.DOSE_OF_BARTHUNDER_OINTMENT,    weight = 12 },
        { itemId = xi.item.DOSE_OF_BARWATER_OINTMENT,      weight =  9 },
        { itemId = xi.item.FLASK_OF_ORANGE_AU_LAIT,        weight = 13 },
        { itemId = xi.item.FLASK_OF_APPLE_AU_LAIT,         weight = 14 },
        { itemId = xi.item.BOTTLE_OF_ORANGE_JUICE,         weight = 17 },
        { itemId = xi.item.BOTTLE_OF_APPLE_JUICE,          weight = 26 },
        { itemId = xi.item.CONTAINER_OF_CARNAL_INCENSE,    weight = 19 },
        { itemId = xi.item.CONTAINER_OF_SPIRITUAL_INCENSE, weight = 13 },
        { itemId = xi.item.CONTAINER_OF_CELESTIAL_INCENSE, weight = 22 },
        { itemId = xi.item.PETRA_EATER,                    weight = 25 },
        { itemId = xi.item.BOTTLE_OF_CATHOLICON,           weight = 25 },
        { itemId = xi.item.BOTTLE_OF_CATHOLICON_1,         weight =  7 },
        { itemId = xi.item.BOTTLE_OF_LETHE_WATER,          weight = 21 },
        { itemId = xi.item.BOTTLE_OF_LETHE_WATER_1,        weight =  9 },
        { itemId = xi.item.DEMORALIZER,                    weight = 26 },
        { itemId = xi.item.DEMORALIZER_1,                  weight =  5 },
        { itemId = xi.item.FLASK_OF_PANACEA,               weight =  0 },
        { itemId = xi.item.MEGALIXIR,                      weight =  2 },
        { itemId = xi.item.PINCH_OF_MANA_POWDER,           weight = 24 },
        { itemId = xi.item.CHUNK_OF_SMELLING_SALTS,        weight =  0 },
        { itemId = xi.item.FLASK_OF_HEALING_POWDER,        weight = 11 },
    },

    high =
    {
        { itemId = xi.item.HI_POTION,                      weight = 24 },
        { itemId = xi.item.X_POTION,                       weight = 16 },
        { itemId = xi.item.MAX_POTION,                     weight =  5 },
        { itemId = xi.item.HI_ETHER,                       weight = 35 },
        { itemId = xi.item.SUPER_ETHER,                    weight = 18 },
        { itemId = xi.item.PRO_ETHER,                      weight = 19 },
        { itemId = xi.item.HI_ELIXIR,                      weight = 21 },
        { itemId = xi.item.ELIXIR,                         weight = 30 },
        { itemId = xi.item.FLASK_OF_EYE_DROPS,             weight = 26 },
        { itemId = xi.item.FLASK_OF_ECHO_DROPS,            weight = 32 },
        { itemId = xi.item.REMEDY,                         weight = 26 },
        { itemId = xi.item.FLASK_OF_POISON_POTION,         weight = 40 },
        { itemId = xi.item.FLASK_OF_SLEEPING_POTION,       weight =  0 },
        { itemId = xi.item.PINCH_OF_PRISM_POWDER,          weight = 10 },
        { itemId = xi.item.POT_OF_SILENT_OIL,              weight =  0 },
        { itemId = xi.item.REVITALIZER,                    weight = 10 },
        { itemId = xi.item.BOTTLE_OF_BODY_BOOST,           weight = 24 },
        { itemId = xi.item.BOTTLE_OF_MANA_BOOST,           weight = 10 },
        { itemId = xi.item.DAEDALUS_WING,                  weight = 17 },
        { itemId = xi.item.VIAL_OF_DRACHENESSENCE,         weight =  0 },
        { itemId = xi.item.DOSE_OF_BARFIRE_OINTMENT,       weight = 15 },
        { itemId = xi.item.DOSE_OF_BARBLIZZARD_OINTMENT,   weight = 15 },
        { itemId = xi.item.DOSE_OF_BARAERO_OINTMENT,       weight = 18 },
        { itemId = xi.item.DOSE_OF_BARSTONE_OINTMENT,      weight = 19 },
        { itemId = xi.item.DOSE_OF_BARTHUNDER_OINTMENT,    weight = 12 },
        { itemId = xi.item.DOSE_OF_BARWATER_OINTMENT,      weight =  9 },
        { itemId = xi.item.FLASK_OF_PEAR_AU_LAIT,          weight = 13 },
        { itemId = xi.item.FLASK_OF_PAMAMA_AU_LAIT,        weight = 14 },
        { itemId = xi.item.BOTTLE_OF_MELON_JUICE,          weight = 17 },
        { itemId = xi.item.BOTTLE_OF_TOMATO_JUICE,         weight = 26 },
        { itemId = xi.item.BOTTLE_OF_GIANTS_DRINK,         weight =  0 },
        { itemId = xi.item.BOTTLE_OF_WIZARDS_DRINK,        weight =  0 },
        { itemId = xi.item.CONTAINER_OF_CARNAL_INCENSE,    weight = 19 },
        { itemId = xi.item.CONTAINER_OF_SPIRITUAL_INCENSE, weight = 13 },
        { itemId = xi.item.CONTAINER_OF_CELESTIAL_INCENSE, weight = 22 },
        { itemId = xi.item.PETRA_EATER,                    weight = 25 },
        { itemId = xi.item.BOTTLE_OF_CATHOLICON,           weight = 25 },
        { itemId = xi.item.BOTTLE_OF_CATHOLICON_1,         weight =  7 },
        { itemId = xi.item.BOTTLE_OF_LETHE_WATER,          weight = 21 },
        { itemId = xi.item.BOTTLE_OF_LETHE_WATER_1,        weight =  9 },
        { itemId = xi.item.DEMORALIZER,                    weight = 26 },
        { itemId = xi.item.DEMORALIZER_1,                  weight =  5 },
        { itemId = xi.item.FLASK_OF_PANACEA,               weight =  0 },
        { itemId = xi.item.MEGALIXIR,                      weight =  2 },
        { itemId = xi.item.PINCH_OF_MANA_POWDER,           weight = 24 },
        { itemId = xi.item.CHUNK_OF_SMELLING_SALTS,        weight =  0 },
        { itemId = xi.item.FLASK_OF_HEALING_POWDER,        weight = 11 },
    },
}

-- The quarry event picks its list off the match level cap the same way.
local function getQuarryItems(levelCap)
    if
        levelCap == 0 or
        levelCap == 50 or
        levelCap == 60
    then
        return quarryItems.high
    end

    return quarryItems.low
end

-- The client's position of an item in the list for this level cap, or nil if it is not on it.
xi.conflict.getTempItemIndex = function(levelCap, itemId)
    for index, info in ipairs(getQuarryItems(levelCap)) do
        if info.itemId == itemId then
            return index - 1
        end
    end
end

xi.conflict.determineQuarryItem = function(levelCap)
    local items = getQuarryItems(levelCap)

    local totalWeight = 0
    for _, info in ipairs(items) do
        totalWeight = totalWeight + info.weight
    end

    local roll       = math.randomInt(1, totalWeight)
    local cumulative = 0
    for _, info in ipairs(items) do
        cumulative = cumulative + info.weight
        if roll <= cumulative then
            return info.itemId
        end
    end
end

-- What a dig turns up: { isPetra = true }, { itemId = id }, or {} for nothing.
local function getQuarryResult(entry, levelCap)
    local roll = math.randomInt(1, 1000)

    -- closestRookDistance is nil while no rook is out, which counts as far away.
    local rookDist = entry:closestRookDistance() or 999

    -- Across 1244 retail digs, 10% found nothing and 23% a petra.
    -- TODO: Capture needed for the curves.
    -- The JP wiki says a dig near a rook finds fewer petras and more items. Missing more often
    -- near a rook is a guess.
    local missChance = math.min(8.5 + 1000 / (rookDist * rookDist), 18)

    local conflict = entry:getConflict()
    local hooks    = xi.conflict.getHooks(conflict)
    if hooks.getQuarryMissChance then
        missChance = hooks.getQuarryMissChance(conflict, missChance)
    end

    if roll <= missChance * 10 then
        return {}
    end

    roll = roll - missChance * 10

    -- Petras are rare beside a rook and commoner with distance, up to about a third.
    local petraChance = 1.5
    if rookDist > 15 then
        petraChance = math.min(33.3, petraChance + (rookDist - 15) * 2)
    end

    -- The JP wiki: fewer for the side ahead or holding a gate breach, more for the side behind.
    -- TODO: Capture needed for the multipliers
    local ownScore, otherScore = entry:getConflict():getTeamScores()
    if entry:getTeamIndex() == 1 then
        ownScore, otherScore = otherScore, ownScore
    end

    if ownScore > otherScore then
        petraChance = petraChance * 0.75
    elseif ownScore < otherScore then
        petraChance = math.min(33.3, petraChance * 1.25)
    end

    if entry:hasGateBreach() then
        petraChance = petraChance * 0.75
    end

    if roll <= petraChance * 10 then
        return { isPetra = true }
    end

    return { itemId = xi.conflict.determineQuarryItem(levelCap) }
end

xi.conflict.onConflictQuarry = function(player)
    local zoneInfo = xi.conflict.getZoneInfo(player:getZoneID())
    local entry    = player:getConflictEntry()
    if not zoneInfo or not entry then
        return
    end

    -- Read before the timer, while the entry is known to be live.
    local levelCap = entry:getConflict():getLevelCap()

    local find = getQuarryResult(entry, levelCap)

    player:setAnimation(xi.conflict.quarryAnimation)

    player:timer(3000, function(timedPlayer)
        timedPlayer:setAnimation(xi.animation.NONE)

        if not xi.conflict.canKeepFind(timedPlayer) then
            return
        end

        local itemId = find.itemId
        if find.isPetra then
            -- The entry captured above may have been freed with its match in the meantime.
            local currentEntry = timedPlayer:getConflictEntry()
            if not currentEntry then
                return
            end

            if
                currentEntry:getHeldPetras() == 0 and
                timedPlayer:hasKeyItem(xi.keyItem.BALLISTA_BAND)
            then
                -- The engine clears this whenever the pouch is emptied, so the offer dies with it.
                timedPlayer:setLocalVar(xi.conflict.localVar.PETRA_OFFER, 1)
                timedPlayer:prepareEventForZone()
                timedPlayer:startEvent(zoneInfo.events.KEEP_FIRST_PETRA)
            else
                timedPlayer:messageSpecial(zoneInfo.text.OBTAIN_PETRA, 1, currentEntry:addPetras(1))
            end
        elseif not itemId then
            timedPlayer:messageSpecial(zoneInfo.text.FIND_NOTHING)
        elseif timedPlayer:hasKeyItem(xi.keyItem.PETRA_SHOVEL) then
            -- The shovel puts the find straight into temporary storage.
            local freeSlots = timedPlayer:getFreeSlotsCount(xi.inv.TEMP_ITEMS)
            if freeSlots == 0 then
                timedPlayer:messageSpecial(zoneInfo.text.CANT_CARRY_MORE_TEMP_ITEMS, itemId)
            elseif timedPlayer:hasItem(itemId, xi.inv.TEMP_ITEMS) then
                timedPlayer:messageSpecial(zoneInfo.text.CAN_ONLY_CARRY_ONE_TEMP_ITEM, itemId)
            else
                timedPlayer:messageSpecial(zoneInfo.text.OBTAIN_TEMP_ITEM, itemId, freeSlots == 1 and 1 or 0)
                timedPlayer:addTempItem(itemId)
            end
        else
            -- Let the player decide what to do with the find. Param 0 is the level cap.
            local params = { [0] = levelCap, [1] = xi.conflict.getTempItemIndex(levelCap, itemId), [2] = 0, [3] = 0 }

            if timedPlayer:hasItem(itemId, xi.inv.TEMP_ITEMS) then
                params[7] = 2
            elseif timedPlayer:getFreeSlotsCount(xi.inv.TEMP_ITEMS) == 0 then
                params[7] = 1

                -- Flag the held items that could be exchanged. One the client's list does not
                -- carry cannot be offered, and the Marshal sells vouchers for two such items.
                for _, inventoryItemId in ipairs(timedPlayer:getItems(xi.inv.TEMP_ITEMS)) do
                    local itemIndex = xi.conflict.getTempItemIndex(levelCap, inventoryItemId)
                    if itemIndex then
                        local paramIdx = 2 + math.floor(itemIndex / 32)
                        params[paramIdx] = params[paramIdx] + bit.lshift(1, itemIndex % 32)
                    end
                end
            end

            timedPlayer:setLocalVar(xi.conflict.localVar.QUARRY_ITEM_ID, itemId)

            -- Quarrying involves no NPC, so the event would otherwise go to the last NPC talked to.
            timedPlayer:prepareEventForZone()
            timedPlayer:startEvent(zoneInfo.events.KEEP_TEMP_ITEM, params)
        end
    end)
end

xi.conflict.distributeInitialItems = function(player)
    local zoneInfo = xi.conflict.getZoneInfo(player:getZoneID())
    if not zoneInfo then
        return false
    end

    local entry    = player:getConflictEntry()
    local levelCap = entry and entry:getConflict():getLevelCap() or 0

    -- Retail hands every entrant the same five, graded like the quarry list for the level cap.
    -- TODO: Capture needed. Seen only at caps 30 and uncapped.
    local isHighList = getQuarryItems(levelCap) == quarryItems.high

    player:addTempItem(isHighList and xi.item.X_POTION or xi.item.HI_POTION)
    player:addTempItem(xi.item.REMEDY)
    player:addTempItem(xi.item.BOTTLE_OF_CATHOLICON)
    player:addTempItem(xi.item.PETRA_EATER)
    player:messageSpecial(zoneInfo.text.PRESENTED_WITH_TEMP_ITEMS, 5)

    -- The inventory does not always update without a delay before the last item.
    player:timer(1000, function(timedPlayer)
        local hasMP = jobsWithMP[timedPlayer:getMainJob()] or jobsWithMP[timedPlayer:getSubJob()]

        -- A job without MP got a Poison Potion in place of the ether.
        -- TODO: Capture needed. Seen on COR and DNC only, and generalised to every job without MP.
        if hasMP then
            timedPlayer:addTempItem(isHighList and xi.item.SUPER_ETHER or xi.item.HI_ETHER)
        else
            timedPlayer:addTempItem(xi.item.FLASK_OF_POISON_POTION)
        end
    end)

    return true
end
