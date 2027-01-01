describe('Treasures of Aht Urhgan', function()
    ---@type CClientEntityPair
    local player

    --
    -- Positions
    --

    local approachingNajasDeskPos = { x = 34.7, y = -6.6, z = -54.1, rot = 237 }

    --
    -- Helpers
    --

    local gotoPositionAndTriggerArea = function(playerArg, position, triggerAreaId)
        playerArg:setPos(position)
        xi.test.world:tick(xi.tick.TRIGGER_AREAS)
        assert(playerArg:isPlayerInTriggerArea(triggerAreaId))
    end

    --
    -- Setup
    --

    before_each(function()
        player = xi.test.world:spawnPlayer()
        player:setLevel(99)

        -- Mission conflicts
        player:addMission(xi.mission.log_id.ASA, xi.mission.id.asa.BURGEONING_DREAD)
        player:addMission(xi.mission.log_id.ACP, xi.mission.id.acp.A_CRYSTALLINE_PROPHECY_FIN)
        player:addMission(xi.mission.log_id.ROV, xi.mission.id.rov.A_RHAPSODY_FOR_THE_AGES)
        player:addMission(xi.mission.log_id.SOA, xi.mission.id.soa.ABOMINATION)
    end)

    --
    -- Missions
    --

    describe('01 - Land of Sacred Serpents', function()
        it("should trigger the introduction cutscene at Salaheem's Sentinels and give Supplies Package key item", function()
            player:addMission(xi.mission.log_id.TOAU, xi.mission.id.toau.LAND_OF_SACRED_SERPENTS)
            player:addKeyItem(xi.keyItem.BOARDING_PERMIT)

            player:gotoZone(xi.zone.AHT_URHGAN_WHITEGATE)
            assert(not player:isPlayerInTriggerArea(3))

            gotoPositionAndTriggerArea(player, approachingNajasDeskPos, 3)
            player.events:expect({ eventId = 3000, finishOption = 0 })

            player.assert:hasMission(xi.mission.log_id.TOAU, xi.mission.id.toau.IMMORTAL_SENTRIES)
            player.assert:hasKI(xi.keyItem.SUPPLIES_PACKAGE)
        end)
    end)

    describe('37 - Path of Blood', function()
        it('should take back the luminian dagger at the Whitegate cutscene', function()
            player:addMission(xi.mission.log_id.TOAU, xi.mission.id.toau.PATH_OF_BLOOD)
            player:setMissionStatus(xi.mission.log_id.TOAU, 1)
            player:addKeyItem(xi.keyItem.LUMINIAN_DAGGER)

            player:gotoZone(xi.zone.AHT_URHGAN_WHITEGATE)
            player.events:expect({ eventId = 3220 })

            player.assert:hasMission(xi.mission.log_id.TOAU, xi.mission.id.toau.STIRRINGS_OF_WAR)
            player.assert.no:hasKI(xi.keyItem.LUMINIAN_DAGGER)
        end)
    end)

    describe('39 - Allied Rumblings', function()
        it('should take back the Allied Council Summons at the palace cutscene', function()
            player:addMission(xi.mission.log_id.TOAU, xi.mission.id.toau.ALLIED_RUMBLINGS)
            player:addKeyItem(xi.keyItem.ALLIED_COUNCIL_SUMMONS)

            player:gotoZone(xi.zone.RULUDE_GARDENS, { x = 0, y = 3, z = 45 })
            player.events:expect({ eventId = 10097 })

            player.assert:hasMission(xi.mission.log_id.TOAU, xi.mission.id.toau.UNRAVELING_REASON)
            player.assert.no:hasKI(xi.keyItem.ALLIED_COUNCIL_SUMMONS)
        end)
    end)

    describe('42 - Path of Darkness', function()
        it('should start the Nyzul Isle cutscene from the lamp at the staging point', function()
            player:addMission(xi.mission.log_id.TOAU, xi.mission.id.toau.PATH_OF_DARKNESS)
            player:addKeyItem(xi.keyItem.NYZUL_ISLE_ROUTE)

            player:gotoZone(xi.zone.ALZADAAL_UNDERSEA_RUINS)
            local lamp = player.entities:get('blank_lamp')
            assert(lamp:getStatus() == xi.status.NORMAL, string.format('The lamp has status %d', lamp:getStatus()))

            player.entities:gotoAndTrigger(lamp, { eventId = 6, finishOption = 0 })
            assert(player:getMissionStatus(xi.mission.log_id.TOAU) == 1)
        end)
    end)
end)
