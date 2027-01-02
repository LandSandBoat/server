describe('Elemental Seal', function()
    ---@type CClientEntityPair
    local caster
    ---@type CClientEntityPair
    local target

    local function requiredBonusMacc(element, skillType)
        for bonusMacc = 0, 2000 do
            local resist = xi.combat.magicHitRate.calculateResistRate(caster, target,
                {
                    magicalElement = element,
                    skillType      = skillType,
                    bonusMacc      = bonusMacc,
                })

            if resist == 1 then
                return bonusMacc
            end
        end

        error('spell never landed unresisted')
    end

    before_each(function()
        caster = xi.test.world:spawnPlayer(
            {
                zone  = xi.zone.GM_HOME,
                job   = xi.job.BLM,
                level = 75,
            })
        target = xi.test.world:spawnPlayer({ zone = xi.zone.GM_HOME })
        target:setMod(xi.mod.MEVA, 1000)

        stub('math.randomFloat', 0.5)
    end)

    local cases =
    {
        { name = 'elemental magic',  element = xi.element.FIRE,    skillType = xi.skill.ELEMENTAL_MAGIC  },
        { name = 'enfeebling magic', element = xi.element.ICE,     skillType = xi.skill.ENFEEBLING_MAGIC },
        { name = 'dark magic',       element = xi.element.THUNDER, skillType = xi.skill.DARK_MAGIC       },
        { name = 'divine magic',     element = xi.element.LIGHT,   skillType = xi.skill.DIVINE_MAGIC     },
        { name = 'healing magic',    element = xi.element.LIGHT,   skillType = xi.skill.HEALING_MAGIC    },
        { name = 'songs',            element = xi.element.EARTH,   skillType = xi.skill.SINGING          },
        { name = 'ninjutsu',         element = xi.element.EARTH,   skillType = xi.skill.NINJUTSU         },
        { name = 'blue magic',       element = xi.element.WATER,   skillType = xi.skill.BLUE_MAGIC       },
    }

    for _, case in ipairs(cases) do
        it(string.format('adds 256 magic accuracy to %s', case.name), function()
            local baseline = requiredBonusMacc(case.element, case.skillType)

            caster:addStatusEffect(xi.effect.ELEMENTAL_SEAL, { power = 1, duration = 60, origin = caster })
            local withSeal = requiredBonusMacc(case.element, case.skillType)

            assert(baseline - withSeal == 256,
                string.format('expected 256 magic accuracy, got %d', baseline - withSeal))
        end)
    end

    local sealOrders =
    {
        { name = 'replaces Dark Seal',       first = xi.effect.DARK_SEAL,      second = xi.effect.ELEMENTAL_SEAL },
        { name = 'is replaced by Dark Seal', first = xi.effect.ELEMENTAL_SEAL, second = xi.effect.DARK_SEAL      },
    }

    for _, order in ipairs(sealOrders) do
        it(string.format('%s without stacking magic accuracy', order.name), function()
            local baseline = requiredBonusMacc(xi.element.THUNDER, xi.skill.DARK_MAGIC)

            caster:addStatusEffect(order.first, { power = 1, duration = 60, origin = caster })
            caster.assert:hasEffect(order.first)

            caster:addStatusEffect(order.second, { power = 1, duration = 60, origin = caster })
            caster.assert:hasEffect(order.second)
            caster.assert.no:hasEffect(order.first)

            local withSeals = requiredBonusMacc(xi.element.THUNDER, xi.skill.DARK_MAGIC)

            assert(baseline - withSeals == 256,
                string.format('expected 256 magic accuracy, got %d', baseline - withSeals))
        end)
    end
end)
