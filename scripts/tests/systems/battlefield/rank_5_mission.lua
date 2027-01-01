-----------------------------------
-- Rank 5 mission battlefield, Qu'Bia Arena
-----------------------------------
local mobIds = zones[xi.zone.QUBIA_ARENA].mob

local function spawnCandidate()
    local player = xi.test.world:spawnPlayer({ zone = xi.zone.QUBIA_ARENA })
    player:addMission(xi.mission.log_id.SANDORIA, xi.mission.id.nation.ARCHLICH)
    player:setMissionStatus(xi.mission.log_id.SANDORIA, 11)
    player:addKeyItem(xi.keyItem.NEW_FEIYIN_SEAL)

    return player
end

describe('Rank 5 mission battlefield', function()
    ---@type CClientEntityPair
    local player
    ---@type CClientEntityPair
    local nextPlayer

    before_each(function()
        player     = spawnCandidate()
        nextPlayer = spawnCandidate()
        player.bcnm:enter('BC_Entrance', xi.battlefield.id.RANK_5_MISSION)
    end)

    after_each(function()
        for _, entrant in ipairs({ player, nextPlayer }) do
            if entrant:getBattlefield() then
                entrant:leaveBattlefield(xi.battlefield.leaveCode.EXIT)
            end
        end

        for _ = 1, 3 do
            xi.test.world:skipTime(11)
            xi.test.world:tick()
        end
    end)

    it('stays open for the next party after a warrior despawns while readying a move', function()
        -- Warriors are not spawned on entry, so nothing resets one before the next fight.
        local warrior = player.entities:get(mobIds.ARCHLICH_TABERQUOAN + 6)
        warrior:spawn()
        player.entities:moveTo(warrior)
        warrior:updateEnmity(player)
        warrior:useMobAbility(xi.mobSkill.HELL_SLASH, player)
        xi.test.world:tick()
        assert(warrior:getCurrentAction() == xi.action.category.MOBABILITY_USING, 'the warrior must be readying when the Archlich dies')

        player.entities:get(mobIds.ARCHLICH_TABERQUOAN):setHP(0)
        player.bcnm:expectWin()

        -- The battlefield cleans up 10 seconds after the win.
        xi.test.world:skipTime(11)
        xi.test.world:tick()
        warrior.assert.no:isSpawned()

        nextPlayer.bcnm:enter('BC_Entrance', xi.battlefield.id.RANK_5_MISSION)
        xi.test.world:tick()

        local battlefield = assert(nextPlayer:getBattlefield())
        assert(battlefield:getStatus() == xi.battlefield.status.OPEN, 'the arena locked before anyone fought')
    end)

    it('stays open for a party that enters while the last fight is still fading', function()
        local archlich = player.entities:get(mobIds.ARCHLICH_TABERQUOAN)
        archlich:updateEnmity(player)
        xi.test.world:tick()

        -- An empty battlefield takes two ticks to clean up.
        player:leaveBattlefield(xi.battlefield.leaveCode.EXIT)
        xi.test.world:tick()
        xi.test.world:tick()
        assert(archlich:getCurrentAction() == xi.action.category.DESPAWN, 'the Archlich must still be fading')

        nextPlayer.bcnm:enter('BC_Entrance', xi.battlefield.id.RANK_5_MISSION)
        xi.test.world:tick()

        local battlefield = assert(nextPlayer:getBattlefield())
        assert(battlefield:getStatus() == xi.battlefield.status.OPEN, 'the arena locked before anyone fought')
    end)
end)
