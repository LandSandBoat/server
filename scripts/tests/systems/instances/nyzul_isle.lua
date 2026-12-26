local instances = require('scripts.tests.helpers.instances')

describe('Nyzul Isle Investigation', function()
    ---@type CClientEntityPair
    local player

    before_each(function()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.ALZADAAL_UNDERSEA_RUINS, level = 75 })
        player:addKeyItem(xi.keyItem.NYZUL_ISLE_ASSAULT_ORDERS)
        player.entities:gotoAndTrigger('_20m')
        player.events:update(405, 0)
        instances.awaitCreation(player, xi.zone.NYZUL_ISLE, 'nyzul_isle_investigation')

        -- Cancelling the runic seal's event starts the transport event.
        player.events:finish(405, utils.EVENT_CANCELLED_OPTION)
        player.events:finish(116, 1)
        instances.arrive(player, xi.zone.NYZUL_ISLE)
    end)

    it('takes the player in and removes their orders', function()
        player.assert.no:hasKI(xi.keyItem.NYZUL_ISLE_ASSAULT_ORDERS)
        assert(player:getCharVar('assaultEntered') ~= 0)
    end)

    it('contains every floor boss', function()
        local instance  = assert(player:getInstance())
        local firstBoss = zones[xi.zone.NYZUL_ISLE].mob.BOSS_OFFSET
        for mobID = firstBoss, firstBoss + 5 do
            assert(GetMobByID(mobID, instance), string.format('Mob %d is missing', mobID))
        end
    end)

    local bosses =
    {
        [ 20] = { offset = 0, armor = { xi.item.ASKAR_GAMBIERAS, xi.item.DENALI_GAMASHES,   xi.item.GOLIARD_CLOGS   } },
        [ 40] = { offset = 1, armor = { xi.item.ASKAR_DIRS,      xi.item.DENALI_KECKS,      xi.item.GOLIARD_TREWS   } },
        [ 60] = { offset = 3, armor = { xi.item.ASKAR_MANOPOLAS, xi.item.DENALI_WRISTBANDS, xi.item.GOLIARD_CUFFS   } },
        [ 80] = { offset = 4, armor = { xi.item.ASKAR_KORAZIN,   xi.item.DENALI_JACKET,     xi.item.GOLIARD_SAIO    } },
        [100] = { offset = 5, armor = { xi.item.ASKAR_ZUCCHETTO, xi.item.DENALI_BONNET,     xi.item.GOLIARD_CHAPEAU } },
    }

    local function countItems(items)
        local count = 0
        for _, itemID in pairs(items) do
            count = count + player:getItemCount(itemID)
        end

        return count
    end

    for floor, boss in pairs(bosses) do
        it(string.format('drops one weapon and one piece of armor from the boss of floor %d', floor), function()
            local instance = assert(player:getInstance())
            local bossId   = zones[xi.zone.NYZUL_ISLE].mob.BOSS_OFFSET + boss.offset

            xi.test.world:setSetting('map.DROP_RATE_MULTIPLIER', 5) -- makes the armor certain
            instance:setLocalVar('Nyzul_Current_Floor', floor)
            SpawnMob(bossId, instance)
            player:claimAndKillMob(assert(GetMobByID(bossId, instance)))
            xi.test.world:skipTime(5)

            assert(countItems(xi.nyzul.baseWeapons) == 1, string.format('%d weapons', countItems(xi.nyzul.baseWeapons)))
            assert(countItems(boss.armor) == 1, string.format('%d pieces of armor', countItems(boss.armor)))
        end)
    end

    it('plays the exit event when it fails', function()
        player.events:expect({ eventId = 51 })

        player:getInstance():fail()
        player.events:expect({ eventId = 1 })
        player.assert:inZone(xi.zone.ALZADAAL_UNDERSEA_RUINS)
    end)
end)
