describe('Job traits', function()
    it('grants a rank at its level', function()
        local below = xi.test.world:spawnPlayer({ zone = xi.zone.WEST_RONFAURE, job = xi.job.WAR, level = 29 })
        local at    = xi.test.world:spawnPlayer({ zone = xi.zone.WEST_RONFAURE, job = xi.job.WAR, level = 30 })

        assert(not below:hasTrait(xi.trait.ATTACK_BONUS), 'Warrior 29 should not have Attack Bonus')
        assert(at:hasTrait(xi.trait.ATTACK_BONUS), 'Warrior 30 should have Attack Bonus')
    end)

    it('grants a support job trait at the support job level', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.WEST_RONFAURE, job = xi.job.WAR, level = 30 })
        player:changesJob(xi.job.THF)
        player:setsLevel(15)

        assert(player:hasTrait(xi.trait.TREASURE_HUNTER), 'WAR/THF15 should have Treasure Hunter')
    end)

    it('grants a rank that has no lower ranks', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.WEST_RONFAURE, job = xi.job.THF, level = 45 })

        assert(player:hasTrait(xi.trait.TREASURE_HUNTER_II), 'Thief 45 should have Treasure Hunter II')
    end)

    it('applies the highest rank', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.WEST_RONFAURE, job = xi.job.DNC, level = 99 })

        assert(player:getMod(xi.mod.SKILLCHAINBONUS) == 23, string.format('Dancer 99 Skillchain Bonus is %d, expected 23', player:getMod(xi.mod.SKILLCHAINBONUS)))
    end)

    it('withholds a merit trait until the merit is upgraded', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.WEST_RONFAURE, job = xi.job.MNK, level = 99 })

        assert(not player:hasTrait(xi.trait.INVIGORATE), 'Monk without the merit should not have Invigorate')
    end)

    it('grants a blue magic trait from set spells', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.WEST_RONFAURE, job = xi.job.BLU, level = 75 })

        assert(not player:hasTrait(xi.trait.BEAST_KILLER), 'Blue Mage without set spells should not have Beast Killer')

        player:addSpell(xi.magic.spell.SPROUT_SMACK)
        player:addSpell(xi.magic.spell.WILD_OATS)
        player.actions:setBlueSpells({ xi.magic.spell.SPROUT_SMACK, xi.magic.spell.WILD_OATS })

        assert(player:hasTrait(xi.trait.BEAST_KILLER), 'Blue Mage with Sprout Smack and Wild Oats set should have Beast Killer')
        assert(player:getMod(xi.mod.BEAST_KILLER) == 8, string.format('Beast Killer is %d, expected 8', player:getMod(xi.mod.BEAST_KILLER)))
    end)

    it('replaces Double Attack with Triple Attack', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.WEST_RONFAURE, job = xi.job.BLU, level = 99 })
        local spells =
        {
            xi.magic.spell.ACRID_STREAM,
            xi.magic.spell.DEMORALIZING_ROAR,
            xi.magic.spell.EMPTY_THRASH,
            xi.magic.spell.HEAVY_STRIKE,
        }

        for _, spell in ipairs(spells) do
            player:addSpell(spell)
        end

        player.actions:setBlueSpells(spells)

        assert(player:getMod(xi.mod.TRIPLE_ATTACK) == 5, string.format('Triple Attack is %d, expected 5', player:getMod(xi.mod.TRIPLE_ATTACK)))
        assert(player:getMod(xi.mod.DOUBLE_ATTACK) == 0, string.format('Double Attack is %d, expected 0', player:getMod(xi.mod.DOUBLE_ATTACK)))
        assert(not player:hasTrait(xi.trait.DOUBLE_ATTACK), 'Triple Attack should replace Double Attack')
    end)

    it('replaces Gilfinder with Treasure Hunter', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.WEST_RONFAURE, job = xi.job.BLU, level = 99 })
        local spells = { xi.magic.spell.CHARGED_WHISKER, xi.magic.spell.AMORPHIC_SPIKES, xi.magic.spell.EVERYONES_GRUDGE }

        for _, spell in ipairs(spells) do
            player:addSpell(spell)
        end

        player.actions:setBlueSpells(spells)

        assert(player:getMod(xi.mod.TREASURE_HUNTER) == 1, string.format('Treasure Hunter is %d, expected 1', player:getMod(xi.mod.TREASURE_HUNTER)))
        assert(player:getMod(xi.mod.GILFINDER) == 0, string.format('Gilfinder is %d, expected 0', player:getMod(xi.mod.GILFINDER)))
        assert(not player:hasTrait(xi.trait.GILFINDER), 'Treasure Hunter should replace Gilfinder')
    end)

    describe('Job Trait Bonus gifts', function()
        ---@type CClientEntityPair
        local player

        local function setSpells(spells)
            for _, spell in ipairs(spells) do
                player:addSpell(spell)
            end

            player.actions:setBlueSpells(spells)
        end

        before_each(function()
            player = xi.test.world:spawnPlayer({ zone = xi.zone.WEST_RONFAURE, job = xi.job.BLU, level = 99 })
            player:masterJob()
        end)

        it('raise a blue magic trait by two ranks', function()
            setSpells({ xi.magic.spell.VENOM_SHELL, xi.magic.spell.POISON_BREATH })

            assert(player:getMod(xi.mod.MPHEAL) == 9, string.format('MP while healing is %d, expected 9', player:getMod(xi.mod.MPHEAL)))
            assert(player:getMod(xi.mod.CLEAR_MIND) == 1, string.format('Clear Mind is %d, expected 1', player:getMod(xi.mod.CLEAR_MIND)))
        end)

        it('do not turn Double Attack into Triple Attack', function()
            setSpells({ xi.magic.spell.ACRID_STREAM, xi.magic.spell.DEMORALIZING_ROAR })

            assert(player:getMod(xi.mod.DOUBLE_ATTACK) == 7, string.format('Double Attack is %d, expected 7', player:getMod(xi.mod.DOUBLE_ATTACK)))
            assert(player:getMod(xi.mod.TRIPLE_ATTACK) == 0, string.format('Triple Attack is %d, expected 0', player:getMod(xi.mod.TRIPLE_ATTACK)))
        end)

        it('do not double Triple Attack', function()
            setSpells(
                {
                    xi.magic.spell.ACRID_STREAM,
                    xi.magic.spell.DEMORALIZING_ROAR,
                    xi.magic.spell.EMPTY_THRASH,
                    xi.magic.spell.HEAVY_STRIKE,
                })

            assert(player:getMod(xi.mod.TRIPLE_ATTACK) == 5, string.format('Triple Attack is %d, expected 5', player:getMod(xi.mod.TRIPLE_ATTACK)))
        end)

        it('do not turn Gilfinder into Treasure Hunter', function()
            setSpells({ xi.magic.spell.CHARGED_WHISKER, xi.magic.spell.AMORPHIC_SPIKES })

            assert(player:getMod(xi.mod.GILFINDER) == 1, string.format('Gilfinder is %d, expected 1', player:getMod(xi.mod.GILFINDER)))
            assert(player:getMod(xi.mod.TREASURE_HUNTER) == 0, string.format('Treasure Hunter is %d, expected 0', player:getMod(xi.mod.TREASURE_HUNTER)))
        end)

        it('do not double Treasure Hunter', function()
            setSpells({ xi.magic.spell.CHARGED_WHISKER, xi.magic.spell.AMORPHIC_SPIKES, xi.magic.spell.EVERYONES_GRUDGE })

            assert(player:getMod(xi.mod.TREASURE_HUNTER) == 1, string.format('Treasure Hunter is %d, expected 1', player:getMod(xi.mod.TREASURE_HUNTER)))
        end)
    end)
end)
