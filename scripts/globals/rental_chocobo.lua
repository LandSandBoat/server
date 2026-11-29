-----------------------------------
-- Rental chocobos
-- Info from:
--     http://wiki.ffxiclopedia.org/wiki/Chocobo_Renter
--     http://ffxi.allakhazam.com/wiki/Traveling_in_Vana'diel
-----------------------------------
require('scripts/globals/missions')
-----------------------------------
xi = xi or {}
xi.rentalChocobo = xi.rentalChocobo or {}

xi.rentalChocobo.rideMinutes = 30

-- Below level 20, a rental rides this long and gear adds nothing.
xi.rentalChocobo.lowLevelRideMinutes = 15

--[[
Description:
[1] Level required to rent a chocobo
[2] Current sales count
[3] is Premium priced, out of town and Jeuno have higher costs, everything else is lower
[4] Shadowreign zone flag
[5] Position player is sent to after event, if applicable
--]]

xi.rentalChocobo.chocoboInfo =
{
    [xi.zone.AL_ZAHBI]                = { levelReq = 20, sales = 0, premiumCost = false, past = false, pos = {  610, -24,  356, 128, xi.zone.WAJAOM_WOODLANDS      } },
    [xi.zone.WAJAOM_WOODLANDS]        = { levelReq = 20, sales = 0, premiumCost = true,  past = false, pos = nil                                                     },
    [xi.zone.SOUTHERN_SAN_DORIA_S]    = { levelReq = 15, sales = 0, premiumCost = false, past = true , pos = {   94, -62,  266,  40, xi.zone.EAST_RONFAURE_S       } },
    [xi.zone.JUGNER_FOREST_S]         = { levelReq = 20, sales = 0, premiumCost = true,  past = true , pos = nil                                                     },
    [xi.zone.BASTOK_MARKETS_S]        = { levelReq = 15, sales = 0, premiumCost = false, past = true , pos = {  380,   0,  147, 192, xi.zone.NORTH_GUSTABERG_S     } },
    [xi.zone.PASHHOW_MARSHLANDS_S]    = { levelReq = 20, sales = 0, premiumCost = true,  past = true , pos = nil                                                     },
    [xi.zone.WINDURST_WATERS_S]       = { levelReq = 15, sales = 0, premiumCost = false, past = true , pos = {  320,  -4,  -46, 192, xi.zone.WEST_SARUTABARUTA_S   } },
    [xi.zone.MERIPHATAUD_MOUNTAINS_S] = { levelReq = 20, sales = 0, premiumCost = true,  past = true , pos = nil                                                     },
    [xi.zone.LA_THEINE_PLATEAU]       = { levelReq = 20, sales = 0, premiumCost = true,  past = false, pos = nil                                                     },
    [xi.zone.KONSCHTAT_HIGHLANDS]     = { levelReq = 20, sales = 0, premiumCost = true,  past = false, pos = nil                                                     },
    [xi.zone.EASTERN_ALTEPA_DESERT]   = { levelReq = 20, sales = 0, premiumCost = true,  past = false, pos = nil                                                     },
    [xi.zone.TAHRONGI_CANYON]         = { levelReq = 20, sales = 0, premiumCost = true,  past = false, pos = nil                                                     },
    [xi.zone.YHOATOR_JUNGLE]          = { levelReq = 20, sales = 0, premiumCost = true,  past = false, pos = nil                                                     },
    [xi.zone.SOUTHERN_SAN_DORIA]      = { levelReq = 15, sales = 0, premiumCost = false, past = false, pos = { -134.940, -62.500, 270.874, 95, xi.zone.WEST_RONFAURE } },
    [xi.zone.BASTOK_MINES]            = { levelReq = 15, sales = 0, premiumCost = false, past = false, pos = {  580,   0, -305,  64, xi.zone.SOUTH_GUSTABERG       } },
    [xi.zone.WINDURST_WOODS]          = { levelReq = 15, sales = 0, premiumCost = false, past = false, pos = { -122,  -4, -520,   0, xi.zone.EAST_SARUTABARUTA     } },
    [xi.zone.UPPER_JEUNO]             = { levelReq = 20, sales = 0, premiumCost = true,  past = false, pos = {  486,   8, -160, 128, xi.zone.BATALLIA_DOWNS        } },
    [xi.zone.LOWER_JEUNO]             = { levelReq = 20, sales = 0, premiumCost = true,  past = false, pos = {  340,  24,  608, 112, xi.zone.ROLANBERRY_FIELDS     } },
    [xi.zone.PORT_JEUNO]              = { levelReq = 20, sales = 0, premiumCost = true,  past = false, pos = { -574,   2,  400,   0, xi.zone.SAUROMUGUE_CHAMPAIGN  } },
    [xi.zone.RABAO]                   = { levelReq = 20, sales = 0, premiumCost = false, past = false, pos = {  420,   8,  360,  64, xi.zone.WESTERN_ALTEPA_DESERT } },
    [xi.zone.KAZHAM]                  = { levelReq = 20, sales = 0, premiumCost = false, past = false, pos = { -240,   0,  528,  64, xi.zone.YUHTUNGA_JUNGLE       } },
    [xi.zone.NORG]                    = { levelReq = 20, sales = 0, premiumCost = false, past = false, pos = { -456,  17, -348,   0, xi.zone.YUHTUNGA_JUNGLE       } },
}

