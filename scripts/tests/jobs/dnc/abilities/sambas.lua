describe('Sambas', function()
    ---@type CClientEntityPair
    local player

    before_each(function()
        player = xi.test.world:spawnPlayer(
        {
            zone  = xi.zone.WEST_RONFAURE,
            job   = xi.job.DNC,
            level = 99,
        })
    end)

    local cases =
    {
        { name = 'Drain Samba',     ability = xi.jobAbility.DRAIN_SAMBA,     effect = xi.effect.DRAIN_SAMBA, duration = 120 },
        { name = 'Drain Samba II',  ability = xi.jobAbility.DRAIN_SAMBA_II,  effect = xi.effect.DRAIN_SAMBA, duration = 90  },
        { name = 'Drain Samba III', ability = xi.jobAbility.DRAIN_SAMBA_III, effect = xi.effect.DRAIN_SAMBA, duration = 90  },
        { name = 'Aspir Samba',     ability = xi.jobAbility.ASPIR_SAMBA,     effect = xi.effect.ASPIR_SAMBA, duration = 120 },
        { name = 'Aspir Samba II',  ability = xi.jobAbility.ASPIR_SAMBA_II,  effect = xi.effect.ASPIR_SAMBA, duration = 90  },
        { name = 'Haste Samba',     ability = xi.jobAbility.HASTE_SAMBA,     effect = xi.effect.HASTE_SAMBA, duration = 90  },
    }

    it('lasts as long as retail without duration bonuses', function()
        for _, case in ipairs(cases) do
            player:delStatusEffect(case.effect)
            player:resetRecasts()
            player:setTP(3000)
            player.actions:useAbility(player, case.ability)
            xi.test.world:tickEntity(player)

            local effect = player:getStatusEffect(case.effect)
            assert(effect, string.format('%s applied no effect', case.name))

            local remaining = effect:getTimeRemaining() / 1000
            assert(
                remaining > case.duration - 5 and remaining <= case.duration,
                string.format('%s: expected %ds, got %.1fs', case.name, case.duration, remaining)
            )
        end
    end)
end)
