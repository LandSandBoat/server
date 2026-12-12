describe('Spawns placed by scripts', function()
    local player

    before_each(function()
        player = xi.test.world:spawnPlayer()
        player:setUnkillable(true)
    end)

    it('calls Xolotl\'s adds beside him away from his home', function()
        local ID = zones[xi.zone.ATTOHWA_CHASM]

        -- His adds despawn in the day.
        xi.test.world:setVanaTime(22, 0)
        player:gotoZone(xi.zone.ATTOHWA_CHASM)

        -- The zone keeps ticking between tests, so clear anything left up.
        for _, id in ipairs({ ID.mob.XOLOTL, ID.mob.XOLOTL + 1, ID.mob.XOLOTL + 2 }) do
            player.entities:get(id):despawn()
        end

        local xolotl = player.entities:get(ID.mob.XOLOTL)
        xolotl:spawn()
        xolotl:setPos(-520.369, -3.507, 19.853)
        xolotl:setLocalVar('hound_spawn_time', 0)
        xolotl:setLocalVar('sacrifice_spawn_time', 0)
        player.entities:moveTo(xolotl)
        xolotl:updateEnmity(player)

        for _, petId in ipairs({ ID.mob.XOLOTL + 1, ID.mob.XOLOTL + 2 }) do
            local pet = player.entities:get(petId)

            for _ = 1, 30 do
                if pet:isSpawned() then
                    break
                end

                xi.test.world:skipTime(1)
            end

            assert(pet:isSpawned(), string.format('%s was never called', pet:getName()))
            assert(pet:checkDistance(xolotl) < 5, string.format('%s appeared %.1f yalms from Xolotl', pet:getName(), pet:checkDistance(xolotl)))
        end
    end)

    it('puts pets and adds where their script places them', function()
        local samples =
        {
            { zone = xi.zone.THE_SHRINE_OF_RUAVITAU, id = 17506397, name = 'Slave_Globe'       },
            { zone = xi.zone.EASTERN_ALTEPA_DESERT,  id = 17244373, name = 'Antican_Decurio'   },
            { zone = xi.zone.ABYSSEA_KONSCHTAT,      id = 16838993, name = 'Arimaspi'          },
            { zone = xi.zone.MAMOOK,                 id = 17043506, name = 'Mamool_Jas_Wyvern' },
            { zone = xi.zone.CASTLE_ZVAHL_BAILEYS,   id = 17436928, name = 'Demons_Elemental'  },
            { zone = xi.zone.DYNAMIS_BEAUCEDINE,     id = 17326604, name = 'Hydras_Hound'      },
        }

        for _, sample in ipairs(samples) do
            player:gotoZone(sample.zone)

            local mob  = player.entities:get(sample.id)
            local home = mob:getSpawnPos()
            mob:despawn()
            mob:setSpawn(home.x + 10, home.y, home.z + 10)
            mob:spawn()

            assert(mob:isSpawned(), string.format('%s did not spawn', sample.name))

            -- It starts roaming as it spawns, so check the spawn point.
            local spawnPos = mob:getSpawnPos()
            assert(math.abs(spawnPos.x - (home.x + 10)) < 0.01, string.format('%s spawned at x %.1f, not %.1f', sample.name, spawnPos.x, home.x + 10))
            assert(math.abs(spawnPos.z - (home.z + 10)) < 0.01, string.format('%s spawned at z %.1f, not %.1f', sample.name, spawnPos.z, home.z + 10))
        end
    end)
end)
