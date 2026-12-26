describe('A mob that dies without a player', function()
    -- This happens when the player who claimed it has left the zone.
    it('runs its death script without an error', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.ROLANBERRY_FIELDS })
        for _, name in ipairs({ 'Goblin_Leecher', 'Goblin_Mugger', 'Goblin_Pathfinder' }) do
            local mob = player.entities:get(name)
            xi.zones[mob:getZoneName()].mobs[name].onMobDeath(mob, nil, { isKiller = false, noKiller = true })
        end
    end)
end)
