-----------------------------------
-- Rock Racketeer (Windurst, Quest ID: 26)
-- Starts with Nanaa Mihgo in Windurst Woods (J-3) !pos 62 -4 240 241
-- Requires Windurst Fame 3 and completion of Mihgo's Amigo
-----------------------------------

-- the actors
local nanaa = 'Nanaa_Mihgo'
local varun = 'Varun'
local ardea = 'Ardea'
local bopa = 'Bopa_Greso'
local cha = 'Cha_Lebagta'
local seam = 'Mythril_Seam'
local seamPos = { x = 210, z = -63 }

-- sets up a new character with the requirements for Rock Racketeer, along with mission completions for first zone-in cutscenes
local function newCharacter()
    local player = xi.test.world:spawnPlayer()
    player:setLevel(99)
    player:addMission(xi.mission.log_id.ASA, xi.mission.id.asa.BURGEONING_DREAD)
    player:addMission(xi.mission.log_id.ACP, xi.mission.id.acp.A_CRYSTALLINE_PROPHECY_FIN)
    player:addMission(xi.mission.log_id.ROV, xi.mission.id.rov.A_RHAPSODY_FOR_THE_AGES)
    player:addMission(xi.mission.log_id.SOA, xi.mission.id.soa.ABOMINATION)
    player:setFame(xi.fameArea.WINDURST, 125)
    player:completeQuest(xi.questLog.WINDURST, xi.quest.id.windurst.MIHGOS_AMIGO)
    return player
end

-- gets the progress of this quest, log 2 is for Windurst, quest 26 is Rock Racketeer
local function progress(player)
    return player:getCharVar('Quest[2][26]Prog')
end

-- gets the entity nearest to the player, for zones with multiple npcs of the same name
local function findNear(player, name, position)
    local nearest
    local nearestDistance = math.huge

    for _, entity in ipairs(player:getZone():queryEntitiesByName(name)) do
        local dx = entity:getXPos() - position.x
        local dz = entity:getZPos() - position.z
        local distance = dx * dx + dz * dz

        if distance < nearestDistance then
            nearest = entity
            nearestDistance = distance
        end
    end

    return assert(nearest, fmt('No -{}- found in this zone.', name))
end

-- get the correct visible Nanaa
local function getNanaa(player)
    for _, entity in ipairs(player:getZone():queryEntitiesByName(nanaa)) do
        if entity:getStatus() == xi.status.NORMAL then
            return entity
        end
    end
end

local function getQuestSeam(player)
    return findNear(player, seam, seamPos)
end

local function fixSeamRoll(roll)
    local originalRandomInt = math.randomInt

    stub('math.randomInt', function(low, high)
        if low == 1 and high == 100 then
            return roll
        end

        return originalRandomInt(low, high)
    end)
end

