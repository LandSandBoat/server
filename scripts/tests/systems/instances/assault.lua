local assaultHelper = require('scripts.tests.helpers.assault')
local instances     = require('scripts.tests.helpers.instances')
local packetReader  = require('scripts.tests.helpers.packet_reader')
local zoning        = require('scripts.tests.helpers.zoning')

describe('Requiem', function()
    ---@type CClientEntityPair
    local player

    before_each(function()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.CAEDARVA_MIRE, level = 75 })
        player:addAssault(xi.assault.mission.REQUIEM)
        player:addKeyItem(xi.keyItem.PERIQIA_ASSAULT_ORDERS)
        player:addKeyItem(xi.keyItem.ASSAULT_ARMBAND)
        xi.test.world:setSetting('main.ASSAULT_MINIMUM', 1)
    end)

    -- The two lowest bits of the option choose the level cap, those above the first 18 the entry in the menu.
    local function enter(capIndex)
        player.entities:gotoAndTrigger('_273')
        player.events:update(143, bit.lshift(1, 18) + capIndex)
        instances.awaitCreation(player, xi.zone.PERIQIA, 'requiem')
        player.events:finish(143, 4)

        return instances.arrive(player, xi.zone.PERIQIA)
    end

    it('turns away a player without an armband', function()
        player:delKeyItem(xi.keyItem.ASSAULT_ARMBAND)
        player.entities:gotoAndTrigger('_273')
        player.events:expectNotInEvent()
    end)

    it('counts only those who go in for the smallest party', function()
        local friend = xi.test.world:spawnPlayer({ zone = xi.zone.CAEDARVA_MIRE, level = 75 })
        player.actions:inviteToParty(friend)
        friend.actions:acceptPartyInvite()
        friend:setPos(0, 0, 0, 0, xi.zone.AHT_URHGAN_WHITEGATE)
        xi.test.world:tick()
        friend.assert:inZone(xi.zone.AHT_URHGAN_WHITEGATE)
        assert(player:getPartySize() == 2, 'Not in a party')

        xi.test.world:setSetting('main.ASSAULT_MINIMUM', 2)
        player.entities:gotoAndTrigger('_273')
        player.events:update(143, bit.lshift(1, 18))
        xi.test.world:tick(xi.tick.TIME)
        assert(not player:getInstance(), 'Went in alone')
    end)

    it('leaves the leader the armband when they back out', function()
        player.entities:gotoAndTrigger('_273')
        player.events:update(143, bit.lshift(1, 18))
        instances.awaitCreation(player, xi.zone.PERIQIA, 'requiem')
        player.events:finish(143, utils.EVENT_CANCELLED_OPTION)
        player.assert:hasKI(xi.keyItem.ASSAULT_ARMBAND)
        assert(player:getCharVar('Assault_Armband') == 0, 'Paid as a leader next time')
    end)

    -- A friend keeps the run open while the player logs back in.
    it('pays once, and the same orders do not open it again', function()
        local instance = enter(0)
        local friend   = xi.test.world:spawnPlayer({ zone = xi.zone.CAEDARVA_MIRE, level = 75 })
        friend:setInstance(instance)
        friend:setPos(0, 0, 0, 0, xi.zone.PERIQIA)
        instances.arrive(friend, xi.zone.PERIQIA)

        local rune = assert(GetNPCByID(zones[xi.zone.PERIQIA].npc.RUNE_OF_RELEASE, instance))
        instance:complete()
        player.entities:gotoAndTrigger(rune)
        friend.entities:gotoAndTrigger(rune)
        player.events:finish(100, 1)
        local paid = player:getAssaultPoint(xi.assault.assaultArea.PERIQIA)
        assert(paid > 100, 'Not paid')

        -- They had the menu open too.
        friend.events:finish(100, 1)
        assert(player:getAssaultPoint(xi.assault.assaultArea.PERIQIA) == paid, 'Paid twice')

        player.network:drain()
        zoning.zoneOut(player, xi.zone.PERIQIA)
        player.network:zoneIn()
        player.assert:inZone(xi.zone.CAEDARVA_MIRE)

        player:addKeyItem(xi.keyItem.ASSAULT_ARMBAND)
        player.entities:gotoAndTrigger('_273')
        player.events:expectNotInEvent()
    end)

    it('takes the armband and pays the entry points', function()
        enter(0)
        player.assert.no:hasKI(xi.keyItem.ASSAULT_ARMBAND)
        assert(player:getCharVar('assaultEntered') == xi.assault.mission.REQUIEM)
        assert(player:getAssaultPoint(xi.assault.assaultArea.PERIQIA) == 100)
    end)

    it('lowers the mobs with the level cap', function()
        local ID       = zones[xi.zone.PERIQIA]
        local instance = enter(1)
        assert(instance:getLevelCap() == 70, string.format('The cap is %d', instance:getLevelCap()))

        local level = GetMobByID(ID.mob.PUTRID_IMMORTAL_GUARD, instance):getMainLvl()
        assert(level <= 75, string.format('The guard is level %d', level))

        assert(player:getMainLvl() == 70, string.format('The player is level %d', player:getMainLvl()))
    end)

    it('shows Level Restriction without a level cap too', function()
        local level = GetMobByID(zones[xi.zone.PERIQIA].mob.PUTRID_IMMORTAL_GUARD, enter(0)):getMainLvl()
        player.assert:hasEffect(xi.effect.LEVEL_RESTRICTION)
        assert(player:getMainLvl() == 75, string.format('The player is level %d', player:getMainLvl()))
        assert(level > 75, string.format('The guard is level %d', level))
    end)

    it('leaves a capped player who logs back in the buffs they got inside', function()
        enter(1)
        player:addStatusEffect(xi.effect.PROTECT, { power = 20, duration = 1800, origin = player })
        player.network:drain()
        zoning.zoneOut(player, xi.zone.PERIQIA)
        player.network:zoneIn()
        player.assert:inZone(xi.zone.PERIQIA)
        player.assert:hasEffect(xi.effect.PROTECT)
        assert(player:getMainLvl() == 70, string.format('The player is level %d', player:getMainLvl()))
    end)

    it('is won with the undead dead, even with the wyverns alive', function()
        local instance = enter(0)
        local undead   = {}
        for _, mob in pairs(instance:getMobs()) do
            if mob:getName() ~= 'Draugars_Wyvern' then
                table.insert(undead, mob)
            end
        end

        assert(#undead == 18, string.format('%d undead', #undead))
        assaultHelper.killAll(player, instance, undead)
        assert(instance:completed(), 'Not won')
        player.events:expectNotInEvent()
    end)

    it('has one unappraised item in the lockbox', function()
        local instance = enter(0)
        local lockbox  = assert(GetNPCByID(zones[xi.zone.PERIQIA].npc.ANCIENT_LOCKBOX, instance))

        local function countItems()
            local count = 0
            for _, itemId in ipairs({ xi.item.UNAPPRAISED_BOX, xi.item.UNAPPRAISED_GLOVES, xi.item.UNAPPRAISED_POLEARM, xi.item.UNAPPRAISED_AXE }) do
                count = count + player:getItemCount(itemId)
            end

            return count
        end

        instance:complete()
        player.entities:gotoAndTrigger(lockbox)
        assert(countItems() == 1, string.format('Got %d items', countItems()))
        player.entities:gotoAndTrigger(lockbox)
        assert(countItems() == 1, 'The lockbox opened twice')
    end)

    it('plays the exit event when it fails', function()
        enter(0):fail()
        player.events:expect({ eventId = 102 })
        player.assert:inZone(xi.zone.CAEDARVA_MIRE)
        assert(player:getCharVar('AssaultFailed') == 1)
    end)

    it('is lost for a player who warps out', function()
        enter(0)
        player:setPos(0, 0, 0, 0, xi.zone.AHT_URHGAN_WHITEGATE)
        xi.test.world:tick()
        player.assert:inZone(xi.zone.AHT_URHGAN_WHITEGATE)
        assert(player:getCharVar('AssaultFailed') == 1 and player:getCharVar('assaultEntered') == 0, 'Not lost')
    end)

    it('is not lost for a player who logs out', function()
        enter(0)
        player.network:drain()
        zoning.zoneOut(player, xi.zone.PERIQIA)
        player.network:zoneIn()
        player.assert:inZone(xi.zone.PERIQIA)
        assert(player:getCharVar('AssaultFailed') == 0 and player:getCharVar('assaultEntered') == xi.assault.mission.REQUIEM, 'Lost')
    end)

    it('does not pay for an answer at the Rune of Release that comes too late', function()
        local instance = enter(0)
        instance:complete()
        player.entities:gotoAndTrigger(assert(GetNPCByID(zones[xi.zone.PERIQIA].npc.RUNE_OF_RELEASE, instance)))
        xi.test.world:skipTime(instance:getTimeLimit())
        player.events:finish(100, 1)
        assert(player:getAssaultPoint(xi.assault.assaultArea.PERIQIA) == 100, 'Paid')
        player.events:expect({ eventId = 102 })
        player.assert:inZone(xi.zone.CAEDARVA_MIRE)
    end)

    it('is lost when nobody ends it at the Rune of Release in time', function()
        local instance = enter(0)
        player:setUnkillable(true)
        instance:complete()
        xi.test.world:skipTime(instance:getTimeLimit())
        assert(packetReader.saidMessage(player, zones[xi.zone.PERIQIA].text.MISSION_FAILED), 'Not told before the exit event')
        player.events:expect({ eventId = 102 })
        player.assert:inZone(xi.zone.CAEDARVA_MIRE)
        assert(player:getCharVar('AssaultFailed') == 1, 'Not lost')
        assert(player:getAssaultPoint(xi.assault.assaultArea.PERIQIA) == 100, 'Paid for it')
    end)
end)

