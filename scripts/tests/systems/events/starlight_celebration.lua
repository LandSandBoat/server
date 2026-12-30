describe('Starlight Celebration: seasonal dates', function()
    local boundaries =
    {
        { 12, 18, 23, false },
        { 12, 19, 16, false },
        { 12, 19, 17, true  },
        { 12, 20,  0, true  },
        { 12, 31, 23, true  },
        {  1, 20,  0, false },
        { 11, 30, 23, false },
    }

    for _, boundary in ipairs(boundaries) do
        it(string.format('checks 2007 at %u/%u %u:00 JST', boundary[1], boundary[2], boundary[3]), function()
            xi.test.world:setSetting('main.STARLIGHT_YEAR', 2007)
            xi.test.world:setSetting('main.STARLIGHT_YEAR_ROUND', 0)
            stub('JstMonth', boundary[1])
            stub('JstDayOfTheMonth', boundary[2])
            stub('JstHour', boundary[3])
            assert(xi.events.starlightCelebration.enabledCheck() == boundary[4])
        end)
    end

    it('preserves December scenery in the default mode', function()
        xi.test.world:setSetting('main.STARLIGHT_YEAR', 0)
        xi.test.world:setSetting('main.STARLIGHT_YEAR_ROUND', 0)
        stub('JstMonth', 12)
        assert(xi.events.starlightCelebration.enabledCheck())
    end)

    it('only forces the supported edition outside December', function()
        xi.test.world:setSetting('main.STARLIGHT_YEAR_ROUND', 1)
        stub('JstMonth', 2)
        for _, edition in ipairs({ 0, 2006, 2008 }) do
            xi.test.world:setSetting('main.STARLIGHT_YEAR', edition)
            assert(not xi.events.starlightCelebration.enabledCheck())
        end

        xi.test.world:setSetting('main.STARLIGHT_YEAR', 2007)
        assert(xi.events.starlightCelebration.enabledCheck())
    end)
end)

