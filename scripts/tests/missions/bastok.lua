describe('Bastok Missions', function()
    ---@type CClientEntityPair
    local player

    before_each(function()
        player = xi.test.world:spawnPlayer()

        player:setNation(xi.nation.BASTOK)

        -- SOA first cutscene conflicts
        player:addMission(xi.mission.log_id.SOA, xi.mission.id.soa.RUMORS_FROM_THE_WEST)
        local missionStatus = player:getMissionStatus(xi.mission.log_id.SOA)
        missionStatus = utils.mask.setBit(missionStatus, 0, true)
        missionStatus = utils.mask.setBit(missionStatus, 1, true)
        player:setMissionStatus(xi.mission.log_id.SOA, missionStatus)
        player:completeMission(xi.mission.log_id.SOA, xi.mission.id.soa.RUMORS_FROM_THE_WEST)
    end)

    describe('The Zeruhn Report', function()
        it('should complete the mission', function()
            player:setRank(1)

            -- Pick up mission from gate guard.
            player:gotoZone(xi.zone.BASTOK_MARKETS)
            player.entities:gotoAndTrigger('Cleades', { eventId = 1000, finishOption = 0 })
            player.assert:hasMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.THE_ZERUHN_REPORT)
            -- Go to Zeruhn Mines and speak to Makarim to get Report Keyitem.
            player:gotoZone(xi.zone.ZERUHN_MINES)
            player.entities:gotoAndTrigger('Rasmus', { eventId = 120 }) -- Optional event.
            player.entities:gotoAndTrigger('Makarim', { eventId = 121 })
            player.assert:hasKI(xi.keyItem.ZERUHN_REPORT)

            -- Hand over the report to Naji in Metalworks.
            player:gotoZone(xi.zone.METALWORKS)
            player.entities:gotoAndTrigger('Naji', { eventId = 710 })
            player.assert.no:hasKI(xi.keyItem.ZERUHN_REPORT)
            player.assert
                :hasMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.NONE)
                :hasCompletedMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.THE_ZERUHN_REPORT)
        end)
    end)

    describe('A Geological Survey', function()
        it('should complete the mission', function()
            player:setRank(1)
            player:addMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.THE_ZERUHN_REPORT)
            player:completeMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.THE_ZERUHN_REPORT)

            -- Pick up mission from gate guard
            player:gotoZone(xi.zone.BASTOK_MARKETS)
            player.entities:gotoAndTrigger('Cleades', { eventId = 1001, finishOption = 1 })
            player.assert:hasMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.GEOLOGICAL_SURVEY)

            -- Talk to Cid in Metalworks to get Keyitem Blue Acidity Tester.
            player:gotoZone(xi.zone.METALWORKS)
            player.entities:gotoAndTrigger('Cid', { eventId = 503 })
            player.assert:hasKI(xi.keyItem.BLUE_ACIDITY_TESTER)

            -- Use the tester at one of the geysers in Dangruf Wadi.
            player:gotoZone(xi.zone.DANGRUF_WADI, { x = -133, y = 3, z = 133 })
            player.events:expect({ eventId = 10 })
            player.assert
                .no:hasKI(xi.keyItem.BLUE_ACIDITY_TESTER)
                :hasKI(xi.keyItem.RED_ACIDITY_TESTER)

            -- Head back to Cid and give the test results.
            player:gotoZone(xi.zone.METALWORKS)
            player.entities:gotoAndTrigger('Cid', { eventId = 504 })
            player.assert.no:hasKI(xi.keyItem.BLUE_ACIDITY_TESTER)
            player.assert
                :hasMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.NONE)
                :hasCompletedMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.GEOLOGICAL_SURVEY)
        end)
    end)

    describe('Fetichism', function()
        it('should complete the mission', function()
            player:setRank(1)
            player:addMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.THE_ZERUHN_REPORT)
            player:completeMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.THE_ZERUHN_REPORT)
            player:addMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.GEOLOGICAL_SURVEY)
            player:completeMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.GEOLOGICAL_SURVEY)

            -- Pick up mission from gate guard
            player:gotoZone(xi.zone.BASTOK_MARKETS)
            player.entities:gotoAndTrigger('Cleades', { eventId = 1001, finishOption = 2 })
            player.assert:hasMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.FETICHISM)

            -- Get the items requested.
            player:addItem(xi.item.QUADAV_FETICH_HEAD)
            player:addItem(xi.item.QUADAV_FETICH_TORSO)
            player:addItem(xi.item.QUADAV_FETICH_ARMS)
            player:addItem(xi.item.QUADAV_FETICH_LEGS)

            -- Trade items to complete mission.
            player.actions:tradeNpc('Cleades',
                {
                    xi.item.QUADAV_FETICH_HEAD,
                    xi.item.QUADAV_FETICH_TORSO,
                    xi.item.QUADAV_FETICH_ARMS,
                    xi.item.QUADAV_FETICH_LEGS,
                },
                { eventId = 1008 })
            player.assert:hasMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.NONE)
            player.assert:hasCompletedMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.FETICHISM)
            player.assert:hasNationRank(2)
        end)
    end)

    describe('The Crystal Line', function()
        it('should complete the mission', function()
            player:setRank(2)
            player:setRankPoints(10000)
            player:addMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.THE_ZERUHN_REPORT)
            player:completeMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.THE_ZERUHN_REPORT)
            player:addMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.GEOLOGICAL_SURVEY)
            player:completeMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.GEOLOGICAL_SURVEY)
            player:addMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.FETICHISM)
            player:completeMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.FETICHISM)

            -- Pick up mission from gate guard
            player:gotoZone(xi.zone.BASTOK_MARKETS)
            player.entities:gotoAndTrigger('Cleades', { eventId = 1001, finishOption = 3 })
            player.assert:hasMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.THE_CRYSTAL_LINE)

            -- Goto Cid in metalworks and gives a crystal
            player:gotoZone(xi.zone.METALWORKS)
            player.entities:gotoAndTrigger('Cid', { eventId = 505, finishOption = 0 })

            -- Goto a teleport crag and trade a crystal to get a faded crystal
            player:gotoZone(xi.zone.LA_THEINE_PLATEAU)
            player:addItem(xi.item.FIRE_CRYSTAL)
            player.actions:tradeNpc('Telepoint', { xi.item.FIRE_CRYSTAL })
            player.assert:hasItem(xi.item.FADED_CRYSTAL)

            -- Got a Faded Crystal from a crag now trade it to Cid to get Keyitem C L Reports
            player:gotoZone(xi.zone.METALWORKS)
            player.entities:gotoAndTrigger('Cid', { eventId = 502 }) -- optional dialog
            player.actions:tradeNpc('Cid', { xi.item.FADED_CRYSTAL }, { eventId = 506 })
            player.assert:hasKI(xi.keyItem.C_L_REPORT)

            -- Hand in Report
            player.entities:gotoAndTrigger('Naji', { eventId = 711 }) -- optional dialog
            player.entities:gotoAndTrigger('Ayame', { eventId = 712 })
            player.assert.no:hasKI(xi.keyItem.C_L_REPORT)
            player.assert:hasMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.NONE)
            player.assert:hasCompletedMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.THE_CRYSTAL_LINE)
        end)
    end)

    describe('Wading Beasts', function()
        it('should complete the mission', function()
            player:setRank(2)
            player:setRankPoints(10000)
            player:addMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.THE_ZERUHN_REPORT)
            player:completeMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.THE_ZERUHN_REPORT)
            player:addMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.GEOLOGICAL_SURVEY)
            player:completeMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.GEOLOGICAL_SURVEY)
            player:addMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.FETICHISM)
            player:completeMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.FETICHISM)

            -- Pick up mission from gate guard
            player:gotoZone(xi.zone.METALWORKS)
            player.entities:gotoAndTrigger('Malduc', { eventId = 1001, finishOption = 4 })
            player.assert:hasMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.WADING_BEASTS)

            -- Trade a Lizard Egg to Alois
            player:addItem(xi.item.LIZARD_EGG)
            player.actions:tradeNpc('Alois', { xi.item.LIZARD_EGG }, { eventId = 372 })
            player.assert:hasMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.NONE)
            player.assert:hasCompletedMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.WADING_BEASTS)
        end)
    end)

    describe('Magicite', function()
        before_each(function()
            player:setRank(4)
            player:setRankPoints(4000)
        end)

        it('should not start the mission from the embassy attendant', function()
            player:gotoZone(xi.zone.RULUDE_GARDENS)
            player.entities:gotoAndTrigger('Goggehn', { eventId = 0 })

            player.assert:hasMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.NONE)
            player.assert.no:hasKI(xi.keyItem.ARCHDUCAL_AUDIENCE_PERMIT)
        end)

        it('should not start the mission when the door event is cancelled', function()
            player:gotoZone(xi.zone.RULUDE_GARDENS)
            player.entities:gotoAndTrigger('_6r2', { eventId = 129, finishOption = utils.EVENT_CANCELLED_OPTION })

            player.assert:hasMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.NONE)
            player.assert.no:hasKI(xi.keyItem.ARCHDUCAL_AUDIENCE_PERMIT)
        end)

        it('should start the mission at the embassy door', function()
            player:gotoZone(xi.zone.RULUDE_GARDENS)
            player.entities:gotoAndTrigger('_6r2', { eventId = 129, finishOption = 1 })

            player.assert:hasMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.MAGICITE)
            player.assert:hasKI(xi.keyItem.ARCHDUCAL_AUDIENCE_PERMIT)
        end)

        it('should give Paya-Sabya a follow up line once the garden scene has played', function()
            player:gotoZone(xi.zone.RULUDE_GARDENS)
            player.entities:gotoAndTrigger('_6r2', { eventId = 129, finishOption = 1 })
            player.entities:gotoAndTrigger('_6r9', { eventId = 128 })

            player:gotoZone(xi.zone.LOWER_JEUNO)
            player.entities:gotoAndTrigger('Aldo', { eventId = 152 })

            player:gotoZone(xi.zone.UPPER_JEUNO)
            player.entities:gotoAndTrigger('Paya-Sabya', { eventId = 80 })
            player.entities:gotoAndTrigger('Paya-Sabya', { eventId = 23 })
        end)

        it('should complete the mission', function()
            player:gotoZone(xi.zone.RULUDE_GARDENS)
            player.entities:gotoAndTrigger('_6r2', { eventId = 129, finishOption = 1 })
            player.entities:gotoAndTrigger('_6r9', { eventId = 128 })
            player.assert:hasKI(xi.keyItem.LETTER_TO_ALDO)

            -- Aldo trades the letter for the silver bell.
            player:gotoZone(xi.zone.LOWER_JEUNO)
            player.entities:gotoAndTrigger('Aldo', { eventId = 152 })
            player.assert:hasKI(xi.keyItem.SILVER_BELL)
            player.assert.no:hasKI(xi.keyItem.LETTER_TO_ALDO)

            player:gotoZone(xi.zone.MONASTIC_CAVERN)
            player.entities:gotoAndTrigger('Magicite', { eventId = 0 })
            player.assert:hasKI(xi.keyItem.MAGICITE_OPTISTONE)

            player:gotoZone(xi.zone.ALTAR_ROOM)
            player.entities:gotoAndTrigger('Magicite', { eventId = 44 })
            player.assert:hasKI(xi.keyItem.MAGICITE_ORASTONE)

            -- The last stone appends the Lion and Shadow of Darkness scene to the same event.
            player:gotoZone(xi.zone.QULUN_DOME)
            player.entities:gotoAndTrigger('Magicite', { eventId = 0 })
            player.assert:hasKI(xi.keyItem.MAGICITE_AURASTONE)

            -- The archduke takes all three stones and issues the airship pass.
            player:gotoZone(xi.zone.RULUDE_GARDENS)
            player.entities:gotoAndTrigger('_6r9', { eventId = 60 })
            player.assert:hasKI(xi.keyItem.AIRSHIP_PASS)
            player.assert.no:hasKI(xi.keyItem.MAGICITE_OPTISTONE)
            player.assert.no:hasKI(xi.keyItem.MAGICITE_ORASTONE)
            player.assert.no:hasKI(xi.keyItem.MAGICITE_AURASTONE)

            player.entities:gotoAndTrigger('Goggehn', { eventId = 35 })
            player.assert
                :hasMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.NONE)
                :hasCompletedMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.MAGICITE)
                :hasKI(xi.keyItem.MESSAGE_TO_JEUNO_BASTOK)
        end)
    end)

    describe('The Salt of the Earth', function()
        it('should take back the miraclesalt when reporting to Alois', function()
            player:setRank(9)
            player:addMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.THE_SALT_OF_THE_EARTH)
            player:setMissionStatus(xi.mission.log_id.BASTOK, 4)
            player:addKeyItem(xi.keyItem.MIRACLESALT)

            player:gotoZone(xi.zone.METALWORKS)
            player.entities:gotoAndTrigger('Alois', { eventId = 776 })

            player.assert:hasCompletedMission(xi.mission.log_id.BASTOK, xi.mission.id.bastok.THE_SALT_OF_THE_EARTH)
            player.assert.no:hasKI(xi.keyItem.MIRACLESALT)
        end)
    end)
end)