describe('Shades of Vengeance', function()
    it('is won with three dead and sends each player out when their event ends', function()
        local leader = xi.test.world:spawnPlayer({ zone = xi.zone.CAEDARVA_MIRE, level = 75 })
        local member = xi.test.world:spawnPlayer({ zone = xi.zone.CAEDARVA_MIRE, level = 75 })
        for _, player in ipairs({ leader, member }) do
            player:addMission(xi.mission.log_id.TOAU, xi.mission.id.toau.SHADES_OF_VENGEANCE)
            player:addKeyItem(xi.keyItem.PERIQIA_ASSAULT_AREA_ENTRY_PERMIT)
            player.entities:moveTo('_273')
        end

        leader.actions:inviteToParty(member)
        member.actions:acceptPartyInvite()

        -- It is the second entry in the menu. The first one is for assaults.
        leader.entities:gotoAndTrigger('_273')
        leader.events:update(143, bit.lshift(1, 18))
        xi.test.world:tick(xi.tick.TIME)
        assert(not leader:getInstance(), 'The first entry led somewhere')

        leader.events:update(143, bit.lshift(2, 18))
        instances.awaitCreation(leader, xi.zone.PERIQIA, 'shades_of_vengeance')
        leader.events:finish(143, 4)

        local instance = assert(instances.arrive(leader, xi.zone.PERIQIA))
        assert(instances.countAlive(instance) == 10, string.format('%d are up', instances.countAlive(instance)))

        for index, mob in ipairs(instance:getMobs()) do
            if index <= 3 then
                assert(not instance:completed(), 'Won too early')
                leader:claimAndKillMob(mob)
            end
        end

        assert(instance:completed(), 'Not won')
        leader.events:expect({ eventId = 102 })
        leader.assert:inZone(xi.zone.CAEDARVA_MIRE)
        member.assert:inZone(xi.zone.PERIQIA)
        assert(leader:getMissionStatus(xi.mission.log_id.TOAU) == 1, 'The mission did not go on')

        member.events:expect({ eventId = 102 })
        member.assert:inZone(xi.zone.CAEDARVA_MIRE)
    end)
end)