describe('Starlight Celebration: matching and named cards', function()
    ---@type CClientEntityPair
    local player
    local moogle

    -- Every random roll returns this value, or its minimum while this is nil.
    -- A second stub on the same function is not restored cleanly, so tests set the value instead.
    local roll

    before_each(function()
        xi.test.world:setSetting('main.STARLIGHT_YEAR', 2007)
        xi.test.world:setSetting('main.STARLIGHT_YEAR_ROUND', 1)
        xi.events.starlightCelebration.update()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.NORTHERN_SAN_DORIA, job = xi.job.WAR, level = 10, race = xi.race.HUME_M })
        if player:isInEvent() then
            player.events:finish()
        end

        local zone = GetZone(xi.zone.NORTHERN_SAN_DORIA)
        assert(zone, 'the matching zone was not loaded')
        moogle = zone:queryEntitiesByName('DE_Starlight_Moogle')[1]
        assert(moogle, 'the matching moogle was not generated')
        player:setPos(moogle:getXPos(), moogle:getYPos(), moogle:getZPos())
        roll = nil
        stub('math.randomInt', function(minimum, maximum)
            return math.min(roll or minimum, maximum)
        end)

        -- The lowest roll draws request 1.
        player.actions:trigger(moogle)
    end)

    -- Settings go back to their defaults before this hook runs.
    after_each(function()
        xi.events.starlightCelebration.update()
    end)

    local function joinParty(race, job, level)
        local partner = xi.test.world:spawnPlayer({ zone = xi.zone.NORTHERN_SAN_DORIA, race = race, job = job, level = level })
        if partner:isInEvent() then
            partner.events:finish()
        end

        partner:setPos(player:getXPos(), player:getYPos(), player:getZPos())
        player.actions:inviteToParty(partner)
        partner.actions:acceptPartyInvite()

        return partner
    end

    -- CHAT_STD holds the text from byte 23.
    local function chatText()
        local lines = {}

        for _, packet in ipairs(player.packets:getIncoming()) do
            if packet.type == 0x017 then
                local chars = {}

                for index = 23, packet.size - 1 do
                    if not packet.data[index] or packet.data[index] == 0 then
                        break
                    end

                    table.insert(chars, string.char(packet.data[index]))
                end

                table.insert(lines, table.concat(chars))
            end
        end

        return table.concat(lines, '\n')
    end

    -- TALKNUMWORK holds the message number at 0x1A, with the hide name flag in its top bit.
    local function saidLine(offset)
        local line = zones[xi.zone.NORTHERN_SAN_DORIA].text.STARLIGHT_MOOGLE_OFFSET + offset

        for _, packet in ipairs(player.packets:getIncoming()) do
            if
                packet.type == 0x02A and
                (packet.data[0x1A] + packet.data[0x1B] * 256) % 0x8000 == line
            then
                return true
            end
        end

        return false
    end

    -- Request 1 asks for level 37 or lower, a male Hume and a warrior.
    local matches =
    {
        { 'no criteria',        xi.race.HUME_F, xi.job.MNK, 38, 1 },
        { 'level only',         xi.race.HUME_F, xi.job.MNK, 10, 2 },
        { 'race only',          xi.race.HUME_M, xi.job.MNK, 38, 2 },
        { 'level and race',     xi.race.HUME_M, xi.job.MNK, 10, 3 },
        { 'job only',           xi.race.HUME_F, xi.job.WAR, 38, 2 },
        { 'level and job',      xi.race.HUME_F, xi.job.WAR, 10, 3 },
        { 'race and job',       xi.race.HUME_M, xi.job.WAR, 38, 3 },
        { 'all three criteria', xi.race.HUME_M, xi.job.WAR, 10, 0 },
    }

    for _, match in ipairs(matches) do
        it(fmt('ranks {} by the number of matches', match[1]), function()
            local partner = joinParty(match[2], match[3], match[4])
            assert(player:getPartySize() == 2)
            player.actions:trigger(moogle)
            assert(player:getCharVar('[Starlight2007]Rank') == match[5])

            if match[5] == 0 then
                player.assert:hasItem(xi.item.DREAM_BOOTS)
                local card = player:findItem(xi.item.ANDROMEDA_CARD)
                assert(card and card:getSignature() == partner:getName())
                assert(player:getCharVar('[Starlight2007]Requirements') == 0)
            else
                local card = player:findItem(xi.item.MAGELLAN_CARD)
                assert(card and card:getSignature() == partner:getName())
                player.actions:trigger(moogle)
                assert(saidLine(12), 'the Moogle did not say the partner is not the person')
                assert(player:getItemCount(xi.item.MAGELLAN_CARD) == 1, 'repeating the same rank issued another card')
            end
        end)
    end

    it('leaves Dancer and Scholar out of new requests without Wings of the Goddess', function()
        -- The highest roll asks for the last job on the list.
        roll = 320
        xi.test.world:setSetting('main.ENABLE_WOTG', 1)
        player:setCharVar('[Starlight2007]Requirements', 0)
        player.actions:trigger(moogle)
        assert(player:getCharVar('[Starlight2007]Requirements') == 320)
        xi.test.world:setSetting('main.ENABLE_WOTG', 0)
        player:setCharVar('[Starlight2007]Requirements', 0)
        player.actions:trigger(moogle)
        assert(player:getCharVar('[Starlight2007]Requirements') == 288)
    end)

    -- Request 320 asks for level 38 or higher, a Galka and a scholar.
    for rank = 1, 3 do
        it(fmt('names the level, then the race, then the job of the stored request at rank {}', rank), function()
            player:setCharVar('[Starlight2007]Requirements', 320)
            player:setCharVar('[Starlight2007]Rank', rank)
            player.actions:trigger(moogle)

            local hints = chatText()
            assert(string.find(hints, 'supposed to be level 38 or higher.', 1, true), string.format('the level hint was wrong: %s', hints))
            assert((string.find(hints, 'looking for a Galka.', 1, true) ~= nil) == (rank >= 2), string.format('the race hint was wrong: %s', hints))
            assert((string.find(hints, 'trained as a scholar...', 1, true) ~= nil) == (rank == 3), string.format('the job hint was wrong: %s', hints))
        end)
    end

    it('names the job in place of the race when the job is the only match', function()
        joinParty(xi.race.HUME_F, xi.job.WAR, 38)
        player.actions:trigger(moogle)

        local hints = chatText()
        assert(string.find(hints, 'level 37 or lower', 1, true), string.format('the level hint was not shown: %s', hints))
        assert(string.find(hints, 'a warrior', 1, true), string.format('the job hint was not shown: %s', hints))
        assert(not string.find(hints, 'Hume', 1, true), string.format('the race hint was shown: %s', hints))
    end)

    it('keeps the hints when a different single match returns', function()
        local partner = joinParty(xi.race.HUME_F, xi.job.WAR, 38)
        player.actions:trigger(moogle)
        assert(player:getCharVar('[Starlight2007]JobFirst') == 1)
        partner:changeJob(xi.job.MNK)
        partner:setLevel(10)
        player.actions:trigger(moogle)
        assert(saidLine(12), 'the Moogle did not say the partner is not the person')
        assert(player:getCharVar('[Starlight2007]Rank') == 2)
        assert(player:getCharVar('[Starlight2007]JobFirst') == 1)
        assert(player:getItemCount(xi.item.MAGELLAN_CARD) == 1)
    end)

    it('refuses a party with three members in the area', function()
        joinParty(xi.race.HUME_M, xi.job.WAR, 10)
        local third = joinParty(xi.race.HUME_M, xi.job.WAR, 10)
        assert(player:getPartySize() == 3)
        player.actions:trigger(moogle)
        assert(player:getCharVar('[Starlight2007]Rank') == 0)
        assert(player:getCharVar('[Starlight2007]Requirements') == 1)
        player.assert.no:hasItem(xi.item.MAGELLAN_CARD)
        player.assert.no:hasItem(xi.item.DREAM_BOOTS)
        third.actions:leaveParty()
        player.actions:trigger(moogle)
        player.assert:hasItem(xi.item.DREAM_BOOTS)
    end)

    it('counts only the party members in the area', function()
        local partner = joinParty(xi.race.HUME_F, xi.job.MNK, 38)
        local absent  = joinParty(xi.race.HUME_M, xi.job.WAR, 10)
        absent:gotoZone(xi.zone.SOUTHERN_SAN_DORIA)
        if absent:isInEvent() then
            absent.events:finish()
        end

        assert(player:getPartySize() == 3)
        player.actions:trigger(moogle)
        assert(player:getCharVar('[Starlight2007]Rank') == 1)
        local card = player:findItem(xi.item.MAGELLAN_CARD)
        assert(card and card:getSignature() == partner:getName())
    end)

    it('retains the best rank when a weaker pair returns', function()
        local partner = joinParty(xi.race.HUME_F, xi.job.WAR, 10)
        player.actions:trigger(moogle)
        assert(player:getCharVar('[Starlight2007]Rank') == 3)
        partner:setLevel(38)
        player.actions:trigger(moogle)
        assert(saidLine(12), 'the Moogle did not say the partner is not the person')
        assert(player:getCharVar('[Starlight2007]Rank') == 3)
        assert(player:getItemCount(xi.item.MAGELLAN_CARD) == 1)
    end)

    it('clears the rank and the job hint on a full match', function()
        local first = joinParty(xi.race.HUME_F, xi.job.WAR, 38)
        player.actions:trigger(moogle)
        assert(player:getCharVar('[Starlight2007]Rank') == 2)
        assert(player:getCharVar('[Starlight2007]JobFirst') == 1)
        first.actions:leaveParty()
        joinParty(xi.race.HUME_M, xi.job.WAR, 10)
        player.actions:trigger(moogle)
        player.assert:hasItem(xi.item.ANDROMEDA_CARD)
        assert(player:getCharVar('[Starlight2007]Rank') == 0)
        assert(player:getCharVar('[Starlight2007]JobFirst') == 0)
    end)

    it('keeps the rank when the Magellan Card cannot fit', function()
        joinParty(xi.race.HUME_F, xi.job.MNK, 10)
        while player:getFreeSlotsCount() > 0 do
            player:addItem(xi.item.BRONZE_SWORD)
        end

        player.actions:trigger(moogle)
        assert(player:getCharVar('[Starlight2007]Rank') == 0)
        player:delItem(xi.item.BRONZE_SWORD, 1)
        player.actions:trigger(moogle)
        assert(player:getCharVar('[Starlight2007]Rank') == 2)
        player.assert:hasItem(xi.item.MAGELLAN_CARD)
    end)

    it('offers to give up after midnight and gives up on the next talk', function()
        player:setCharVar('[Starlight2007]Rank', 3)
        player:setCharVar('[Starlight2007]JobFirst', 1)
        player.actions:trigger(moogle)
        player.actions:trigger(moogle)
        assert(player:getCharVar('[Starlight2007]Requirements') == 1, 'the request was dropped before midnight')

        -- 25 Vana'diel days are one Earth day.
        xi.test.world:skipVanaDays(25)
        player.actions:trigger(moogle)
        assert(player:getCharVar('[Starlight2007]Requirements') == 1, 'the first talk after midnight dropped the request')
        assert(player:getCharVar('[Starlight2007]Rank') == 3)
        player.actions:trigger(moogle)
        assert(player:getCharVar('[Starlight2007]Requirements') == 0)
        assert(player:getCharVar('[Starlight2007]Rank') == 0)
        assert(player:getCharVar('[Starlight2007]JobFirst') == 0)
    end)

    it('withdraws the offer to give up when the player talks in a party', function()
        player:setCharVar('[Starlight2007]Rank', 3)
        xi.test.world:skipVanaDays(25)
        player.actions:trigger(moogle)
        local partner = joinParty(xi.race.HUME_F, xi.job.MNK, 38)
        player.actions:trigger(moogle)
        partner.actions:leaveParty()
        assert(player:getPartySize() == 1)
        player.actions:trigger(moogle)
        assert(player:getCharVar('[Starlight2007]Requirements') == 1, 'a talk in a party did not withdraw the offer')
        assert(player:getCharVar('[Starlight2007]Rank') == 3)
        player.actions:trigger(moogle)
        assert(player:getCharVar('[Starlight2007]Requirements') == 0)
    end)

    it('retains a completed match when only one reward slot is free', function()
        joinParty(xi.race.HUME_M, xi.job.WAR, 10)
        while player:getFreeSlotsCount() > 1 do
            player:addItem(xi.item.BRONZE_SWORD)
        end

        player.actions:trigger(moogle)
        assert(player:getCharVar('[Starlight2007]Requirements') == 1)
        player.assert.no:hasItem(xi.item.DREAM_BOOTS)
        player.assert.no:hasItem(xi.item.ANDROMEDA_CARD)
        player:delItem(xi.item.BRONZE_SWORD, 1)
        player.actions:trigger(moogle)
        player.assert:hasItem(xi.item.DREAM_BOOTS)
        player.assert:hasItem(xi.item.ANDROMEDA_CARD)
    end)

    it('keeps a completed match when the drawn belt or collar is already held', function()
        player:addItem(xi.item.DREAM_BOOTS)
        player:addItem(xi.item.RABBIT_BELT)
        joinParty(xi.race.HUME_M, xi.job.WAR, 10)
        player.actions:trigger(moogle)
        assert(player:getCharVar('[Starlight2007]Requirements') == 1)
        player.assert.no:hasItem(xi.item.ANDROMEDA_CARD)
        roll = 2
        player.actions:trigger(moogle)
        player.assert:hasItem(xi.item.WORM_BELT)
        player.assert:hasItem(xi.item.ANDROMEDA_CARD)
    end)

    it('rejects a card named for someone else without consuming it', function()
        player:addItem({ id = xi.item.MAGELLAN_CARD, signature = 'Someoneelse' })
        player.actions:tradeNpc(moogle:getID(), { xi.item.MAGELLAN_CARD })
        assert(saidLine(21), 'the Moogle did not say the card is for someone else')
        assert(player:getItemCount(xi.item.MAGELLAN_CARD) == 1)
        player.assert.no:hasItem(xi.item.DREAM_PLATTER)
    end)

    it('leaves a furnishing the player already holds out of the draw', function()
        player:addItem(xi.item.DREAM_PLATTER)
        player:addItem({ id = xi.item.MAGELLAN_CARD, signature = player:getName() })
        player.actions:tradeNpc(moogle:getID(), { xi.item.MAGELLAN_CARD })
        player.assert.no:hasItem(xi.item.MAGELLAN_CARD)
        player.assert:hasItem(xi.item.DREAM_COFFER)
    end)

    it('draws each upgrade only while the plain piece is held and the upgrade is not', function()
        for _, itemId in ipairs({ xi.item.DREAM_PLATTER, xi.item.DREAM_COFFER, xi.item.DREAM_STOCKING }) do
            player:addItem(itemId)
        end

        -- With every furnishing held, the lowest roll is the first upgrade in the draw, or the first firework.
        player:addItem({ id = xi.item.MAGELLAN_CARD, signature = player:getName() })
        player.actions:tradeNpc(moogle:getID(), { xi.item.MAGELLAN_CARD })
        assert(player:getItemCount(xi.item.SPARKLING_HAND) == 12)
        player:addItem(xi.item.DREAM_BOOTS)
        player:addItem({ id = xi.item.MAGELLAN_CARD, signature = player:getName() })
        player.actions:tradeNpc(moogle:getID(), { xi.item.MAGELLAN_CARD })
        player.assert:hasItem(xi.item.DREAM_BOOTS_P1)
        player:addItem(xi.item.DREAM_ROBE)
        player:addItem({ id = xi.item.MAGELLAN_CARD, signature = player:getName() })
        player.actions:tradeNpc(moogle:getID(), { xi.item.MAGELLAN_CARD })
        player.assert:hasItem(xi.item.DREAM_ROBE_P1)
        player:addItem({ id = xi.item.MAGELLAN_CARD, signature = player:getName() })
        player.actions:tradeNpc(moogle:getID(), { xi.item.MAGELLAN_CARD })
        assert(player:getItemCount(xi.item.SPARKLING_HAND) == 24)
    end)

    it('always upgrades the boots with an Andromeda Card', function()
        -- The highest roll is the last sweet, so only the fixed reward gives the boots.
        roll = 99
        player:addItem(xi.item.DREAM_BOOTS)
        player:addItem({ id = xi.item.ANDROMEDA_CARD, signature = player:getName() })
        player.actions:tradeNpc(moogle:getID(), { xi.item.ANDROMEDA_CARD })
        player.assert:hasItem(xi.item.DREAM_BOOTS_P1)
        player:addItem({ id = xi.item.ANDROMEDA_CARD, signature = player:getName() })
        player.actions:tradeNpc(moogle:getID(), { xi.item.ANDROMEDA_CARD })
        player.assert:hasItem(xi.item.ROAST_TURKEY)
        assert(player:getItemCount(xi.item.DREAM_BOOTS_P1) == 1)
    end)

    it('draws the sweets of a Magellan Card from its own list', function()
        -- The highest roll is the last sweet on the list.
        roll = 99
        player:addItem({ id = xi.item.MAGELLAN_CARD, signature = player:getName() })
        player.actions:tradeNpc(moogle:getID(), { xi.item.MAGELLAN_CARD })
        player.assert:hasItem(xi.item.ROLL_OF_BUCHE_AU_CHOCOLAT)
    end)

    it('keeps the card when the bag is full and redeems it on retry', function()
        player:addItem({ id = xi.item.ANDROMEDA_CARD, signature = player:getName() })
        while player:getFreeSlotsCount() > 0 do
            player:addItem(xi.item.BRONZE_SWORD)
        end

        player.actions:tradeNpc(moogle:getID(), { xi.item.ANDROMEDA_CARD })
        player.assert:hasItem(xi.item.ANDROMEDA_CARD)
        player.assert.no:hasItem(xi.item.DREAM_PLATTER)
        player:delItem(xi.item.BRONZE_SWORD, 1)
        player.actions:tradeNpc(moogle:getID(), { xi.item.ANDROMEDA_CARD })
        player.assert.no:hasItem(xi.item.ANDROMEDA_CARD)
        player.assert:hasItem(xi.item.DREAM_PLATTER)
    end)

    it('does not consume a valid card mixed with an unrelated item', function()
        player:addItem({ id = xi.item.MAGELLAN_CARD, signature = player:getName() })
        player:addItem(xi.item.FIRE_CRYSTAL)
        player.actions:tradeNpc(moogle:getID(), { xi.item.MAGELLAN_CARD, xi.item.FIRE_CRYSTAL })
        assert(saidLine(22), 'the Moogle did not ask for one card')
        player.assert:hasItem(xi.item.MAGELLAN_CARD)
        player.assert:hasItem(xi.item.FIRE_CRYSTAL)
        player.assert.no:hasItem(xi.item.DREAM_PLATTER)
    end)

    it('sells the event stock at the three merchant Moogles', function()
        for _, zoneId in ipairs({ xi.zone.NORTHERN_SAN_DORIA, xi.zone.PORT_BASTOK, xi.zone.WINDURST_WATERS }) do
            local buyer = xi.test.world:spawnPlayer({ zone = zoneId })
            if buyer:isInEvent() then
                buyer.events:finish()
            end

            buyer:setGil(1000)
            buyer.entities:gotoAndTrigger('DE_Starlight_Merchant')
            buyer.actions:shopBuy(6, 1)
            buyer.assert:hasItem(xi.item.POPSTAR)
            assert(buyer:getGil() == 560, 'the merchant did not charge the listed price')
        end
    end)

    it('hides the Moogles outside the event and shows the same ones again', function()
        local zone = GetZone(xi.zone.NORTHERN_SAN_DORIA)
        assert(zone, 'the matching zone was not loaded')
        xi.test.world:setSetting('main.STARLIGHT_YEAR', 2008)
        xi.events.starlightCelebration.update()
        assert(moogle:getStatus() == xi.status.DISAPPEAR)
        xi.test.world:skipTime(1)
        xi.test.world:setSetting('main.STARLIGHT_YEAR', 2007)
        xi.events.starlightCelebration.update()
        assert(moogle:getStatus() == xi.status.NORMAL, 'the hidden Moogle did not come back')
        assert(#zone:queryEntitiesByName('DE_Starlight_Moogle') == 1, 'a second Moogle was made')
        assert(#zone:queryEntitiesByName('DE_Starlight_Merchant') == 1, 'a second merchant was made')
    end)

    it('gets no answer from a hidden Moogle reached from a Mog House', function()
        local merchant = player.entities:get('DE_Starlight_Merchant')
        player:setCharVar('[Starlight2007]Requirements', 0)
        player:addItem({ id = xi.item.MAGELLAN_CARD, signature = player:getName() })
        player:setGil(1000)
        xi.test.world:setSetting('main.STARLIGHT_YEAR', 2008)
        xi.events.starlightCelebration.update()
        player:gotoMogHouse(xi.zone.NORTHERN_SAN_DORIA)
        if player:isInEvent() then
            player.events:finish()
        end

        player:setPos(moogle:getXPos(), moogle:getYPos(), moogle:getZPos())
        player.actions:trigger(moogle)
        assert(player:getCharVar('[Starlight2007]Requirements') == 0, 'a hidden Moogle drew a request')
        player.actions:tradeNpc(moogle:getID(), { xi.item.MAGELLAN_CARD })
        player.assert:hasItem(xi.item.MAGELLAN_CARD)
        player:setPos(merchant:getXPos(), merchant:getYPos(), merchant:getZPos())
        player.actions:trigger(merchant)
        player.actions:shopBuy(6, 1)
        player.assert.no:hasItem(xi.item.POPSTAR)

        -- Purchases are rate limited.
        xi.test.world:skipTime(1)
        xi.test.world:setSetting('main.STARLIGHT_YEAR', 2007)
        xi.events.starlightCelebration.update()
        player.actions:trigger(merchant)
        player.actions:shopBuy(6, 1)
        player.assert:hasItem(xi.item.POPSTAR)
        player:setPos(moogle:getXPos(), moogle:getYPos(), moogle:getZPos())
        player.actions:trigger(moogle)
        assert(player:getCharVar('[Starlight2007]Requirements') == 1)
        player.actions:tradeNpc(moogle:getID(), { xi.item.MAGELLAN_CARD })
        player.assert.no:hasItem(xi.item.MAGELLAN_CARD)
    end)

    it('shows the Smilebringer during the 2007 event and hides her outside it', function()
        local smilebringer = player.entities:get('Charmealaut')
        assert(smilebringer:getStatus() == xi.status.NORMAL)
        xi.test.world:setSetting('main.STARLIGHT_YEAR', 0)
        stub('JstMonth', 12)
        xi.events.starlightCelebration.update()
        assert(smilebringer:getStatus() == xi.status.DISAPPEAR)
    end)
end)

describe('Starlight Celebration: children and Smilebringers', function()
    ---@type CClientEntityPair
    local player

    before_each(function()
        xi.test.world:setSetting('main.STARLIGHT_YEAR', 2007)
        xi.test.world:setSetting('main.STARLIGHT_YEAR_ROUND', 1)
        xi.events.starlightCelebration.update()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.NORTHERN_SAN_DORIA, job = xi.job.WAR, level = 10 })
        if player:isInEvent() then
            player.events:finish()
        end
    end)

    -- Settings go back to their defaults before this hook runs.
    after_each(function()
        xi.events.starlightCelebration.update()
    end)

    it('grants one free present per Vana day and permits the next day', function()
        player.entities:gotoAndTrigger('Charmealaut', { eventId = 768 })
        player.assert:hasItem(xi.item.PRESENT_FOR_THE_KIDDIES)
        player.entities:gotoAndTrigger('Charmealaut', { eventId = 32742 })
        assert(player:getItemCount(xi.item.PRESENT_FOR_THE_KIDDIES) == 1)
        player:delItem(xi.item.PRESENT_FOR_THE_KIDDIES, 1)
        xi.test.world:skipVanaDays(1)
        player.entities:gotoAndTrigger('Charmealaut', { eventId = 768 })
        player.assert:hasItem(xi.item.PRESENT_FOR_THE_KIDDIES)
    end)

    it('offers the teleport with a full bag and gives the present once a slot is free', function()
        player:addItem(xi.item.DREAM_HAT)
        player:equipItem(xi.item.DREAM_HAT, nil, xi.slot.HEAD)
        while player:getFreeSlotsCount() > 0 do
            player:addItem(xi.item.BRONZE_SWORD)
        end

        player.entities:gotoAndTrigger('Charmealaut', { eventId = 32741 })
        assert(player:getCharVar('[Starlight2007]KiddiePresent') == 0)
        player.assert.no:hasItem(xi.item.PRESENT_FOR_THE_KIDDIES)
        player:delItem(xi.item.BRONZE_SWORD, 1)
        player.entities:gotoAndTrigger('Charmealaut', { eventId = 768 })
        player.assert:hasItem(xi.item.PRESENT_FOR_THE_KIDDIES)
    end)

    it('gives no present when the present event is cancelled', function()
        player.entities:gotoAndTrigger('Charmealaut', { eventId = 768, finishOption = utils.EVENT_CANCELLED_OPTION })
        player.assert.no:hasItem(xi.item.PRESENT_FOR_THE_KIDDIES)
        player.entities:gotoAndTrigger('Charmealaut', { eventId = 768 })
        player.assert:hasItem(xi.item.PRESENT_FOR_THE_KIDDIES)
    end)

    it('takes no gift outside the 2007 event', function()
        local month = 2
        stub('JstMonth', function()
            return month
        end)

        -- The 2007 event outside its dates, then the default mode in December.
        player:addItem(xi.item.DREAM_HAT)
        player:equipItem(xi.item.DREAM_HAT, nil, xi.slot.HEAD)
        player:addItem(xi.item.POPSTAR)
        xi.test.world:setSetting('main.STARLIGHT_YEAR_ROUND', 0)
        player.actions:tradeNpc('Ailbeche', { xi.item.POPSTAR })
        assert(player:getCharVar('[Starlight2007]DreamPower') == 0)
        month = 12
        xi.test.world:setSetting('main.STARLIGHT_YEAR', 0)
        player.actions:tradeNpc('Ailbeche', { xi.item.POPSTAR })
        assert(player:getCharVar('[Starlight2007]DreamPower') == 0)
        xi.test.world:setSetting('main.STARLIGHT_YEAR', 2007)
        xi.test.world:setSetting('main.STARLIGHT_YEAR_ROUND', 1)
        player.actions:tradeNpc('Ailbeche', { xi.item.POPSTAR })
        assert(player:getCharVar('[Starlight2007]DreamPower') == 1)
    end)

    it('requires a Dream Hat and rejects unrelated gifts', function()
        player:addItem(xi.item.POPSTAR)
        player.actions:tradeNpc('Ailbeche', { xi.item.POPSTAR })
        player.assert:hasItem(xi.item.POPSTAR)
        assert(player:getCharVar('[Starlight2007]DreamPower') == 0)
        player:addItem(xi.item.DREAM_HAT)
        player:equipItem(xi.item.DREAM_HAT, nil, xi.slot.HEAD)
        for _, itemId in ipairs({ xi.item.MUTEPPO, xi.item.DATECHOCHIN, xi.item.FIRE_CRYSTAL }) do
            player:addItem(itemId)
            player.actions:tradeNpc('Ailbeche', { itemId })
            player.assert:hasItem(itemId)
        end

        assert(player:getCharVar('[Starlight2007]DreamPower') == 0)
        player.actions:tradeNpc('Ailbeche', { xi.item.POPSTAR })
        player.assert.no:hasItem(xi.item.POPSTAR)
        assert(player:getCharVar('[Starlight2007]DreamPower') == 1)
    end)

    it('gives two Dream Power for the present and one for a firework, up to 12', function()
        player:addItem(xi.item.DREAM_HAT)
        player:equipItem(xi.item.DREAM_HAT, nil, xi.slot.HEAD)
        player:addItem(xi.item.PRESENT_FOR_THE_KIDDIES)
        player.actions:tradeNpc('Ailbeche', { xi.item.PRESENT_FOR_THE_KIDDIES })
        player.assert.no:hasItem(xi.item.PRESENT_FOR_THE_KIDDIES)
        assert(player:getCharVar('[Starlight2007]DreamPower') == 2)
        player:addItem(xi.item.ANGELWING)
        player.actions:tradeNpc('Ailbeche', { xi.item.ANGELWING })
        player.assert.no:hasItem(xi.item.ANGELWING)
        assert(player:getCharVar('[Starlight2007]DreamPower') == 3)
        player:setCharVar('[Starlight2007]DreamPower', 11)
        player:addItem(xi.item.PRESENT_FOR_THE_KIDDIES)
        player.actions:tradeNpc('Ailbeche', { xi.item.PRESENT_FOR_THE_KIDDIES })
        assert(player:getCharVar('[Starlight2007]DreamPower') == 12)
    end)

    it('accepts gifts at a documented child in each city', function()
        local children =
        {
            { xi.zone.NORTHERN_SAN_DORIA, 'Kuu_Mohzolhi' },
            { xi.zone.SOUTHERN_SAN_DORIA, 'Raminel' },
            { xi.zone.BASTOK_MINES,       'Roh_Latteh' },
            { xi.zone.WINDURST_WATERS,    'Clais' },
            { xi.zone.WINDURST_WATERS,    'Yohra-Ora' },
            { xi.zone.WINDURST_WOODS,     'Etsa_Rhuyuli' },
        }

        player:addItem(xi.item.DREAM_HAT)
        player:equipItem(xi.item.DREAM_HAT, nil, xi.slot.HEAD)
        for index, child in ipairs(children) do
            player:gotoZone(child[1])
            if player:isInEvent() then
                player.events:finish()
            end

            player:addItem(xi.item.POPSTAR)
            player.actions:tradeNpc(child[2], { xi.item.POPSTAR })
            player.assert.no:hasItem(xi.item.POPSTAR)
            assert(player:getCharVar('[Starlight2007]DreamPower') == index)
        end
    end)

    -- Growing Flowers answers every trade to Kuu Mohzolhi with an event of its own.
    it('answers every gift to Kuu Mohzolhi with the joy line', function()
        player:addItem(xi.item.DREAM_HAT)
        player:equipItem(xi.item.DREAM_HAT, nil, xi.slot.HEAD)
        for _ = 1, 2 do
            player:addItem(xi.item.POPSTAR)
            player.actions:tradeNpc('Kuu_Mohzolhi', { xi.item.POPSTAR })
            assert(not player:isInEvent(), 'another quest took the gift trade')
        end

        -- TALKNUMWORK holds the message number at 0x1A, with the hide name flag in its top bit.
        local joyLine  = zones[xi.zone.NORTHERN_SAN_DORIA].text.STARLIGHT_CHILD_OFFSET + 7
        local joyLines = 0

        for _, packet in ipairs(player.packets:getIncoming()) do
            if
                packet.type == 0x02A and
                (packet.data[0x1A] + packet.data[0x1B] * 256) % 0x8000 == joyLine
            then
                joyLines = joyLines + 1
            end
        end

        assert(joyLines == 2, string.format('the child said the joy line %d times', joyLines))
    end)

    it('supports the HQ hat and leaves a mixed gift trade untouched', function()
        player:addItem(xi.item.DREAM_HAT_P1)
        player:equipItem(xi.item.DREAM_HAT_P1, nil, xi.slot.HEAD)
        player:addItem(xi.item.POPSTAR)
        player:addItem(xi.item.FIRE_CRYSTAL)
        player.actions:tradeNpc('Ailbeche', { xi.item.POPSTAR, xi.item.FIRE_CRYSTAL })
        player.assert:hasItem(xi.item.POPSTAR)
        player.assert:hasItem(xi.item.FIRE_CRYSTAL)
        player.actions:tradeNpc('Ailbeche', { xi.item.POPSTAR })
        assert(player:getCharVar('[Starlight2007]DreamPower') == 1)
    end)

    it('revalidates the warp cost and lands in Bastok Markets for two power', function()
        player:addItem(xi.item.DREAM_HAT)
        player:equipItem(xi.item.DREAM_HAT, nil, xi.slot.HEAD)
        player:setCharVar('[Starlight2007]KiddiePresent', 1)
        player:setCharVar('[Starlight2007]DreamPower', 1)
        player.entities:gotoAndTrigger('Charmealaut', { eventId = 32741, finishOption = 2 })
        assert(player:getZoneID() == xi.zone.NORTHERN_SAN_DORIA)
        assert(player:getCharVar('[Starlight2007]DreamPower') == 1)
        player:setCharVar('[Starlight2007]DreamPower', 4)
        player.entities:gotoAndTrigger('Charmealaut', { eventId = 32741, finishOption = 2 })
        assert(player:getZoneID() == xi.zone.BASTOK_MARKETS)
        assert(player:getCharVar('[Starlight2007]DreamPower') == 2)
    end)

    it('lands every teleport on ground a player can walk on', function()
        local trips =
        {
            { xi.zone.BASTOK_MINES,       'Christina',       1, xi.zone.SOUTHERN_SAN_DORIA },
            { xi.zone.NORTHERN_SAN_DORIA, 'Charmealaut',     2, xi.zone.BASTOK_MARKETS },
            { xi.zone.NORTHERN_SAN_DORIA, 'Charmealaut',     3, xi.zone.WINDURST_WOODS },
            { xi.zone.WINDURST_WATERS,    'Atagei-Portagei', 1, xi.zone.SOUTHERN_SAN_DORIA },
        }

        player:addItem(xi.item.DREAM_HAT)
        player:equipItem(xi.item.DREAM_HAT, nil, xi.slot.HEAD)
        player:setCharVar('[Starlight2007]KiddiePresent', 1)
        for _, trip in ipairs(trips) do
            player:gotoZone(trip[1])
            if player:isInEvent() then
                player.events:finish()
            end

            player:setCharVar('[Starlight2007]DreamPower', 2)
            player.entities:gotoAndTrigger(trip[2], { eventId = 32741, finishOption = trip[3] })
            assert(player:getZoneID() == trip[4])

            local terrain = player:getZone():getTerrainType(player:getPos())
            assert(terrain ~= xi.terrain.DEEP_WATER and terrain ~= xi.terrain.NONE,
                string.format('landing in zone %d is on terrain %d', trip[4], terrain))

            -- A cutscene on arrival blocks the next trip.
            if player:isInEvent() then
                player.events:finish()
            end
        end
    end)

    it('refuses a cancelled menu and a teleport to the current nation', function()
        player:addItem(xi.item.DREAM_HAT)
        player:equipItem(xi.item.DREAM_HAT, nil, xi.slot.HEAD)
        player:setCharVar('[Starlight2007]KiddiePresent', 1)
        player:setCharVar('[Starlight2007]DreamPower', 4)
        player.entities:gotoAndTrigger('Charmealaut', { eventId = 32741, finishOption = utils.EVENT_CANCELLED_OPTION })
        assert(player:getZoneID() == xi.zone.NORTHERN_SAN_DORIA)
        assert(player:getCharVar('[Starlight2007]DreamPower') == 4)
        player.entities:gotoAndTrigger('Charmealaut', { eventId = 32741, finishOption = 1 })
        assert(player:getZoneID() == xi.zone.NORTHERN_SAN_DORIA)
        assert(player:getCharVar('[Starlight2007]DreamPower') == 4)
        player.entities:gotoAndTrigger('Charmealaut', { eventId = 32741, finishOption = 3 })
        assert(player:getZoneID() == xi.zone.WINDURST_WOODS)
    end)

    it('keeps a Special Present that cannot be opened and opens it once it can', function()
        local present = player:addItem(xi.item.SPECIAL_PRESENT)
        assert(present)
        player:addItem(xi.item.DREAM_HAT_P1)
        player.actions:useItem(player, present:getSlotID(), xi.inv.INVENTORY)
        xi.test.world:skipTime(5)
        player.assert:hasItem(xi.item.SPECIAL_PRESENT)
        assert(player:getItemCount(xi.item.DREAM_HAT_P1) == 1)
        player:delItem(xi.item.DREAM_HAT_P1, 1)
        while player:getFreeSlotsCount() > 0 do
            assert(player:addItem(xi.item.BRONZE_SWORD))
        end

        player.actions:useItem(player, present:getSlotID(), xi.inv.INVENTORY)
        xi.test.world:skipTime(5)
        player.assert:hasItem(xi.item.SPECIAL_PRESENT)
        player.assert.no:hasItem(xi.item.DREAM_HAT_P1)
        player:delItem(xi.item.BRONZE_SWORD, 1)
        player.actions:useItem(player, present:getSlotID(), xi.inv.INVENTORY)
        xi.test.world:skipTime(5)
        player.assert.no:hasItem(xi.item.SPECIAL_PRESENT)
        player.assert:hasItem(xi.item.DREAM_HAT_P1)
    end)
