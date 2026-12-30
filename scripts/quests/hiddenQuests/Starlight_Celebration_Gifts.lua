-----------------------------------
-- Starlight Celebration 2007 gifts
-----------------------------------
-- Charmealaut     : !pos 0.000 0.499 29.303 231
-- Christina       : !pos 23.703 0.000 -86.034 234
-- Atagei-Portagei : !pos -56.848 -5.571 217.380 238
-----------------------------------
-- Source: https://www.playonline.com/pcd/topics/ff11/detail/2679/detail.html
-- Source: https://www.playonline.com/pcd/topics/ff11us/detail/2681/detail.html
-- Source: https://wikiwiki.jp/ffxi/%E3%82%A4%E3%83%99%E3%83%B3%E3%83%88/%E6%98%9F%E8%8A%92%E7%A5%AD2007
-- Source: https://wiki.ffo.jp/html/6602.html
-- Source: https://wiki.ffo.jp/html/8812.html
-----------------------------------

local quest = HiddenQuest:new('starlightCelebrationGifts')

local varNames =
{
    DREAM_POWER    = '[Starlight2007]DreamPower',
    FOOD_DAY       = '[Starlight2007]FoodDay',
    FURNITURE      = '[Starlight2007]Furniture{}',
    GIFT_FURNITURE = '[Starlight2007]GiftFurniture',
    KIDDIE_PRESENT = '[Starlight2007]KiddiePresent',
}

-- The first ready tree in this order gives the gift.
local furnishings =
{
    xi.item.SAN_DORIAN_HOLIDAY_TREE,
    xi.item.BASTOKAN_HOLIDAY_TREE,
    xi.item.WINDURSTIAN_HOLIDAY_TREE,
    xi.item.DREAM_PLATTER,
    xi.item.DREAM_COFFER,
    xi.item.DREAM_STOCKING,
}

local dreamFurniture =
{
    [xi.item.DREAM_PLATTER]  = { event = 30018, food = { xi.item.ROAST_TURKEY, xi.item.ROLL_OF_BUCHE_AU_CHOCOLAT } },
    [xi.item.DREAM_COFFER]   = { event = 30019, food = { xi.item.CANDY_RING, xi.item.GATEAU_AUX_FRAISES } },
    [xi.item.DREAM_STOCKING] = { event = 30020, food = { xi.item.CANDY_CANE, xi.item.SERVING_OF_BLACK_PUDDING } },
}

local smilebringers =
{
    [xi.zone.BASTOK_MINES]       = { name = 'Christina',       presentEvent = 252, destination = 2 },
    [xi.zone.NORTHERN_SAN_DORIA] = { name = 'Charmealaut',     presentEvent = 768, destination = 1 },
    [xi.zone.WINDURST_WATERS]    = { name = 'Atagei-Portagei', presentEvent = 892, destination = 3 },
}

-- Each landing is the arrival point from the field zone outside that gate.
local destinations =
{
    [1] = {  110.234,  -2.127,  -54.223, 160, xi.zone.SOUTHERN_SAN_DORIA }, -- Capture needed
    [2] = { -363.536, -12.108, -183.525, 224, xi.zone.BASTOK_MARKETS },     -- Capture needed
    [3] = {  124.043,  -7.704,  -39.992, 128, xi.zone.WINDURST_WOODS },     -- Capture needed
}

-- Offsets from STARLIGHT_CHILD_OFFSET.
local childText =
{
    PLAIN_THANKS  = 0,
    MITHRA_THANKS = 1,
    ELVAAN_THANKS = 2,
    JOY           = 7,
    GREAT_JOY     = 8,
}

-- Each child thanks the player in the speech style of its race.
-- Capture needed
local children =
{
    [xi.zone.BASTOK_MINES] =
    {
        ['Detzo']      = childText.PLAIN_THANKS,
        ['Gumbah']     = childText.PLAIN_THANKS,
        ['Roh_Latteh'] = childText.MITHRA_THANKS,
        ['Vaghron']    = childText.PLAIN_THANKS,
        ['Valeri']     = childText.PLAIN_THANKS,
    },

    [xi.zone.NORTHERN_SAN_DORIA] =
    {
        ['Ailbeche']     = childText.ELVAAN_THANKS,
        ['Kuu_Mohzolhi'] = childText.MITHRA_THANKS,
        ['Maurinne']     = childText.ELVAAN_THANKS,
        ['Taurette']     = childText.ELVAAN_THANKS,
    },

    [xi.zone.SOUTHERN_SAN_DORIA] =
    {
        ['Raminel'] = childText.ELVAAN_THANKS,
    },

    [xi.zone.WINDURST_WATERS] =
    {
        ['Clais']     = childText.PLAIN_THANKS,
        ['Yohra-Ora'] = childText.PLAIN_THANKS,
    },

    [xi.zone.WINDURST_WOODS] =
    {
        ['Etsa_Rhuyuli'] = childText.MITHRA_THANKS,
    },
}

