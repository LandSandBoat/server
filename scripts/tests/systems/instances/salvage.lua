local instances = require('scripts.tests.helpers.instances')

describe('Zhayolm Remnants', function()
    ---@type CClientEntityPair
    local player
    local instance

    before_each(function()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.ALZADAAL_UNDERSEA_RUINS, level = 75 })
        player:addKeyItem(xi.keyItem.REMNANTS_PERMIT)
        instances.create(player, xi.zone.ZHAYOLM_REMNANTS, 'zhayolm_remnants')
        player:setPos(0, 0, 0, 0, xi.zone.ZHAYOLM_REMNANTS)
        instance = instances.arrive(player, xi.zone.ZHAYOLM_REMNANTS)
    end)

    it('takes the permit, seals the player and spawns the first floor', function()
        player.assert:hasEffect(xi.effect.ENCUMBRANCE_I)
        player.assert:hasEffect(xi.effect.DEBILITATION)
        player.assert.no:hasKI(xi.keyItem.REMNANTS_PERMIT)
        assert(instance:getStage() == 1 and instances.countAlive(instance) > 0, 'The first floor is empty')
    end)

    it('plays the exit event when it fails', function()
        instance:fail()
        player.events:expect({ eventId = 1 })
        player.assert:inZone(xi.zone.ALZADAAL_UNDERSEA_RUINS)
    end)

    local ID    = zones[xi.zone.ZHAYOLM_REMNANTS]
    local sides =
    {
        north =
        {
            mobs =
            {
                utils.slice(ID.mob.MAMOOL_JA_SAVANT, 2, 11),
                utils.slice(ID.mob.MAMOOL_JA_SOPHIST, 1, 10),
                utils.slice(ID.mob.MAMOOL_JA_MIMICKER, 1, 12),
            },

            rampart = ID.mob.ARCHAIC_RAMPART[2],
            loot    = { [xi.item.ENYOS_GAUNTLETS] = 1, [xi.item.NEMAINS_CUFFS] = 1 },
        },
        south =
        {
            mobs =
            {
                utils.slice(ID.mob.MAMOOL_JA_ZENIST, 6, 12),
                utils.slice(ID.mob.MAMOOL_JA_SPEARMAN, 2, 8),
                utils.slice(ID.mob.MAMOOL_JA_STRAPER, 1, 7),
                utils.slice(ID.mob.MAMOOL_JA_BOUNDER, 2, 4),
            },

            rampart = ID.mob.ARCHAIC_RAMPART[1],
            loot    = { [xi.item.HUMILUS_CELL] = 5, [xi.item.SPISSATUS_CELL] = 5 },
        },
    }

    for name, side in pairs(sides) do
        it(string.format('gives the third floor boss its loot when the %s Rampart dies last', name), function()
            instance:setStage(3)
            xi.salvage.spawnGroup(instance, { side.mobs, side.rampart })

            for _, group in ipairs(side.mobs) do
                for _, mobID in ipairs(group) do
                    local mob = assert(GetMobByID(mobID, instance))
                    mob:setMobMod(xi.mobMod.NO_DROPS, 1) -- leaves the bag empty for the boss's loot
                    player:claimAndKillMob(mob)
                end
            end

            local boss = assert(GetMobByID(ID.mob.POROGGO_MADAME[3], instance))
            assert(not boss:isSpawned(), 'The boss came before the Rampart died')
            player:claimAndKillMob(assert(GetMobByID(side.rampart, instance)))
            assert(boss:isSpawned(), 'The boss did not spawn')
            player:claimAndKillMob(boss)
            xi.test.world:skipTime(5)

            for itemID, count in pairs(side.loot) do
                assert(player:getItemCount(itemID) == count, string.format('%d of item %d', player:getItemCount(itemID), itemID))
            end
        end)
    end
end)
