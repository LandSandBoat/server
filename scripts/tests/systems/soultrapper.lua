describe('Soultrapper', function()
    ---@type CClientEntityPair
    local player
    ---@type CBaseEntity
    local euvhi
    local soultrapper

    before_each(function()
        player = xi.test.world:spawnPlayer(
        {
            job = xi.job.SMN,
            level = 75,
            zone = xi.zone.ALTAIEU
        })

        player:setUnkillable(true)
        -- Add equipment needed to take pictures
        player:addItem(xi.item.SOULTRAPPER_2000)
        player:addItem(xi.item.BLANK_SOUL_PLATE, 12)
        soultrapper = player:findItem(xi.item.SOULTRAPPER_2000)
        assert(soultrapper)

        -- Equip soultrapper and plates
        player:equipItem(xi.item.SOULTRAPPER_2000)
        player:equipItem(xi.item.BLANK_SOUL_PLATE)

        -- Force ZNM success to 100% for testing
        xi.znm.SOULTRAPPER_SUCCESS = 100

        -- Find a mob to take picture of
        euvhi = player.entities:moveTo('Aweuvhi')
    end)

    it('cant be used before timer reaches 0', function()
        player.actions:useItem(euvhi, soultrapper:getSlotID())
        xi.test.world:skipTime(1)

        -- If we have a soul plate before the timer is up, the test fails
        player.assert.no:hasItem(xi.item.SOUL_PLATE)
    end)

    it('can be used when timer reaches 0', function()
        xi.test.world:skipTime(31)
        player.actions:useItem(euvhi, soultrapper:getSlotID())
        xi.test.world:skipTime(1)
        xi.test.world:tickEntity(player)
        player.assert:hasItem(xi.item.SOUL_PLATE)
    end)

    it('cant be reused before cooldown reaches 0', function()
        -- Take first picture
        xi.test.world:skipTime(31)
        player.actions:useItem(euvhi, soultrapper:getSlotID())
        xi.test.world:skipTime(1)
        xi.test.world:tickEntity(player)
        player.assert:hasItem(xi.item.SOUL_PLATE)
        player:delItem(xi.item.SOUL_PLATE, 1, xi.inv.INVENTORY)

        -- Try to use again immediately
        player.actions:useItem(euvhi, soultrapper:getSlotID())
        xi.test.world:skipTime(1)
        xi.test.world:tickEntity(player)
        player.assert.no:hasItem(xi.item.SOUL_PLATE)
    end)

    it('truncates long mob names to match retail encoding', function()
        -- Goobbue_Parasite -> Goobbue_Parasit -> GoobbueParasit
        player:gotoZone(xi.zone.THE_SANCTUARY_OF_ZITAH)
        local mob = player.entities:moveTo('Goobbue_Parasite')

        xi.test.world:skipTime(31)
        player.actions:useItem(mob, player:findItem(xi.item.SOULTRAPPER_2000):getSlotID())
        xi.test.world:skipTime(1)
        xi.test.world:tickEntity(player)

        local plate = player:findItem(xi.item.SOUL_PLATE)
        assert(plate)

        local ex = plate:getExData()
        assert(ex.signature == 'GoobbueParasit',
            string.format('expected signature GoobbueParasit, got %s (target %s id %d alive %s)',
                tostring(ex.signature), mob:getName(), mob:getID(), tostring(mob:isAlive())))
    end)

    it('can be reused when cooldown reaches 0', function()
        -- Take first picture
        xi.test.world:skipTime(31)
        player.actions:useItem(euvhi, soultrapper:getSlotID())
        xi.test.world:skipTime(1)
        xi.test.world:tickEntity(player)
        player.assert:hasItem(xi.item.SOUL_PLATE)
        player:delItem(xi.item.SOUL_PLATE, 1, xi.inv.INVENTORY)

        -- Reuse after 30s
        xi.test.world:skipTime(31)
        player.actions:useItem(euvhi, soultrapper:getSlotID())
        xi.test.world:skipTime(1)
        xi.test.world:tickEntity(player)
        player.assert:hasItem(xi.item.SOUL_PLATE)
    end)

    describe('refusals', function()
        local function assertRefused(target, messageId)
            local soultrapperItem = player:findItem(xi.item.SOULTRAPPER_2000)
            assert(soultrapperItem)

            local charges = soultrapperItem:getCurrentCharges()
            local blanks  = player:getItemCount(xi.item.BLANK_SOUL_PLATE)

            xi.test.world:skipTime(31)
            player.packets:clear()
            player.actions:useItem(target, soultrapperItem:getSlotID())

            local messages = {}
            for _, packet in ipairs(player.packets:getIncoming()) do
                if packet.type == 0x029 then
                    messages[bit.band(packet.data[0x18] + packet.data[0x19] * 256, 0x7FFF)] = true
                end
            end

            assert(messages[messageId], string.format('expected message %d', messageId))

            xi.test.world:skipTime(1)
            xi.test.world:tickEntity(player)

            player.assert.no:hasItem(xi.item.SOUL_PLATE)
            assert(soultrapperItem:getCurrentCharges() == charges, 'expected no charge to be spent')
            assert(player:getItemCount(xi.item.BLANK_SOUL_PLATE) == blanks, 'expected no blank plate to be spent')
        end

        it('refuses a mob claimed by another player', function()
            local outsider = xi.test.world:spawnPlayer({ zone = xi.zone.ALTAIEU })
            euvhi:updateClaim(outsider)

            assertRefused(euvhi, xi.msg.basic.ALREADY_CLAIMED)
        end)

        it('accepts a mob claimed by a party member', function()
            local ally = xi.test.world:spawnPlayer({ zone = xi.zone.ALTAIEU })
            player.actions:inviteToParty(ally)
            ally.actions:acceptPartyInvite()
            euvhi:updateClaim(ally)

            xi.test.world:skipTime(31)
            player.actions:useItem(euvhi, soultrapper:getSlotID())
            xi.test.world:skipTime(1)
            xi.test.world:tickEntity(player)
            player.assert:hasItem(xi.item.SOUL_PLATE)
        end)

        it('refuses a mob that cannot be photographed', function()
            player:gotoZone(xi.zone.BHAFLAU_THICKETS)

            assertRefused(player.entities:moveTo('Locus_Colibri'), xi.msg.basic.ITEM_CANNOT_USE_TARGET)
        end)
    end)
end)