end)

describe('Starlight Celebration: scenery', function()
    -- Settings go back to their defaults before this hook runs.
    after_each(function()
        xi.events.starlightCelebration.update()
    end)

    it('checks the event once a minute on the time server tick', function()
        local visitor = xi.test.world:spawnPlayer({ zone = xi.zone.NORTHERN_SAN_DORIA })
        if visitor:isInEvent() then
            visitor.events:finish()
        end

        local now = GetSystemTime()
        stub('GetSystemTime', function()
            return now
        end)

        xi.test.world:setSetting('main.STARLIGHT_YEAR', 2007)
        xi.test.world:setSetting('main.STARLIGHT_YEAR_ROUND', 1)
        xi.events.starlightCelebration.nextCheck = 0
        xi.test.world:tick(xi.tick.TIME)
        local moogle = visitor.entities:get('DE_Starlight_Moogle')
        assert(moogle:getStatus() == xi.status.NORMAL, 'the tick did not start the event')
        xi.test.world:setSetting('main.STARLIGHT_YEAR', 2008)
        now = now + 59
        xi.test.world:tick(xi.tick.TIME)
        assert(moogle:getStatus() == xi.status.NORMAL, 'the event was checked again inside the minute')
        now = now + 1
        xi.test.world:tick(xi.tick.TIME)
        assert(moogle:getStatus() == xi.status.DISAPPEAR, 'the event was not checked after a minute')
    end)

    it('plays the Starlight music in Jeuno during the event and restores the zone music after it', function()
        local visitor = xi.test.world:spawnPlayer({ zone = xi.zone.LOWER_JEUNO })
        local zone    = visitor:getZone()
        assert(zone, 'Lower Jeuno was not loaded')
        xi.test.world:setSetting('main.STARLIGHT_YEAR', 2008)
        xi.events.starlightCelebration.update()
        local dayMusic   = zone:getBackgroundMusicDay()
        local nightMusic = zone:getBackgroundMusicNight()
        assert(dayMusic ~= 239 and nightMusic ~= 239, 'the Starlight music played outside the event')
        xi.test.world:setSetting('main.STARLIGHT_YEAR', 2007)
        xi.test.world:setSetting('main.STARLIGHT_YEAR_ROUND', 1)
        xi.events.starlightCelebration.update()
        assert(zone:getBackgroundMusicDay() == 239 and zone:getBackgroundMusicNight() == 239, 'the Starlight music did not play')
        xi.test.world:setSetting('main.STARLIGHT_YEAR', 2008)
        xi.events.starlightCelebration.update()
        assert(zone:getBackgroundMusicDay() == dayMusic, 'the day music was not restored')
        assert(zone:getBackgroundMusicNight() == nightMusic, 'the night music was not restored')
    end)

    it('hides the decorations outside the event and shows the same ones again', function()
        local visitor = xi.test.world:spawnPlayer({ zone = xi.zone.BASTOK_MARKETS })
        if visitor:isInEvent() then
            visitor.events:finish()
        end

        xi.test.world:setSetting('main.STARLIGHT_YEAR', 2007)
        xi.test.world:setSetting('main.STARLIGHT_YEAR_ROUND', 1)
        xi.events.starlightCelebration.update()
        local count      = #xi.events.starlightCelebration.entities
        local decoration = GetNPCByID(xi.events.starlightCelebration.entities[1])
        assert(decoration and decoration:getStatus() == xi.status.NORMAL, 'the decorations were not shown')
        xi.test.world:setSetting('main.STARLIGHT_YEAR', 2008)
        xi.events.starlightCelebration.update()
        assert(decoration:getStatus() == xi.status.INVISIBLE, 'the decorations stayed outside the event')
        xi.test.world:setSetting('main.STARLIGHT_YEAR', 0)
        stub('JstMonth', 12)
        xi.events.starlightCelebration.update()
        assert(decoration:getStatus() == xi.status.NORMAL, 'the decorations did not come back')
        assert(#xi.events.starlightCelebration.entities == count, 'the decorations were generated twice')
    end)
end)
