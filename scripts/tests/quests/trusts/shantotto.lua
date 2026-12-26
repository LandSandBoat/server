-----------------------------------
-- Trust: Shantotto
-- Shantotto : !pos 122 -2 112 239
-----------------------------------
local packetReader = require('scripts.tests.helpers.packet_reader')
-----------------------------------

local requiredTrusts =
{
    xi.magic.spell.KUPIPI,
    xi.magic.spell.NANAA_MIHGO,
    xi.magic.spell.AJIDO_MARUJIDO,
    xi.magic.spell.EXCENMILLE,
    xi.magic.spell.CURILLA,
    xi.magic.spell.TRION,
    xi.magic.spell.AYAME,
    xi.magic.spell.NAJI,
    xi.magic.spell.VOLKER,
}

-- Talks to Shantotto, declines the ritual and returns the params of event 529.
local function ritualParams(player)
    player:gotoZone(xi.zone.WINDURST_WALLS)
    player.packets:clear()
    player.entities:gotoAndTrigger('Shantotto', { eventId = 529, finishOption = 1 })

    return packetReader.lastEventStart(player).params
end

describe('Trust: Shantotto', function()
    ---@type CClientEntityPair
    local player

    before_each(function()
        player = xi.test.world:spawnPlayer()

        -- Skips the Rhapsodies of Vana'diel cutscene on entering a city.
        player:addMission(xi.mission.log_id.ROV, xi.mission.id.rov.RESONANCE)
        player:addKeyItem(xi.keyItem.WINDURST_TRUST_PERMIT)
        player:completeQuest(xi.questLog.WINDURST, xi.quest.id.windurst.CURSES_FOILED_A_GOLEM)

        for _, trustSpell in ipairs(requiredTrusts) do
            player:addSpell(trustSpell, { silentLog = true })
        end
    end)

    it('shares no memories with a player who has none', function()
        local params = ritualParams(player)

        assert(params[3] == 0, string.format('Expected no memories, got %d', params[3]))
        assert(params[7] == 1, string.format('Expected the ritual flag 1, got %d', params[7]))
    end)

    it('remembers Moon Reading', function()
        player:addMission(xi.mission.log_id.WINDURST, xi.mission.id.windurst.MOON_READING)
        player:completeMission(xi.mission.log_id.WINDURST, xi.mission.id.windurst.MOON_READING)

        local params = ritualParams(player)
        assert(params[3] == 2, string.format('Expected memory 2, got %d', params[3]))
    end)

    it('remembers The Road Forks once it is over', function()
        player:addMission(xi.mission.log_id.COP, xi.mission.id.cop.THE_ROAD_FORKS)
        assert(ritualParams(player)[3] == 0, 'Expected no memory while The Road Forks is current')

        player:addMission(xi.mission.log_id.COP, xi.mission.id.cop.TENDING_AGED_WOUNDS)
        local params = ritualParams(player)
        assert(params[3] == 4, string.format('Expected memory 4, got %d', params[3]))
    end)

    it('remembers the Ragnarok incident', function()
        player:addMission(xi.mission.log_id.TOAU, xi.mission.id.toau.THE_EMPRESS_CROWNED)
        player:completeMission(xi.mission.log_id.TOAU, xi.mission.id.toau.THE_EMPRESS_CROWNED)

        local params = ritualParams(player)
        assert(params[3] == 8, string.format('Expected memory 8, got %d', params[3]))
    end)

    it('remembers The Root of the Problem', function()
        player:completeQuest(xi.questLog.WINDURST, xi.quest.id.windurst.THE_ROOT_OF_THE_PROBLEM)

        local params = ritualParams(player)
        assert(params[7] == 1, string.format('Expected the ritual flag 1, got %d', params[7]))
        assert(params[3] == 64, string.format('Expected memory 64, got %d', params[3]))
    end)

    it('mentions the impostors after A Shantotto Ascension', function()
        player:addMission(xi.mission.log_id.ASA, xi.mission.id.asa.AN_UNEASY_PEACE)
        player:completeMission(xi.mission.log_id.ASA, xi.mission.id.asa.AN_UNEASY_PEACE)

        local params = ritualParams(player)
        assert(params[7] == 2, string.format('Expected the ritual flag 2, got %d', params[7]))
    end)

    it('refuses a player who has not finished Curses Foiled a Golem', function()
        player:delQuest(xi.questLog.WINDURST, xi.quest.id.windurst.CURSES_FOILED_A_GOLEM)

        local params = ritualParams(player)
        assert(params[7] == 0, string.format('Expected the refusal flag 0, got %d', params[7]))
    end)

    it('teaches the trust when the ritual succeeds', function()
        player:gotoZone(xi.zone.WINDURST_WALLS)
        player.entities:gotoAndTrigger('Shantotto', { eventId = 529, finishOption = 2 })

        assert(player:hasSpell(xi.magic.spell.SHANTOTTO), 'Expected to learn Trust: Shantotto')
    end)
end)
