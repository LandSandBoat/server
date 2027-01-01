local packetReader = require('scripts.tests.helpers.packet_reader')

describe('Lockstyle', function()
    ---@type CClientEntityPair
    local player

    before_each(function()
        player = xi.test.world:spawnPlayer(
            {
                zone = xi.zone.SOUTHERN_SAN_DORIA,
            })
    end)

    it('equipped item model appears in the appearance update', function()
        player:addItem(xi.item.BRONZE_HARNESS)
        player:equipItem(xi.item.BRONZE_HARNESS)
        player.packets:clear()

        player.actions:setLockstyle(3,
            {
                { itemId = xi.item.BRONZE_HARNESS, slot = xi.slot.BODY },
            })

        for _, pkt in pairs(player.packets:getIncoming()) do
            if pkt.type == 0x051 then
                local bodyModel = pkt.data[8] + pkt.data[9] * 256
                assert(bodyModel == 0x200F,
                    string.format('expected body model 0x200F, got 0x%04X', bodyModel))
                return
            end
        end

        assert(false, 'did not receive GRAP_LIST packet')
    end)

    it('nonexistent item zeroes the body slot in the appearance update', function()
        player.packets:clear()

        player.actions:setLockstyle(3,
            {
                { itemId = 99999, slot = xi.slot.BODY },
            })

        for _, pkt in pairs(player.packets:getIncoming()) do
            if pkt.type == 0x051 then
                local bodyModel = pkt.data[8] + pkt.data[9] * 256
                assert(bodyModel == 0x2000,
                    string.format('expected zeroed body 0x2000, got 0x%04X', bodyModel))
                return
            end
        end

        assert(false, 'did not receive GRAP_LIST packet')
    end)

    it('toggling on and off is safe', function()
        player.actions:setLockstyle(3)
        player.actions:setLockstyle(4)
        player.actions:setLockstyle(0)
    end)

    describe('across a zone', function()
        -- The value at offset in the last packet of the given type.
        local function lastU16(packetType, offset)
            local value
            for _, packet in ipairs(player.packets:getIncoming()) do
                if packet.type == packetType then
                    value = packetReader.readU16(packet.data, offset)
                end
            end

            return assert(value, string.format('No 0x%03X was sent', packetType))
        end

        -- A Warrior locks the harness they wear, takes it off and zones into their Mog House.
        before_each(function()
            player:addItem(xi.item.BRONZE_HARNESS)
            player:equipItem(xi.item.BRONZE_HARNESS)
            player.actions:setLockstyle(4)
            player:unequipItem(xi.slot.BODY)

            player:gotoMogHouse(xi.zone.WINDURST_WOODS)
            if player:isInEvent() then
                player.events:finish()
            end

            player.packets:clear()
        end)

        it('keeps the style on a slot with nothing worn', function()
            player:gotoZone(xi.zone.SOUTHERN_SAN_DORIA)

            local body = lastU16(0x00A, 0x48)
            assert(body == 0x200F, string.format('expected the locked body 0x200F, got 0x%04X', body))
        end)

        it('shows the gear being worn once it is turned off', function()
            player:addItem(xi.item.BRONZE_CAP)
            player:equipItem(xi.item.BRONZE_CAP)
            player:gotoZone(xi.zone.SOUTHERN_SAN_DORIA)
            player.packets:clear()

            player.actions:setLockstyle(0)

            local head = lastU16(0x051, 0x06)
            local body = lastU16(0x051, 0x08)
            assert(head == 0x100F, string.format('expected the worn cap 0x100F, got 0x%04X', head))
            assert(body == 0x2000, string.format('expected a bare body 0x2000, got 0x%04X', body))
        end)

        it('drops a saved look with nothing worn and the lock off', function()
            local bronzeHarnessModel = 15
            player:setModelId(bronzeHarnessModel, xi.slot.BODY)
            player.actions:setLockstyle(4)
            player.actions:setLockstyle(0)
            player:gotoZone(xi.zone.SOUTHERN_SAN_DORIA)

            local body = lastU16(0x00A, 0x48)
            assert(body == 0x2000, string.format('expected a bare body 0x2000, got 0x%04X', body))
        end)
    end)
end)
