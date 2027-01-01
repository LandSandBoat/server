describe('To Cure a Cough', function()
    ---@type CClientEntityPair
    local player

    before_each(function()
        player = xi.test.world:spawnPlayer()
        player:setLevel(99)
        player:completeQuest(xi.questLog.SANDORIA, xi.quest.id.sandoria.THE_MEDICINE_WOMAN)
        player:completeQuest(xi.questLog.SANDORIA, xi.quest.id.sandoria.A_SQUIRES_TEST_II)
    end)

    it('should let the diary be read to page 3 before the quest is accepted', function()
        player:gotoZone(xi.zone.SOUTHERN_SAN_DORIA_S)

        -- Read the diary through pages 1 to 3 while the quest is still available.
        player.entities:gotoAndTrigger('Diary', { eventId = 639, finishOption = 0 })
        player.entities:gotoAndTrigger('Diary', { eventId = 640, finishOption = 2 })
        player.entities:gotoAndTrigger('Diary', { eventId = 641, finishOption = 3 })

        -- Amaura offers the quest once page 3 has been read.
        player.entities:gotoAndTrigger('Amaura', { eventId = 645 })
        player.assert:hasQuest(xi.questLog.SANDORIA, xi.quest.id.sandoria.TO_CURE_A_COUGH)
    end)
end)
