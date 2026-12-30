-----------------------------------
-- Anastase's quests, Proto-Waypoints and Geomagnetic Founts
--
-- Event ids are from the client's event files. Finish options were seen in game: 10213 declines
-- with 1 and accepts with 2, the waypoint keepers record with 1 and Anastase's 10225 returns the tier (1 to 3).
-- The waypoint menu sends the destination (West Ronfaure = 9) as both the update and the finish
-- option, as in Mogsafe capture 0uRPBDBQLBQC.
-----------------------------------
local packetReader = require('scripts.tests.helpers.packet_reader')
-----------------------------------

describe('Quest: Anastase', function()
    ---@type CClientEntityPair
    local player

    local townVar    = xi.protoWaypoint.recordVar[xi.protoWaypoint.category.TOWN]
    local middleVar  = xi.protoWaypoint.recordVar[xi.protoWaypoint.category.MIDDLE]
    local furtherVar = xi.protoWaypoint.recordVar[xi.protoWaypoint.category.FURTHER]

    -- Talks to Anastase, answers his event's update and returns the parameters the server sent.
    local function updateParams(eventId)
        player.entities:gotoAndTrigger('Anastase')
        player.packets:clear()
        player.events:update(eventId, 0)

        local params
        for _, packet in pairs(player.packets:getIncoming()) do
            if packet.type == 0x05C then
                params = packetReader.readParams(packet.data, 0x04)
            end
        end

        player.events:finish(eventId, 0)

        return assert(params, string.format('event %d should be answered with an update', eventId))
    end

    before_each(function()
        player = xi.test.world:spawnPlayer()
    end)

    it('Researchers from the West: records the four towns and completes', function()
        player:gotoZone(xi.zone.RULUDE_GARDENS)
        player.entities:gotoAndTrigger('Anastase', { eventId = 10213, finishOption = 1 })
        player.assert.no:hasQuest(xi.questLog.JEUNO, xi.quest.id.jeuno.RESEARCHERS_FROM_THE_WEST)

        player.entities:gotoAndTrigger('Anastase', { eventId = 10213, finishOption = 2 })
        player.assert
            :hasQuest(xi.questLog.JEUNO, xi.quest.id.jeuno.RESEARCHERS_FROM_THE_WEST)
            :hasKI(xi.keyItem.PROTOTYPE_ATTUNER)

        -- The menu already opens while the quest is in progress.
        player.entities:gotoAndTrigger('Proto-Waypoint', { eventId = 10209 })

        local keepers =
        {
            { zone = xi.zone.SELBINA, npc = 'Jillia',        event = 10015 },
            { zone = xi.zone.MHAURA,  npc = 'Zurko-Bazurko', event = 348   },
            { zone = xi.zone.RABAO,   npc = 'Quwi_Orihbhe',  event = 144   },
            { zone = xi.zone.NORG,    npc = 'Wistful_Bison', event = 269   },
        }

        for _, keeper in ipairs(keepers) do
            player:gotoZone(keeper.zone)
            player.entities:gotoAndTrigger(keeper.npc, { eventId = keeper.event, finishOption = 1 })
        end

        assert(player:getCharVar(townVar) == 15, 'all four towns should be recorded')

        player:gotoZone(xi.zone.RULUDE_GARDENS)
        player.entities:gotoAndTrigger('Anastase', { eventId = 10215 })
        player.assert
            :hasCompletedQuest(xi.questLog.JEUNO, xi.quest.id.jeuno.RESEARCHERS_FROM_THE_WEST)
            :hasItem(xi.item.TRAIL_COOKIE)
    end)

    it('Middle Lands Investigation: offered only after zoning out of Ru\'Lude Gardens', function()
        player:addQuest(xi.questLog.JEUNO, xi.quest.id.jeuno.RESEARCHERS_FROM_THE_WEST)
        player:setCharVar(townVar, 15)
        player:gotoZone(xi.zone.RULUDE_GARDENS)
        player.entities:gotoAndTrigger('Anastase', { eventId = 10215 })

        -- Retail repeats 10216 on every talk until the player zones.
        player.entities:gotoAndTrigger('Anastase', { eventId = 10216 })
        player.entities:gotoAndTrigger('Anastase', { eventId = 10216 })

        player:gotoZone(xi.zone.UPPER_JEUNO)
        player:gotoZone(xi.zone.RULUDE_GARDENS)
        player.entities:gotoAndTrigger('Anastase', { eventId = 10217, finishOption = 1 })
        player.assert:hasQuest(xi.questLog.JEUNO, xi.quest.id.jeuno.MIDDLE_LANDS_INVESTIGATION)
    end)

    it('records a Geomagnetic Fount only with the Prototype Attuner', function()
        player:gotoZone(xi.zone.WEST_RONFAURE)
        player.entities:gotoAndTrigger('Geomagnetic_Fount')
        assert(player:getCharVar(middleVar) == 0, 'the fount should not record without the attuner')

        player:addKeyItem(xi.keyItem.PROTOTYPE_ATTUNER)
        player.entities:gotoAndTrigger('Geomagnetic_Fount')
        assert(utils.mask.getBit(player:getCharVar(middleVar), 0), 'West Ronfaure should be recorded')
    end)

    it('gives a fount\'s experience once, without its quest', function()
        player:addKeyItem(xi.keyItem.PROTOTYPE_ATTUNER)
        player:setLevel(50)
        player:gotoZone(xi.zone.THE_BOYAHDA_TREE)

        -- Experience announced by the server for one touch of the fount.
        local function touchFount()
            player.packets:clear()
            player.entities:gotoAndTrigger('Geomagnetic_Fount')

            local gained = 0
            for _, packet in pairs(player.packets:getIncoming()) do
                if
                    packet.type == 0x02D and
                    packetReader.readU16(packet.data, 0x18) == xi.msg.basic.EXPERIENCE_POINTS_GAINED
                then
                    gained = gained + packetReader.readU32(packet.data, 0x10)
                end
            end

            return gained
        end

        assert(touchFount() == 900 * xi.settings.main.EXP_RATE, 'the Boyahda Tree should give 900 experience')
        assert(touchFount() == 0, 'a recorded fount should give nothing more')
    end)

    it('sends the records that mark the riddle menus', function()
        player:addQuest(xi.questLog.JEUNO, xi.quest.id.jeuno.RESEARCHERS_FROM_THE_WEST)
        player:setCharVar(townVar, 14)
        player:setCharVar(middleVar, 328)
        player:setCharVar(furtherVar, 70)
        player:gotoZone(xi.zone.RULUDE_GARDENS)
        assert(updateParams(10214)[1] == 14, '10214 reads the towns from parameter 1')

        player:completeQuest(xi.questLog.JEUNO, xi.quest.id.jeuno.RESEARCHERS_FROM_THE_WEST)
        assert(updateParams(10217)[2] == 328, '10217 reads the founts from parameter 2')
        player:addQuest(xi.questLog.JEUNO, xi.quest.id.jeuno.MIDDLE_LANDS_INVESTIGATION)
        assert(updateParams(10217)[2] == 328, '10217 should send the founts while the quest is active')

        player:completeQuest(xi.questLog.JEUNO, xi.quest.id.jeuno.MIDDLE_LANDS_INVESTIGATION)
        assert(updateParams(10221)[3] == 70, '10221 reads the founts from parameter 3')
        player:addQuest(xi.questLog.JEUNO, xi.quest.id.jeuno.FURTHER_FOUNTS)
        assert(updateParams(10221)[3] == 70, '10221 should send the founts while the quest is active')
    end)

    it('completes the fount quests without an offer when every fount is recorded', function()
        player:addQuest(xi.questLog.JEUNO, xi.quest.id.jeuno.RESEARCHERS_FROM_THE_WEST)
        player:completeQuest(xi.questLog.JEUNO, xi.quest.id.jeuno.RESEARCHERS_FROM_THE_WEST)
        player:setCharVar(middleVar, 2047)
        player:setCharVar(furtherVar, 1023)

        player:gotoZone(xi.zone.RULUDE_GARDENS)
        player.entities:gotoAndTrigger('Anastase', { eventId = 10218 })
        player.assert:hasCompletedQuest(xi.questLog.JEUNO, xi.quest.id.jeuno.MIDDLE_LANDS_INVESTIGATION)
        player.entities:gotoAndTrigger('Anastase', { eventId = 10220 })

        player:gotoZone(xi.zone.UPPER_JEUNO)
        player:gotoZone(xi.zone.RULUDE_GARDENS)
        player.entities:gotoAndTrigger('Anastase', { eventId = 10222 })
        player.assert:hasCompletedQuest(xi.questLog.JEUNO, xi.quest.id.jeuno.FURTHER_FOUNTS)
        assert(player:getItemCount(xi.item.TRAIL_COOKIE) == 18, 'both rewards should be given')
    end)

    it('completes the accepted fount quests', function()
        player:addQuest(xi.questLog.JEUNO, xi.quest.id.jeuno.RESEARCHERS_FROM_THE_WEST)
        player:completeQuest(xi.questLog.JEUNO, xi.quest.id.jeuno.RESEARCHERS_FROM_THE_WEST)
        player:addQuest(xi.questLog.JEUNO, xi.quest.id.jeuno.MIDDLE_LANDS_INVESTIGATION)
        player:setCharVar(middleVar, 2047)

        player:gotoZone(xi.zone.RULUDE_GARDENS)
        player.entities:gotoAndTrigger('Anastase', { eventId = 10219 })
        player.assert:hasCompletedQuest(xi.questLog.JEUNO, xi.quest.id.jeuno.MIDDLE_LANDS_INVESTIGATION)

        player:gotoZone(xi.zone.UPPER_JEUNO)
        player:gotoZone(xi.zone.RULUDE_GARDENS)
        player.entities:gotoAndTrigger('Anastase', { eventId = 10221, finishOption = 1 })
        player.assert:hasQuest(xi.questLog.JEUNO, xi.quest.id.jeuno.FURTHER_FOUNTS)
        player:setCharVar(furtherVar, 1023)
        player.entities:gotoAndTrigger('Anastase', { eventId = 10223 })
        player.assert:hasCompletedQuest(xi.questLog.JEUNO, xi.quest.id.jeuno.FURTHER_FOUNTS)
    end)

    describe('Proto-Waypoint', function()
        before_each(function()
            player:addQuest(xi.questLog.JEUNO, xi.quest.id.jeuno.RESEARCHERS_FROM_THE_WEST)
            player:completeQuest(xi.questLog.JEUNO, xi.quest.id.jeuno.RESEARCHERS_FROM_THE_WEST)
            player:addCurrency('kinetic_unit', 1000)
            player:gotoZone(xi.zone.SELBINA)
        end)

        it('warps to a recorded fount and charges its cost', function()
            player:setCharVar(middleVar, 1)
            player.entities:gotoAndTrigger('Proto-Waypoint', { eventId = 10012, updates = { 9 }, finishOption = 9 })
            player.assert:inZone(xi.zone.WEST_RONFAURE)
            assert(player:getCurrency('kinetic_unit') == 900, 'West Ronfaure should cost 100 kinetic units')
        end)

        it('does not warp to a fount that is not recorded', function()
            player.entities:gotoAndTrigger('Proto-Waypoint', { eventId = 10012, updates = { 9 }, finishOption = 9 })
            player.assert:inZone(xi.zone.SELBINA)
            assert(player:getCurrency('kinetic_unit') == 1000, 'nothing should be charged')
        end)
    end)
end)
