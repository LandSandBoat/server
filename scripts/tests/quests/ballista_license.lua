-----------------------------------
-- Conflict (Ballista): the licence quest.
--
-- The Herald and the Pursuivants refuse anyone without a Ballista Licence, so this is the only
-- way into a scheduled match. There is one quest per nation, and they are mutually exclusive: the
-- director of your own nation sends you to the other two nations' leaders carrying a letter each,
-- and issues the licence once both are delivered and your own leader has received you.
-----------------------------------
local packetReader = require('scripts.tests.helpers.packet_reader')
-----------------------------------

describe('Ballista License', function()
    ---@type CClientEntityPair
    local player

    local function spawnCitizenOf(nation)
        local p = xi.test.world:spawnPlayer()

        p:setNation(nation)
        p:setRank(3)

        -- A fresh character starts on the first SoA mission, whose zone-in cutscene fires in
        -- Northern San d'Oria and would intercept the quest NPC.
        p:addMission(xi.mission.log_id.SOA, xi.mission.id.soa.RUMORS_FROM_THE_WEST)

        local missionStatus = p:getMissionStatus(xi.mission.log_id.SOA)
        missionStatus = utils.mask.setBit(missionStatus, 0, true)
        missionStatus = utils.mask.setBit(missionStatus, 1, true)
        p:setMissionStatus(xi.mission.log_id.SOA, missionStatus)
        p:completeMission(xi.mission.log_id.SOA, xi.mission.id.soa.RUMORS_FROM_THE_WEST)

        return p
    end

    -- Heaven's Tower carries a cutscene-only duplicate of its NPCs at a lower id than the real
    -- one, and a name lookup finds the duplicate first. The second result is the one that talks.
    local function realEntityId(zone, name)
        local found = zone:queryEntitiesByName(name)

        return found[#found]:getID()
    end

    before_each(function()
        player = spawnCitizenOf(xi.nation.SANDORIA)
    end)

    it('refuses anyone below rank 3', function()
        player:setRank(2)

        player:gotoZone(xi.zone.NORTHERN_SAN_DORIA)
        player.entities:gotoAndTrigger('Excenmille', { eventId = 29 })

        player.assert.no:hasKI(xi.keyItem.LETTER_TO_THE_BAS_CONFLICT_CMD1)

        local bastokan = spawnCitizenOf(xi.nation.BASTOK)
        bastokan:setRank(2)

        bastokan:gotoZone(xi.zone.METALWORKS)
        bastokan.entities:gotoAndTrigger('Invincible_Shield', { eventId = 810 })

        bastokan.assert.no:hasKI(xi.keyItem.LETTER_TO_THE_SAN_CONFLICT_CMD1)

        local windurstian = spawnCitizenOf(xi.nation.WINDURST)
        windurstian:setRank(2)

        windurstian:gotoZone(xi.zone.HEAVENS_TOWER)

        local zone = windurstian:getZone()
        assert(zone, 'setup: the player should be in a zone')
        windurstian.entities:gotoAndTrigger(realEntityId(zone, 'Mhabi_Molkot'), { eventId = 410 })

        windurstian.assert.no:hasKI(xi.keyItem.LETTER_TO_THE_SAN_CONFLICT_CMD2)
    end)

    -- Both wikis: a foreign leader has to receive the visitor before that nation's director takes the letter.
    it('keeps the letter until the foreign leader has received the visitor', function()
        player:gotoZone(xi.zone.NORTHERN_SAN_DORIA)
        player.entities:gotoAndTrigger('Excenmille', { eventId = 36, finishOption = 1 })

        player:gotoZone(xi.zone.METALWORKS)
        player.entities:gotoAndTrigger('Invincible_Shield', { eventId = 825 })

        player.assert:hasKI(xi.keyItem.LETTER_TO_THE_BAS_CONFLICT_CMD1)

        player.entities:gotoAndTrigger('_6ld', { eventId = 828 })
        player.entities:gotoAndTrigger('Invincible_Shield', { eventId = 821 })

        player.assert.no:hasKI(xi.keyItem.LETTER_TO_THE_BAS_CONFLICT_CMD1)
    end)

    -- The JP wiki: report back to your own director first, and only then does your own leader receive you.
    it('only lets your own leader receive you once you have reported back', function()
        player:gotoZone(xi.zone.NORTHERN_SAN_DORIA)
        player.entities:gotoAndTrigger('Excenmille', { eventId = 36, finishOption = 1 })

        player:gotoZone(xi.zone.METALWORKS)
        player.entities:gotoAndTrigger('_6ld', { eventId = 828 })
        player.entities:gotoAndTrigger('Invincible_Shield', { eventId = 821 })

        player:gotoZone(xi.zone.HEAVENS_TOWER)

        local zone = player:getZone()
        assert(zone, 'setup: the player should be in a zone')
        player.entities:gotoAndTrigger(realEntityId(zone, 'Kupipi'), { eventId = 427 })
        player.entities:gotoAndTrigger(realEntityId(zone, 'Mhabi_Molkot'), { eventId = 421 })

        -- Going straight to the king does nothing for the quest.
        player:gotoZone(xi.zone.CHATEAU_DORAGUILLE)
        player.entities:gotoAndTrigger('_6h4')
        player.events:expectNotInEvent()

        player:gotoZone(xi.zone.NORTHERN_SAN_DORIA)
        player.entities:gotoAndTrigger('Excenmille', { eventId = 33 })

        player.assert.no:hasKI(xi.keyItem.BALLISTA_LICENSE)
    end)

    it('hands over both letters when the offer is accepted', function()
        player:gotoZone(xi.zone.NORTHERN_SAN_DORIA)
        player.entities:gotoAndTrigger('Excenmille', { eventId = 36, finishOption = 1 })

        player.assert:hasKI(xi.keyItem.LETTER_TO_THE_BAS_CONFLICT_CMD1)
        player.assert:hasKI(xi.keyItem.LETTER_TO_THE_WIN_CONFLICT_CMD1)
    end)

    it('hands over no letters when the offer is declined', function()
        player:gotoZone(xi.zone.NORTHERN_SAN_DORIA)
        player.entities:gotoAndTrigger('Excenmille', { eventId = 36, finishOption = 0 })

        player.assert.no:hasKI(xi.keyItem.LETTER_TO_THE_BAS_CONFLICT_CMD1)

        -- Declining is remembered, so the second conversation is the shorter one.
        player.entities:gotoAndTrigger('Excenmille', { eventId = 31 })
    end)

    -- Excenmille has a zone script of his own whose default line is 29, which is also the quest's
    -- rank refusal, so that case cannot tell the two apart. This one can.
    it('tells a letter carrier to get on with it', function()
        player:gotoZone(xi.zone.NORTHERN_SAN_DORIA)
        player.entities:gotoAndTrigger('Excenmille', { eventId = 36, finishOption = 1 })

        player.entities:gotoAndTrigger('Excenmille', { eventId = 34 })
    end)

    -- Each nation's quest is gated on citizenship, so changing flag stops the run where it is
    -- rather than resetting it.
    it('stops answering once the player leaves the nation', function()
        player:gotoZone(xi.zone.NORTHERN_SAN_DORIA)
        player.entities:gotoAndTrigger('Excenmille', { eventId = 36, finishOption = 1 })

        player:setNation(xi.nation.BASTOK)

        -- Excenmille now only remarks on the visitor's nation.
        player.entities:gotoAndTrigger('Excenmille', { eventId = 35 })

        player.assert:hasKI(xi.keyItem.LETTER_TO_THE_BAS_CONFLICT_CMD1)
    end)

    -- The letters name the commander they are addressed to, so a pair drawn under one flag can
    -- never be handed in under another. Signing up again has to clear them or they are stuck in
    -- the key item list for good.
    it('clears the letters from a run started under another flag', function()
        player:gotoZone(xi.zone.NORTHERN_SAN_DORIA)
        player.entities:gotoAndTrigger('Excenmille', { eventId = 36, finishOption = 1 })

        player.assert:hasKI(xi.keyItem.LETTER_TO_THE_BAS_CONFLICT_CMD1)
        player.assert:hasKI(xi.keyItem.LETTER_TO_THE_WIN_CONFLICT_CMD1)

        -- Rank is held per nation, so a new citizen has to earn Bastok's rank 3 of their own.
        player:setNation(xi.nation.BASTOK)
        player:setRank(3)

        player:gotoZone(xi.zone.METALWORKS)
        player.entities:gotoAndTrigger('Invincible_Shield', { eventId = 813, finishOption = 1 })

        player.assert:hasKI(xi.keyItem.LETTER_TO_THE_SAN_CONFLICT_CMD1)
        player.assert:hasKI(xi.keyItem.LETTER_TO_THE_WIN_CONFLICT_CMD2)

        player.assert.no:hasKI(xi.keyItem.LETTER_TO_THE_BAS_CONFLICT_CMD1)
        player.assert.no:hasKI(xi.keyItem.LETTER_TO_THE_WIN_CONFLICT_CMD1)
    end)

    -- Retail sends the visitor's nation in param 0.
    it('receives a citizen of another nation at the San dOrian leader', function()
        local bastokan = spawnCitizenOf(xi.nation.BASTOK)

        bastokan:gotoZone(xi.zone.METALWORKS)
        bastokan.entities:gotoAndTrigger('Invincible_Shield', { eventId = 813, finishOption = 1 })

        bastokan.assert:hasKI(xi.keyItem.LETTER_TO_THE_SAN_CONFLICT_CMD1)

        bastokan:gotoZone(xi.zone.CHATEAU_DORAGUILLE)
        bastokan.packets:clear()
        bastokan.entities:gotoAndTrigger('_6h4', { eventId = 71 })

        local param = packetReader.lastEventStart(bastokan).params[0]
        assert(param == xi.nation.BASTOK, string.format('event 71 param 0 was %d', param))
    end)

    -- The San d'Orian run end to end, up to and including the licence.
    local function runSanDorianQuest()
        player:gotoZone(xi.zone.NORTHERN_SAN_DORIA)
        player.entities:gotoAndTrigger('Excenmille', { eventId = 36, finishOption = 1 })

        -- Bastok: the leader receives them, then the director takes the letter.
        player:gotoZone(xi.zone.METALWORKS)
        player.entities:gotoAndTrigger('_6ld', { eventId = 828 })
        player.entities:gotoAndTrigger('Invincible_Shield', { eventId = 821 })

        player.assert.no:hasKI(xi.keyItem.LETTER_TO_THE_BAS_CONFLICT_CMD1)

        -- Windurst, where both NPCs have a cutscene-only duplicate.
        player:gotoZone(xi.zone.HEAVENS_TOWER)

        local zone = player:getZone()
        assert(zone, 'setup: the player should be in a zone')
        player.entities:gotoAndTrigger(realEntityId(zone, 'Kupipi'), { eventId = 427 })
        player.entities:gotoAndTrigger(realEntityId(zone, 'Mhabi_Molkot'), { eventId = 421 })

        player.assert.no:hasKI(xi.keyItem.LETTER_TO_THE_WIN_CONFLICT_CMD1)

        -- Report back, then be received by their own leader.
        player:gotoZone(xi.zone.NORTHERN_SAN_DORIA)
        player.entities:gotoAndTrigger('Excenmille', { eventId = 33 })

        player:gotoZone(xi.zone.CHATEAU_DORAGUILLE)
        player.entities:gotoAndTrigger('_6h4', { eventId = 70 })

        -- The licence is issued on the third option.
        player:gotoZone(xi.zone.NORTHERN_SAN_DORIA)
        player.entities:gotoAndTrigger('Excenmille', { eventId = 32, finishOption = 3 })

        player.assert:hasKI(xi.keyItem.BALLISTA_LICENSE)
    end

    it('walks a San d\'Orian through to the licence', function()
        runSanDorianQuest()

        -- The earring is a container of its own, because a finished quest stops answering.
        player:gotoZone(xi.zone.SOUTHERN_SAN_DORIA)
        player:gotoZone(xi.zone.NORTHERN_SAN_DORIA)

        player.entities:gotoAndTrigger('Excenmille', { eventId = 32, finishOption = 1 })
        player.assert:hasKI(xi.keyItem.BALLISTA_EARRING)

        player.entities:gotoAndTrigger('Excenmille', { eventId = 32, finishOption = 2 })

        player.assert.no:hasKI(xi.keyItem.BALLISTA_EARRING)
    end)

    -- Both wikis: the licence is for life and survives a change of nation.
    it('keeps the licence after a change of nation', function()
        runSanDorianQuest()

        player:setNation(xi.nation.BASTOK)
        player:setRank(3)

        player:gotoZone(xi.zone.METALWORKS)
        player.packets:clear()
        player.entities:gotoAndTrigger('Invincible_Shield', { eventId = 820, finishOption = 1 })

        -- The earring menu, under the new nation's bits.
        local param = packetReader.lastEventStart(player).params[0]
        assert(param == bit.lshift(xi.nation.BASTOK, 5) + 1, string.format('event 820 param 0 was %d', param))

        player.assert:hasKI(xi.keyItem.BALLISTA_LICENSE)
        player.assert:hasKI(xi.keyItem.BALLISTA_EARRING)
    end)

    -- Changing nation strands a half-finished run. Once the licence is in hand no citizen can
    -- ever take another nation's, so the progress left behind has nothing left to answer for.
    it('clears the progress of the other two nations once the licence is issued', function()
        player:setNation(xi.nation.BASTOK)
        player:setRank(3)

        player:gotoZone(xi.zone.METALWORKS)
        player.entities:gotoAndTrigger('Invincible_Shield', { eventId = 813, finishOption = 1 })

        assert(player:getVar('HQuest[BallistaLicenseBastok]Prog') ~= 0, 'setup: the Bastokan run should be under way')

        player:setNation(xi.nation.SANDORIA)
        player:setRank(3)

        runSanDorianQuest()

        assert(player:getVar('HQuest[BallistaLicenseBastok]Prog') == 0, 'the abandoned run was left on the character')
        assert(player:getVar('HQuest[BallistaLicenseWindurst]Prog') == 0, 'the untouched run was left on the character')
    end)

    it('walks a Bastokan through to the licence', function()
        local bastokan = spawnCitizenOf(xi.nation.BASTOK)

        bastokan:gotoZone(xi.zone.METALWORKS)
        bastokan.entities:gotoAndTrigger('Invincible_Shield', { eventId = 813, finishOption = 1 })

        bastokan:gotoZone(xi.zone.CHATEAU_DORAGUILLE)
        bastokan.entities:gotoAndTrigger('_6h4', { eventId = 71 })

        bastokan:gotoZone(xi.zone.NORTHERN_SAN_DORIA)
        bastokan.entities:gotoAndTrigger('Excenmille', { eventId = 26 })

        bastokan.assert.no:hasKI(xi.keyItem.LETTER_TO_THE_SAN_CONFLICT_CMD1)

        bastokan:gotoZone(xi.zone.HEAVENS_TOWER)

        local zone = bastokan:getZone()
        assert(zone, 'setup: the player should be in a zone')
        bastokan.entities:gotoAndTrigger(realEntityId(zone, 'Kupipi'), { eventId = 428 })
        bastokan.entities:gotoAndTrigger(realEntityId(zone, 'Mhabi_Molkot'), { eventId = 422 })

        bastokan.assert.no:hasKI(xi.keyItem.LETTER_TO_THE_WIN_CONFLICT_CMD2)

        bastokan:gotoZone(xi.zone.METALWORKS)
        bastokan.entities:gotoAndTrigger('Invincible_Shield', { eventId = 819 })
        bastokan.entities:gotoAndTrigger('_6ld', { eventId = 827 })
        -- Retail sends the nation in bits 5 and up, plus 1 to offer the earring or 3 to take it back.
        local function expectDirectorParam(expected)
            local param = packetReader.lastEventStart(bastokan).params[0]
            assert(param == expected, string.format('event 820 param 0 was %d, expected %d', param, expected))
        end

        bastokan.packets:clear()
        bastokan.entities:gotoAndTrigger('Invincible_Shield', { eventId = 820, finishOption = 3 })
        expectDirectorParam(32)

        bastokan.assert:hasKI(xi.keyItem.BALLISTA_LICENSE)

        bastokan:gotoZone(xi.zone.BASTOK_MARKETS)
        bastokan:gotoZone(xi.zone.METALWORKS)

        bastokan.packets:clear()
        bastokan.entities:gotoAndTrigger('Invincible_Shield', { eventId = 820, finishOption = 1 })
        expectDirectorParam(33)
        bastokan.assert:hasKI(xi.keyItem.BALLISTA_EARRING)

        bastokan.packets:clear()
        bastokan.entities:gotoAndTrigger('Invincible_Shield', { eventId = 820, finishOption = 2 })
        expectDirectorParam(35)
        bastokan.assert.no:hasKI(xi.keyItem.BALLISTA_EARRING)
    end)

    -- A foreign director remarks on the visitor's nation, and param 1 marks a licence holder.
    it('tells a foreign director whether the visitor holds a licence', function()
        local bastokan = spawnCitizenOf(xi.nation.BASTOK)

        local function expectRemark(npcName, eventId, licensed)
            bastokan.packets:clear()
            bastokan.entities:gotoAndTrigger(npcName, { eventId = eventId })

            local params = packetReader.lastEventStart(bastokan).params
            assert(params[0] == xi.nation.BASTOK, string.format('event %d param 0 was %d', eventId, params[0]))
            assert(params[1] == licensed, string.format('event %d param 1 was %d', eventId, params[1]))
        end

        bastokan:gotoZone(xi.zone.NORTHERN_SAN_DORIA)
        expectRemark('Excenmille', 35, 0)

        bastokan:addKeyItem(xi.keyItem.BALLISTA_LICENSE)
        expectRemark('Excenmille', 35, 1)

        bastokan:gotoZone(xi.zone.HEAVENS_TOWER)

        local zone = bastokan:getZone()
        assert(zone, 'setup: the player should be in a zone')
        expectRemark(realEntityId(zone, 'Mhabi_Molkot'), 424, 1)
    end)

    -- Excenmille also runs the Trust quest, which nobody may be locked out of.
    it('leaves Excenmille to the Trust quest while it is under way', function()
        player:addQuest(xi.questLog.SANDORIA, xi.quest.id.sandoria.TRUST_SANDORIA)

        -- An applicant who has not taken the offer yet.
        player:gotoZone(xi.zone.NORTHERN_SAN_DORIA)
        player.entities:gotoAndTrigger('Excenmille', { eventId = 893 })

        -- A licence holder, who would otherwise get the earring menu.
        player:addKeyItem(xi.keyItem.BALLISTA_LICENSE)
        xi.quest.setVar(player, xi.questLog.SANDORIA, xi.quest.id.sandoria.TRUST_SANDORIA, 'Prog', 0)
        player.entities:gotoAndTrigger('Excenmille', { eventId = 893 })

        -- A foreigner, who would otherwise get the remark on their nation.
        local bastokan = spawnCitizenOf(xi.nation.BASTOK)
        bastokan:addQuest(xi.questLog.SANDORIA, xi.quest.id.sandoria.TRUST_SANDORIA)

        bastokan:gotoZone(xi.zone.NORTHERN_SAN_DORIA)
        bastokan.entities:gotoAndTrigger('Excenmille', { eventId = 893 })
    end)

    it('walks a Windurstian through to the licence', function()
        local windurstian = spawnCitizenOf(xi.nation.WINDURST)

        windurstian:gotoZone(xi.zone.HEAVENS_TOWER)

        local zone = windurstian:getZone()
        assert(zone, 'setup: the player should be in a zone')
        windurstian.entities:gotoAndTrigger(realEntityId(zone, 'Mhabi_Molkot'), { eventId = 413, finishOption = 1 })

        windurstian:gotoZone(xi.zone.CHATEAU_DORAGUILLE)
        windurstian.entities:gotoAndTrigger('_6h4', { eventId = 72 })

        windurstian:gotoZone(xi.zone.NORTHERN_SAN_DORIA)
        windurstian.entities:gotoAndTrigger('Excenmille', { eventId = 28 })

        windurstian.assert.no:hasKI(xi.keyItem.LETTER_TO_THE_SAN_CONFLICT_CMD2)

        windurstian:gotoZone(xi.zone.METALWORKS)
        windurstian.entities:gotoAndTrigger('_6ld', { eventId = 829 })
        windurstian.entities:gotoAndTrigger('Invincible_Shield', { eventId = 823 })

        windurstian.assert.no:hasKI(xi.keyItem.LETTER_TO_THE_BAS_CONFLICT_CMD2)

        windurstian:gotoZone(xi.zone.HEAVENS_TOWER)

        zone = windurstian:getZone()
        windurstian.entities:gotoAndTrigger(realEntityId(zone, 'Mhabi_Molkot'), { eventId = 419 })
        windurstian.entities:gotoAndTrigger(realEntityId(zone, 'Kupipi'), { eventId = 426 })
        windurstian.entities:gotoAndTrigger(realEntityId(zone, 'Mhabi_Molkot'), { eventId = 420, finishOption = 3 })

        windurstian.assert:hasKI(xi.keyItem.BALLISTA_LICENSE)

        windurstian:gotoZone(xi.zone.WINDURST_WALLS)
        windurstian:gotoZone(xi.zone.HEAVENS_TOWER)

        zone = windurstian:getZone()
        windurstian.entities:gotoAndTrigger(realEntityId(zone, 'Mhabi_Molkot'), { eventId = 420, finishOption = 1 })
        windurstian.assert:hasKI(xi.keyItem.BALLISTA_EARRING)

        windurstian.entities:gotoAndTrigger(realEntityId(zone, 'Mhabi_Molkot'), { eventId = 420, finishOption = 2 })
        windurstian.assert.no:hasKI(xi.keyItem.BALLISTA_EARRING)
    end)

    -- Observed on retail: a Windurstian reported to Mhabi Molkot before Kupipi received them.
    it('makes a Windurstian report back before Kupipi receives them', function()
        local windurstian = spawnCitizenOf(xi.nation.WINDURST)

        windurstian:gotoZone(xi.zone.HEAVENS_TOWER)

        local zone = windurstian:getZone()
        assert(zone, 'setup: the player should be in a zone')
        windurstian.entities:gotoAndTrigger(realEntityId(zone, 'Mhabi_Molkot'), { eventId = 413, finishOption = 1 })

        windurstian:gotoZone(xi.zone.CHATEAU_DORAGUILLE)
        windurstian.entities:gotoAndTrigger('_6h4', { eventId = 72 })

        windurstian:gotoZone(xi.zone.NORTHERN_SAN_DORIA)
        windurstian.entities:gotoAndTrigger('Excenmille', { eventId = 28 })

        -- Iron Eater receives the visitor as well as the President's door.
        windurstian:gotoZone(xi.zone.METALWORKS)
        windurstian.entities:gotoAndTrigger('Iron_Eater', { eventId = 829 })
        windurstian.entities:gotoAndTrigger('Invincible_Shield', { eventId = 823 })

        windurstian:gotoZone(xi.zone.HEAVENS_TOWER)

        zone = windurstian:getZone()
        windurstian.entities:gotoAndTrigger(realEntityId(zone, 'Kupipi'), { eventId = 251 })
        windurstian.entities:gotoAndTrigger(realEntityId(zone, 'Mhabi_Molkot'), { eventId = 419 })
        windurstian.entities:gotoAndTrigger(realEntityId(zone, 'Kupipi'), { eventId = 426 })
        windurstian.entities:gotoAndTrigger(realEntityId(zone, 'Mhabi_Molkot'), { eventId = 420, finishOption = 3 })

        windurstian.assert:hasKI(xi.keyItem.BALLISTA_LICENSE)
    end)

    it('hands over the letters when the second offer is accepted', function()
        player:gotoZone(xi.zone.NORTHERN_SAN_DORIA)
        player.entities:gotoAndTrigger('Excenmille', { eventId = 36, finishOption = 0 })
        player.entities:gotoAndTrigger('Excenmille', { eventId = 31, finishOption = 1 })

        player.assert:hasKI(xi.keyItem.LETTER_TO_THE_BAS_CONFLICT_CMD1)
        player.assert:hasKI(xi.keyItem.LETTER_TO_THE_WIN_CONFLICT_CMD1)

        local bastokan = spawnCitizenOf(xi.nation.BASTOK)

        bastokan:gotoZone(xi.zone.METALWORKS)
        bastokan.entities:gotoAndTrigger('Invincible_Shield', { eventId = 813, finishOption = 0 })
        bastokan.entities:gotoAndTrigger('Invincible_Shield', { eventId = 814, finishOption = 1 })

        bastokan.assert:hasKI(xi.keyItem.LETTER_TO_THE_SAN_CONFLICT_CMD1)
        bastokan.assert:hasKI(xi.keyItem.LETTER_TO_THE_WIN_CONFLICT_CMD2)

        local windurstian = spawnCitizenOf(xi.nation.WINDURST)

        windurstian:gotoZone(xi.zone.HEAVENS_TOWER)

        local zone = windurstian:getZone()
        assert(zone, 'setup: the player should be in a zone')
        windurstian.entities:gotoAndTrigger(realEntityId(zone, 'Mhabi_Molkot'), { eventId = 413, finishOption = 0 })
        windurstian.entities:gotoAndTrigger(realEntityId(zone, 'Mhabi_Molkot'), { eventId = 414, finishOption = 1 })

        windurstian.assert:hasKI(xi.keyItem.LETTER_TO_THE_SAN_CONFLICT_CMD2)
        windurstian.assert:hasKI(xi.keyItem.LETTER_TO_THE_BAS_CONFLICT_CMD2)
    end)

    it('changes nothing when the sign-up is cancelled', function()
        player:gotoZone(xi.zone.NORTHERN_SAN_DORIA)
        player.entities:gotoAndTrigger('Excenmille', { eventId = 36, finishOption = 2 })

        player.assert.no:hasKI(xi.keyItem.LETTER_TO_THE_BAS_CONFLICT_CMD1)
        assert(player:getVar('HQuest[BallistaLicenseSanDoria]Prog') == 0, 'a cancelled sign-up moved the quest on')

        player.entities:gotoAndTrigger('Excenmille', { eventId = 36 })
    end)

    -- Another nation's sign-up takes the letters, so a half-delivered run has to start again.
    it('offers the letters again once another nation\'s sign-up has taken them', function()
        player:gotoZone(xi.zone.NORTHERN_SAN_DORIA)
        player.entities:gotoAndTrigger('Excenmille', { eventId = 36, finishOption = 1 })

        player:gotoZone(xi.zone.METALWORKS)
        player.entities:gotoAndTrigger('_6ld', { eventId = 828 })
        player.entities:gotoAndTrigger('Invincible_Shield', { eventId = 821 })

        player:setNation(xi.nation.BASTOK)
        player:setRank(3)
        player.entities:gotoAndTrigger('Invincible_Shield', { eventId = 813, finishOption = 1 })

        player.assert.no:hasKI(xi.keyItem.LETTER_TO_THE_WIN_CONFLICT_CMD1)

        player:setNation(xi.nation.SANDORIA)
        player:setRank(3)

        player:gotoZone(xi.zone.NORTHERN_SAN_DORIA)
        player.entities:gotoAndTrigger('Excenmille', { eventId = 31, finishOption = 1 })

        player.assert:hasKI(xi.keyItem.LETTER_TO_THE_BAS_CONFLICT_CMD1)
        player.assert:hasKI(xi.keyItem.LETTER_TO_THE_WIN_CONFLICT_CMD1)
        player.assert.no:hasKI(xi.keyItem.LETTER_TO_THE_SAN_CONFLICT_CMD1)
        assert(player:getVar('HQuest[BallistaLicenseSanDoria]Stage') == 0, 'the old deliveries were kept')
    end)

    it('tells a Bastokan or Windurstian letter carrier to get on with it', function()
        local bastokan = spawnCitizenOf(xi.nation.BASTOK)

        bastokan:gotoZone(xi.zone.METALWORKS)
        bastokan.entities:gotoAndTrigger('Invincible_Shield', { eventId = 813, finishOption = 1 })
        bastokan.entities:gotoAndTrigger('Invincible_Shield', { eventId = 815 })

        local windurstian = spawnCitizenOf(xi.nation.WINDURST)

        windurstian:gotoZone(xi.zone.HEAVENS_TOWER)

        local zone = windurstian:getZone()
        assert(zone, 'setup: the player should be in a zone')
        windurstian.entities:gotoAndTrigger(realEntityId(zone, 'Mhabi_Molkot'), { eventId = 413, finishOption = 1 })
        windurstian.entities:gotoAndTrigger(realEntityId(zone, 'Mhabi_Molkot'), { eventId = 415 })
    end)

    it('sends a visitor who comes to the director first on to the leader', function()
        local bastokan = spawnCitizenOf(xi.nation.BASTOK)

        bastokan:gotoZone(xi.zone.METALWORKS)
        bastokan.entities:gotoAndTrigger('Invincible_Shield', { eventId = 813, finishOption = 1 })

        bastokan:gotoZone(xi.zone.NORTHERN_SAN_DORIA)
        bastokan.entities:gotoAndTrigger('Excenmille', { eventId = 30 })

        bastokan.assert:hasKI(xi.keyItem.LETTER_TO_THE_SAN_CONFLICT_CMD1)

        player:gotoZone(xi.zone.NORTHERN_SAN_DORIA)
        player.entities:gotoAndTrigger('Excenmille', { eventId = 36, finishOption = 1 })

        player:gotoZone(xi.zone.HEAVENS_TOWER)

        local zone = player:getZone()
        assert(zone, 'setup: the player should be in a zone')
        player.entities:gotoAndTrigger(realEntityId(zone, 'Mhabi_Molkot'), { eventId = 425 })

        player.assert:hasKI(xi.keyItem.LETTER_TO_THE_WIN_CONFLICT_CMD1)
    end)

    it('tells a foreign director that a visitor without a letter holds no licence', function()
        local function expectRemark(npcName, eventId)
            player.packets:clear()
            player.entities:gotoAndTrigger(npcName, { eventId = eventId })

            local params = packetReader.lastEventStart(player).params
            assert(params[0] == xi.nation.SANDORIA, string.format('event %d param 0 was %d', eventId, params[0]))
            assert(params[1] == 0, string.format('event %d param 1 was %d', eventId, params[1]))
        end

        player:gotoZone(xi.zone.METALWORKS)
        expectRemark('Invincible_Shield', 824)

        player:gotoZone(xi.zone.HEAVENS_TOWER)

        local zone = player:getZone()
        assert(zone, 'setup: the player should be in a zone')
        expectRemark(realEntityId(zone, 'Mhabi_Molkot'), 424)
    end)

    -- Kupipi also runs the Trust quest, which nobody may be locked out of.
    it('leaves Kupipi to the Trust quest while it is under way', function()
        player:addQuest(xi.questLog.WINDURST, xi.quest.id.windurst.TRUST_WINDURST)

        player:gotoZone(xi.zone.NORTHERN_SAN_DORIA)
        player.entities:gotoAndTrigger('Excenmille', { eventId = 36, finishOption = 1 })

        player:gotoZone(xi.zone.HEAVENS_TOWER)

        local zone = player:getZone()
        assert(zone, 'setup: the player should be in a zone')
        player.entities:gotoAndTrigger(realEntityId(zone, 'Kupipi'), { eventId = 435 })

        assert(player:getVar('HQuest[BallistaLicenseSanDoria]Stage') == 0, 'Kupipi received the visitor during the Trust quest')
    end)

    it('gives a Bastokan nothing at the President\'s door before reporting back', function()
        local bastokan = spawnCitizenOf(xi.nation.BASTOK)

        bastokan:gotoZone(xi.zone.METALWORKS)
        bastokan.entities:gotoAndTrigger('Invincible_Shield', { eventId = 813, finishOption = 1 })

        bastokan:gotoZone(xi.zone.CHATEAU_DORAGUILLE)
        bastokan.entities:gotoAndTrigger('_6h4', { eventId = 71 })

        bastokan:gotoZone(xi.zone.NORTHERN_SAN_DORIA)
        bastokan.entities:gotoAndTrigger('Excenmille', { eventId = 26 })

        bastokan:gotoZone(xi.zone.HEAVENS_TOWER)

        local zone = bastokan:getZone()
        assert(zone, 'setup: the player should be in a zone')
        bastokan.entities:gotoAndTrigger(realEntityId(zone, 'Kupipi'), { eventId = 428 })
        bastokan.entities:gotoAndTrigger(realEntityId(zone, 'Mhabi_Molkot'), { eventId = 422 })

        -- The door's own default event, not the quest's.
        bastokan:gotoZone(xi.zone.METALWORKS)
        bastokan.entities:gotoAndTrigger('_6ld', { eventId = 604 })

        assert(bastokan:getVar('HQuest[BallistaLicenseBastok]Prog') == 2, 'the President received a Bastokan who had not reported back')
    end)
end)