describe('Quest: Rock Racketeer', function()
    describe('from the offer to the reward', function()
        ---@type CClientEntityPair
        local player
        local nanaaID

        setup(function()
            player = newCharacter()
            player:gotoZone(xi.zone.WINDURST_WOODS)
            nanaaID = assert(getNanaa(player), 'Failed to find visible Nanaa Mihgo'):getID()
        end)

        it('is offered by Nanaa Mihgo from Windurst Woods fame level 3', function()
            -- try without level 3 fame
            player:setFame(xi.fameArea.WINDURST, 124)

            player.entities:gotoAndTrigger(nanaaID, { eventId = 76 })
            player.assert.no:hasQuest(xi.questLog.WINDURST, xi.quest.id.windurst.ROCK_RACKETEER)

            -- try with level 3 fame
            player:setFame(xi.fameArea.WINDURST, 125)
            player.entities:gotoAndTrigger(nanaaID, { eventId = 93, finishOption = 1 })
            player.assert
                :hasQuest(xi.questLog.WINDURST, xi.quest.id.windurst.ROCK_RACKETEER)
                :hasKI(xi.keyItem.SHARP_GRAY_STONE)
        end)

        it('has Nanaa Mihgo and two optional townfolk talk about the stone', function()
            -- talk to Nanaa and optional npcs to verify correct events play
            player.entities:gotoAndTrigger(nanaaID, { eventId = 94 })
            player.entities:gotoAndTrigger(bopa, { eventId = 96 })
            player.entities:gotoAndTrigger(cha, { eventId = 97 })
        end)

        it('travel to Bastok Markets to speak with Ardea', function()
            -- test refusing to sell at first
            player:gotoZone(xi.zone.BASTOK_MARKETS)
            player.entities:gotoAndTrigger(ardea, { eventId = 261, finishOption = 1 })
            player.assert:hasKI(xi.keyItem.SHARP_GRAY_STONE)
            assert(progress(player) == 0, fmt('player progress is {}', progress(player)))
        end)

        it('return to Nanaa Mihgo to get scolded', function()
            player:gotoZone(xi.zone.WINDURST_WOODS)
            player.entities:gotoAndTrigger(nanaaID, { eventId = 95 })
        end)

        it('travel to Bastok Markets to sell the stone to Ardea', function()
            player:gotoZone(xi.zone.BASTOK_MARKETS)
            local gil = player:getGil()
            player.entities:gotoAndTrigger(ardea, { eventId = 261, finishOption = 0 })
            player.assert.no:hasKI(xi.keyItem.SHARP_GRAY_STONE)
            -- check gil before and after, Ardea pays a pitiful 10 gil
            assert(player:getGil() == gil + math.floor(10 * xi.settings.main.GIL_RATE), fmt('player gil went from {} to {}', gil, player:getGil()))
            assert(progress(player) == 1, fmt('player progress is {}', progress(player)))
            -- check again after sale to confirm next event id
            player.entities:gotoAndTrigger(ardea, { eventId = 262 })
        end)

        it('return to Windurst Woods and speak with Nanaa', function()
            player:gotoZone(xi.zone.WINDURST_WOODS)
            player.entities:gotoAndTrigger(nanaaID, { eventId = 98 })
            assert(progress(player) == 2, fmt('player progress is {}', progress(player)))
            -- talk to her again for follow up same message but different event id
            player.entities:gotoAndTrigger(nanaaID, { eventId = 99 })
        end)

        it('sent to speak with Varun', function()
            -- Varun tells story with event 100
            player.entities:gotoAndTrigger(varun, { eventId = 100 })
            -- Varun only names the stone with event 101
            player.entities:gotoAndTrigger(varun, { eventId = 101 })
        end)

        it('return to Ardea to buy back stone', function()
            player:gotoZone(xi.zone.BASTOK_MARKETS)
            -- Ardea doesn't have the stone anymore
            player.entities:gotoAndTrigger(ardea, { eventId = 263 })
        end)

        it('travel to Palborough Mines to test mining fail', function()
            -- test mining with a fail
            player:gotoZone(xi.zone.PALBOROUGH_MINES)
            player:addItem(xi.item.PICKAXE)
            -- use stub to temporarily change the outcome of the randomInt function to fail
            fixSeamRoll(100)
            player.actions:tradeNpc(getQuestSeam(player), { xi.item.PICKAXE }, { eventId = 47 })
            player.assert.no:hasItem(xi.item.PICKAXE)
            player.assert.no:hasItem(xi.item.SHARP_STONE)
        end)

        it('dig the Sharp Stone out of the Mythril Seam', function()
            player:addItem(xi.item.PICKAXE)
            -- use stub to temporarily change the outcome again to succeed
            fixSeamRoll(1)
            player.actions:tradeNpc(getQuestSeam(player), { xi.item.PICKAXE }, { eventId = 51 })
            player.assert:hasItem(xi.item.SHARP_STONE)
            player.assert.no:hasItem(xi.item.PICKAXE)
            assert(progress(player) == 3, fmt('player progress is {}', progress(player)))
        end)

        it('tests trading the wrong item to Varun', function()
            player:gotoZone(xi.zone.WINDURST_WOODS)
            player:addItem(xi.item.CHUNK_OF_MINE_GRAVEL)
            player.actions:tradeNpc(varun, { xi.item.CHUNK_OF_MINE_GRAVEL })
            player.events:expectNotInEvent()
            player.assert:hasItem(xi.item.CHUNK_OF_MINE_GRAVEL)
            player.assert:hasQuest(xi.questLog.WINDURST, xi.quest.id.windurst.ROCK_RACKETEER)
        end)

        it('trade the Sharp Stone to Varun', function()
            -- rewards 2100 gil and 30 fame
            local gil = player:getGil()
            local fame = player:getFame(xi.fameArea.WINDURST)
            player.actions:tradeNpc(varun, { xi.item.SHARP_STONE }, { eventId = 102 })
            player.assert:hasCompletedQuest(xi.questLog.WINDURST, xi.quest.id.windurst.ROCK_RACKETEER)
            player.assert.no:hasItem(xi.item.SHARP_STONE)
            assert(player:getGil() == gil + 2100, fmt('player gil went from {} to {}', gil, player:getGil()))
            assert(player:getFame(xi.fameArea.WINDURST) == fame + 30, fmt('fame went from {} to {}', fame, player:getFame(xi.fameArea.WINDURST)))
        end)

        it('is thanked repeatedly until the next zone change', function()
            player.entities:gotoAndTrigger(varun, { eventId = 103 })
            player.entities:gotoAndTrigger(bopa, { eventId = 96 })
            player.entities:gotoAndTrigger(cha, { eventId = 97 })
            -- change zones to clear flag
            player:gotoZone(xi.zone.WINDURST_WALLS)
            player:gotoZone(xi.zone.WINDURST_WOODS)
            player.entities:gotoAndTrigger(varun, { eventId = 104 })
        end)
    end)
end)
