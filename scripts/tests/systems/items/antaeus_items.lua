local perforatedWing = require('scripts/items/perforated_wing')
local seaMonkVenom = require('scripts/items/vial_of_sea_monk_venom')
local undyingMoiety = require('scripts/items/undying_moiety')

describe('Antaeus item effects', function()
    ---@type CClientEntityPair
    local player
    ---@type CBaseEntity
    local mob

    before_each(function()
        player = xi.test.world:spawnPlayer(
        {
            job = xi.job.WAR,
            level = 75,
            zone = xi.zone.DYNAMIS_QUFIM,
        })

        mob = player.entities:moveTo('Antaeus')
    end)

    it('Perforated Wing removes Mighty Strikes', function()
        mob:addStatusEffect(xi.effect.MIGHTY_STRIKES, { power = 1, duration = 7200, origin = mob })
        assert(mob:hasStatusEffect(xi.effect.MIGHTY_STRIKES))

        ---@diagnostic disable-next-line: missing-parameter
        perforatedWing.onItemUse(mob)

        assert(not mob:hasStatusEffect(xi.effect.MIGHTY_STRIKES))
    end)

    it('Sea Monk Venom removes Regen', function()
        mob:setMod(xi.mod.REGEN, 1000)
        assert(mob:getMod(xi.mod.REGEN) == 1000)

        ---@diagnostic disable-next-line: missing-parameter
        seaMonkVenom.onItemUse(mob)

        assert(mob:getMod(xi.mod.REGEN) == 0)
    end)

    it('Undying Moiety removes Received Damage Cap', function()
        mob:setMod(xi.mod.RECEIVED_DAMAGE_CAP, 100)
        assert(mob:getMod(xi.mod.RECEIVED_DAMAGE_CAP) == 100)

        ---@diagnostic disable-next-line: missing-parameter
        undyingMoiety.onItemUse(mob)

        assert(mob:getMod(xi.mod.RECEIVED_DAMAGE_CAP) == 0)
    end)
end)
