-----------------------------------
-- Conflict (Ballista): the match calendar.
--
-- Matches run on even Vana'diel days, rotating between the three zones. The nations that meet
-- depend on the season, the level cap climbs through the month, and the entry fee follows the cap.
--
-- These read the calendar rather than start anything, so no zone needs to be loaded.
-----------------------------------

describe('Conflict (Ballista) calendar', function()
    local ballistaZones =
    {
        [xi.zone.JUGNER_FOREST]         = true,
        [xi.zone.PASHHOW_MARSHLANDS]    = true,
        [xi.zone.MERIPHATAUD_MOUNTAINS] = true,
    }

    -- The fee is a function of the level cap, and an uncapped match is the dearest.
    local feeForCap =
    {
        [30] = 500,
        [40] = 1000,
        [50] = 1500,
        [60] = 2000,
        [0]  = 3000,
    }

    -- Matches run on even days, so the next one starts today. The calendar reads the Vana'diel
    -- clock, which skipVanaDays moves.
    before_each(function()
        if VanadielDayOfTheMonth() % 2 == 1 then
            xi.test.world:skipVanaDays(1)
        end
    end)

    it('starts the next match today on a match day', function()
        local info = xi.conflict.getNextBallistaInfo()

        assert(info.zoneId ~= 0, 'an even day should carry a match')
        assert(info.startTime == VanadielUniqueDay() * xi.conflict.vanaTime.MINUTES_PER_DAY,
            string.format('the match should start at midnight today, got %d', info.startTime))
    end)

    it('always describes a match in one of the three Ballista zones', function()
        local info = xi.conflict.getNextBallistaInfo()

        assert(info, 'the calendar returned nothing')

        assert(ballistaZones[info.zoneId], string.format('scheduled in a zone that does not host Ballista: %s', tostring(info.zoneId)))
    end)

    it('charges the fee that matches the level cap', function()
        local info = xi.conflict.getNextBallistaInfo()

        assert(info.zoneId ~= 0, 'setup: an even day should carry a match')

        assert(feeForCap[info.levelCap], string.format('unexpected level cap %s', tostring(info.levelCap)))
        assert(info.signupFee == feeForCap[info.levelCap],
            string.format('cap %d should cost %d, got %s', info.levelCap, feeForCap[info.levelCap], tostring(info.signupFee)))
    end)

    it('pits two different nations against each other', function()
        local info = xi.conflict.getNextBallistaInfo()

        assert(info.zoneId ~= 0, 'setup: an even day should carry a match')

        assert(info.nation1 >= 0 and info.nation1 <= 2, string.format('nation1 out of range: %s', tostring(info.nation1)))
        assert(info.nation2 >= 0 and info.nation2 <= 2, string.format('nation2 out of range: %s', tostring(info.nation2)))
        assert(info.nation1 ~= info.nation2, 'a nation cannot fight itself')
    end)

    -- The client's own calculator produces every pairing with the lower nation first.
    it('always seats the lower-numbered nation as the first team #long', function()
        -- A full Vana'diel year, so every zone is visited in each of the three seasons.
        for _ = 1, 360 do
            local info = xi.conflict.getNextBallistaInfo()

            if info.zoneId ~= 0 then
                assert(info.nation1 < info.nation2,
                    string.format('zone %d seated nation %d ahead of %d', info.zoneId, info.nation1, info.nation2))
            end

            xi.test.world:skipVanaDays(1)
        end
    end)

    it('keeps rotating as the calendar advances', function()
        local seenZones = {}
        local seenCaps  = {}

        -- Two full Vana'diel months, which is long enough to visit every slot in the six day
        -- rotation and every level bracket.
        for _ = 1, 60 do
            local info = xi.conflict.getNextBallistaInfo()

            if info.zoneId ~= 0 then
                seenZones[info.zoneId] = true
                seenCaps[info.levelCap] = true
            end

            xi.test.world:skipVanaDays(1)
        end

        local zoneCount = 0
        for _ in pairs(seenZones) do
            zoneCount = zoneCount + 1
        end

        assert(zoneCount == 3, string.format('all three zones should host a match across two months, saw %d', zoneCount))

        assert(seenCaps[0], 'the uncapped bracket should appear')
        assert(seenCaps[30], 'the level 30 bracket should appear')
    end)
end)
