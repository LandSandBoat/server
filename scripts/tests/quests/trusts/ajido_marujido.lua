-----------------------------------
-- Trust: Ajido-Marujido
-- Apururu : !pos -11 -2 13 241
-----------------------------------
local packetReader = require('scripts.tests.helpers.packet_reader')
-----------------------------------

-- Talks to Apururu, declines the trial and returns the params of event 866.
local function trialParams(player)
    player:gotoZone(xi.zone.WINDURST_WOODS)
    player.packets:clear()
    -- The default line alternates with the script, so the first talk plays the default.
    player.entities:gotoAndTrigger('Apururu', { finishOption = 0 })
    player.entities:gotoAndTrigger('Apururu', { eventId = 866, finishOption = 1 })

    return packetReader.lastEventStart(player).params
end

describe('Trust: Ajido-Marujido', function()
    ---@type CClientEntityPair
    local player

    before_each(function()
        player = xi.test.world:spawnPlayer()

        -- Skips the Rhapsodies of Vana'diel and Seekers of Adoulin cutscenes on entering a city.
        player:addMission(xi.mission.log_id.ROV, xi.mission.id.rov.RESONANCE)
        player:addMission(xi.mission.log_id.SOA, xi.mission.id.soa.ABOMINATION)
        player:addKeyItem(xi.keyItem.WINDURST_TRUST_PERMIT)
        player:setNation(xi.nation.BASTOK)
        player:setRank(6)
    end)

    it('shares no memories with a player who has none', function()
        local params = trialParams(player)

        assert(params[3] == 0, string.format('Expected no memories, got %d', params[3]))
        assert(params[7] == 1, string.format('Expected the gate flag 1, got %d', params[7]))
    end)

    it('remembers the Windurst Waters opening and no other', function()
        player:setNation(xi.nation.WINDURST)
        assert(trialParams(player)[3] == 0, 'Expected no memory for a Windurst national with no opening recorded')

        player:setUniqueEvent(xi.uniqueEvent.WINDURST_WOODS_ARRIVAL)
        assert(trialParams(player)[3] == 0, 'Expected no memory after the Windurst Woods opening')

        player:setUniqueEvent(xi.uniqueEvent.WINDURST_WATERS_ARRIVAL)
        local params = trialParams(player)
        assert(params[3] == 2, string.format('Expected memory 2, got %d', params[3]))
    end)

    it('remembers Wonder Wands', function()
        player:completeQuest(xi.questLog.WINDURST, xi.quest.id.windurst.WONDER_WANDS)

        local params = trialParams(player)
        assert(params[3] == 4, string.format('Expected memory 4, got %d', params[3]))
    end)

    it('remembers The Tigress Stirs once it is complete', function()
        player:addQuest(xi.questLog.CRYSTAL_WAR, xi.quest.id.crystalWar.THE_TIGRESS_STIRS)
        assert(trialParams(player)[3] == 0, 'Expected no memory while The Tigress Stirs is accepted')

        player:completeQuest(xi.questLog.CRYSTAL_WAR, xi.quest.id.crystalWar.THE_TIGRESS_STIRS)
        local params = trialParams(player)
        assert(params[3] == 8, string.format('Expected memory 8, got %d', params[3]))
    end)

    it('remembers I Can Hear a Rainbow', function()
        player:completeQuest(xi.questLog.WINDURST, xi.quest.id.windurst.I_CAN_HEAR_A_RAINBOW)

        local params = trialParams(player)
        assert(params[3] == 16, string.format('Expected memory 16, got %d', params[3]))
    end)

    it('remembers Moon Reading', function()
        player:addMission(xi.mission.log_id.WINDURST, xi.mission.id.windurst.MOON_READING)
        player:completeMission(xi.mission.log_id.WINDURST, xi.mission.id.windurst.MOON_READING)

        local params = trialParams(player)
        assert(params[3] == 64, string.format('Expected memory 64, got %d', params[3]))
    end)

    it('leaves out Hero\'s Combat with every other memory and the Superhero title', function()
        player:setUniqueEvent(xi.uniqueEvent.WINDURST_WATERS_ARRIVAL)
        player:completeQuest(xi.questLog.WINDURST, xi.quest.id.windurst.WONDER_WANDS)
        player:completeQuest(xi.questLog.CRYSTAL_WAR, xi.quest.id.crystalWar.THE_TIGRESS_STIRS)
        player:completeQuest(xi.questLog.WINDURST, xi.quest.id.windurst.I_CAN_HEAR_A_RAINBOW)
        player:addMission(xi.mission.log_id.WINDURST, xi.mission.id.windurst.MOON_READING)
        player:completeMission(xi.mission.log_id.WINDURST, xi.mission.id.windurst.MOON_READING)
        player:addTitle(xi.title.SUPERHERO)

        local params = trialParams(player)
        assert(params[3] == 94, string.format('Expected memories 94, got %d', params[3]))
    end)

    it('refuses a player below rank 6', function()
        player:setRank(5)

        local params = trialParams(player)
        assert(params[7] == 0, string.format('Expected the refusal flag 0, got %d', params[7]))
    end)

    it('teaches the trust when the trial succeeds', function()
        player:gotoZone(xi.zone.WINDURST_WOODS)
        -- The default line alternates with the script, so the first talk plays the default.
        player.entities:gotoAndTrigger('Apururu', { finishOption = 0 })
        player.entities:gotoAndTrigger('Apururu', { eventId = 866, finishOption = 2 })

        assert(player:hasSpell(xi.magic.spell.AJIDO_MARUJIDO), 'Expected to learn Trust: Ajido-Marujido')
    end)
end)
