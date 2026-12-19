-----------------------------------
-- Anastase's quests, Proto-Waypoints and Geomagnetic Founts
--
-- Event ids are from the client's event files. Finish options were seen in game: 10213 declines
-- with 1 and accepts with 2, the waypoint keepers record with 1 and Anastase's 10225 returns the tier (1 to 3).
-- The waypoint menu sends the destination (West Ronfaure = 9) as both the update and the finish
-- option, as in Mogsafe capture 0uRPBDBQLBQC.
-----------------------------------

describe('Quest: Anastase', function()
    ---@type CClientEntityPair
    local player

    local townVar   = xi.protoWaypoint.recordVar[xi.protoWaypoint.category.TOWN]
    local middleVar = xi.protoWaypoint.recordVar[xi.protoWaypoint.category.MIDDLE]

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
