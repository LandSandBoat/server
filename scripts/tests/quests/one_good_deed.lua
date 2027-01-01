describe('Quest: One Good Deed?', function()
    ---@type CClientEntityPair
    local player

    before_each(function()
        player = xi.test.world:spawnPlayer()

        -- Keep the expansion intro cutscenes from playing on zone-in.
        player:addMission(xi.mission.log_id.ASA, xi.mission.id.asa.BURGEONING_DREAD)
        player:addMission(xi.mission.log_id.ACP, xi.mission.id.acp.A_CRYSTALLINE_PROPHECY_FIN)
        player:addMission(xi.mission.log_id.ROV, xi.mission.id.rov.A_RHAPSODY_FOR_THE_AGES)
        player:addMission(xi.mission.log_id.SOA, xi.mission.id.soa.ABOMINATION)
    end)

    it('should take back the deed at the Boneyard Gully cutscene', function()
        player:addQuest(xi.questLog.WINDURST, xi.quest.id.windurst.ONE_GOOD_DEED)
        xi.quest.setVar(player, xi.questLog.WINDURST, xi.quest.id.windurst.ONE_GOOD_DEED, 'Prog', 2)
        player:addKeyItem(xi.keyItem.DEED_TO_PURGONORGO_ISLE)

        player:gotoZone(xi.zone.BONEYARD_GULLY)
        player.events:expect({ eventId = 8, updates = { 100, 101 }, finishOption = 101 })

        player.assert:hasKI(xi.keyItem.MAP_OF_THE_ATTOHWA_CHASM)
        player.assert.no:hasKI(xi.keyItem.DEED_TO_PURGONORGO_ISLE)
    end)
end)
