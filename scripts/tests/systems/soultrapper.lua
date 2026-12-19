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
        euvhi:setMobMod(xi.mobMod.NO_MOVE, 1)
        euvhi:clearPath()
    end)

    -- turn is how far the player faces away from the target, 64 is 90 degrees
    local function takePicture(target, turn)
        player:setPos(target:getXPos() - 4, target:getYPos(), target:getZPos(), turn or 0)
        player.actions:useItem(target, player:findItem(xi.item.SOULTRAPPER_2000):getSlotID())
        xi.test.world:skipTime(1)
        xi.test.world:tickEntity(player)
    end

    it('cant be used before timer reaches 0', function()
        player.actions:useItem(euvhi, soultrapper:getSlotID())
        xi.test.world:skipTime(1)

        -- If we have a soul plate before the timer is up, the test fails
        player.assert.no:hasItem(xi.item.SOUL_PLATE)
    end)

    it('can be used when timer reaches 0', function()
        xi.test.world:skipTime(31)
        takePicture(euvhi)
        player.assert:hasItem(xi.item.SOUL_PLATE)
    end)

    it('cant be reused before cooldown reaches 0', function()
        -- Take first picture
        xi.test.world:skipTime(31)
        takePicture(euvhi)
        player.assert:hasItem(xi.item.SOUL_PLATE)
        player:delItem(xi.item.SOUL_PLATE, 1, xi.inv.INVENTORY)

        -- Try to use again immediately
        takePicture(euvhi)
        player.assert.no:hasItem(xi.item.SOUL_PLATE)
    end)

    it('truncates long mob names to match retail encoding', function()
        -- Goobbue_Parasite -> Goobbue_Parasit -> GoobbueParasit
        player:gotoZone(xi.zone.THE_SANCTUARY_OF_ZITAH)
        local mob = player.entities:moveTo('Goobbue_Parasite')

        mob:setMobMod(xi.mobMod.NO_MOVE, 1)
        mob:clearPath()
        xi.test.world:skipTime(31)
        takePicture(mob)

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
        takePicture(euvhi)
        player.assert:hasItem(xi.item.SOUL_PLATE)
        player:delItem(xi.item.SOUL_PLATE, 1, xi.inv.INVENTORY)

        -- Reuse after 30s
        xi.test.world:skipTime(31)
        takePicture(euvhi)
        player.assert:hasItem(xi.item.SOUL_PLATE)
    end)

    describe('hit rate', function()
        local function stubRoll(roll)
            stub('math.randomInt', function(low, high)
                return high == 100 and roll or low
            end)
        end

        before_each(function()
            xi.test.world:skipTime(31)
        end)

        it('halves at 45 degrees and hits on the threshold', function()
            stubRoll(50)
            takePicture(euvhi, 32)
            player.assert:hasItem(xi.item.SOUL_PLATE)
        end)

        it('halves at 45 degrees and misses past the threshold', function()
            stubRoll(51)
            takePicture(euvhi, 32)
            player.assert.no:hasItem(xi.item.SOUL_PLATE)
        end)

        it('is zero at 90 degrees and still spends the blank plate', function()
            local blanks = player:getItemCount(xi.item.BLANK_SOUL_PLATE)

            stubRoll(1)
            takePicture(euvhi, 64)
            player.assert.no:hasItem(xi.item.SOUL_PLATE)
            assert(player:getItemCount(xi.item.BLANK_SOUL_PLATE) == blanks - 1, 'expected a blank plate to be spent')
        end)

        it('is zero when facing away', function()
            stubRoll(1)
            takePicture(euvhi, 128)
            player.assert.no:hasItem(xi.item.SOUL_PLATE)
        end)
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
            takePicture(euvhi)
            player.assert:hasItem(xi.item.SOUL_PLATE)
        end)

        it('refuses a mob that cannot be photographed', function()
            player:gotoZone(xi.zone.BHAFLAU_THICKETS)

            assertRefused(player.entities:moveTo('Locus_Colibri'), xi.msg.basic.ITEM_CANNOT_USE_TARGET)
        end)
    end)

    describe('plate quality', function()
        local function assertQuality(expected)
            local quality = xi.znm.soultrapper.getPlateQuality(euvhi, player)
            assert(quality == expected, string.format('expected quality %d, got %s', expected, tostring(quality)))
        end

        before_each(function()
            player:setPos(euvhi:getXPos() + 4, euvhi:getYPos(), euvhi:getZPos())
            euvhi:lookAt(player:getXPos(), player:getYPos(), player:getZPos())
        end)

        it('is low for an idle mob', function()
            assertQuality(13)
        end)

        it('drops when the mob faces away', function()
            euvhi:lookAt(euvhi:getXPos() - 4, euvhi:getYPos(), euvhi:getZPos())
            assertQuality(9)
        end)

        it('drops with distance', function()
            player:setPos(euvhi:getXPos() + 9, euvhi:getYPos(), euvhi:getZPos())
            assertQuality(11)
        end)

        it('is high for an unclaimed mob fighting the player', function()
            euvhi:engage(player:getTargID())
            assertQuality(39)
        end)

        it('rises as the mob loses HP', function()
            euvhi:engage(player:getTargID())
            euvhi:setHP(math.floor(euvhi:getMaxHP() / 2))
            assertQuality(49)

            euvhi:setHP(math.floor(euvhi:getMaxHP() / 10))
            assertQuality(57)
        end)

        it('ignores the mob level', function()
            euvhi:setMobLevel(1)
            assertQuality(13)

            euvhi:engage(player:getTargID())
            assertQuality(39)
        end)

        it('ignores the player level', function()
            local plateData = { quality = 39, familyId = euvhi:getFamily(), signature = euvhi:getName() }
            local payout    = xi.znm.calculatePlateZeni(player, plateData)

            player:setLevel(10)
            assertQuality(13)
            assert(xi.znm.calculatePlateZeni(player, plateData) == payout, 'expected the same payout at level 10')
        end)

        it('is high for a mob fighting and claimed by a party member', function()
            local ally = xi.test.world:spawnPlayer({ zone = xi.zone.ALTAIEU })
            player.actions:inviteToParty(ally)
            ally.actions:acceptPartyInvite()
            euvhi:engage(ally:getTargID())
            euvhi:updateClaim(ally)
            assertQuality(39)
        end)

        it('is low for an unclaimed mob fighting another player', function()
            local outsider = xi.test.world:spawnPlayer({ zone = xi.zone.ALTAIEU })
            euvhi:engage(outsider:getTargID())
            assertQuality(13)
        end)

        it('is stored on the plate', function()
            euvhi:lookAt(euvhi:getXPos() - 4, euvhi:getYPos(), euvhi:getZPos())
            xi.test.world:skipTime(31)
            takePicture(euvhi)

            local plate = player:findItem(xi.item.SOUL_PLATE)
            assert(plate)
            assert(plate:getExData().quality == 13, 'expected the idle quality on the plate')
        end)
    end)

    describe('payout', function()
        local species = xi.mobSpecies

        -- The family and ecosystem come from the species
        local function getPlateData(speciesId, level, quality)
            local plate = player:addItem({ id = xi.item.SOUL_PLATE, silent = true })
            assert(plate)

            plate:setExData({ signature = 'Test', speciesId = speciesId, level = level, quality = quality })

            local plateData = plate:getExData()
            player:delItem(xi.item.SOUL_PLATE, 1, xi.inv.INVENTORY)

            return plateData
        end

        it('stores the template of the photographed mob, reads its family and ecosystem', function()
            xi.test.world:skipTime(31)
            takePicture(euvhi)

            local plate = player:findItem(xi.item.SOUL_PLATE)
            assert(plate)

            local plateData = plate:getExData()
            assert(plateData.zoneId == euvhi:getZoneID(), 'expected the zone of the mob')
            assert(plateData.templateId == euvhi:getPool(), 'expected the template of the mob')
            assert(plateData.speciesId == euvhi:getSpecies(), 'expected the species of the mob')
            assert(plateData.familyId == euvhi:getFamily(), 'expected the family of the mob')
            assert(plateData.ecosystem == euvhi:getEcosystem(), 'expected the ecosystem of the mob')
        end)

        it('matches subjects of interest by family, species and ecosystem', function()
            -- subject, species, same family, same ecosystem
            local cases =
            {
                {  0, species.CRAB,              true,  true  },
                {  0, species.PUGIL,             false, true  },
                { 15, species.YELLOW_BEE,        true,  true  },
                { 15, species.WARRIOR,           false, false },
                { 49, species.THUNDER_ELEMENTAL, true,  true  },
                { 51, species.DARK_ELEMENTAL,    true,  true  },
                { 51, species.EARTH_ELEMENTAL,   false, true  },
                { 52, species.MOBLIN,            true,  true  },
                { 52, species.GOBLIN,            false, true  },
                { 55, species.WARRIOR,           true,  true  },
                { 55, species.DEMON,             false, true  },
                { 55, species.TOAD,              false, true  },
                { 55, species.IMP,               false, false },
                { 56, species.LAMIAE,            true,  true  },
                { 56, species.MERROW,            false, true  },
                { 57, species.MERROW,            true,  true  },
            }

            for _, case in ipairs(cases) do
                SetServerVariable('[ZNM][Sanraku]Interest', case[1])

                local plateData = getPlateData(case[2], 75, 12)
                assert(xi.znm.isCurrentFamily(plateData) == case[3], string.format('subject %d species %d: wrong family match', case[1], case[2]))
                assert(xi.znm.isCurrentEcosystem(plateData) == case[4], string.format('subject %d species %d: wrong ecosystem match', case[1], case[2]))
            end
        end)
    end)
end)