-- Dream Power for each gift. Muteppo and Datechochin are not accepted.
local childGifts =
{
    [xi.item.PRESENT_FOR_THE_KIDDIES] = 2,
    [xi.item.CRACKER]                 = 1,
    [xi.item.TWINKLE_SHOWER]          = 1,
    [xi.item.LITTLE_COMET]            = 1,
    [xi.item.KONRON_HASSEN]           = 1,
    [xi.item.KONGOU_INAHO]            = 1,
    [xi.item.MEIFU_GOMA]              = 1,
    [xi.item.AIRBORNE]                = 1,
    [xi.item.POPSTAR]                 = 1,
    [xi.item.BRILLIANT_SNOW]          = 1,
    [xi.item.SPARKLING_HAND]          = 1,
    [xi.item.AIR_RIDER]               = 1,
    [xi.item.CRACKLER]                = 1,
    [xi.item.OUKA_RANMAN]             = 1,
    [xi.item.PAPILLION]               = 1,
    [xi.item.ANGELWING]               = 1,
}

quest.sections =
{
    -- Mog House gifts from furniture.
    {
        check = function(player, questVars, vars)
            return xi.settings.main.STARLIGHT_YEAR == 2007 and
                xi.events.starlightCelebration.enabledCheck() and
                player:inMogHouse(xi.mogHouse.OWN) and
                xi.moghouse.inMogHouseInHomeNation(player)
        end,
    },

    -- Smilebringers and children in the cities.
    {
        check = function(player, questVars, vars)
            return xi.settings.main.STARLIGHT_YEAR == 2007 and
                xi.events.starlightCelebration.enabledCheck() and
                not player:inMogHouse()
        end,
    },

    -- Furniture placed or removed in any Mog House.
    {
        check = function(player, questVars, vars)
            return xi.settings.main.STARLIGHT_YEAR == 2007
        end,
    },
}

local function onFoodEventFinish(player, csid, option, npc)
    local furniture = dreamFurniture[player:getLocalVar(varNames.GIFT_FURNITURE)]

    -- Each furnishing gives one of its two foods.
    -- Capture needed
    if
        option == 0 and
        npcUtil.giveItem(player, utils.randomEntry(furniture.food))
    then
        player:setCharVar(varNames.FOOD_DAY, 1, JstMidnight())
    end
end

local furnishing =
{
    onFurniturePlaced = function(player, item)
        -- Furniture placed outside the event dates starts its wait at the first Moogle visit.
        if xi.events.starlightCelebration.enabledCheck() then
            player:setCharVar(fmt(varNames.FURNITURE, item:getID()), JstMidnight())
        end
    end,

    onFurnitureRemoved = function(player, item)
        player:setCharVar(fmt(varNames.FURNITURE, item:getID()), 0)
    end,
}

local furnitureSection =
{
    ['san_dorian_holiday_tree']  = furnishing,
    ['bastokan_holiday_tree']    = furnishing,
    ['windurstian_holiday_tree'] = furnishing,
    ['dream_platter']            = furnishing,
    ['dream_coffer']             = furnishing,
    ['dream_stocking']           = furnishing,
}

local mogHouseSection =
{
    ['Moogle'] =
    {
        onTrigger = function(player, npc)
            if player:getFreeSlotsCount() == 0 then
                return
            end

            local currentTime    = GetSystemTime()
            local headId         = player:getEquipID(xi.slot.HEAD)
            local readyFurniture = {}
            local readyTree

            for _, itemId in ipairs(furnishings) do
                local isInstalled = false

                -- Furniture in Mog Safe 2 or on the second floor does not count.
                for _, item in ipairs(player:findItems(itemId, xi.inv.MOG_SAFE)) do
                    if item:isInstalled() and not item:getExData().on2ndFloor then
                        isInstalled = true
                        break
                    end
                end

                if isInstalled then
                    local furnitureVar = fmt(varNames.FURNITURE, itemId)
                    local eligibleTime = player:getCharVar(furnitureVar)

                    -- Furniture placed outside the event starts its wait here.
                    if eligibleTime == 0 then
                        player:setCharVar(furnitureVar, JstMidnight())
                    elseif eligibleTime <= currentTime then
                        if dreamFurniture[itemId] then
                            table.insert(readyFurniture, itemId)

                        -- A tree only counts with a Dream Hat on, and a talk without one leaves its wait as it is.
                        -- Capture needed
                        elseif
                            headId == xi.item.DREAM_HAT or
                            headId == xi.item.DREAM_HAT_P1
                        then
                            -- Talking to the Moogle below 10 Dream Power restarts the wait of a tree.
                            if player:getCharVar(varNames.DREAM_POWER) < 10 then
                                player:setCharVar(furnitureVar, JstMidnight())
                            elseif not readyTree then
                                readyTree = itemId
                            end
                        end
                    end
                end
            end

            -- A ready tree always gives the gift, unless a Dream Hat +1 or a Special Present is held.
            -- Capture needed
            if
                readyTree and
                not player:hasItem(xi.item.DREAM_HAT_P1) and
                not player:hasItem(xi.item.SPECIAL_PRESENT)
            then
                player:setLocalVar(varNames.GIFT_FURNITURE, readyTree)

                return quest:progressEvent(30017, 0, 0, 0, readyTree)
            end

            -- The furnishings share one food gift a day.
            if #readyFurniture == 0 or player:getCharVar(varNames.FOOD_DAY) ~= 0 then
                return
            end

            -- A missed roll waits for the next midnight.
            -- Capture needed
            if math.randomInt(1, 100) <= 95 then
                local furnitureId = utils.randomEntry(readyFurniture)

                player:setLocalVar(varNames.GIFT_FURNITURE, furnitureId)

                return quest:progressEvent(dreamFurniture[furnitureId].event, 0, 0, 0, furnitureId)
            else
                player:setCharVar(varNames.FOOD_DAY, 1, JstMidnight())
            end
        end,
    },

    onEventFinish =
    {
        [30017] = function(player, csid, option, npc)
            if option == 0 and npcUtil.giveItem(player, xi.item.SPECIAL_PRESENT) then
                player:setCharVar(varNames.DREAM_POWER, player:getCharVar(varNames.DREAM_POWER) - 10)
                player:setCharVar(fmt(varNames.FURNITURE, player:getLocalVar(varNames.GIFT_FURNITURE)), JstMidnight())
            end
        end,

        [30018] = onFoodEventFinish,
        [30019] = onFoodEventFinish,
        [30020] = onFoodEventFinish,
    },
}

