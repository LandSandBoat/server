describe('Quest: Beadeaux Smog', function()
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

    it('should take back the corrupted dirt when reporting to High Bear', function()
        player:addQuest(xi.questLog.BASTOK, xi.quest.id.bastok.BEADEAUX_SMOG)
        player:addKeyItem(xi.keyItem.CORRUPTED_DIRT)

        player:gotoZone(xi.zone.METALWORKS)
        player.entities:gotoAndTrigger('High_Bear', { eventId = 732 })

        player.assert
            :hasCompletedQuest(xi.questLog.BASTOK, xi.quest.id.bastok.BEADEAUX_SMOG)
            :hasItem(xi.item.CHAKRAM)
        player.assert.no:hasKI(xi.keyItem.CORRUPTED_DIRT)
    end)
end)
