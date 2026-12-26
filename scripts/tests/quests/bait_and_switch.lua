-----------------------------------
-- Bait and Switch
--
-- Event options and params are taken from retail captures of the first six tools.
-- The switch order is random, so each test pins it to a captured one.
--
-- Source: https://wiki.ffo.jp/html/1357.html
-----------------------------------
local packetReader = require('scripts.tests.helpers.packet_reader')
-----------------------------------
local metalID   = zones[xi.zone.METALWORKS]
local questLog  = xi.questLog.BASTOK
local questId   = xi.quest.id.bastok.BAIT_AND_SWITCH
local varPrefix = 'Quest[1][83]'

local switches =
{
    S = { name = 'Small_Switch',  eventId = 908 },
    M = { name = 'Medium_Switch', eventId = 909 },
    L = { name = 'Large_Switch',  eventId = 910 },
}

-- menuOption is what event 900 returns and orderIndex the row holding the captured order.
local runs =
{
    { name = 'scope',                menuOption = 1,    orderIndex = 2, order = 'SLM',      reward = xi.item.POT_OF_SILENT_OIL     },
    { name = 'bard\'s harp',         menuOption = 2,    orderIndex = 2, order = 'SLSM',     reward = xi.item.PINCH_OF_PRISM_POWDER },
    { name = 'lead guardsman\'s ID', menuOption = 3,    orderIndex = 1, order = 'LMSSML',   reward = xi.item.HI_POTION             },
    { name = 'snares',               menuOption = 6656, orderIndex = 6, order = 'LSMSLMSS', reward = xi.item.HI_ETHER              },
    { name = 'lucky charm',          menuOption = 4,    orderIndex = 2, order = 'LMSSSMLM', reward = xi.item.KEY_RING_BELT         },
    { name = 'pocket watch',         menuOption = 7,    orderIndex = 2, order = 'LMSSSMLM', reward = xi.item.HERMES_QUENCHER       },
}

local scope       = runs[1]
local harp        = runs[2]
local pocketWatch = runs[6]

