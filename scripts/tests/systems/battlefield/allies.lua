-----------------------------------
-- Battlefield allies
-----------------------------------

describe('Battlefield allies', function()
    ---@type CClientEntityPair
    local player

    before_each(function()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.NAVUKGO_EXECUTION_CHAMBER, job = xi.job.WAR, level = 75 })
        player:addMission(xi.mission.log_id.TOAU, xi.mission.id.toau.SHIELD_OF_DIPLOMACY)
        player:setMissionStatus(xi.mission.log_id.TOAU, 2)
        player.bcnm:enter('_1s0', xi.battlefield.id.SHIELD_OF_DIPLOMACY)
    end)

    after_each(function()
        local battlefield = player:getBattlefield()
        if battlefield then
            battlefield:cleanup(true)
        end

        xi.test.world:tick()
    end)

    it('spawns Karababa', function()
        local battlefield = assert(player:getBattlefield())
        local allies      = battlefield:getAllies()

        assert(#allies == 1, string.format('expected one ally, found %d', #allies))

        local karababa = allies[1]
        assert(karababa:getName() == 'Karababa', string.format('unexpected ally %s', karababa:getName()))
        assert(karababa:isSpawned(), 'Karababa did not spawn')
        assert(karababa:getMainLvl() == 75, string.format('Karababa is level %d', karababa:getMainLvl()))
        assert(karababa:getMainJob() == xi.job.BLM, 'Karababa is not a black mage')
        assert(karababa:getAllegiance() == xi.allegiance.PLAYER, 'Karababa is not on the player side')
        assert(karababa:getMobMod(xi.mobMod.CHARMABLE) == 0, 'Karababa can be charmed')
    end)

    it('returns nil for an unknown ally', function()
        local battlefield = assert(player:getBattlefield())

        assert(battlefield:insertAlly('Prishe') == nil, 'Prishe is not an ally of this zone')
    end)
end)
