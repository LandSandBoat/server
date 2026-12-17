local packetReader = require('scripts.tests.helpers.packet_reader')

describe('Wings of the Goddess', function()
    ---@type CClientEntityPair
    local player

    --
    -- Setup
    --

    before_each(function()
        player = xi.test.world:spawnPlayer()
        player:setLevel(99)

        -- Mission conflicts
        player:addMission(xi.mission.log_id.ASA, xi.mission.id.asa.BURGEONING_DREAD)
        player:addMission(xi.mission.log_id.ACP, xi.mission.id.acp.A_CRYSTALLINE_PROPHECY_FIN)
        player:addMission(xi.mission.log_id.ROV, xi.mission.id.rov.A_RHAPSODY_FOR_THE_AGES)
        player:addMission(xi.mission.log_id.SOA, xi.mission.id.soa.ABOMINATION)
    end)

    --
    -- Missions
    --

    describe('01 - Cavernous Maws', function()
        local presentMawZones = {
            ['Batallia Downs']       = xi.zone.BATALLIA_DOWNS,
            ['Rolanberry Fields']    = xi.zone.ROLANBERRY_FIELDS,
            ['Sauromugue Champaign'] = xi.zone.SAUROMUGUE_CHAMPAIGN,
        }

        local pastMawZones = set{
            xi.zone.BATALLIA_DOWNS_S,
            xi.zone.ROLANBERRY_FIELDS_S,
            xi.zone.SAUROMUGUE_CHAMPAIGN_S,
        }

        local playerIsInPastMawZone = function()
            return pastMawZones[player:getZoneID()] ~= nil
        end

        local cavernousMawsMissionBody = function(zoneId)
            player:addMission(xi.mission.log_id.WOTG, xi.mission.id.wotg.CAVERNOUS_MAWS)

            player:gotoZone(zoneId)
            player.entities:gotoAndTrigger('Cavernous_Maw', { eventId = 500 })

            player.assert:hasMission(xi.mission.log_id.WOTG, xi.mission.id.wotg.BACK_TO_THE_BEGINNING)
            player.assert:hasKI(xi.keyItem.PURE_WHITE_FEATHER)
            assert(playerIsInPastMawZone())
        end

        for zoneName, zoneId in pairs(presentMawZones) do
            it(fmt('should trigger the Maw in {}, get the CS, and be sent to a random Maw zone in the past', zoneName), function()
                cavernousMawsMissionBody(zoneId)
            end)
        end
    end)

    describe('14 - A Nation on the Brink', function()
        local ID = zones[xi.zone.EVERBLOOM_HOLLOW]

        local groupSize     = 5
        local rongeloutsId  = ID.mob.ANOTB.ALLIES
        local zazargId      = ID.mob.ANOTB.ALLIES + 1
        local romaaMihgoId  = ID.mob.ANOTB.ALLIES + 2
        local lastAllyId    = ID.mob.ANOTB.GWAJBOJ - 1
        local lastBeastmanId = ID.mob.ANOTB.YAGUDO_WEST + groupSize - 1

        ---@return CBaseEntity
        local function getRawInstanceMob(mobId)
            local mob = GetMobByID(mobId, player:getInstance())
            assert(mob, string.format('Missing instance mob %d', mobId))

            return mob
        end

        ---@return CTestEntity
        local function getInstanceMob(mobId)
            return player.entities:get(getRawInstanceMob(mobId))
        end

        ---@return CInstance
        local function getInstance()
            local instance = player:getInstance()
            assert(instance, 'The player should be in the battle')

            return instance
        end

        local function killMobs(first, last)
            for mobId = first, last do
                player:claimAndKillMob(getInstanceMob(mobId))
            end
        end

        -- The first update asks for the instance, and the second enters once it has loaded.
        local function enterBattle()
            player:gotoZone(xi.zone.BATALLIA_DOWNS_S)
            player.entities:gotoAndTrigger('Underpass_Hatch')
            player.events:update(204, 0)
            xi.test.world:tick(xi.tick.TIME)
            player.events:update(204, 0)
            player.events:finish(204, 4)
            xi.test.world:tick()
        end

        local function killEveryBeastman()
            killMobs(ID.mob.ANOTB.ORCS_WEST, lastBeastmanId)
            xi.test.world:skipTime(1)
        end

        local function lastEventParam()
            return packetReader.lastEventStart(player).params[0]
        end

        -- True when the speaker said the message since the last clear.
        local function said(speakerId, messageId)
            for _, packet in ipairs(player.packets:getIncoming()) do
                if
                    packet.type == 0x036 and
                    packetReader.readU32(packet.data, 0x04) == speakerId and
                    bit.band(packetReader.readU16(packet.data, 0x0A), 0x7FFF) == messageId
                then
                    return true
                end
            end

            return false
        end

        local function skipSeconds(seconds)
            for _ = 1, seconds do
                xi.test.world:skipTime(1)
            end
        end

        before_each(function()
            player:addMission(xi.mission.log_id.WOTG, xi.mission.id.wotg.A_NATION_ON_THE_BRINK)
            player:setMissionStatus(xi.mission.log_id.WOTG, 1)
            player:addKeyItem(xi.keyItem.UNDERPASS_HATCH_KEY)
        end)

        it('replaces a lost hatch key at the Bulwark Gate', function()
            player:delKeyItem(xi.keyItem.UNDERPASS_HATCH_KEY)
            player:gotoZone(xi.zone.SAUROMUGUE_CHAMPAIGN_S)
            player.entities:gotoAndTrigger('Bulwark_Gate', { eventId = 6 })

            player.assert:hasKI(xi.keyItem.UNDERPASS_HATCH_KEY)
        end)

        it('plays the hatch cutscene before the battle is unlocked', function()
            player:setMissionStatus(xi.mission.log_id.WOTG, 0)
            player:gotoZone(xi.zone.BATALLIA_DOWNS_S)
            player.entities:gotoAndTrigger('Underpass_Hatch', { eventId = 3 })

            assert(player:getMissionStatus(xi.mission.log_id.WOTG) == 1, 'The cutscene should unlock the battle')
        end)

        it('enters the battle, takes the key, lends the map and strips buffs', function()
            player:addStatusEffect(xi.effect.PROTECT, { power = 10, duration = 300, origin = player })
            enterBattle()

            player.assert:inZone(xi.zone.EVERBLOOM_HOLLOW)
                :hasKI(xi.keyItem.MAP_OF_EVERBLOOM_HOLLOW)
            player.assert.no:hasKI(xi.keyItem.UNDERPASS_HATCH_KEY)
            player.assert.no:hasEffect(xi.effect.PROTECT)
        end)

        it('lets only the leader open the hatch, then brings a veteran member in', function()
            player:gotoZone(xi.zone.BATALLIA_DOWNS_S)

            local member = xi.test.world:spawnPlayer({ zone = xi.zone.BATALLIA_DOWNS_S })
            member:addMission(xi.mission.log_id.WOTG, xi.mission.id.wotg.A_NATION_ON_THE_BRINK)
            member:completeMission(xi.mission.log_id.WOTG, xi.mission.id.wotg.A_NATION_ON_THE_BRINK)

            local hatchPos = player.entities:get('Underpass_Hatch'):getPos()
            member:setPos(hatchPos.x, hatchPos.y, hatchPos.z)
            player.actions:inviteToParty(member)
            member.actions:acceptPartyInvite()

            member.entities:gotoAndTrigger('Underpass_Hatch')
            assert(not member:isInEvent(), 'A member should not open the hatch')

            member.packets:clear()
            player.entities:gotoAndTrigger('Underpass_Hatch')
            player.events:update(204, 0)
            xi.test.world:tick(xi.tick.TIME)
            player.events:update(204, 0)

            local memberEvent = packetReader.lastEventStart(member).eventId
            assert(memberEvent == 201, string.format('Member got event %d', memberEvent))

            player.events:finish(204, 4)
            xi.test.world:tick()
            member.assert:inZone(xi.zone.EVERBLOOM_HOLLOW)
        end)

        it('marches each column off at its own time', function()
            enterBattle()
            player.packets:clear()

            xi.test.world:skipTime(114)
            assert(said(rongeloutsId, ID.text.RONGELOUTS_MARCH), 'Rongelouts should call the march')
            assert(getInstanceMob(rongeloutsId):isFollowingPath(), 'Rongelouts should be marching')
            assert(not said(romaaMihgoId, ID.text.ROMAA_MIHGO_MARCH), 'Romaa Mihgo should still be in camp')

            xi.test.world:skipTime(10)
            assert(said(zazargId, ID.text.ZAZARG_MARCH), 'Zazarg should call the march')
            assert(said(romaaMihgoId, ID.text.ROMAA_MIHGO_MARCH), 'Romaa Mihgo should call the march')
            assert(getInstanceMob(romaaMihgoId):isFollowingPath(), 'Romaa Mihgo should be marching')
        end)

        it('holds a column in camp to fight a beastman that comes close', function()
            enterBattle()

            local rongelouts = getInstanceMob(rongeloutsId)
            local campPos    = rongelouts:getPos()

            getInstanceMob(ID.mob.ANOTB.ORCS_WEST):setPos(campPos.x + 3, campPos.y, campPos.z)
            for _ = 1, 15 do
                if rongelouts:isEngaged() then
                    break
                end

                xi.test.world:skipTime(1)
            end

            assert(rongelouts:isEngaged(), 'Rongelouts should be fighting the orc')

            player.packets:clear()
            xi.test.world:skipTime(120)
            assert(not said(rongeloutsId, ID.text.RONGELOUTS_MARCH), 'Rongelouts should hold the march')
            assert(not rongelouts:isFollowingPath(), 'Rongelouts should stay in camp')
        end)

        it('walks a column on to the next group once its vanguard is wiped', function()
            enterBattle()

            local rongelouts = getInstanceMob(rongeloutsId)

            -- As if Rongelouts had marched to the end of his route.
            getInstance():setLocalVar('Departed1', 1)
            killMobs(ID.mob.ANOTB.ORCS_WEST, ID.mob.ANOTB.ORCS_WEST + groupSize - 1)
            rongelouts:setPos(-45.3, 10.5, -138.0)
            xi.test.world:skipTime(1)
            assert(rongelouts:isFollowingPath(), 'Rongelouts should set off for the orc reserve')

            local startPos = rongelouts:getPos()
            skipSeconds(10)

            -- The reserve is to the north, along the road back past the vanguard's route.
            local northward = rongelouts:getPos().z - startPos.z
            assert(northward > 2, string.format('Rongelouts went %.1f north', northward))
        end)

        it('sends a reserve once its own vanguard is wiped', function()
            enterBattle()

            local orcReserve    = getInstanceMob(ID.mob.ANOTB.ORCS_EAST)
            local quadavReserve = getInstanceMob(ID.mob.ANOTB.QUADAVS_SOUTH)
            local orcStartX     = orcReserve:getPos().x
            local quadavStart   = quadavReserve:getPos()

            killMobs(ID.mob.ANOTB.ORCS_WEST, ID.mob.ANOTB.ORCS_WEST + groupSize - 1)
            skipSeconds(25)

            -- The route heads west, further than a roam would take it.
            local movedX = orcStartX - orcReserve:getPos().x
            assert(movedX > 15, string.format('Orc reserve moved %.1f west', movedX))

            local quadavPos = quadavReserve:getPos()
            local quadavMoved = math.sqrt((quadavPos.x - quadavStart.x) ^ 2 + (quadavPos.z - quadavStart.z) ^ 2)
            assert(quadavMoved < 15, string.format('Quadav reserve moved %.1f with its vanguard alive', quadavMoved))
        end)

        it('keeps a captain alive against the beastmen but not against Gwajboj or slip damage', function()
            enterBattle()

            local rongelouts = getRawInstanceMob(rongeloutsId)
            local zazarg     = getRawInstanceMob(zazargId)

            rongelouts:takeDamage(rongelouts:getHP() + 100, getRawInstanceMob(ID.mob.ANOTB.ORCS_WEST))
            assert(rongelouts:getHP() == 1, string.format('Rongelouts has %d HP after the orc', rongelouts:getHP()))

            rongelouts:delHP(rongelouts:getHP())
            assert(rongelouts:getHP() == 0, 'Slip damage should finish Rongelouts')

            zazarg:takeDamage(zazarg:getHP() + 100, getRawInstanceMob(ID.mob.ANOTB.GWAJBOJ))
            assert(zazarg:getHP() == 0, 'Gwajboj should be able to kill Zazarg')
        end)

        it('has the captains call out their special moves', function()
            enterBattle()

            local romaa   = getInstanceMob(romaaMihgoId)
            local campPos = romaa:getPos()
            local yagudo  = getRawInstanceMob(ID.mob.ANOTB.YAGUDO_SOUTH)
            local quadav  = getRawInstanceMob(ID.mob.ANOTB.QUADAVS_NORTH)

            -- Their lines only reach players within 50 yalms.
            player:setPos(campPos.x, campPos.y, campPos.z)
            yagudo:setPos(campPos.x + 3, campPos.y, campPos.z)
            quadav:setPos(campPos.x - 3, campPos.y, campPos.z)
            for _ = 1, 15 do
                if romaa:isEngaged() then
                    break
                end

                xi.test.world:skipTime(1)
            end

            assert(romaa:isEngaged(), 'Romaa Mihgo should be fighting the yagudo')

            player.packets:clear()
            romaa:useMobAbility(xi.mobSkill.COBRA_CLAMP_2386, yagudo)
            getInstanceMob(zazargId):useMobAbility(xi.mobSkill.ORBITAL_EARTHREND, quadav)
            xi.test.world:skipTime(2)
            assert(said(romaaMihgoId, ID.text.ROMAA_MIHGO_COBRA_CLAMP), 'Romaa Mihgo should call out Cobra Clamp')
            assert(said(zazargId, ID.text.ZAZARG_ORBITAL_EARTHREND), 'Zazarg should call out Orbital Earthrend')

            romaa:setHP(math.floor(romaa:getMaxHP() * 0.2))
            for _ = 1, 10 do
                if romaa:hasStatusEffect(xi.effect.PERFECT_DODGE) then
                    break
                end

                xi.test.world:skipTime(1)
            end

            assert(romaa:hasStatusEffect(xi.effect.PERFECT_DODGE), 'Romaa Mihgo should use Perfect Dodge under 25% HP')
            assert(said(romaaMihgoId, ID.text.ROMAA_MIHGO_PERFECT_DODGE), 'Romaa Mihgo should call out Perfect Dodge')
        end)

        it('has the captains hand out supplies to players nearby', function()
            local drinks = { xi.item.BOTTLE_OF_MONARCHS_DRINK, xi.item.BOTTLE_OF_BARBARIANS_DRINK, xi.item.BOTTLE_OF_ORACLES_DRINK }

            enterBattle()

            local gwajbojPos = getInstanceMob(ID.mob.ANOTB.GWAJBOJ):getPos()
            player:setPos(gwajbojPos.x, gwajbojPos.y, gwajbojPos.z)
            xi.test.world:skipTime(421)

            for _, itemId in ipairs(drinks) do
                player.assert.no:hasItem(itemId)
            end

            local zazargPos = getInstanceMob(zazargId):getPos()
            player:setPos(zazargPos.x, zazargPos.y, zazargPos.z)
            player.packets:clear()
            xi.test.world:skipTime(300)

            for _, itemId in ipairs(drinks) do
                player.assert:hasItem(itemId)
            end

            local range = 0
            for _, packet in ipairs(player.packets:getIncoming()) do
                if
                    packet.type == 0x02A and
                    packetReader.readU32(packet.data, 0x04) == zazargId and
                    bit.band(packetReader.readU16(packet.data, 0x1A), 0x7FFF) == ID.text.ZAZARG_SUPPLIES
                then
                    range = packetReader.readU32(packet.data, 0x14)
                end
            end

            assert(range == 2000, string.format('Zazarg should call out supplies with a 20 yalm range, got %d', range))
        end)

        it('reveals Gwajboj once every beastman is dead', function()
            enterBattle()

            local gwajboj = getInstanceMob(ID.mob.ANOTB.GWAJBOJ)

            killMobs(ID.mob.ANOTB.ORCS_WEST, lastBeastmanId - 1)
            xi.test.world:skipTime(1)
            assert(gwajboj:getStatus() == xi.status.DISAPPEAR, 'Gwajboj should wait for the last beastman')

            killMobs(lastBeastmanId, lastBeastmanId)
            xi.test.world:skipTime(1)
            assert(gwajboj:getStatus() == xi.status.NORMAL, 'Gwajboj should appear')
        end)

        it('has Gwajboj dance at once and use Invincible once under 80% HP', function()
            enterBattle()
            killEveryBeastman()

            local gwajboj    = getInstanceMob(ID.mob.ANOTB.GWAJBOJ)
            local gwajbojPos = gwajboj:getPos()

            -- His lines only reach players within 50 yalms.
            player:setPos(gwajbojPos.x, gwajbojPos.y, gwajbojPos.z)
            gwajboj:updateEnmityFromDamage(player, 100)
            for _ = 1, 10 do
                if gwajboj:isEngaged() then
                    break
                end

                xi.test.world:skipTime(1)
            end

            assert(gwajboj:isEngaged(), 'Gwajboj should take on the player')

            player.packets:clear()
            skipSeconds(10)
            assert(said(ID.mob.ANOTB.GWAJBOJ, ID.text.GWAJBOJ_BATTLE_DANCE), 'Gwajboj should call his first Battle Dance')

            gwajboj:setHP(math.floor(gwajboj:getMaxHP() * 0.79))
            skipSeconds(5)
            assert(said(ID.mob.ANOTB.GWAJBOJ, ID.text.GWAJBOJ_INVINCIBLE), 'Gwajboj should use Invincible under 80% HP')

            -- He calls out every other dance, so dancing through this window would include a call.
            player.packets:clear()
            skipSeconds(15)
            assert(not said(ID.mob.ANOTB.GWAJBOJ, ID.text.GWAJBOJ_BATTLE_DANCE), 'Gwajboj should hold his dances during Invincible')

            gwajboj:setHP(math.floor(gwajboj:getMaxHP() * 0.5))
            skipSeconds(20)
            assert(said(ID.mob.ANOTB.GWAJBOJ, ID.text.GWAJBOJ_BATTLE_DANCE), 'Gwajboj should dance again after Invincible')
            assert(not said(ID.mob.ANOTB.GWAJBOJ, ID.text.GWAJBOJ_INVINCIBLE), 'Gwajboj should use Invincible only once')
        end)

        it('wins when Gwajboj falls and plays through to the flag', function()
            enterBattle()

            -- Columns on the march exercise their targeting through Gwajboj's death.
            xi.test.world:skipTime(130)
            killEveryBeastman()

            player.packets:clear()
            player:claimAndKillMob(getInstanceMob(ID.mob.ANOTB.GWAJBOJ))
            assert(lastEventParam() == 300, string.format('Event 10000 param 0 was %d', lastEventParam()))

            player.events:expect({ eventId = 10000 })
            player.assert:inZone(xi.zone.BATALLIA_DOWNS_S)
            player.assert.no:hasKI(xi.keyItem.MAP_OF_EVERBLOOM_HOLLOW)

            player.events:expect({ eventId = 4, updates = { 1 } })
            player.events:expect({ eventId = 20 })
            player.events:expect({ eventId = 21 })
            player.events:expect({ eventId = 22 })

            player.assert:hasMission(xi.mission.log_id.WOTG, xi.mission.id.wotg.CROSSROADS_OF_TIME)
                :hasItem(xi.item.JEUNOAN_FLAG)
            assert(player:hasTitle(xi.title.BATTLE_OF_JEUNO_VETERAN), 'Missing the Battle of Jeuno Veteran title')
        end)

        it('keeps the flag at the tower when the inventory is full', function()
            while player:getFreeSlotsCount() > 0 do
                player:addItem(xi.item.BRONZE_SWORD)
            end

            player:setMissionStatus(xi.mission.log_id.WOTG, 2)
            player:gotoZone(xi.zone.BATALLIA_DOWNS_S)
            player.events:expect({ eventId = 4, updates = { 1 } })
            player.events:expect({ eventId = 20 })
            player.events:expect({ eventId = 21 })
            player.events:expect({ eventId = 22 })

            player.assert.no:hasItem(xi.item.JEUNOAN_FLAG)

            player:delItem(xi.item.BRONZE_SWORD, 1)
            player.entities:gotoAndTrigger('_qm5', { eventId = 5, finishOption = 1 })

            player.assert:hasItem(xi.item.JEUNOAN_FLAG)
            assert(xi.mission.getVar(player, xi.mission.log_id.WOTG, xi.mission.id.wotg.A_NATION_ON_THE_BRINK, 'Unclaimed') == 0, 'The flag should be claimed')
        end)

        it('fails once every ally has fallen, not just the captains', function()
            enterBattle()

            killMobs(rongeloutsId, romaaMihgoId)
            xi.test.world:skipTime(1)
            assert(not getInstance():failed(), 'The escorts should carry on without their captains')

            player.packets:clear()
            killMobs(romaaMihgoId + 1, lastAllyId)
            xi.test.world:skipTime(1)
            assert(lastEventParam() == 500, string.format('Event 10000 param 0 was %d', lastEventParam()))

            player.events:expect({ eventId = 10000 })
            player.assert:inZone(xi.zone.BATALLIA_DOWNS_S)
            assert(player:getMissionStatus(xi.mission.log_id.WOTG) == 1, 'A failure should not advance the mission')
        end)

        it('fails when time runs out, and leaves a map the player already owned', function()
            player:addKeyItem(xi.keyItem.MAP_OF_EVERBLOOM_HOLLOW)
            enterBattle()

            player.packets:clear()
            xi.test.world:skipTime(getInstance():getTimeLimit() + 1)
            assert(lastEventParam() == 500, string.format('Event 10000 param 0 was %d', lastEventParam()))

            player.events:expect({ eventId = 10000 })
            player.assert:inZone(xi.zone.BATALLIA_DOWNS_S)
                :hasKI(xi.keyItem.MAP_OF_EVERBLOOM_HOLLOW)
            assert(player:getMissionStatus(xi.mission.log_id.WOTG) == 1, 'A failure should not advance the mission')
        end)
    end)
end)