describe('Quest: Bait and Switch', function()
    ---@type CClientEntityPair
    local player

    before_each(function()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.METALWORKS, level = 75 })
        player:setFame(xi.fameArea.BASTOK, 125)

        -- Keep the expansion intro cutscenes from playing on zone-in.
        player:addMission(xi.mission.log_id.ASA, xi.mission.id.asa.BURGEONING_DREAD)
        player:addMission(xi.mission.log_id.ACP, xi.mission.id.acp.A_CRYSTALLINE_PROPHECY_FIN)
        player:addMission(xi.mission.log_id.ROV, xi.mission.id.rov.A_RHAPSODY_FOR_THE_AGES)
        player:addMission(xi.mission.log_id.SOA, xi.mission.id.soa.ABOMINATION)
    end)

    local function getQuestVar(name)
        return player:getCharVar(varPrefix .. name)
    end

    -- Trigger an NPC, finish the event and return the params the server sent with it.
    local function triggerAndGetParams(npcName, eventId, finishOption)
        player.packets:clear()
        player.entities:gotoAndTrigger(npcName)
        local start = packetReader.lastEventStart(player)
        player.events:expect({ eventId = eventId, finishOption = finishOption })

        return start.params
    end

    local function startAttempt(run)
        player.entities:gotoAndTrigger('Salim', { eventId = 899, finishOption = 0 })
        player.entities:gotoAndTrigger('qm4', { eventId = 900, finishOption = run.menuOption })
        player:setCharVar(varPrefix .. 'Order', run.orderIndex)
    end

    local function pressSwitches(order)
        for letter in order:gmatch('.') do
            local switchData = switches[letter]
            player.entities:gotoAndTrigger(switchData.name, { eventId = switchData.eventId, finishOption = 2 })
        end
    end

    local function completeRun(run)
        startAttempt(run)
        pressSwitches(run.order)
        player.entities:gotoAndTrigger('qm4', { eventId = 920, finishOption = 0 })
    end

    -- Option 8 on a switch gets Luto caught. Ferghus and Folzen get her out.
    local function getCaught()
        player.entities:gotoAndTrigger('Small_Switch', { eventId = 908, finishOption = 8 })
    end

    local function rescueThief()
        player.entities:gotoAndTrigger('Ferghus', { eventId = 923, finishOption = 0 })
        player.entities:gotoAndTrigger('Folzen', { eventId = 916, finishOption = 0 })
    end

    it('is not offered below Bastok fame 3', function()
        player:setFame(xi.fameArea.BASTOK, 124)
        player.entities:gotoAndTrigger('Salim', { eventId = 400, finishOption = 0 })
    end)

    it('gives Salim his default line between the request and the tool', function()
        player.entities:gotoAndTrigger('Salim', { eventId = 899, finishOption = 0 })
        assert(player:getQuestStatus(questLog, questId) == xi.questStatus.QUEST_ACCEPTED, 'quest was not accepted')
        player.entities:gotoAndTrigger('Salim', { eventId = 400, finishOption = 0 })
    end)

    for _, run in ipairs(runs) do
        it('completes with the ' .. run.name, function()
            completeRun(run)
            assert(player:hasCompletedQuest(questLog, questId), 'the quest did not complete')
            player.assert:hasItem(run.reward)
            assert(getQuestVar('Prog') == 0, 'completion did not end the attempt')
        end)
    end

    it('sends each hint once per attempt', function()
        startAttempt(scope)
        assert(triggerAndGetParams('Darha', 906, 0)[3] == 1, 'Darha did not hint at the small switch')
        assert(triggerAndGetParams('Striking_Snake', 903, 0)[3] == 2, 'Striking Snake did not hint at the medium switch')
        assert(triggerAndGetParams('Hungry_Wolf', 905, 0)[3] == 3, 'Hungry Wolf gave the wrong hint')
        player.entities:gotoAndTrigger('Darha', { eventId = 551, finishOption = 0 })
    end)

    it('undoes the pressed switches after a wrong one', function()
        startAttempt(scope)
        pressSwitches('SL')
        assert(getQuestVar('Step') == 2, 'the correct switches did not count')

        pressSwitches('S')
        assert(getQuestVar('Step') == 0, 'the wrong switch did not undo the others')

        pressSwitches(scope.order)
        player.entities:gotoAndTrigger('qm4', { eventId = 920, finishOption = 0 })
        player.assert:hasItem(scope.reward)
    end)

    it('keeps the pressed switches through a capture and rescue', function()
        startAttempt(scope)
        pressSwitches('S')
        getCaught()

        -- Nothing can be pressed until she is out.
        player.entities:gotoAndTrigger('Large_Switch')
        player.events:expectNotInEvent()

        rescueThief()
        pressSwitches('LM')
        player.entities:gotoAndTrigger('qm4', { eventId = 920, finishOption = 0 })
        player.assert:hasItem(scope.reward)
    end)

    it('fails on the third capture and starts over at Salim', function()
        startAttempt(scope)
        getCaught()
        rescueThief()
        getCaught()
        rescueThief()
        getCaught()

        player.entities:gotoAndTrigger('Small_Switch')
        player.events:expectNotInEvent()
        completeRun(scope)
        player.assert:hasItem(scope.reward)
    end)

    it('fails when leaving the Metalworks', function()
        startAttempt(scope)
        pressSwitches('SL')
        player:gotoZone(xi.zone.PORT_BASTOK)
        player:gotoZone(xi.zone.METALWORKS)

        player.entities:gotoAndTrigger('Medium_Switch')
        player.events:expectNotInEvent()
        completeRun(scope)
        player.assert:hasItem(scope.reward)
    end)

    it('fails when the pocket watch runs out', function()
        local now = GetSystemTime()
        stub('GetSystemTime', function()
            return now
        end)

        startAttempt(pocketWatch)
        now = now + 3599
        pressSwitches('L')

        now = now + 1
        player.packets:clear()
        player.entities:gotoAndTrigger('qm4')
        player.events:expectNotInEvent()

        -- A message with no speaker carries 0x8000 in its number.
        assert(packetReader.saidMessage(player, metalID.text.TIME_LIMIT_EXCEEDED + 0x8000), 'the time limit message was not shown')
        player.entities:gotoAndTrigger('Salim', { eventId = 899, finishOption = 0 })
    end)

    it('gives up at the ???', function()
        startAttempt(scope)
        player.entities:gotoAndTrigger('qm4', { eventId = 907, finishOption = 0 })
        assert(player:getQuestStatus(questLog, questId) == xi.questStatus.QUEST_ACCEPTED, 'declining gave up the quest')

        player.entities:gotoAndTrigger('qm4', { eventId = 907, finishOption = 1 })
        assert(player:getQuestStatus(questLog, questId) == xi.questStatus.QUEST_AVAILABLE, 'the quest was not dropped')
        player.entities:gotoAndTrigger('Salim', { eventId = 899, finishOption = 0 })
    end)

    it('holds the reward until there is room for it', function()
        startAttempt(scope)
        pressSwitches(scope.order)
        player:changeContainerSize(xi.inv.INVENTORY, -player:getFreeSlotsCount())
        player.entities:gotoAndTrigger('qm4', { eventId = 920, finishOption = 0 })
        player.assert.no:hasItem(scope.reward)
        assert(not player:hasCompletedQuest(questLog, questId), 'the quest completed without its reward')

        player:changeContainerSize(xi.inv.INVENTORY, 1)
        player.entities:gotoAndTrigger('qm4')
        player.events:expectNotInEvent()
        player.assert:hasItem(scope.reward)
        assert(player:hasCompletedQuest(questLog, questId), 'the quest did not complete')
    end)

    it('pays 10 gil for each guest scene with the harp', function()
        startAttempt(harp)
        local startGil = player:getGil()
        player.entities:gotoAndTrigger('Small_Switch', { eventId = 908, finishOption = 1154 })
        player.entities:gotoAndTrigger('Large_Switch', { eventId = 910, finishOption = 1282 })
        player.entities:gotoAndTrigger('Medium_Switch', { eventId = 909, finishOption = 1538 })
        pressSwitches(harp.order)
        assert(player:getGil() == startGil + 30, string.format('expected 30 gil, got %d', player:getGil() - startGil))
    end)

    it('repeats with any tool after the next conquest tally', function()
        local tally = NextConquestTally()
        stub('NextConquestTally', function()
            return tally
        end)

        -- An event whose params are all 0 is sent without any, so they read as zeros.
        assert(triggerAndGetParams('Salim', 899, 0)[6] == 0, 'the first job did not mention a friar')
        player:setCharVar(varPrefix .. 'Prog', 0)
        completeRun(scope)

        player.entities:gotoAndTrigger('Salim', { eventId = 400, finishOption = 0 })

        tally = tally + 7 * 86400
        assert(triggerAndGetParams('Salim', 899, 0)[6] == 2, 'the second job did not mention a bard')
        assert(triggerAndGetParams('qm4', 900, scope.menuOption)[6] == 2, 'the thieves did not remember the player')
        player:setCharVar(varPrefix .. 'Order', scope.orderIndex)
        pressSwitches(scope.order)
        player.entities:gotoAndTrigger('qm4', { eventId = 920, finishOption = 0 })
        assert(player:getItemCount(scope.reward) == 2, 'the repeat gave no reward')
    end)
end)
