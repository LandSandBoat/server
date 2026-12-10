-----------------------------------
-- Logging out aboard a ship.
-- Boats put you ashore at login once your voyage is over.
-- Airships carry you on whatever flight is in the air.
-- A login on a docked ship in port is moved to its dock.
-- Tests have no ship schedule. GetVoyageDeparture is stubbed by zone, and the boarded leg is set by hand.
-----------------------------------
local zoning = require('scripts.tests.helpers.zoning')

-- Zones the stub leaves unset use the real binding, which has no schedule in tests.
local realGetVoyageDeparture = GetVoyageDeparture

describe('Logging out aboard a ship', function()
    -- Stubbed schedule by zone. 0 is between legs.
    local departures

    -- Zones a player aboard with their boarded leg set.
    local function board(zoneId, boarded)
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.BASTOK_MINES })

        player:setCharVar('[transport]departure', boarded)

        -- Riders keep their ticket. Without it the port skips its arrival cutscene.
        player:addKeyItem(xi.keyItem.FERRY_TICKET)
        player:addKeyItem(xi.keyItem.SILVER_SEA_FERRY_TICKET)
        player:gotoZone(zoneId)

        return player
    end

    -- True when the player stands on ground a player can walk on.
    local function onGround(player)
        local zone = player:getZone()
        assert(zone)

        local terrain = zone:getTerrainType(player:getPos())

        return terrain ~= xi.terrain.DEEP_WATER and terrain ~= xi.terrain.NONE
    end

    before_each(function()
        departures = {}

        stub('GetVoyageDeparture', function(zoneId)
            return departures[zoneId] or realGetVoyageDeparture(zoneId)
        end)
    end)

    describe('on a boat', function()
        local boats =
        {
            { name = 'Ship bound for Selbina',          zone = xi.zone.SHIP_BOUND_FOR_SELBINA,         event = 2048, port = xi.zone.SELBINA              },
            { name = 'Ship bound for Mhaura',           zone = xi.zone.SHIP_BOUND_FOR_MHAURA,          event = 2048, port = xi.zone.MHAURA               },
            { name = 'Ship bound for Selbina, pirates', zone = xi.zone.SHIP_BOUND_FOR_SELBINA_PIRATES, event = 2048, port = xi.zone.SELBINA              },
            { name = 'Ship bound for Mhaura, pirates',  zone = xi.zone.SHIP_BOUND_FOR_MHAURA_PIRATES,  event = 2048, port = xi.zone.MHAURA               },
            { name = 'Open sea route to Al Zahbi',      zone = xi.zone.OPEN_SEA_ROUTE_TO_AL_ZAHBI,     event = 1027, port = xi.zone.AHT_URHGAN_WHITEGATE },
            { name = 'Open sea route to Mhaura',        zone = xi.zone.OPEN_SEA_ROUTE_TO_MHAURA,       event = 1027, port = xi.zone.MHAURA               },
            { name = 'Silver Sea route to Nashmau',     zone = xi.zone.SILVER_SEA_ROUTE_TO_NASHMAU,    event = 1027, port = xi.zone.NASHMAU              },
            { name = 'Silver Sea route to Al Zahbi',    zone = xi.zone.SILVER_SEA_ROUTE_TO_AL_ZAHBI,   event = 1027, port = xi.zone.AHT_URHGAN_WHITEGATE },
            { name = 'Manaclipper',                     zone = xi.zone.MANACLIPPER,                    event = 0,    port = xi.zone.BIBIKI_BAY           },
            { name = 'Phanauet Channel',                zone = xi.zone.PHANAUET_CHANNEL,               event = 0,    port = xi.zone.CARPENTERS_LANDING   },
        }

        for _, boat in ipairs(boats) do
            it(string.format('puts ashore only a player whose own leg is over (%s)', boat.name), function()
                departures[boat.zone] = 100

                local rider = board(boat.zone, 100)
                rider.events:expectNotInEvent()
                assert(rider:getZoneID() == boat.zone, 'The player was put ashore during the leg they boarded')

                departures[boat.zone] = 200

                local unsaved = board(boat.zone, 0)
                unsaved.events:expectNotInEvent()
                assert(unsaved:getZoneID() == boat.zone, 'A player with no saved leg was put ashore')

                local late = board(boat.zone, 100)
                late.events:expect({ eventId = boat.event })
                assert(late:getZoneID() == boat.port, string.format('The player is in zone %u', late:getZoneID()))
                assert(onGround(late), 'The landing spot is not ground')
                late.events:expectNotInEvent()

                -- No leg under way counts as over too.
                departures[boat.zone] = 0

                local idle = board(boat.zone, 100)
                idle.events:expect({ eventId = boat.event })
                assert(idle:getZoneID() == boat.port, string.format('The player is in zone %u', idle:getZoneID()))
            end)
        end

        it('leaves everyone aboard where the server keeps no schedule for the zone', function()
            -- Arrives at 0, 0, 0, so the zone-in has to place the player on the deck.
            local player = xi.test.world:spawnPlayer({ zone = xi.zone.BASTOK_MINES })
            player:setCharVar('[transport]departure', 100)
            player.network:drain()
            assert(zoning.zoneOut(player, xi.zone.SHIP_BOUND_FOR_SELBINA) == 'login', 'The player did not zone out')
            player.network:zoneIn()

            player.events:expectNotInEvent()
            assert(player:getZoneID() == xi.zone.SHIP_BOUND_FOR_SELBINA, 'The player was put ashore')
            assert(player:getZPos() ~= 0, 'The zone-in did not place the player on the deck')
        end)

        it('lands a Manaclipper login at Sunset Docks even when the ride was bound for Purgonorgo Isle', function()
            -- The Manaclipper at this hour is bound for Purgonorgo Isle.
            xi.test.world:setVanaTime(6, 0)
            departures[xi.zone.MANACLIPPER] = 100

            local player = board(xi.zone.MANACLIPPER, 100)
            player.events:expectNotInEvent()
            assert(player:getCharVar('[manaclipper]arrivalEventId') == 13, 'Boarding did not save the Purgonorgo Isle arrival')

            -- Logs back in during a later ride.
            player:gotoZone(xi.zone.BASTOK_MINES)
            departures[xi.zone.MANACLIPPER] = 200
            player:gotoZone(xi.zone.MANACLIPPER)

            player.events:expect({ eventId = 0 })
            assert(player:getZoneID() == xi.zone.BIBIKI_BAY, string.format('The player is in zone %u', player:getZoneID()))
            assert(player:getXPos() > 0, string.format('The player landed at x %.3f, which is not Sunset Docks', player:getXPos()))
            assert(player:getCharVar('[manaclipper]arrivalEventId') == 0, 'The saved arrival was left behind')
            player.events:expectNotInEvent()
        end)

        it('lands a barge login at the dock the barge they boarded was bound for', function()
            -- Boards the barge bound for North Landing, then logs back in while the next one is bound for South Landing.
            xi.test.world:setVanaTime(12, 0)
            departures[xi.zone.PHANAUET_CHANNEL] = 100

            local north = board(xi.zone.PHANAUET_CHANNEL, 100)
            north.events:expectNotInEvent()
            north:gotoZone(xi.zone.BASTOK_MINES)
            xi.test.world:setVanaTime(6, 0)
            departures[xi.zone.PHANAUET_CHANNEL] = 200
            north:gotoZone(xi.zone.PHANAUET_CHANNEL)

            north.events:expect({ eventId = 0 })
            assert(north:getZoneID() == xi.zone.CARPENTERS_LANDING, string.format('The player is in zone %u', north:getZoneID()))
            assert(north:getZPos() > 400, string.format('The player landed at z %.3f, which is not North Landing', north:getZPos()))
            assert(onGround(north), 'The landing spot is not ground')
            assert(north:getCharVar('[barge]destinationDockId') == 0, 'The saved dock was left behind')
            north.events:expectNotInEvent()

            -- Boards the barge bound for Central Landing by way of the Emfea Waterway.
            xi.test.world:setVanaTime(2, 0)
            departures[xi.zone.PHANAUET_CHANNEL] = 100

            local central = board(xi.zone.PHANAUET_CHANNEL, 100)
            central.events:expectNotInEvent()
            central:gotoZone(xi.zone.BASTOK_MINES)
            xi.test.world:setVanaTime(6, 0)
            departures[xi.zone.PHANAUET_CHANNEL] = 200
            central:gotoZone(xi.zone.PHANAUET_CHANNEL)

            central.events:expect({ eventId = 0 })
            assert(central:getZoneID() == xi.zone.CARPENTERS_LANDING, string.format('The player is in zone %u', central:getZoneID()))
            assert(math.abs(central:getZPos()) < 200, string.format('The player landed at z %.3f, which is not Central Landing', central:getZPos()))
            assert(onGround(central), 'The landing spot is not ground')
            central.events:expectNotInEvent()
        end)

        it('still plays the barge arrival for a rider who stays to the end', function()
            -- The barge at this hour is bound for North Landing.
            xi.test.world:setVanaTime(12, 0)
            departures[xi.zone.PHANAUET_CHANNEL] = 100

            local player = board(xi.zone.PHANAUET_CHANNEL, 100)
            player.events:expectNotInEvent()
            assert(player:getZoneID() == xi.zone.PHANAUET_CHANNEL, 'The player was put ashore')

            xi.test.world:disembarkAll(xi.zone.PHANAUET_CHANNEL, '')
            player.events:expect({ eventId = 0 })
            assert(player:getZoneID() == xi.zone.CARPENTERS_LANDING, string.format('The player is in zone %u', player:getZoneID()))
            player.events:expect({ eventId = 11 }) -- North Landing arrival.
        end)
    end)

    describe('in port', function()
        it('forgets the last ride when the ship collects a boarder', function()
            departures[xi.zone.OPEN_SEA_ROUTE_TO_MHAURA] = 200

            local player = xi.test.world:spawnPlayer({ zone = xi.zone.AHT_URHGAN_WHITEGATE })
            player:setCharVar('[transport]departure', 100)
            player:addKeyItem(xi.keyItem.FERRY_TICKET)
            player:setPos(-21.650, 0.15, -153.100)
            xi.test.world:tick(xi.tick.TRIGGER_AREAS)
            assert(player:isPlayerInTriggerArea(569), 'The player is not in the boarding area')

            xi.test.world:transportDepart(xi.zone.AHT_URHGAN_WHITEGATE, 569, xi.zone.OPEN_SEA_ROUTE_TO_MHAURA, '')
            player.events:expect({ eventId = 200 })
            assert(player:getZoneID() == xi.zone.OPEN_SEA_ROUTE_TO_MHAURA, string.format('The player is in zone %u', player:getZoneID()))
            player.events:expectNotInEvent()
        end)
    end)

    describe('when the ship docks', function()
        it('holds the arrival event until a player who logs in aboard has loaded the zone', function()
            departures[xi.zone.SHIP_BOUND_FOR_SELBINA] = 0

            local player = xi.test.world:spawnPlayer({ zone = xi.zone.BASTOK_MINES })
            player.network:drain()
            assert(zoning.zoneOut(player, xi.zone.SHIP_BOUND_FOR_SELBINA) == 'login', 'The player did not zone out')
            assert(player.network:login(), 'The login failed')

            xi.test.world:disembarkAll(xi.zone.SHIP_BOUND_FOR_SELBINA, '')
            assert(not player:isInEvent(), 'The arrival event went out while the client was loading the zone')

            player.network:finishLoading()
            xi.test.world:disembarkAll(xi.zone.SHIP_BOUND_FOR_SELBINA, '')
            assert(not player:isInEvent(), 'The arrival event went out under 3 s after GAMEOK')

            xi.test.world:skipTime(3)
            xi.test.world:disembarkAll(xi.zone.SHIP_BOUND_FOR_SELBINA, '')
            player.events:expect({ eventId = 255 })
        end)

        it('does not start the arrival again on a player already going ashore', function()
            departures[xi.zone.SHIP_BOUND_FOR_SELBINA] = 100

            local player = board(xi.zone.SHIP_BOUND_FOR_SELBINA, 100)
            departures[xi.zone.SHIP_BOUND_FOR_SELBINA] = 0

            xi.test.world:disembarkAll(xi.zone.SHIP_BOUND_FOR_SELBINA, '')
            assert(player:isInEvent(), 'The arrival event did not start')

            -- The finish asks to zone, which waits for the next zone tick.
            player.events:finish(255, 0)
            xi.test.world:disembarkAll(xi.zone.SHIP_BOUND_FOR_SELBINA, '')
            assert(not player:isInEvent(), 'The arrival event started again')

            xi.test.world:tick()
            assert(player:getZoneID() == xi.zone.SELBINA, string.format('The player is in zone %u', player:getZoneID()))
        end)
    end)

    describe('on an airship', function()
        local airships =
        {
            { name = 'Kazham airship',     zone = xi.zone.KAZHAM_JEUNO_AIRSHIP,    event = 10,  outbound = 'jeuno_kazham_airship',   inbound = 'kazham_jeuno_airship',   port = xi.zone.KAZHAM         },
            { name = 'Bastok airship',     zone = xi.zone.BASTOK_JEUNO_AIRSHIP,    event = 100, outbound = 'jeuno_bastok_airship',   inbound = 'bastok_jeuno_airship',   port = xi.zone.PORT_BASTOK    },
            { name = "San d'Oria airship", zone = xi.zone.SAN_DORIA_JEUNO_AIRSHIP, event = 100, outbound = 'jeuno_sandoria_airship', inbound = 'sandoria_jeuno_airship', port = xi.zone.PORT_SAN_DORIA },
            { name = 'Windurst airship',   zone = xi.zone.WINDURST_JEUNO_AIRSHIP,  event = 100, outbound = 'jeuno_windurst_airship', inbound = 'windurst_jeuno_airship', port = xi.zone.PORT_WINDURST  },
        }

        for _, airship in ipairs(airships) do
            it(string.format('lands riders at the port the flight reached (%s)', airship.name), function()
                departures[airship.zone] = 100

                -- Both board at the far port. This one stays aboard for the flight back.
                local stayed = xi.test.world:spawnPlayer({ zone = airship.port })
                stayed:gotoZone(airship.zone)
                xi.test.world:disembarkAll(airship.zone, airship.outbound)
                stayed.events:expect({ eventId = airship.event })
                assert(stayed:getZoneID() == airship.port, string.format('The player is in zone %u', stayed:getZoneID()))
                assert(stayed:isInEvent(), 'The arrival cutscene did not play')

                local rider = xi.test.world:spawnPlayer({ zone = airship.port })
                rider:gotoZone(airship.zone)
                xi.test.world:disembarkAll(airship.zone, airship.inbound)
                rider.events:expect({ eventId = airship.event })
                assert(rider:getZoneID() == xi.zone.PORT_JEUNO, string.format('The player is in zone %u', rider:getZoneID()))
                assert(rider:isInEvent(), 'The arrival cutscene did not play')
            end)

            it(string.format('lands a player who logs in after the flight with no arrival cutscene (%s)', airship.name), function()
                departures[airship.zone] = 0

                local outbound = xi.test.world:spawnPlayer({ zone = airship.zone })
                xi.test.world:disembarkAll(airship.zone, airship.outbound)
                outbound.events:expect({ eventId = airship.event })
                assert(outbound:getZoneID() == airship.port, string.format('The player is in zone %u', outbound:getZoneID()))
                assert(onGround(outbound), 'The landing spot is not ground')
                outbound.events:expectNotInEvent()

                local inbound = xi.test.world:spawnPlayer({ zone = airship.zone })
                xi.test.world:disembarkAll(airship.zone, airship.inbound)
                inbound.events:expect({ eventId = airship.event })
                assert(inbound:getZoneID() == xi.zone.PORT_JEUNO, string.format('The player is in zone %u', inbound:getZoneID()))
                assert(onGround(inbound), 'The landing spot is not ground')
                inbound.events:expectNotInEvent()
            end)
        end
    end)

    describe('on the dock', function()
        -- Logs a player in at a spot.
        local function loginAt(zoneId, spot)
            local player = xi.test.world:spawnPlayer({ zone = xi.zone.BASTOK_MINES })
            player.network:drain()
            assert(zoning.zoneOut(player, zoneId, { spot[1], spot[2], spot[3], 0 }) == 'login', 'The player did not zone out')
            player.network:zoneIn()

            return player
        end

        -- The middle of each boarding area.
        local boardingAreas =
        {
            { name = 'Mhaura',                         zone = xi.zone.MHAURA,               area = 493, middle = {   -1.450, -3.25,   -7.300 } },
            { name = 'Selbina',                        zone = xi.zone.SELBINA,              area = 485, middle = {    8.350, -3.25,  -68.600 } },
            { name = 'Whitegate, Mhaura boat',         zone = xi.zone.AHT_URHGAN_WHITEGATE, area = 569, middle = {  -21.650,  0.15, -153.100 } },
            { name = 'Whitegate, Nashmau boat',        zone = xi.zone.AHT_URHGAN_WHITEGATE, area = 570, middle = {   21.650,  0.15,  153.100 } },
            { name = 'Nashmau',                        zone = xi.zone.NASHMAU,              area = 571, middle = {    2.350,  0.15, -113.100 } },
            { name = 'Sunset Docks',                   zone = xi.zone.BIBIKI_BAY,           area = 1,   middle = {  492.500,  0.00,  687.500 } },
            { name = 'Purgonorgo Isle',                zone = xi.zone.BIBIKI_BAY,           area = 2,   middle = { -390.500,  0.00, -364.000 } },
            { name = 'North barge landing',            zone = xi.zone.CARPENTERS_LANDING,   area = 1,   middle = { -292.195, -6.40,  517.710 } },
            { name = 'South barge landing',            zone = xi.zone.CARPENTERS_LANDING,   area = 2,   middle = {  246.380, -6.40, -530.980 } },
            { name = 'Central barge landing',          zone = xi.zone.CARPENTERS_LANDING,   area = 3,   middle = { -124.200, -6.40,   71.950 } },
            { name = "Port Jeuno, San d'Oria airship", zone = xi.zone.PORT_JEUNO,           area = 474, middle = {  -68.000, 10.00,  127.150 } },
            { name = 'Port Jeuno, Bastok airship',     zone = xi.zone.PORT_JEUNO,           area = 475, middle = {  -70.000, 10.00, -127.150 } },
            { name = 'Port Jeuno, Windurst airship',   zone = xi.zone.PORT_JEUNO,           area = 476, middle = {   -6.000, 10.00, -127.150 } },
            { name = 'Port Jeuno, Kazham airship',     zone = xi.zone.PORT_JEUNO,           area = 477, middle = {   -4.000, 10.00,  127.150 } },
            { name = "Port San d'Oria",                zone = xi.zone.PORT_SAN_DORIA,       area = 369, middle = {   20.000, -2.40,   54.150 } },
            { name = 'Port Bastok',                    zone = xi.zone.PORT_BASTOK,          area = 315, middle = {  -26.300,  6.00,  -77.300 } },
            { name = 'Port Windurst',                  zone = xi.zone.PORT_WINDURST,        area = 416, middle = {  249.470, -3.90,   69.175 } },
            { name = 'Kazham',                         zone = xi.zone.KAZHAM,               area = 512, middle = {    6.150, -3.90,   32.150 } },
        }

        for _, boarding in ipairs(boardingAreas) do
            it(string.format('moves a login on a docked ship to the dock and leaves the dock alone (%s)', boarding.name), function()
                local player = loginAt(boarding.zone, boarding.middle)
                local moved  = player:checkDistance(boarding.middle[1], boarding.middle[2], boarding.middle[3])

                local zone = player:getZone()
                assert(zone)

                assert(moved > 1, 'The player was left on the ship')
                assert(moved < 30, string.format('The player was moved %.1f yalms, past the dock', moved))
                assert(not zone:isPointInTriggerArea(boarding.area, player:getPos()), 'The player landed back on the ship')
                assert(onGround(player), 'The dock spot is not ground')

                -- As far past the landing spot as the middle of the ship is before it.
                local landed = player:getPos()
                local beyond = { 2 * landed.x - boarding.middle[1], 2 * landed.y - boarding.middle[2], 2 * landed.z - boarding.middle[3] }

                local onDock = loginAt(boarding.zone, beyond)
                assert(onDock:checkDistance(beyond[1], beyond[2], beyond[3]) < 0.01, 'A player on the dock was moved')
            end)
        end

        it('checks every side of the boarding area', function()
            -- Spots half a yalm inside and outside each side of the Mhaura boarding area.
            local inside =
            {
                { -12.2, -3.0,  -7.0 },
                {   9.3, -3.0,  -7.0 },
                {  -1.5, -6.1,  -7.0 },
                {  -1.5, -0.4,  -7.0 },
                {  -1.5, -3.0, -15.9 },
                {  -1.5, -3.0,   1.3 },
            }
            local outside =
            {
                { -13.2, -3.0,  -7.0 },
                {  10.3, -3.0,  -7.0 },
                {  -1.5, -7.1,  -7.0 },
                {  -1.5,  0.6,  -7.0 },
                {  -1.5, -3.0, -16.9 },
                {  -1.5, -3.0,   2.3 },
            }

            for _, spot in ipairs(outside) do
                local player = loginAt(xi.zone.MHAURA, spot)
                assert(player:checkDistance(spot[1], spot[2], spot[3]) < 0.01, string.format('The player at %.1f, %.1f, %.1f was moved', spot[1], spot[2], spot[3]))
            end

            for _, spot in ipairs(inside) do
                local player = loginAt(xi.zone.MHAURA, spot)
                assert(player:checkDistance(spot[1], spot[2], spot[3]) > 1, string.format('The player at %.1f, %.1f, %.1f was left on the boat', spot[1], spot[2], spot[3]))
            end
        end)

        it('follows a turned boarding area', function()
            -- The boarding area at the north barge landing is turned 45 degrees.
            -- The first spot is outside the turned area but inside it unturned, and the second is the other way round.
            local outside = loginAt(xi.zone.CARPENTERS_LANDING, { -272.0, -1.5, 530.0 })
            assert(outside:checkDistance(-272.0, -1.5, 530.0) < 0.01, 'The player outside the turned area was moved')

            local inside = loginAt(xi.zone.CARPENTERS_LANDING, { -278.1, -1.5, 503.6 })
            assert(inside:checkDistance(-278.1, -1.5, 503.6) > 1, 'The player inside the turned area was left on the barge')
        end)
    end)
end)
