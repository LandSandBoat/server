describe('Quest: Shadows of the Departed', function()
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

    it('should take back the note when handing in the slivers', function()
        player:addQuest(xi.questLog.JEUNO, xi.quest.id.jeuno.SHADOWS_OF_THE_DEPARTED)
        player:addKeyItem(xi.keyItem.NOTE_WRITTEN_BY_ESHANTARL)
        player:addKeyItem(xi.keyItem.PROMYVION_HOLLA_SLIVER)
        player:addKeyItem(xi.keyItem.PROMYVION_DEM_SLIVER)
        player:addKeyItem(xi.keyItem.PROMYVION_MEA_SLIVER)

        player:gotoZone(xi.zone.RULUDE_GARDENS, { x = 0, y = 3, z = 45 })
        player.events:expect({ eventId = 162 })

        player.assert:hasCompletedQuest(xi.questLog.JEUNO, xi.quest.id.jeuno.SHADOWS_OF_THE_DEPARTED)
        player.assert.no:hasKI(xi.keyItem.NOTE_WRITTEN_BY_ESHANTARL)
    end)
end)