local timeServerCounter = 0

-- This runs on every zone in the xi.rentalChocobo.chocoboInfo global.
-- This will also run for every unloaded zone (on another process), but the computation is so cheap it may not matter.
---@return nil
xi.rentalChocobo.onTimeServerTick = function()
    -- Run every (2,400 * 25) ms (1 minute)
    if timeServerCounter % 25 == 0 then
        for idx, _ in pairs(xi.rentalChocobo.chocoboInfo) do
            local sales = xi.rentalChocobo.chocoboInfo[idx].sales

            -- Reduce sales by 1, but don't go below zero
            xi.rentalChocobo.chocoboInfo[idx].sales = math.max(0, sales - 1)
        end
    end

    timeServerCounter = timeServerCounter + 1
end

---@param zoneId integer
---@return nil
xi.rentalChocobo.increaseSales = function(zoneId)
    -- Increase sales to boost price
    xi.rentalChocobo.chocoboInfo[zoneId].sales = xi.rentalChocobo.chocoboInfo[zoneId].sales + 1
end

---@param player CBaseEntity
---@return integer
xi.rentalChocobo.getPrice = function(player)
    local zoneId      = player:getZoneID()
    local sales       = xi.rentalChocobo.chocoboInfo[zoneId].sales
    local premiumCost = xi.rentalChocobo.chocoboInfo[zoneId].premiumCost
    local basePrice   = premiumCost and 100 or 50
    local levelMult   = premiumCost and 2 or 1
    local level       = player and player:getMainLvl() or 100 -- If we don't have a player, assume lvl 100

    -- Calculate base price, such as 100 + 99 * 2
    basePrice = math.floor(basePrice + level * levelMult) -- Floor just in case...

    -- Add in the 5% per sale cost
    return basePrice + math.floor(basePrice * 0.05 * sales)
end

---@param zone CZone
---@return nil
xi.rentalChocobo.initZone = function(zone)
    local zoneId = zone:getID()

    if xi.rentalChocobo.chocoboInfo[zoneId] then
        xi.rentalChocobo.chocoboInfo[zoneId].sales = 0
    else
        printf('[warning] bad zoneId %i in xi.rentalChocobo.initZone (%s)', zoneId, zone:getName())
    end
end

---@param player CBaseEntity
---@param npc CBaseEntity
---@param trade CTradeContainer
---@param eventSucceed integer
---@param eventFail integer
---@return nil
xi.rentalChocobo.renterOnTrade = function(player, npc, trade, eventSucceed, eventFail)
    local zoneId = player:getZoneID()
    local info   = xi.rentalChocobo.chocoboInfo[zoneId]

    if not info then
        printf('[warning] player %s passed bad zoneId %i in xi.rentalChocobo.renterOntrade', player:getName(), zoneId)
        return
    end

    local validChocopassZones = set({
        xi.zone.WINDURST_WOODS,
        xi.zone.BASTOK_MINES,
        xi.zone.SOUTHERN_SAN_DORIA,
    })

    if
        npcUtil.tradeHasExactly(trade, xi.item.FREE_CHOCOPASS) and
        validChocopassZones[zoneId] -- Chocopass does nothing for Non-Starter Cities
    then
        local currency = player:getGil()
        local price = 0
        player:setLocalVar('Chocopass', 1)
        player:setLocalVar('ChocopassDuration', 180)
        player:startEvent(eventSucceed, price, currency)
    elseif npcUtil.tradeHasExactly(trade, xi.item.CHOCOBO_TICKET) then
        if not info.past then -- Does nothing in past zones
            -- Chocobo riding uses the original level during Level Sync.
            -- https://www.playonline.com/pcd/verup/ff11/detail/3654/detail.html
            -- https://www.playonline.com/pcd/verup/ff11us/detail/3661/detail.html
            local mLvl = player:hasStatusEffect(xi.effect.LEVEL_SYNC) and player:getJobLevel(player:getMainJob()) or player:getMainLvl()

            if
                mLvl >= 20 and
                player:hasKeyItem(xi.keyItem.CHOCOBO_LICENSE)
            then
                local currency = player:getGil()
                local price    = 0
                local duration = (xi.rentalChocobo.rideMinutes + player:getMod(xi.mod.CHOCOBO_RIDING_TIME)) * 60

                player:setLocalVar('Chocopass', 1)
                player:setLocalVar('ChocopassDuration', duration)
                player:startEvent(eventSucceed, price, currency)
            else
                player:startEvent(eventFail) -- Fail Closed
            end
        end
    end