for _, zoneId in ipairs(xi.moghouse.moghouseZones) do
    quest.sections[1][zoneId] = mogHouseSection
    quest.sections[3][zoneId] = furnitureSection
end

for zoneId, zoneChildren in pairs(children) do
    quest.sections[2][zoneId] = {}

    for childName, thanksOffset in pairs(zoneChildren) do
        quest.sections[2][zoneId][childName] =
        {
            onTrade = function(player, npc, trade)
                local itemId    = trade:getItemId()
                local giftPower = childGifts[itemId]
                local headId    = player:getEquipID(xi.slot.HEAD)

                if
                    not giftPower or
                    (headId ~= xi.item.DREAM_HAT and headId ~= xi.item.DREAM_HAT_P1) or
                    not npcUtil.tradeMatches(trade, { { itemId, 1 } })
                then
                    return
                end

                local textBase = zones[zoneId].text.STARLIGHT_CHILD_OFFSET

                -- A child never turns down a gift.
                -- The client lines at offsets 3 to 6 that do are not sent.
                -- Capture needed
                player:tradeComplete()
                player:setCharVar(varNames.DREAM_POWER, utils.clamp(player:getCharVar(varNames.DREAM_POWER) + giftPower, 0, 12))
                player:showText(npc, textBase + thanksOffset)

                -- Priority 1001 outranks the Progress event Growing Flowers returns for every trade to Kuu Mohzolhi.
                -- The present gets the stronger joy line.
                -- Capture needed
                if giftPower == 2 then
                    return quest:messageSpecial(textBase + childText.GREAT_JOY):setPriority(1001)
                else
                    return quest:messageSpecial(textBase + childText.JOY):setPriority(1001)
                end
            end,
        }
    end
end

for zoneId, smilebringer in pairs(smilebringers) do
    quest.sections[2][zoneId][smilebringer.name] =
    {
        onTrigger = function(player, npc)
            if player:getCharVar(varNames.KIDDIE_PRESENT) == 0 then
                if player:getFreeSlotsCount() > 0 then
                    return quest:progressEvent(smilebringer.presentEvent)
                end

                -- A full bag keeps the present for a later talk and does not block the teleport.
                player:messageSpecial(zones[zoneId].text.ITEM_CANNOT_BE_OBTAINED, xi.item.PRESENT_FOR_THE_KIDDIES)
            end

            local headId = player:getEquipID(xi.slot.HEAD)

            if headId ~= xi.item.DREAM_HAT and headId ~= xi.item.DREAM_HAT_P1 then
                return quest:event(32742)
            end

            local dreamPower = player:getCharVar(varNames.DREAM_POWER)

            -- The event greys out the current nation and rates Dream Power in bands of two.
            -- It only teleports when the last param is 20 or more.
            return quest:progressEvent(32741, bit.lshift(1, smilebringer.destination), math.floor((dreamPower + 1) / 2), dreamPower * 10)
        end,
    }

    quest.sections[2][zoneId].onEventFinish =
    {
        [smilebringer.presentEvent] = function(player, csid, option, npc)
            if
                option == 0 and
                npcUtil.giveItem(player, xi.item.PRESENT_FOR_THE_KIDDIES)
            then
                player:setCharVar(varNames.KIDDIE_PRESENT, 1, getVanaMidnight())
            end
        end,

        [32741] = function(player, csid, option, npc)
            local destination = destinations[option]
            local dreamPower  = player:getCharVar(varNames.DREAM_POWER)

            if
                not destination or
                option == smilebringer.destination or
                dreamPower < 2
            then
                return
            end

            player:setCharVar(varNames.DREAM_POWER, dreamPower - 2)
            player:setPos(unpack(destination))
        end,
    }
end

return quest
