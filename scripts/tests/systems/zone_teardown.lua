describe('Zone teardown', function()
    it('destroys an instance whose mob has enmity on a mob destroyed before it', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.AHT_URHGAN_WHITEGATE })
        player:createInstance(xi.assault.instance.GOLDEN_SALVAGE)

        -- The instance is made on the next time tick, and the player is sent in on the tick after.
        xi.test.world:tick(xi.tick.TIME)
        xi.test.world:tick()

        local mobs = {}
        for _, mob in pairs(player:getInstance():getMobs()) do
            table.insert(mobs, mob)
        end

        -- Mobs are destroyed in id order, so the first one goes before the last one.
        table.sort(mobs, function(a, b)
            return a:getID() < b:getID()
        end)

        local first = mobs[1]
        local last  = mobs[#mobs]

        -- A mob only gets enmity on an entity from another side.
        first:setAllegiance(xi.allegiance.PLAYER)
        last:addEnmity(first, 1, 1)

        local found = false
        for _, entry in pairs(last:getEnmityList()) do
            found = found or entry.entity:getID() == first:getID()
        end

        -- The instance is destroyed when xi_test shuts down, which crashed while the enmity entry was still there.
        assert(found, 'the last mob has no enmity on the first one')
    end)
end)
