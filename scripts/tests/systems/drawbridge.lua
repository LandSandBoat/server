-----------------------------------
-- Port Bastok's drawbridge.
-- Anyone on it gets the warning cutscene a minute before it rises, and the cutscene raises it for them.
-----------------------------------
local packetReader = require('scripts.tests.helpers.packet_reader')
local ID = zones[xi.zone.PORT_BASTOK]

describe('Port Bastok drawbridge', function()
    ---@type CClientEntityPair
    local player
    local bridge

    -- Moves the Vana'diel clock to the given minute after 18:00 and runs the time triggers.
    local function atMinute(minute)
        player.packets:clear()
        xi.test.world:setVanaTime(18, minute)
        xi.test.world:tick(xi.tick.TIME)
    end

    local function stepOnBridge()
        player:setPos(60.5, 5.5, -114.35)
        xi.test.world:tick(xi.tick.TRIGGER_AREAS)
        assert(player:isPlayerInTriggerArea(2), 'The player is not on the bridge')
    end

    -- How many event starts the server sent since the packets were last cleared.
    local function eventStarts()
        local count = 0
        for _, packet in ipairs(player.packets:getIncoming()) do
            if packet.type == 0x032 then
                count = count + 1
            end
        end

        return count
    end

    before_each(function()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.PORT_BASTOK })
        bridge = GetNPCByID(ID.npc.DRAWBRIDGE_1)
        assert(bridge, 'No drawbridge')

        -- A whole day makes every trigger due once, so the bridge starts down.
        xi.test.world:skipVanaDays(1)
        atMinute(2)
        assert(bridge:getAnimation() == xi.animation.OPEN_DOOR, 'The bridge is not down')
    end)

    it('warns a player on it a minute before it rises', function()
        stepOnBridge()
        atMinute(3)

        local start = packetReader.lastEventStart(player)
        assert(start.eventId == 70, string.format('Expected event 70, got %d', start.eventId))
        assert(
            start.mode == bit.bor(xi.cutsceneFlag.SEND_POSITION, xi.cutsceneFlag.NO_IDLE_WAIT),
            string.format('Unexpected cutscene flags 0x%X', start.mode)
        )
        assert(bridge:getAnimation() == xi.animation.OPEN_DOOR, 'The bridge rose with the warning')

        player.events:expect({ eventId = 70, finishOption = 0 })
    end)

    it('rises on time without warning the same player twice', function()
        stepOnBridge()
        atMinute(3)
        assert(player:isInEvent(), 'The player was not warned')

        atMinute(4)
        assert(eventStarts() == 0, 'The player was warned again')
        assert(bridge:getAnimation() == xi.animation.CLOSE_DOOR, 'The bridge did not rise')

        player.events:expect({ eventId = 70, finishOption = 0 })
    end)

    it('warns a player who steps on after the warning', function()
        atMinute(3)
        assert(eventStarts() == 0, 'A player off the bridge was warned')

        stepOnBridge()
        atMinute(4)

        local start = packetReader.lastEventStart(player)
        assert(start.eventId == 70, string.format('Expected event 70, got %d', start.eventId))
        assert(bridge:getAnimation() == xi.animation.CLOSE_DOOR, 'The bridge did not rise')

        player.events:expect({ eventId = 70, finishOption = 0 })
    end)
end)
