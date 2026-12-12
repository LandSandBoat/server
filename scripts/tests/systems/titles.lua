-----------------------------------
-- Titles: granting, lookup, and title changer purchases.
-----------------------------------
local packetReader = require('scripts.tests.helpers.packet_reader')

describe('Titles', function()
    ---@type CClientEntityPair
    local player

    before_each(function()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.PORT_BASTOK })
    end)

    describe('enum', function()
        it('keys titles by their retail names', function()
            assert(xi.title.NEW_ADVENTURER == 206)
            assert(xi.title.SEARINGSTAR == 382)
            assert(xi.title.GOLD_BALLISTAR == 378)
            assert(xi.title.CRYSTAL_CRUSHER == 1041)
            assert(xi.title.VENERATED_ADVENTURER == 1149)
        end)
    end)

    describe('grant', function()
        it('adds, sets, and deletes titles', function()
            player:addTitle(xi.title.CRYSTAL_CRUSHER)
            assert(player:hasTitle(xi.title.CRYSTAL_CRUSHER))
            assert(player:getTitle() == xi.title.CRYSTAL_CRUSHER)

            player:setTitle(xi.title.BUCKET_FISHER)
            assert(player:hasTitle(xi.title.BUCKET_FISHER))
            assert(player:getTitle() == xi.title.BUCKET_FISHER)

            player:delTitle(xi.title.BUCKET_FISHER)
            assert(not player:hasTitle(xi.title.BUCKET_FISHER))
            assert(player:getTitle() == xi.title.NONE)
            assert(player:hasTitle(xi.title.CRYSTAL_CRUSHER))
        end)

        it('stores the highest title id', function()
            player:addTitle(xi.title.VENERATED_ADVENTURER)
            assert(player:hasTitle(xi.title.VENERATED_ADVENTURER))
        end)
    end)

    describe('kill title', function()
        it('goes to every party member in the zone and nobody else', function()
            player:gotoZone(xi.zone.GHELSBA_OUTPOST)
            local member = xi.test.world:spawnPlayer({ zone = xi.zone.GHELSBA_OUTPOST })
            local outsider = xi.test.world:spawnPlayer({ zone = xi.zone.GHELSBA_OUTPOST })
            player.actions:inviteToParty(member)
            member.actions:acceptPartyInvite()

            local vatgit = player.entities:get('Warchief_Vatgit')
            vatgit:respawn()
            player.entities:moveTo(vatgit)
            player:claimAndKillMob(vatgit)

            assert(player:hasTitle(xi.title.WARCHIEF_WRECKER), 'Expected the killer to get the title')
            assert(player:getTitle() == xi.title.WARCHIEF_WRECKER, 'Expected the title to be set')
            assert(member:hasTitle(xi.title.WARCHIEF_WRECKER), 'Expected the party member to get the title')
            assert(not outsider:hasTitle(xi.title.WARCHIEF_WRECKER), 'Expected the outsider not to get the title')
        end)
    end)

    describe('title changer', function()
        local bardsChoice = 0xFFFFFFFF
        local noChoice    = 0x40000000

        -- Each 0x027 the player was sent since the last clear.
        local function messages(client)
            local found = {}
            for _, packet in ipairs(client.packets:getIncoming()) do
                if packet.type == 0x027 then
                    table.insert(found,
                    {
                        actor   = packetReader.readU32(packet.data, 0x04),
                        message = packetReader.readU16(packet.data, 0x0A),
                        params  =
                        {
                            packetReader.readU32(packet.data, 0x10),
                            packetReader.readU32(packet.data, 0x14),
                            packetReader.readU32(packet.data, 0x18),
                            packetReader.readU32(packet.data, 0x1C),
                        },
                        name    = packetReader.readString(packet.data, 0x20, 32),
                        speaker = packetReader.readString(packet.data, 0x40, 16),
                    })
                end
            end

            return found
        end

        before_each(function()
            player:setGil(1000)
            xi.titleChanger.lastSong = {}
        end)

        it('hides every price the player holds no titles for', function()
            player:addTitle(xi.title.BUCKET_FISHER)
            player.packets:clear()
            player.entities:gotoAndTrigger('Styi_Palneh', { eventId = 200, finishOption = noChoice })

            local params = packetReader.lastEventStart(player).params
            assert(params[0] ~= 0xFFFFFFFE, 'Expected the first price to show')
            for i = 1, 5 do
                assert(params[i] == 0xFFFFFFFE, string.format('Expected price %d to be hidden, got %08X', i + 1, params[i]))
            end
        end)

        it('offers the bard\'s choice only when the player holds another of its titles', function()
            -- Test players hold New Adventurer; as the current title, it leaves the bard nothing to choose.
            player:setTitle(xi.title.NEW_ADVENTURER)
            player.packets:clear()
            player.entities:gotoAndTrigger('Styi_Palneh', { eventId = 200, finishOption = noChoice })
            assert(packetReader.lastEventStart(player).params[6] == 0, 'Expected no bard\'s choice')

            player:addTitle(xi.title.BUCKET_FISHER)
            player.packets:clear()
            player.entities:gotoAndTrigger('Styi_Palneh', { eventId = 200, finishOption = noChoice })
            assert(packetReader.lastEventStart(player).params[6] == 0x80000000, 'Expected the bard\'s choice')
        end)

        it('lets the bard choose another held title for free', function()
            player:addTitle(xi.title.BUCKET_FISHER)
            player:setTitle(xi.title.NEW_ADVENTURER)

            player.entities:gotoAndTrigger('Styi_Palneh', { eventId = 200, finishOption = bardsChoice })

            assert(player:getTitle() == xi.title.BUCKET_FISHER, 'Expected the only other title')
            assert(player:getGil() == 1000, string.format('Expected no charge, got %d gil', player:getGil()))
        end)

        it('does nothing when the bard has no title to choose', function()
            player:setTitle(xi.title.NEW_ADVENTURER)
            player.packets:clear()

            player.entities:gotoAndTrigger('Styi_Palneh', { eventId = 200, finishOption = bardsChoice })

            assert(player:getTitle() == xi.title.NEW_ADVENTURER)
            assert(#messages(player) == 0, 'Expected no song')
        end)

        describe('Moozo-Koozo', function()
            local ID = zones[xi.zone.SOUTHERN_SAN_DORIA]

            before_each(function()
                player = xi.test.world:spawnPlayer({ zone = xi.zone.SOUTHERN_SAN_DORIA })
                player:setGil(1720)

                -- The titles of the retail capture: New Adventurer, Mog's Master, and The Trustworthy as the current title.
                player:addTitle(xi.title.NEW_ADVENTURER)
                player:addTitle(xi.title.MOGS_MASTER)
                player:setTitle(xi.title.THE_TRUSTWORTHY)
            end)

            it('sends the retail params', function()
                player.packets:clear()
                player.entities:gotoAndTrigger('Moozo-Koozo', { eventId = 675, finishOption = noChoice })

                local start = packetReader.lastEventStart(player)
                local expected = { [0] = 0xFEF7FFFC, 0xFFFFFFFE, 0xFFFFFFFE, 0xFFFFFFFE, 0xFFFFFFFE, 0xFFFFFFFE, 0x80000000, 1720 }
                for i = 0, 7 do
                    assert(start.params[i] == expected[i], string.format('Expected param %d %08X, got %08X', i, expected[i], start.params[i]))
                end

                for i = 0, 3 do
                    assert(start.strings[i] == '', string.format('Expected string %d to be empty, got %s', i, start.strings[i]))
                end
            end)

            it('sings of the title the bard chose', function()
                stub('math.randomInt', 1)
                player.packets:clear()

                player.entities:gotoAndTrigger('Moozo-Koozo', { eventId = 675, finishOption = bardsChoice })

                assert(player:getTitle() == xi.title.NEW_ADVENTURER, 'Expected New Adventurer')
                assert(player:getGil() == 1720, string.format('Expected no charge, got %d gil', player:getGil()))

                local songs = messages(player)
                assert(#songs == 1, string.format('Expected one song, got %d', #songs))

                local song = songs[1]
                assert(song.actor == player.entities:get('Moozo-Koozo'):getID(), 'Expected Moozo-Koozo to sing')
                assert(song.message == ID.text.TITLE_CHANGE_SONG, string.format('Expected message %d, got %d', ID.text.TITLE_CHANGE_SONG, song.message))
                -- The title, then not paid, then the masks of the third and fourth prices.
                assert(song.params[1] == xi.title.NEW_ADVENTURER)
                assert(song.params[2] == 0)
                assert(song.params[3] == 0xFFFFFFFE)
                assert(song.params[4] == 0xFFFFFFFE)
                assert(song.name == player:getName(), string.format('Expected the player\'s name, got %s', song.name))
                assert(song.speaker == 'Moozo-Koozo', string.format('Expected the speaker, got %s', song.speaker))
            end)

            it('sings of the last title to the next player first', function()
                stub('math.randomInt', 1)
                player.entities:gotoAndTrigger('Moozo-Koozo', { eventId = 675, finishOption = bardsChoice })

                -- With its only title current, the next player gets no bard's choice, so p6 is the last title alone.
                local other = xi.test.world:spawnPlayer({ zone = xi.zone.SOUTHERN_SAN_DORIA })
                other:setTitle(xi.title.NEW_ADVENTURER)
                other.packets:clear()
                other.entities:gotoAndTrigger('Moozo-Koozo', { eventId = 675, finishOption = noChoice })

                local start = packetReader.lastEventStart(other)
                assert(start.params[6] == xi.title.NEW_ADVENTURER, string.format('Expected the last title alone, got %08X', start.params[6]))
                for i = 0, 3 do
                    assert(start.strings[i] == player:getName(), string.format('Expected string %d to be the last player\'s name, got %s', i, start.strings[i]))
                end
            end)

            it('sends the retail params for a paid change and remembers it', function()
                -- As in a retail capture: one player let the bard choose New Adventurer, then a second player paid 600 gil.
                stub('math.randomInt', 1)
                player.entities:gotoAndTrigger('Moozo-Koozo', { eventId = 675, finishOption = bardsChoice })

                local player2 = xi.test.world:spawnPlayer({ zone = xi.zone.SOUTHERN_SAN_DORIA })
                local held =
                {
                    xi.title.NEW_ADVENTURER,
                    xi.title.LOST_CHILD_OFFICER,
                    xi.title.KNIGHT_IN_TRAINING,
                    xi.title.FAMILY_COUNSELOR,
                    xi.title.MOGS_MASTER,
                    xi.title.THE_TRUSTWORTHY,
                    xi.title.SPELUNKER,
                    xi.title.MOGS_KIND_MASTER,
                    xi.title.TRIED_AND_TESTED_KNIGHT,
                    xi.title.HEIR_TO_THE_HOLY_CREST,
                    xi.title.MOGS_EXCEPTIONALLY_KIND_MASTER,
                    xi.title.PARAGON_OF_WHITE_MAGE_EXCELLENCE,
                    xi.title.PARAGON_OF_DRAGOON_EXCELLENCE,
                    xi.title.HEIR_OF_THE_GREAT_ICE,
                    xi.title.MOGS_LOVING_MASTER,
                    xi.title.DYNAMIS_SAN_DORIA_INTERLOPER,
                }

                for _, title in ipairs(held) do
                    player2:addTitle(title)
                end

                player2:setTitle(xi.title.ONYCHOPHORA_OBLITERATOR)
                player2:setGil(34792803)
                player2.packets:clear()

                -- Paragon of White Mage Excellence, the 11th title of the 600 gil list.
                player2.entities:gotoAndTrigger('Moozo-Koozo', { eventId = 675, finishOption = bit.bor(bit.lshift(4, 8), 11) })

                local start = packetReader.lastEventStart(player2)
                local expected = { [0] = 0xFEF2F7FC, 0xFFEFFF7E, 0xFFFFFEE6, 0xFFFFFFFE, 0xFFFD17FE, 0xFFFFFFFE, 0x800000CE, 34792803 }
                for i = 0, 7 do
                    assert(start.params[i] == expected[i], string.format('Expected param %d %08X, got %08X', i, expected[i], start.params[i]))
                end

                assert(start.strings[0] == player:getName(), string.format('Expected the last player\'s name, got %s', start.strings[0]))
                assert(player2:getTitle() == xi.title.PARAGON_OF_WHITE_MAGE_EXCELLENCE)
                assert(player2:getGil() == 34792203, string.format('Expected 600 gil paid, got %d left', player2:getGil()))

                local songs = messages(player2)
                assert(#songs == 1, string.format('Expected one song, got %d', #songs))

                local paidSong = { xi.title.PARAGON_OF_WHITE_MAGE_EXCELLENCE, 1, 0xFFFFFEE6, 0xFFFFFFFE }
                for i = 1, 4 do
                    assert(songs[1].params[i] == paidSong[i], string.format('Expected song number %d %08X, got %08X', i, paidSong[i], songs[1].params[i]))
                end

                -- The second player's next talk: bit 30 marks a paid song.
                player2.packets:clear()
                player2.entities:gotoAndTrigger('Moozo-Koozo', { eventId = 675, finishOption = noChoice })

                start = packetReader.lastEventStart(player2)
                assert(start.params[6] == 0xC00000DF, string.format('Expected C00000DF, got %08X', start.params[6]))
                assert(start.params[7] == 34792203)
                assert(start.strings[0] == player2:getName(), string.format('Expected the second player\'s name, got %s', start.strings[0]))
            end)

            it('sets Furniture Store Owner, the 14th title of the 700 gil list', function()
                player:addTitle(xi.title.FURNITURE_STORE_OWNER)

                player.entities:gotoAndTrigger('Moozo-Koozo', { eventId = 675, finishOption = bit.bor(bit.lshift(5, 8), 14) })

                assert(player:getTitle() == xi.title.FURNITURE_STORE_OWNER)
                assert(player:getGil() == 1020, string.format('Expected 1020 gil left, got %d', player:getGil()))
            end)
        end)

        it('shows only the titles the player holds', function()
            player:addTitle(xi.title.BUCKET_FISHER)
            player.packets:clear()
            player.entities:gotoAndTrigger('Styi_Palneh', { eventId = 200, finishOption = 0 })

            local mask = packetReader.lastEventStart(player).params[0]
            assert(bit.band(mask, bit.lshift(1, 3)) == 0, 'Expected Bucket Fisher to be listed')
            assert(bit.band(mask, bit.lshift(1, 2)) ~= 0, 'Expected Bastok Welcoming Committee to be hidden')
        end)

        it('sets a held title for the page price', function()
            player:addTitle(xi.title.MOG_HOUSE_HANDYPERSON)
            player:setTitle(xi.title.NEW_ADVENTURER)

            player.entities:gotoAndTrigger('Styi_Palneh', { eventId = 200, finishOption = bit.bor(bit.lshift(5, 8), 1) })

            assert(player:getTitle() == xi.title.MOG_HOUSE_HANDYPERSON)
            assert(player:getGil() == 300, string.format('Expected 300 gil left, got %d', player:getGil()))
        end)

        it('refuses a title the player does not hold', function()
            player:setTitle(xi.title.NEW_ADVENTURER)

            player.entities:gotoAndTrigger('Styi_Palneh', { eventId = 200, finishOption = 3 })

            assert(player:getTitle() == xi.title.NEW_ADVENTURER)
            assert(not player:hasTitle(xi.title.BUCKET_FISHER))
            assert(player:getGil() == 1000)
        end)

        it('refuses a title the player cannot afford', function()
            player:addTitle(xi.title.MOG_HOUSE_HANDYPERSON)
            player:setTitle(xi.title.NEW_ADVENTURER)
            player:setGil(699)

            player.entities:gotoAndTrigger('Styi_Palneh', { eventId = 200, finishOption = bit.bor(bit.lshift(5, 8), 1) })

            assert(player:getTitle() == xi.title.NEW_ADVENTURER)
            assert(player:getGil() == 699)
        end)
    end)
end)
