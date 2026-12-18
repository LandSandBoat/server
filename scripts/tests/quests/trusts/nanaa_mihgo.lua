-----------------------------------
-- Trust: Nanaa Mihgo
-- Nanaa Mihgo : !pos 62 -4 240 241
-----------------------------------
local packetReader = require('scripts.tests.helpers.packet_reader')
-----------------------------------

-- Two hidden copies of her share the name and only appear in cutscenes.
local function visibleNanaa(player)
    for _, nanaa in ipairs(player:getZone():queryEntitiesByName('Nanaa_Mihgo')) do
        if nanaa:getStatus() == xi.status.NORMAL then
            return nanaa
        end
    end

    error('No visible Nanaa Mihgo in Windurst Woods')
end

-- Talks to Nanaa Mihgo, declines the trust and returns the params of event 865.
local function trustParams(player)
    player:gotoZone(xi.zone.WINDURST_WOODS)
    player.packets:clear()
    -- The default line alternates with the script, so the first talk plays the default.
    player.entities:gotoAndTrigger(visibleNanaa(player), { finishOption = 0 })
    player.entities:gotoAndTrigger(visibleNanaa(player), { eventId = 865, finishOption = 1 })

    return packetReader.lastEventStart(player).params
end

describe('Trust: Nanaa Mihgo', function()
    ---@type CClientEntityPair
    local player

    before_each(function()
        player = xi.test.world:spawnPlayer()

        -- Skips the Rhapsodies of Vana'diel and Seekers of Adoulin cutscenes on entering a city.
        player:addMission(xi.mission.log_id.ROV, xi.mission.id.rov.RESONANCE)
        player:addMission(xi.mission.log_id.SOA, xi.mission.id.soa.ABOMINATION)
        player:addKeyItem(xi.keyItem.WINDURST_TRUST_PERMIT)
        player:setRank(3)
        player:completeQuest(xi.questLog.WINDURST, xi.quest.id.windurst.MIHGOS_AMIGO)
    end)

    it('shares no memories with a player who has none', function()
        local params = trustParams(player)

        assert(params[3] == 0, string.format('Expected no memories, got %d', params[3]))
        assert(params[7] == 3, string.format('Expected the trust flag 3, got %d', params[7]))
    end)

    it('remembers only the Windurst Woods opening', function()
        player:setUniqueEvent(xi.uniqueEvent.WINDURST_WATERS_ARRIVAL)
        assert(trustParams(player)[3] == 0, 'Expected no memory after the Windurst Waters opening')

        player:setUniqueEvent(xi.uniqueEvent.WINDURST_WOODS_ARRIVAL)
        local params = trustParams(player)
        assert(params[3] == 2, string.format('Expected memory 2, got %d', params[3]))
    end)

    it('remembers Rock Racketeer', function()
        player:completeQuest(xi.questLog.WINDURST, xi.quest.id.windurst.ROCK_RACKETEER)

        local params = trustParams(player)
        assert(params[3] == 4, string.format('Expected memory 4, got %d', params[3]))
    end)

    it('remembers Hitting the Marquisate', function()
        player:completeQuest(xi.questLog.WINDURST, xi.quest.id.windurst.HITTING_THE_MARQUISATE)

        local params = trustParams(player)
        assert(params[3] == 8, string.format('Expected memory 8, got %d', params[3]))
    end)

    it('remembers Crying Over Onions', function()
        player:completeQuest(xi.questLog.WINDURST, xi.quest.id.windurst.CRYING_OVER_ONIONS)

        local params = trustParams(player)
        assert(params[3] == 16, string.format('Expected memory 16, got %d', params[3]))
    end)

    it('remembers her statues once both are on show', function()
        local statues =
        {
            xi.item.NANAA_MIHGO_STATUE,
            xi.item.NANAA_MIHGO_STATUE_II,
        }

        for _, statue in ipairs(statues) do
            player:addItem(statue)
        end

        assert(trustParams(player)[3] == 0, 'Expected no memory while the statues are only held')

        player:gotoMogHouse(xi.zone.WINDURST_WOODS)
        if player:isInEvent() then
            player.events:finish()
        end

        for index, statue in ipairs(statues) do
            player.actions:moveItem(xi.inv.INVENTORY, player:findItem(statue, xi.inv.INVENTORY):getSlotID(), xi.inv.MOG_SAFE, 1)
            player.actions:placeFurniture(xi.inv.MOG_SAFE, player:findItem(statue, xi.inv.MOG_SAFE):getSlotID(), 0, index * 8)
        end

        player.actions:finishFurnishing()

        local params = trustParams(player)
        assert(params[3] == 32, string.format('Expected memory 32, got %d', params[3]))
    end)

    it('remembers the cat burglar fight', function()
        player:addMission(xi.mission.log_id.AMK, xi.mission.id.amk.ROAR_A_CAT_BURGLAR_BARES_HER_FANGS)
        player:completeMission(xi.mission.log_id.AMK, xi.mission.id.amk.ROAR_A_CAT_BURGLAR_BARES_HER_FANGS)

        local params = trustParams(player)
        assert(params[3] == 64, string.format('Expected memory 64, got %d', params[3]))
    end)

    it('refuses a player below rank 3', function()
        player:setRank(1)

        local params = trustParams(player)
        assert(params[7] == 0, string.format('Expected the trust flag 0, got %d', params[7]))
    end)

    it('refuses a player who has not finished Mihgo\'s Amigo', function()
        -- Accepted, so her offer of the quest doesn't take the talk.
        player:delQuest(xi.questLog.WINDURST, xi.quest.id.windurst.MIHGOS_AMIGO)
        player:addQuest(xi.questLog.WINDURST, xi.quest.id.windurst.MIHGOS_AMIGO)

        local params = trustParams(player)
        assert(params[7] == 1, string.format('Expected the trust flag 1, got %d', params[7]))
    end)

    it('refuses a player who fails both requirements', function()
        player:setRank(1)
        player:delQuest(xi.questLog.WINDURST, xi.quest.id.windurst.MIHGOS_AMIGO)
        player:addQuest(xi.questLog.WINDURST, xi.quest.id.windurst.MIHGOS_AMIGO)

        local params = trustParams(player)
        assert(params[7] == 2, string.format('Expected the trust flag 2, got %d', params[7]))
    end)

    it('teaches the trust when she agrees', function()
        player:gotoZone(xi.zone.WINDURST_WOODS)
        -- The default line alternates with the script, so the first talk plays the default.
        player.entities:gotoAndTrigger(visibleNanaa(player), { finishOption = 0 })
        player.entities:gotoAndTrigger(visibleNanaa(player), { eventId = 865, finishOption = 2 })

        assert(player:hasSpell(xi.magic.spell.NANAA_MIHGO), 'Expected to learn Trust: Nanaa Mihgo')
    end)
end)
