local packetReader = require('scripts.tests.helpers.packet_reader')

describe('Level Sync', function()
    it('resets TP when applied, and for a player joining afterwards', function()
        local leader = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 75, zone = xi.zone.SOUTHERN_SAN_DORIA })
        local target = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 20, zone = xi.zone.SOUTHERN_SAN_DORIA })
        local joiner = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 75, zone = xi.zone.SOUTHERN_SAN_DORIA })

        leader.actions:inviteToParty(target)
        target.actions:acceptPartyInvite()

        leader:setTP(1000)
        target:setTP(1000)

        leader.actions:setLevelSync(target)

        leader.assert:hasEffect(xi.effect.LEVEL_SYNC)
        assert(leader:getMainLvl() == 20, string.format('expected sync to 20, level=%d', leader:getMainLvl()))
        assert(leader:getTP() == 0, string.format('expected leader TP reset, TP=%d', leader:getTP()))
        assert(target:getTP() == 0, string.format('expected target TP reset, TP=%d', target:getTP()))

        joiner:setTP(1000)
        leader.actions:inviteToParty(joiner)
        joiner.actions:acceptPartyInvite()

        joiner.assert:hasEffect(xi.effect.LEVEL_SYNC)
        assert(joiner:getMainLvl() == 20, string.format('expected joiner sync to 20, level=%d', joiner:getMainLvl()))
        assert(joiner:getTP() == 0, string.format('expected joiner TP reset, TP=%d', joiner:getTP()))
    end)

    it('clears enhancements on activation and when joining', function()
        local leader = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 75, zone = xi.zone.SOUTHERN_SAN_DORIA })
        local target = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 20, zone = xi.zone.SOUTHERN_SAN_DORIA })
        local joiner = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 75, zone = xi.zone.SOUTHERN_SAN_DORIA })

        leader.actions:inviteToParty(target)
        target.actions:acceptPartyInvite()

        for _, player in ipairs({ leader, target, joiner }) do
            player:addStatusEffect(xi.effect.PROTECT, { power = 10, duration = 300, origin = player })
            player:addStatusEffect(xi.effect.FLURRY_II, { power = 15, duration = 300, origin = player })
            player:addStatusEffect(xi.effect.FAST_CAST, { power = 10, duration = 180, origin = player })
            player:addStatusEffect(xi.effect.BLOOD_RAGE, { power = 20, duration = 60, origin = player })
            player:addStatusEffect(xi.effect.ENMITY_BOOST, { power = 30, duration = 300, origin = player })
            player:addStatusEffect(xi.effect.QUICKENING, { power = 10, duration = 300, origin = player })
            player:addStatusEffect(xi.effect.ATTACK_DOWN, { power = 25, duration = 300, origin = player })
            player:addStatusEffect(xi.effect.DEDICATION, { power = 50, duration = 300, origin = player })
            player:addStatusEffect(xi.effect.PROWESS_TH, { power = 1, origin = player })
        end

        leader.actions:setLevelSync(target)

        assert(leader:getMainLvl() == 20, string.format('expected sync to 20, level=%d', leader:getMainLvl()))

        leader.actions:inviteToParty(joiner)
        joiner.actions:acceptPartyInvite()

        assert(joiner:getMainLvl() == 20, string.format('expected joiner sync to 20, level=%d', joiner:getMainLvl()))

        for _, player in ipairs({ leader, target, joiner }) do
            player.assert:hasEffect(xi.effect.LEVEL_SYNC)
            player.assert.no:hasEffect(xi.effect.PROTECT)
            player.assert.no:hasEffect(xi.effect.FLURRY_II)
            player.assert.no:hasEffect(xi.effect.FAST_CAST)
            player.assert.no:hasEffect(xi.effect.BLOOD_RAGE)
            player.assert.no:hasEffect(xi.effect.ENMITY_BOOST)
            player.assert.no:hasEffect(xi.effect.QUICKENING)
            player.assert:hasEffect(xi.effect.ATTACK_DOWN)
            player.assert:hasEffect(xi.effect.DEDICATION)
            player.assert:hasEffect(xi.effect.PROWESS_TH)
        end
    end)

    it('clears spell, Field Manual and consumable Reraise and keeps earring Reraise', function()
        local leader = xi.test.world:spawnPlayer({ job = xi.job.WHM, level = 75, zone = xi.zone.WEST_RONFAURE })
        local bookUser = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 75, zone = xi.zone.WEST_RONFAURE })
        local scrollUser = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 75, zone = xi.zone.WEST_RONFAURE })
        local potionUser = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 75, zone = xi.zone.WEST_RONFAURE })
        local earringUser = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 75, zone = xi.zone.WEST_RONFAURE })

        for _, member in ipairs({ bookUser, scrollUser, potionUser, earringUser }) do
            leader.actions:inviteToParty(member)
            member.actions:acceptPartyInvite()
        end

        earringUser:addItem(xi.item.RERAISE_EARRING)
        earringUser:equipItem(xi.item.RERAISE_EARRING, nil, xi.slot.EAR1)
        xi.test.world:skipTime(31)

        bookUser:addCurrency('valor_point', 10)
        xi.regime.bookOnEventFinish(bookUser, 37, xi.regime.type.FIELDS)

        scrollUser:addItem(xi.item.SCROLL_OF_INSTANT_RERAISE)
        potionUser:addItem(xi.item.RERAISER)
        local scroll = scrollUser:findItem(xi.item.SCROLL_OF_INSTANT_RERAISE)
        local potion = potionUser:findItem(xi.item.RERAISER)
        local earring = earringUser:findItem(xi.item.RERAISE_EARRING)
        assert(scroll and potion and earring)

        leader:addSpell(xi.magic.spell.RERAISE)
        leader.actions:useSpell(leader, xi.magic.spell.RERAISE)
        scrollUser.actions:useItem(scrollUser, scroll:getSlotID(), xi.inv.INVENTORY)
        potionUser.actions:useItem(potionUser, potion:getSlotID(), xi.inv.INVENTORY)
        earringUser.actions:useItem(earringUser, earring:getSlotID(), xi.inv.INVENTORY)
        xi.test.world:tick()
        xi.test.world:skipTime(15)

        local clearedPlayers = { leader, bookUser, scrollUser, potionUser }
        for _, player in ipairs(clearedPlayers) do
            player.assert:hasEffect(xi.effect.RERAISE)
        end

        earringUser.assert:hasEffect(xi.effect.RERAISE)

        leader.actions:setLevelSync(leader)

        for _, player in ipairs(clearedPlayers) do
            player.assert:hasEffect(xi.effect.LEVEL_SYNC)
            player.assert.no:hasEffect(xi.effect.RERAISE)
        end

        earringUser.assert:hasEffect(xi.effect.LEVEL_SYNC)
        earringUser.assert:hasEffect(xi.effect.RERAISE)
    end)

    it('keeps Sneak, Invisible and Deodorize from items and clears the spell versions', function()
        local itemUser = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 75, zone = xi.zone.WEST_RONFAURE })
        local spellUser = xi.test.world:spawnPlayer({ job = xi.job.WHM, level = 30, zone = xi.zone.WEST_RONFAURE })
        itemUser.actions:inviteToParty(spellUser)
        spellUser.actions:acceptPartyInvite()

        local gearSources =
        {
            { effect = xi.effect.SNEAK,     item = xi.item.DREAM_BOOTS_P1,   slot = xi.slot.FEET  },
            { effect = xi.effect.INVISIBLE, item = xi.item.DREAM_MITTENS_P1, slot = xi.slot.HANDS },
            { effect = xi.effect.SNEAK,     item = xi.item.SNEAKING_BOOTS,   slot = xi.slot.FEET  },
            { effect = xi.effect.INVISIBLE, item = xi.item.INVISIBLE_MANTLE, slot = xi.slot.BACK  },
        }

        for _, source in ipairs(gearSources) do
            source.player = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 75, zone = xi.zone.WEST_RONFAURE })
            itemUser.actions:inviteToParty(source.player)
            source.player.actions:acceptPartyInvite()
            source.player:addItem(source.item)
            source.player:equipItem(source.item, nil, source.slot)
        end

        xi.test.world:skipTime(31)

        for _, source in ipairs(gearSources) do
            local item = source.player:findItem(source.item)
            assert(item)
            source.player.actions:useItem(source.player, item:getSlotID(), xi.inv.INVENTORY)
        end

        xi.test.world:tick()
        xi.test.world:skipTime(15)
        -- The item state ends one tick after the use finishes, and the next use needs it gone.
        xi.test.world:skipTime(3)

        for _, source in ipairs(gearSources) do
            source.player.assert:hasEffect(source.effect)
        end

        -- The party is full, so the Dream Boots +1 user also takes the Rainbow Powder.
        local powderUser = gearSources[1].player
        powderUser:addItem(xi.item.PINCH_OF_RAINBOW_POWDER)
        local powder = powderUser:findItem(xi.item.PINCH_OF_RAINBOW_POWDER)
        assert(powder)
        powderUser.actions:useItem(powderUser, powder:getSlotID(), xi.inv.INVENTORY)
        xi.test.world:tick()
        xi.test.world:skipTime(15)
        powderUser.assert:hasEffect(xi.effect.INVISIBLE)
        powderUser.assert:hasEffect(xi.effect.SNEAK)

        local stealthSources =
        {
            { effect = xi.effect.SNEAK,     item = xi.item.POT_OF_SILENT_OIL,     spell = xi.magic.spell.SNEAK     },
            { effect = xi.effect.DEODORIZE, item = xi.item.FLASK_OF_DEODORIZER,   spell = xi.magic.spell.DEODORIZE },
            { effect = xi.effect.INVISIBLE, item = xi.item.PINCH_OF_PRISM_POWDER, spell = xi.magic.spell.INVISIBLE },
        }

        for _, source in ipairs(stealthSources) do
            itemUser:addItem(source.item)
            local item = itemUser:findItem(source.item)
            assert(item)
            itemUser.actions:useItem(itemUser, item:getSlotID(), xi.inv.INVENTORY)
            spellUser:addSpell(source.spell)
            spellUser.actions:useSpell(spellUser, source.spell)
            xi.test.world:tick()
            xi.test.world:skipTime(15)
            xi.test.world:skipTime(3)
        end

        for _, source in ipairs(stealthSources) do
            itemUser.assert:hasEffect(source.effect)
            spellUser.assert:hasEffect(source.effect)
        end

        itemUser.actions:setLevelSync(spellUser)

        assert(itemUser:getMainLvl() == 30)
        spellUser.assert:hasEffect(xi.effect.LEVEL_SYNC)
        for _, source in ipairs(stealthSources) do
            itemUser.assert:hasEffect(source.effect)
            spellUser.assert.no:hasEffect(source.effect)
        end

        for _, source in ipairs(gearSources) do
            source.player.assert:hasEffect(xi.effect.LEVEL_SYNC)
            source.player.assert:hasEffect(source.effect)
        end

        powderUser.assert:hasEffect(xi.effect.INVISIBLE)
    end)

    it('checks the pet summon level when Level Sync starts', function()
        local target = xi.test.world:spawnPlayer({ job = xi.job.PUP, level = 20, zone = xi.zone.WEST_RONFAURE })
        local member = xi.test.world:spawnPlayer({ job = xi.job.PUP, level = 21, zone = xi.zone.WEST_RONFAURE })

        target.actions:inviteToParty(member)
        member.actions:acceptPartyInvite()
        target:spawnPet(xi.petId.HARLEQUIN_FRAME)
        member:spawnPet(xi.petId.HARLEQUIN_FRAME)
        local targetPet = target:getPet()
        local memberPet = member:getPet()
        assert(targetPet and targetPet:getMainLvl() == 20)
        assert(memberPet and memberPet:getMainLvl() == 21)

        target.actions:setLevelSync(target)

        assert(target:getPet() and target:getPet():getID() == targetPet:getID())
        assert(member:getPet() == nil)
    end)

    it('clears pet enhancements when the master keeps their level', function()
        local target = xi.test.world:spawnPlayer({ job = xi.job.DRG, level = 20, zone = xi.zone.WEST_RONFAURE })
        local member = xi.test.world:spawnPlayer({ job = xi.job.BST, level = 20, zone = xi.zone.WEST_RONFAURE })
        member:setPos(target:getXPos(), target:getYPos(), target:getZPos())

        target.actions:inviteToParty(member)
        member.actions:acceptPartyInvite()
        target:spawnPet(xi.petId.WYVERN)
        local wyvern = target:getPet()
        local worm = member.entities:get('Carrion_Worm')
        assert(wyvern and worm)
        member.entities:moveTo(worm)
        member:charm(worm, 600)
        assert(worm:isCharmed())

        for _, pet in ipairs({ wyvern, worm }) do
            pet:addStatusEffect(xi.effect.PROTECT, { power = 10, duration = 300, origin = pet })
            pet:addStatusEffect(xi.effect.SHELL, { power = 10, duration = 300, origin = pet })
            pet:addStatusEffect(xi.effect.ATTACK_DOWN, { power = 25, duration = 300, origin = pet })
        end

        target.actions:setLevelSync(target)

        assert(target:getMainLvl() == 20 and member:getMainLvl() == 20)
        assert(target:getPet() and target:getPet():getID() == wyvern:getID())
        assert(member:getPet() and member:getPet():getID() == worm:getID())

        for _, pet in ipairs({ wyvern, worm }) do
            assert(not pet:hasStatusEffect(xi.effect.PROTECT), string.format('expected %s to lose Protect', pet:getName()))
            assert(not pet:hasStatusEffect(xi.effect.SHELL), string.format('expected %s to lose Shell', pet:getName()))
            assert(pet:hasStatusEffect(xi.effect.ATTACK_DOWN), string.format('expected %s to keep Attack Down', pet:getName()))
        end
    end)

    it('makes Activate ready when Level Sync takes away a full HP automaton', function()
        local target  = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 20, zone = xi.zone.WEST_RONFAURE })
        local fullPup = xi.test.world:spawnPlayer({ job = xi.job.PUP, level = 75, zone = xi.zone.WEST_RONFAURE })
        local hurtPup = xi.test.world:spawnPlayer({ job = xi.job.PUP, level = 75, zone = xi.zone.WEST_RONFAURE })

        target.actions:inviteToParty(fullPup)
        fullPup.actions:acceptPartyInvite()
        target.actions:inviteToParty(hurtPup)
        hurtPup.actions:acceptPartyInvite()

        for _, pup in ipairs({ fullPup, hurtPup }) do
            pup:spawnPet(xi.petId.HARLEQUIN_FRAME)
            pup:addRecast(xi.recast.ABILITY, xi.recastID.ACTIVATE, 1200)
        end

        local fullPet = fullPup:getPet()
        local hurtPet = hurtPup:getPet()
        assert(fullPet and fullPet:getHP() == fullPet:getMaxHP())
        assert(hurtPet)
        hurtPet:setHP(1)

        target.actions:setLevelSync(target)

        assert(fullPup:getPet() == nil and hurtPup:getPet() == nil)
        assert(not fullPup:hasRecast(xi.recast.ABILITY, xi.recastID.ACTIVATE))
        assert(hurtPup:hasRecast(xi.recast.ABILITY, xi.recastID.ACTIVATE))
    end)

    it('sends a ready Activate when the sync target drops a level and takes away a full HP automaton', function()
        local target   = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 21, zone = xi.zone.WEST_RONFAURE })
        local pup      = xi.test.world:spawnPlayer({ job = xi.job.PUP, level = 75, zone = xi.zone.WEST_RONFAURE })
        local readyPup = xi.test.world:spawnPlayer({ job = xi.job.PUP, level = 75, zone = xi.zone.WEST_RONFAURE })

        for _, member in ipairs({ pup, readyPup }) do
            target.actions:inviteToParty(member)
            member.actions:acceptPartyInvite()
        end

        target.actions:setLevelSync(target)

        pup:spawnPet(xi.petId.HARLEQUIN_FRAME)
        readyPup:spawnPet(xi.petId.HARLEQUIN_FRAME)
        pup:addRecast(xi.recast.ABILITY, xi.recastID.ACTIVATE, 1200)
        local pet = pup:getPet()
        assert(pet and pet:getHP() == pet:getMaxHP())

        pup.packets:clear()
        readyPup.packets:clear()
        target:delExp(20000)

        assert(target:getMainLvl() == 20)
        assert(pup:getPet() == nil and readyPup:getPet() == nil)
        assert(not pup:hasRecast(xi.recast.ABILITY, xi.recastID.ACTIVATE))

        -- 0x119 holds 8 byte timers from 0x04, with the seconds left in the first 2 bytes and the recast id in the 4th.
        local ready = false
        for _, packet in ipairs(pup.packets:getIncoming()) do
            if packet.type == 0x119 then
                for offset = 0x04, 0x04 + 30 * 8, 8 do
                    if
                        packet.data[offset + 3] == xi.recastID.ACTIVATE and
                        packetReader.readU16(packet.data, offset) == 0
                    then
                        ready = true
                    end
                end
            end
        end

        assert(ready, 'expected an ability recast packet with Activate ready')

        -- Activate was already ready, so there is nothing to send.
        for _, packet in ipairs(readyPup.packets:getIncoming()) do
            assert(packet.type ~= 0x119, 'expected no ability recast packet when Activate was already ready')
        end
    end)

    it('requires room for EXP at a pre-merit limit break', function()
        local leader = xi.test.world:spawnPlayer({ level = 75, zone = xi.zone.WEST_RONFAURE })
        local target = xi.test.world:spawnPlayer({ level = 50, zone = xi.zone.WEST_RONFAURE })
        leader.actions:inviteToParty(target)
        target.actions:acceptPartyInvite()
        target:setLevelCap(50)
        target:setLevel(50) -- The test helper leaves the player 1 EXP short of leveling.
        leader.actions:setLevelSync(target)
        leader.assert.no:hasEffect(xi.effect.LEVEL_SYNC)

        target:delExp(1)
        leader.actions:setLevelSync(target)
        leader.assert:hasEffect(xi.effect.LEVEL_SYNC)
    end)

    it('ends Level Sync when a member joins Campaign Battle', function()
        local leader = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 75, zone = xi.zone.WEST_RONFAURE })
        local target = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 20, zone = xi.zone.WEST_RONFAURE })

        leader.actions:inviteToParty(target)
        target.actions:acceptPartyInvite()
        leader.actions:setLevelSync(target)
        leader.assert:hasEffect(xi.effect.LEVEL_SYNC)

        target:addStatusEffect(xi.effect.ALLIED_TAGS, { origin = target })
        xi.test.world:skipTime(31)

        leader.assert.no:hasEffect(xi.effect.LEVEL_SYNC)
        target.assert.no:hasEffect(xi.effect.LEVEL_SYNC)
        target.assert:hasEffect(xi.effect.ALLIED_TAGS)
    end)

    it('keeps Level Sync when an unsynced member gets a restriction in another area', function()
        local leader = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 75 })
        local target = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 20 })
        local member = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 75 })
        for _, player in ipairs({ leader, target, member }) do
            player:gotoZone(xi.zone.WEST_RONFAURE)
        end

        for _, player in ipairs({ target, member }) do
            leader.actions:inviteToParty(player)
            player.actions:acceptPartyInvite()
        end

        member:gotoZone(xi.zone.EAST_RONFAURE)
        leader.actions:setLevelSync(target)
        leader.assert:hasEffect(xi.effect.LEVEL_SYNC)
        member.assert.no:hasEffect(xi.effect.LEVEL_SYNC)

        member:addStatusEffect(xi.effect.SJ_RESTRICTION, { origin = member })
        local sync = assert(leader:getStatusEffect(xi.effect.LEVEL_SYNC))
        assert(sync:getDuration() == 0, string.format('expected no countdown, duration=%d', sync:getDuration()))
        xi.test.world:skipTime(31)

        leader.assert:hasEffect(xi.effect.LEVEL_SYNC)
        target.assert:hasEffect(xi.effect.LEVEL_SYNC)
    end)

    it('keeps the remaining cap when either overlapping restriction wears off first', function()
        local leader = xi.test.world:spawnPlayer({ level = 75, zone = xi.zone.WEST_RONFAURE })
        local target = xi.test.world:spawnPlayer({ level = 20, zone = xi.zone.WEST_RONFAURE })
        local member = xi.test.world:spawnPlayer({ level = 75, zone = xi.zone.WEST_RONFAURE })
        for _, player in ipairs({ target, member }) do
            leader.actions:inviteToParty(player)
            player.actions:acceptPartyInvite()
        end

        leader.actions:setLevelSync(target)
        for _, player in ipairs({ leader, member }) do
            player:addStatusEffect(xi.effect.LEVEL_RESTRICTION, { power = 10, origin = player })
            assert(player:getMainLvl() == 10)
        end

        member:delStatusEffect(xi.effect.LEVEL_RESTRICTION)
        assert(member:getMainLvl() == 20)
        xi.test.world:skipTime(31)
        assert(member:getMainLvl() == 75)
        assert(leader:getMainLvl() == 10)
        leader:delStatusEffect(xi.effect.LEVEL_RESTRICTION)
        assert(leader:getMainLvl() == 75)
    end)

    it('keeps the level restriction a joiner already has and ends Level Sync', function()
        local leader = xi.test.world:spawnPlayer({ level = 75, zone = xi.zone.WEST_RONFAURE })
        local target = xi.test.world:spawnPlayer({ level = 20, zone = xi.zone.WEST_RONFAURE })
        local member = xi.test.world:spawnPlayer({ level = 75, zone = xi.zone.WEST_RONFAURE })
        leader.actions:inviteToParty(target)
        target.actions:acceptPartyInvite()
        leader.actions:setLevelSync(target)
        leader.assert:hasEffect(xi.effect.LEVEL_SYNC)

        member:addStatusEffect(xi.effect.LEVEL_RESTRICTION, { power = 30, origin = member })
        member:addStatusEffect(xi.effect.PROTECT, { power = 10, duration = 300, origin = member })
        member:setTP(1000)
        leader.actions:inviteToParty(member)
        member.actions:acceptPartyInvite()

        assert(member:getMainLvl() == 30 and member:getTP() == 1000)
        member.assert:hasEffect(xi.effect.PROTECT)
        member.assert.no:hasEffect(xi.effect.LEVEL_SYNC)
        xi.test.world:skipTime(31)
        leader.assert.no:hasEffect(xi.effect.LEVEL_SYNC)
        target.assert.no:hasEffect(xi.effect.LEVEL_SYNC)
    end)

    it('clears enhancements when a member returns to an active Level Sync area', function()
        local leader = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 75 })
        local target = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 20 })
        local member = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 75 })
        for _, player in ipairs({ leader, target, member }) do
            player:gotoZone(xi.zone.WEST_RONFAURE)
        end

        leader.actions:inviteToParty(target)
        target.actions:acceptPartyInvite()
        leader.actions:inviteToParty(member)
        member.actions:acceptPartyInvite()
        leader.actions:setLevelSync(target)
        member:addStatusEffect(xi.effect.FLURRY_II, { power = 15, duration = 300, origin = member })

        member:gotoZone(xi.zone.EAST_RONFAURE)
        member.assert.no:hasEffect(xi.effect.LEVEL_SYNC)
        member.assert:hasEffect(xi.effect.FLURRY_II)
        leader.assert:hasEffect(xi.effect.LEVEL_SYNC)
        member:setTP(1000)

        member:gotoZone(xi.zone.WEST_RONFAURE)
        xi.test.world:tick()
        member.assert:hasEffect(xi.effect.LEVEL_SYNC)
        member.assert.no:hasEffect(xi.effect.FLURRY_II)
        assert(member:getTP() == 0, string.format('expected TP reset, TP=%d', member:getTP()))
    end)

    it('shows the Level Sync flag to nearby players when a member returns to the area', function()
        local leader = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 75 })
        local target = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 20 })
        local member = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 75 })
        for _, player in ipairs({ leader, target, member }) do
            player:gotoZone(xi.zone.WEST_RONFAURE)
        end

        for _, player in ipairs({ target, member }) do
            leader.actions:inviteToParty(player)
            player.actions:acceptPartyInvite()
        end

        leader.actions:setLevelSync(target)
        member:gotoZone(xi.zone.EAST_RONFAURE)
        member.assert.no:hasEffect(xi.effect.LEVEL_SYNC)

        leader.packets:clear()
        member:gotoZone(xi.zone.WEST_RONFAURE)
        xi.test.world:tick()
        member.assert:hasEffect(xi.effect.LEVEL_SYNC)

        -- 0x067 type 0x02 is the char sync packet, and flag 0x04 at 0x10 is the Level Sync icon.
        local memberId = member:getID()
        local flagged = false
        for _, packet in ipairs(leader.packets:getIncoming()) do
            if
                packet.type == 0x067 and
                packet.data[0x04] == 0x02 and
                packetReader.readU32(packet.data, 0x08) == memberId and
                bit.band(packet.data[0x10], 0x04) ~= 0
            then
                flagged = true
            end
        end

        assert(flagged, 'expected a char sync packet with the Level Sync flag for the returning member')
    end)

    -- Exp is handed out one member at a time, so the target can level before the rest of the party on the same kill
    it('raises a member who levels up right after the sync target', function()
        local target = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 21, zone = xi.zone.WEST_RONFAURE })
        local member = xi.test.world:spawnPlayer({ job = xi.job.SAM, level = 21, zone = xi.zone.WEST_RONFAURE })
        member:setPos(target:getXPos(), target:getYPos(), target:getZPos())

        target.actions:inviteToParty(member)
        member.actions:acceptPartyInvite()
        target.actions:setLevelSync(target)

        target:addExp(20000)
        member:addExp(20000)

        assert(target:getMainLvl() == 22, string.format('expected target to reach 22, level=%d', target:getMainLvl()))
        assert(member:getMainLvl() == 22, string.format('expected member to follow the sync to 22, level=%d', member:getMainLvl()))
    end)

    it('keeps a charmed pet, enhancements and TP when the sync level goes up', function()
        local target = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 21, zone = xi.zone.WEST_RONFAURE })
        local member = xi.test.world:spawnPlayer({ job = xi.job.BST, level = 21, zone = xi.zone.WEST_RONFAURE })
        member:setPos(target:getXPos(), target:getYPos(), target:getZPos())

        target.actions:inviteToParty(member)
        member.actions:acceptPartyInvite()
        target.actions:setLevelSync(target)
        local rabbit = member.entities:get('Wild_Rabbit')
        assert(rabbit)
        member.entities:moveTo(rabbit)
        member:charm(rabbit, 600)
        assert(rabbit:isCharmed())
        member:addStatusEffect(xi.effect.PROTECT, { power = 10, duration = 300, origin = member })
        target:setTP(1000)
        member:setTP(1000)

        target:addExp(20000)
        member:addExp(20000)

        assert(member:getMainLvl() == 22)
        assert(target:getTP() == 1000)
        assert(member:getTP() == 1000)
        assert(rabbit:isCharmed() and member:getPet():getID() == rabbit:getID())
        member.assert:hasEffect(xi.effect.PROTECT)
    end)
end)
