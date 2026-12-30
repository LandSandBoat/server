-----------------------------------
-- Conflict (Ballista): the notice given on entering a Ballista zone.
--
-- Observed on retail: the only notice is the line telling the player to report to the Herald, and
-- it is given only in the zone hosting the next match, while its sign-ups are open.
-----------------------------------

describe('Conflict (Ballista) zone-in notice', function()
    local ballistaZones =
    {
        xi.zone.JUGNER_FOREST,
        xi.zone.PASHHOW_MARSHLANDS,
        xi.zone.MERIPHATAUD_MOUNTAINS,
    }

    -- Sign-ups open at 12:00 on the odd day before a match and close at the 22:00 line-up.
    local function moveToOddDay(vanaHour)
        xi.test.world:setVanaTime(vanaHour, 0)
        if VanadielDayOfTheMonth() % 2 == 0 then
            xi.test.world:skipVanaDays(1)
        end
    end

    -- The Ballista lines a new arrival in the zone was sent.
    ---@param zoneId integer
    local function zoneInMessages(zoneId)
        local zoneInfo = xi.conflict.getZoneInfo(zoneId)
        assert(zoneInfo, 'setup: the zone should carry Conflict zone data')

        local player = xi.test.world:spawnPlayer({ zone = zoneId, job = xi.job.WAR, level = 75 })

        local first    = zoneInfo.text.BALLISTA_ANNOUNCEMENT
        local messages = {}
        for _, packet in ipairs(player.packets:getIncoming()) do
            if packet.type == 0x02A then
                -- TALKNUMWORK holds the message at 0x1A. The top bit marks a player speaker.
                local messageId = bit.band(packet.data[0x1A] + packet.data[0x1B] * 256, 0x7FFF)
                if messageId >= first and messageId < first + 200 then
                    table.insert(messages, messageId)
                end
            end
        end

        return messages
    end

    it('tells a player in the host zone to report to the Herald while sign-ups are open', function()
        moveToOddDay(15)

        local zoneId   = xi.conflict.getNextBallistaInfo().zoneId
        local messages = zoneInMessages(zoneId)
        local zoneInfo = xi.conflict.getZoneInfo(zoneId)
        assert(zoneInfo, 'setup: the host zone should carry Conflict zone data')

        assert(#messages == 1, string.format('expected only the report line, got %d lines', #messages))
        assert(messages[1] == zoneInfo.text.TAKE_PART, string.format('expected the report line, got %d', messages[1]))
    end)

    it('says nothing before sign-ups open', function()
        moveToOddDay(10)

        local zoneId   = xi.conflict.getNextBallistaInfo().zoneId
        local messages = zoneInMessages(zoneId)

        assert(#messages == 0, string.format('expected no notice, got %d lines', #messages))
    end)

    it('says nothing once the line-up has started', function()
        moveToOddDay(23)

        local zoneId   = xi.conflict.getNextBallistaInfo().zoneId
        local messages = zoneInMessages(zoneId)

        assert(#messages == 0, string.format('expected no notice, got %d lines', #messages))
    end)

    it('says nothing in a Ballista zone not hosting the match', function()
        moveToOddDay(15)

        local hostZoneId = xi.conflict.getNextBallistaInfo().zoneId
        for _, zoneId in ipairs(ballistaZones) do
            if zoneId ~= hostZoneId then
                local messages = zoneInMessages(zoneId)
                assert(#messages == 0, string.format('zone %d gave %d lines', zoneId, #messages))
            end
        end
    end)
end)
