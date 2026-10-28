local packetReader         = require('scripts.tests.helpers.packet_reader')
local sacrificialChamberID = zones[xi.zone.SACRIFICIAL_CHAMBER]

-- A sister's skill lands once she is in range and done readying it.
---@param player CClientEntityPair
---@param effect xi.effect
local function waitForEffect(player, effect)
    local waited = 0
    while not player:hasStatusEffect(effect) and waited < 10 do
        xi.test.world:skipTime(1)
        waited = waited + 1
    end
end

describe('ASA M13 - Project: Shantottofication', function()
    ---@type CClientEntityPair
    local player

    local tablets =
    {
        xi.keyItem.TABLET_OF_HEXES_GREED,
        xi.keyItem.TABLET_OF_HEXES_ENVY,
        xi.keyItem.TABLET_OF_HEXES_MALICE,
        xi.keyItem.TABLET_OF_HEXES_DECEIT,
        xi.keyItem.TABLET_OF_HEXES_PRIDE,
        xi.keyItem.TABLET_OF_HEXES_BALE,
        xi.keyItem.TABLET_OF_HEXES_DESPAIR,
        xi.keyItem.TABLET_OF_HEXES_REGRET,
        xi.keyItem.TABLET_OF_HEXES_RAGE,
        xi.keyItem.TABLET_OF_HEXES_AGONY,
        xi.keyItem.TABLET_OF_HEXES_DOLOR,
        xi.keyItem.TABLET_OF_HEXES_RANCOR,
        xi.keyItem.TABLET_OF_HEXES_STRIFE,
        xi.keyItem.TABLET_OF_HEXES_PENURY,
        xi.keyItem.TABLET_OF_HEXES_BLIGHT,
        xi.keyItem.TABLET_OF_HEXES_DEATH,
    }

    local function enter()
        player.bcnm:enter('_4j0', xi.battlefield.id.PROJECT_SHANTOTTOFICATION)

        -- The tablets are consumed on the first battlefield tick, a second after entry.
        xi.test.world:skipTime(2)
    end

    -- The win event comes on the battlefield tick after the last kill.
    local function win()
        player.bcnm:killMobs()
        xi.test.world:skipTime(2)
        player.bcnm:expectWin()
    end

    -- Each area holds one pair, Shantotto first.
    local function getSisters()
        local shantotto = player.entities:get(sacrificialChamberID.mob.SHANTOTTO + (player:getBattlefield():getArea() - 1) * 2)

        return shantotto, player.entities:get(shantotto:getID() + 1)
    end

    -- updateEnmity only engages, and the hate entry needs the player in range.
    ---@param mob CTestEntity
    local function engage(mob)
        player:setPos(mob:getXPos() + 3, mob:getYPos(), mob:getZPos())
        mob:updateEnmity(player)
        mob:addEnmity(player, 1, 1)
    end

    -- Mob ticks run on the steady clock, rage timers on Earth time, which moves in 2.4 second steps.
    -- Step both a second at a time.
    local elapsed = 0
    local function waitSeconds(seconds)
        for _ = 1, seconds do
            local minutes = math.floor((elapsed + 1) / 2.4 + 0.5) - math.floor(elapsed / 2.4 + 0.5)
            elapsed = elapsed + 1
            if minutes > 0 then
                local total = VanadielHour() * 60 + VanadielMinute() + minutes
                xi.test.world:setVanaTime(math.floor(total / 60) % 24, total % 60)
            end

            xi.test.world:skipTime(1)
        end
    end

    before_each(function()
        elapsed = 0
        player = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 99, zone = xi.zone.SACRIFICIAL_CHAMBER })
        player:addMission(xi.mission.log_id.ASA, xi.mission.id.asa.PROJECT_SHANTOTTOFICATION)
        for _, tablet in ipairs(tablets) do
            player:addKeyItem(tablet)
        end
    end)

    it('absorbs every tablet on entry and buffs the player for the fight', function()
        local strength = player:getMod(xi.mod.STR)
        enter()

        for _, tablet in ipairs(tablets) do
            player.assert.no:hasKI(tablet)
        end

        player.assert:hasModifier(xi.mod.STR, strength + 150)
        player.assert:hasModifier(xi.mod.HPP, 200)
        player.assert:hasEffect(xi.effect.RERAISE)

        -- The buffs are lost on zoning.
        player:gotoZone(xi.zone.SACRIFICIAL_CHAMBER)
        player.assert:hasModifier(xi.mod.STR, strength)
    end)

    it('does not open without a tablet', function()
        for _, tablet in ipairs(tablets) do
            player:delKeyItem(tablet)
        end

        player.entities:gotoAndTrigger('_4j0')
        player.events:expectNotInEvent()
        assert(not player:getBattlefield(), 'Expected no battlefield without a tablet')
    end)

    it('does not open while the Tonberry key is held', function()
        player:addKeyItem(xi.keyItem.TONBERRY_KEY)

        player.packets:clear()
        player.entities:gotoAndTrigger('_4j0')
        player.events:expectNotInEvent()
        assert(packetReader.saidMessage(player, sacrificialChamberID.text.CANNOT_ENTER_WITH_KEY), 'Expected the Tonberry key refusal')
        assert(not player:getBattlefield(), 'Expected no battlefield with the Tonberry key')
        player.assert:hasKI(xi.keyItem.TABLET_OF_HEXES_GREED)
    end)

    it('does not mention the Tonberry key to a player who cannot enter anyway', function()
        player:addKeyItem(xi.keyItem.TONBERRY_KEY)
        for _, tablet in ipairs(tablets) do
            player:delKeyItem(tablet)
        end

        player.packets:clear()
        player.entities:gotoAndTrigger('_4j0')
        assert(not packetReader.saidMessage(player, sacrificialChamberID.text.CANNOT_ENTER_WITH_KEY), 'Expected no Tonberry key refusal')
    end)

    it('gives the Tonberry key and completes the mission on a win', function()
        enter()
        win()

        player.assert:hasKI(xi.keyItem.TONBERRY_KEY)
        player.assert:hasMission(xi.mission.log_id.ASA, xi.mission.id.asa.AN_UNEASY_PEACE)
    end)

    it('buffs and rewards a party member who follows the leader in', function()
        local member = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 99, zone = xi.zone.SACRIFICIAL_CHAMBER })
        member:addMission(xi.mission.log_id.ASA, xi.mission.id.asa.PROJECT_SHANTOTTOFICATION)
        for _, tablet in ipairs(tablets) do
            member:addKeyItem(tablet)
        end

        player.actions:inviteToParty(member)
        member.actions:acceptPartyInvite()

        local strength = member:getMod(xi.mod.STR)
        enter()

        local content = xi.battlefield.contents[xi.battlefield.id.PROJECT_SHANTOTTOFICATION]
        local option  = bit.lshift(content.index, 4) + player:getBattlefield():getArea()
        member.entities:gotoAndTrigger('_4j0', { eventId = 32000, updates = { option } })
        xi.test.world:skipTime(2)

        for _, tablet in ipairs(tablets) do
            member.assert.no:hasKI(tablet)
        end

        member.assert:hasModifier(xi.mod.STR, strength + 150)
        member.assert:hasModifier(xi.mod.HPP, 200)
        member.assert:hasEffect(xi.effect.RERAISE)

        win()
        member.bcnm:expectWin()

        member.assert:hasKI(xi.keyItem.TONBERRY_KEY)
        member.assert:hasMission(xi.mission.log_id.ASA, xi.mission.id.asa.AN_UNEASY_PEACE)
    end)

    it('can be repeated after the mission', function()
        player:completeMission(xi.mission.log_id.ASA, xi.mission.id.asa.PROJECT_SHANTOTTOFICATION)
        player:addMission(xi.mission.log_id.ASA, xi.mission.id.asa.AN_UNEASY_PEACE)

        enter()
        win()

        player.assert:hasKI(xi.keyItem.TONBERRY_KEY)
        player.assert:hasMission(xi.mission.log_id.ASA, xi.mission.id.asa.AN_UNEASY_PEACE)
    end)

    it('has both sisters land every additional effect on a hit', function()
        -- Rules out a miss and a resist, so only the effect tables are under test.
        stub('xi.mobskills.processDamage', true)
        stub('xi.data.statusEffect.isTargetResistant', false)
        stub('xi.data.statusEffect.isResistRateSuccessfull', true)
        stub('xi.combat.magicHitRate.calculateResistRate', 1)
        player:setUnkillable(true)
        enter()

        local shantotto, dShantotto = getSisters()

        player:setPos(shantotto:getXPos() + 3, shantotto:getYPos(), shantotto:getZPos())
        shantotto:useMobAbility(xi.mobSkill.DIVINE_MALISON_1, player)
        waitForEffect(player, xi.effect.STUN)

        player.assert:hasEffect(xi.effect.STUN)
        player.assert:hasEffect(xi.effect.SILENCE)
        player.assert:hasEffect(xi.effect.DIA)
        player.assert.no:hasEffect(xi.effect.PLAGUE)
        assert(math.floor(player:getStatusEffect(xi.effect.SILENCE):getDuration() / 1000) == 150, 'Expected a 150 second Silence')

        player:setPos(dShantotto:getXPos() + 3, dShantotto:getYPos(), dShantotto:getZPos())
        dShantotto:useMobAbility(xi.mobSkill.SALVATION_SCYTHE_1, player)
        waitForEffect(player, xi.effect.POISON)

        player.assert:hasEffect(xi.effect.POISON)
        player.assert:hasEffect(xi.effect.PARALYSIS)
        player.assert:hasEffect(xi.effect.BIO)
        player.assert.no:hasEffect(xi.effect.SLOW)
        assert(math.floor(player:getStatusEffect(xi.effect.PARALYSIS):getDuration() / 1000) == 150, 'Expected a 150 second Paralysis')
        assert(math.floor(player:getStatusEffect(xi.effect.BIO):getDuration() / 1000) == 90, 'Expected a 90 second Bio')

        win()
    end)

    it('has Divine Malison reach a party member 12.4 yalms from Shantotto', function()
        stub('xi.mobskills.processDamage', true)
        stub('xi.data.statusEffect.isTargetResistant', false)
        stub('xi.data.statusEffect.isResistRateSuccessfull', true)
        stub('xi.combat.magicHitRate.calculateResistRate', 1)

        local member = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 99, zone = xi.zone.SACRIFICIAL_CHAMBER })
        member:addMission(xi.mission.log_id.ASA, xi.mission.id.asa.PROJECT_SHANTOTTOFICATION)
        member:addKeyItem(xi.keyItem.TABLET_OF_HEXES_GREED)
        player.actions:inviteToParty(member)
        member.actions:acceptPartyInvite()
        player:setUnkillable(true)
        member:setUnkillable(true)
        enter()

        local content = xi.battlefield.contents[xi.battlefield.id.PROJECT_SHANTOTTOFICATION]
        local option  = bit.lshift(content.index, 4) + player:getBattlefield():getArea()
        member.entities:gotoAndTrigger('_4j0', { eventId = 32000, updates = { option } })
        xi.test.world:skipTime(2)

        local shantotto = getSisters()

        player:setPos(shantotto:getXPos() + 3, shantotto:getYPos(), shantotto:getZPos())
        member:setPos(shantotto:getXPos() - 12.4, shantotto:getYPos(), shantotto:getZPos())
        shantotto:useMobAbility(xi.mobSkill.DIVINE_MALISON_1, player)
        waitForEffect(member, xi.effect.SILENCE)

        member.assert:hasEffect(xi.effect.SILENCE)

        win()
    end)

    it('has Shantotto and D. Shantotto immune to elegy, sleep and plague', function()
        enter()

        local shantotto, dShantotto = getSisters()

        assert(shantotto:hasImmunity(xi.immunity.ELEGY), 'Expected Shantotto to be immune to elegy')
        assert(dShantotto:hasImmunity(xi.immunity.LIGHT_SLEEP), 'Expected D. Shantotto to be immune to sleep')
        assert(dShantotto:hasImmunity(xi.immunity.DARK_SLEEP), 'Expected D. Shantotto to be immune to sleep')
        assert(dShantotto:hasImmunity(xi.immunity.PLAGUE), 'Expected D. Shantotto to be immune to plague')

        win()
    end)

    it('has Shantotto rage below 75% for 30 seconds', function()
        -- The rage timer runs in her fight tick, which stops if the player falls.
        player:setUnkillable(true)
        enter()

        local shantotto = getSisters()
        local damage    = shantotto:getMod(xi.mod.UDMGPHYS)
        engage(shantotto)
        shantotto:setHP(math.floor(shantotto:getMaxHP() * 0.7))

        -- The rage waits for her to engage and be free to act.
        waitSeconds(6)
        shantotto.assert:hasModifier(xi.mod.UDMGPHYS, damage - 7000)

        waitSeconds(20)
        shantotto.assert:hasModifier(xi.mod.UDMGPHYS, damage - 7000)

        waitSeconds(12)
        shantotto.assert:hasModifier(xi.mod.UDMGPHYS, damage)

        win()
    end)

    it('has D. Shantotto chain weapon skills through a rage', function()
        player:setUnkillable(true)
        enter()

        local _, dShantotto = getSisters()
        engage(dShantotto)
        dShantotto:setTP(0)

        local physical = spy('xi.mobskills.mobPhysicalMove')
        local magical  = spy('xi.mobskills.mobMagicalMove')
        dShantotto:setHP(math.floor(dShantotto:getMaxHP() * 0.7))
        waitSeconds(20)

        -- Observed on retail: five weapon skills in 14 seconds. Outside a rage she needs TP for one.
        local uses = #physical.calls + #magical.calls
        assert(uses >= 2, string.format('Expected at least 2 weapon skills in the rage, got %d', uses))

        win()
    end)

    it('holds a threshold crossed mid-rage until the rage ends', function()
        player:setUnkillable(true)
        enter()

        local _, dShantotto = getSisters()
        engage(dShantotto)
        dShantotto:setHP(math.floor(dShantotto:getMaxHP() * 0.7))
        waitSeconds(6)

        player.packets:clear()
        dShantotto:setHP(math.floor(dShantotto:getMaxHP() * 0.4))
        waitSeconds(20)
        assert(not packetReader.saidMessage(player, sacrificialChamberID.text.D_SHANTOTTO_NO_QUARTER), 'Expected no 50% line during the rage')

        waitSeconds(15)
        assert(packetReader.saidMessage(player, sacrificialChamberID.text.D_SHANTOTTO_NO_QUARTER), 'Expected the 50% line once the rage ends')

        win()
    end)
end)