describe('Assaults', function()
    ---@type CClientEntityPair
    local player

    local function enter(name, capIndex)
        local instance
        player, instance = assaultHelper.enter(name, capIndex)

        return instance
    end

    local findAlive = assaultHelper.findAlive

    local function killAll(instance, mobs)
        assaultHelper.killAll(player, instance, mobs)
    end

    it('report what is wrong with an assault', function()
        local function loads(name, field, value)
            local tested = InstanceAssault:new(
            {
                suggestedLevel = 70,
                points         = 1000,
                releaseGrid    = 'F-9',
                runeOfRelease  = { 1, 2, 3, 0 },
                ancientLockbox = { 1, 2, 3, 0 },
                loot           = { appraisalReward = { { { itemId = xi.item.UNAPPRAISED_BOX, weight = 1 } } }, bonusLoot = {} },
            })

            tested.name   = name
            tested.groups = {}

            if field then
                tested[field] = value
            end

            return (pcall(tested.run, tested, 'onLoad'))
        end

        assert(loads('requiem'), 'Nothing is wrong')
        assert(not loads('requiems'), 'No such assault')
        assert(not loads('requiem', 'releaseGrid', 'F9'), 'No grid')
        assert(not loads('requiem', 'loot', { bonusLoot = {} }), 'No appraisalReward')
        assert(not loads('requiem', 'loot', { appraisalReward = {}, bonusLoot = { { { itemId = nil, weight = 1 } } } }), 'An item that does not exist')
    end)

    it('keep their level cap when they are experimental', function()
        local instance = enter('troll_fugitives', 3)
        local content  = GetCachedInstanceScript(xi.zone.LEBROS_CAVERN, 'troll_fugitives')
        local troll    = content:find(instance, 'Broken_Troll_Soldier')

        content.experimental = true
        DespawnMob(troll:getID(), instance)
        instances.wait(5)
        SpawnMob(troll:getID(), instance)
        content.experimental = nil

        assert(troll:getMainLvl() > 75 and troll:getMainLvl() < 140, string.format('Level %d', troll:getMainLvl()))
    end)

    for zoneId, area in pairs(assaultHelper.areas) do
        for _, name in ipairs(area.names) do
            it(string.format('%s pays and lets the player out at the Rune of Release', name), function()
                local instance = enter(name)
                local rune     = assert(GetNPCByID(zones[zoneId].npc.RUNE_OF_RELEASE, instance))
                local assault  = GetCachedInstanceScript(zoneId, name)
                local paidIn   = xi.assault.missionToArea[assault:getAssaultId()]
                assert(rune:getStatus() ~= xi.status.NORMAL, 'The rune is out at the start')
                assert(#assault.loot.appraisalReward == 1, 'The lockbox has no unappraised item')

                instance:complete()
                player.entities:gotoAndTrigger(rune)
                player.events:finish(100, 1)

                -- The leader gets 10% more and a first win 50% more.
                local paid = player:getAssaultPoint(paidIn)
                assert(paid == math.floor(assault.points * 1.1 * 1.5), string.format('Paid %d', paid))
                player.events:expect({ eventId = 102 })
                player.assert:inZone(area.entrance.zone)
            end)

            it(string.format('%s lowers its mobs with the level cap', name), function()
                local instance = enter(name, 3)
                local mobs     = findAlive(instance, '')
                for _, mob in ipairs(mobs) do
                    assert(mob:getMainLvl() <= 60, string.format('%s is level %d', mob:getName(), mob:getMainLvl()))
                end

                assert(#mobs > 0 or name == 'desperately_seeking_cephalopods', 'No mob is up')
            end)
        end
    end

    it('Leujaoam Cleansing is won by killing the worms', function()
        local instance = enter('leujaoam_cleansing')
        local worms    = findAlive(instance, 'Leujaoam_Worm')
        assert(#worms == 15, string.format('%d worms', #worms))

        killAll(instance, worms)
        assert(instance:completed(), 'Not won')
    end)

    it('Troll Fugitives is won by killing the trolls', function()
        local instance = enter('troll_fugitives')
        local trolls   = findAlive(instance, 'Broken_Troll_Soldier')
        assert(#trolls == 15, string.format('%d trolls', #trolls))

        killAll(instance, trolls)
        assert(instance:completed(), 'Not won')
    end)

    it('Wamoura Farm Raid is won by killing the wamouracampas', function()
        local instance = enter('wamoura_farm_raid')
        local campas   = findAlive(instance, 'Ranch_Wamouracampa')
        assert(#campas == 17, string.format('%d wamouracampas', #campas))

        killAll(instance, campas)
        assert(instance:completed(), 'Not won')
    end)

    it('Preemptive Strike does not need the puks killed', function()
        local instance     = enter('preemptive_strike')
        local executioners = findAlive(instance, 'Mamool_Ja_Executioner')
        assert(#executioners == 13, string.format('%d executioners', #executioners))

        killAll(instance, executioners)
        assert(#findAlive(instance, 'Puk_Executioner') == 7, 'The puks are gone')
        assert(instance:completed(), 'Not won')
    end)

    it('Extermination raises one of the carrion as undead', function()
        local instance = enter('extermination')
        local carrion  = findAlive(instance, 'Carrion')
        assert(#carrion == 20, string.format('%d carrion', #carrion))
        assert(#findAlive(instance, 'Undead') == 0, 'An undead is up at the start')

        killAll(instance, carrion)
        assert(not instance:completed(), 'Won with the undead alive')

        local undead = findAlive(instance, 'Undead')
        assert(#undead == 1, string.format('%d undead', #undead))

        killAll(instance, undead)
        assert(instance:completed(), 'Not won')
    end)

    it('Excavation Duty is won by breaking the five rocks', function()
        local ID       = zones[xi.zone.LEBROS_CAVERN]
        local instance = enter('excavation_duty')
        local rocks    = {}
        for offset = 1, 9, 2 do
            table.insert(rocks, GetMobByID(ID.mob.BRITTLE_ROCK + offset, instance))
        end

        killAll(instance, rocks)
        assert(instance:completed(), 'Not won')
        assert(GetNPCByID(ID.npc._jr1, instance):getAnimation() == xi.animation.OPEN_DOOR, 'The way is still shut')
        assert(#findAlive(instance, 'Volcanic_Bomb') == 8, 'The bombs are gone')
    end)

    it('Golden Salvage is won by opening the chest with the figurehead', function()
        local ID       = zones[xi.zone.ILRUSI_ATOLL]
        local instance = enter('golden_salvage')
        local chestId  = instance:getLocalVar('[Chest]NonMimicId')
        assert(#findAlive(instance, 'Cursed_Chest') == 12, 'Not every chest is out')

        local mimic = assert(GetMobByID(chestId == ID.mob.CURSED_CHEST and chestId + 1 or ID.mob.CURSED_CHEST, instance))
        player.entities:gotoAndTrigger(mimic)
        xi.test.world:skipTime(30)
        assert(mimic:getLocalVar('[Chest]Revealed') == 1, 'The mimic did not show itself')
        assert(not instance:completed(), 'A mimic won the run')

        player:claimAndKillMob(mimic)
        player.entities:gotoAndTrigger(assert(GetMobByID(chestId, instance)))
        xi.test.world:skipTime(15)
        assert(not instance:completed(), 'Won before the chest is gone')
        xi.test.world:skipTime(10)
        assert(instance:completed(), 'Not won')
    end)

    it('Imperial Agent Rescue is won by finding the agent', function()
        local ID       = zones[xi.zone.MAMOOL_JA_TRAINING_GROUNDS]
        local instance = enter('imperial_agent_rescue')
        local agent    = assert(GetNPCByID(ID.npc.BRUJEEL, instance))
        local hatchId  = instance:getLocalVar('brujeelHatch')
        assert(#findAlive(instance, 'Mamool_Ja_Warder') == 11, 'Not every warder is up')
        assert(#findAlive(instance, 'Dilapidated_Gate') == 3, 'Not every gate is up')

        player.entities:gotoAndTrigger(assert(GetNPCByID(hatchId, instance)))
        assert(instance:getLocalVar('brujeelHatch') == hatchId, 'It opened behind its gate')

        for _, gate in ipairs(findAlive(instance, 'Dilapidated_Gate')) do
            gate:setHP(0)
        end

        for _, id in ipairs({ ID.npc._JUL, ID.npc._JUM, ID.npc._JUN }) do
            if id ~= hatchId then
                player.entities:gotoAndTrigger(assert(GetNPCByID(id, instance)))
            end
        end

        xi.test.world:skipTime(40)
        assert(agent:getStatus() ~= xi.status.NORMAL, 'The agent is behind the wrong hatch')
        assert(not instance:completed(), 'An empty room won the run')

        player.entities:gotoAndTrigger(assert(GetNPCByID(hatchId, instance)))
        xi.test.world:skipTime(5)
        assert(agent:getStatus() == xi.status.NORMAL, 'The agent did not come out')
        assert(not instance:completed(), 'Won before the agent left')
        xi.test.world:skipTime(30)
        assert(instance:completed(), 'Not won')
    end)

    describe('Seagull Grounded', function()
        -- Runs up to the time limit in steps of 400 ms. The player stays with the prisoner for the first steps given.
        local function escort(instance, escortedSteps)
            local excaliace = assert(GetMobByID(zones[xi.zone.PERIQIA].mob.EXCALIACE, instance))
            local offset    = GetSystemTime() - xi.test.world:getSteadyTime()

            -- The simulation only moves the steady clock.
            stub('GetSystemTime', function()
                return math.floor(offset + xi.test.world:getSteadyTime())
            end)

            for step = 1, 4400 do
                if instance:completed() or instance:failed() then
                    break
                end

                if step <= escortedSteps then
                    player:setPos(excaliace:getXPos() + 4, excaliace:getYPos(), excaliace:getZPos())
                end

                xi.test.world:tick()
            end

            -- He is done walking, so the run did not just run out of time.
            assert(excaliace:getLocalVar('state') == 5, 'He is still on his way')
        end

        it('is won by escorting the prisoner to the holding area', function()
            local instance = enter('seagull_grounded')
            assert(#findAlive(instance, 'Debaucher') == 3, 'Not every Debaucher is up')
            for _, mob in pairs(instance:getMobs()) do
                if mob:getName() ~= 'Excaliace' then
                    DespawnMob(mob:getID(), instance)
                end
            end

            escort(instance, 4400)

            assert(instance:completed(), 'Not won')
        end)

        it('is lost when the prisoner gets away', function()
            local instance = enter('seagull_grounded')

            escort(instance, 12)

            assert(instance:failed(), 'Not lost')
            player.events:expect({ eventId = 102 })
            player.assert:inZone(xi.zone.CAEDARVA_MIRE)
        end)
    end)
end)