end

---@param player CBaseEntity
---@param npc CBaseEntity
---@param eventSucceed integer
---@param eventFail integer
---@return nil
xi.rentalChocobo.renterOnTrigger = function(player, npc, eventSucceed, eventFail)
    local mLvl    = player:hasStatusEffect(xi.effect.LEVEL_SYNC) and player:getJobLevel(player:getMainJob()) or player:getMainLvl()
    local zoneId  = player:getZoneID()
    local info    = xi.rentalChocobo.chocoboInfo[zoneId]
    local canRace = xi.chocoboGame.raceCheck(player, npc)

    if not info then
        return
    end

    -- JP wiki: a gladiator holding the writ is refused a chocobo.
    if
        player:hasKeyItem(xi.keyItem.CHOCOBO_LICENSE) and
        not player:hasKeyItem(xi.keyItem.GLADIATORIAL_WRIT_OF_SUMMONS) and
        mLvl >= info.levelReq and
        (player:hasCompletedMission(xi.mission.log_id.WOTG, xi.mission.id.wotg.BACK_TO_THE_BEGINNING) or not info.past)
    then
        if canRace then -- Check if NPC can start A Chocobo Riding Game
            xi.chocoboGame.startRaceEvent(player, canRace, eventSucceed)
        else
            local price = xi.rentalChocobo.getPrice(player)
            player:setLocalVar('[CHOCOBO]price', price)

            local currency = 0
            if info.past then
                currency = player:getCurrency('allied_notes')
            else
                currency = player:getGil()
            end

            local soundParam = xi.rentalChocobo.chocoboInfo[zoneId].pos and 0 or 1
            player:startEvent(eventSucceed, price, currency, soundParam)
        end
    else
        player:startEvent(eventFail)
    end
end

---@param player CBaseEntity
---@param csid integer
---@param option integer
---@param eventSucceed integer
---@return nil
xi.rentalChocobo.renterOnEventFinish = function(player, csid, option, eventSucceed)
    local chocoGame = player:getCharVar('[ChocoGame]DestCity')

    if csid == eventSucceed and option == 0 then
        local mLvl     = player:hasStatusEffect(xi.effect.LEVEL_SYNC) and player:getJobLevel(player:getMainJob()) or player:getMainLvl()
        local zoneId   = player:getZoneID()
        local info     = xi.rentalChocobo.chocoboInfo[zoneId]
        local trade    = player:getLocalVar('Chocopass')
        local duration = xi.rentalChocobo.lowLevelRideMinutes * 60

        if not info then
            return
        end

        if trade == 1 then -- If the player used a Chocopass/Chocobo Ticket
            duration = player:getLocalVar('ChocopassDuration')
            player:tradeComplete()

            player:setLocalVar('Chocopass', 0)
            player:setLocalVar('ChocopassDuration', 0)
        else -- Regular rental
            local price = player:getLocalVar('[CHOCOBO]price')
            player:setLocalVar('[CHOCOBO]price', 0)

            if mLvl >= 20 then
                duration = (xi.rentalChocobo.rideMinutes + player:getMod(xi.mod.CHOCOBO_RIDING_TIME)) * 60
            end

            if chocoGame ~= 0 then -- Start A Chocobo Riding Game
                xi.chocoboGame.beginRace(player, option)
            elseif -- Deduct normal chocobo cost
                price and
                (info.past and player:getCurrency('allied_notes') >= price) or
                (not info.past and player:delGil(price))
            then
                if info.past then
                    player:delCurrency('allied_notes', price)
                end

                xi.rentalChocobo.increaseSales(zoneId)
            else
                return
            end
        end

        player:addStatusEffect(xi.effect.MOUNTED, { duration = duration, origin = player, silent = true })

        -- Renting a chocobo force despawns every type of pets
        -- Note: This does not honor cooldown reductions offered otherwise when dismissing pets with full life.
        -- TODO: Supposed to despawn without animation
        player:despawnPet()

        if info.pos then
            player:setPos(unpack(info.pos))
        end
    elseif chocoGame ~= 0 and csid == eventSucceed then
        player:despawnPet()
        xi.chocoboGame.beginRace(player, option)
    end
end
