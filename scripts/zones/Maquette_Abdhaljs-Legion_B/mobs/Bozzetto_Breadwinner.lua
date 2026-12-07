-----------------------------------
-- Bozzetto Breadwinner (Meeble)
-- https://ffxiclopedia.fandom.com/wiki/Ambuscade/Battlefield_Archive/Bozzetto_Breadwinner
--
-- Will Warble approximately once every 30 seconds.
-- Every Warble move has roughly 2 seconds of readying time on Very Easy,
-- shortening as the difficulty setting rises.
-- Warbles have a chance to summon Urchins and activate the Housemaker,
-- and will wake any nearby Urchins. Inflicting Silence on the Breadwinner
-- may (but not reliably so) prevent Warbles from summoning Urchins or
-- activating the Housemaker.[3].
-----------------------------------
mixins = { require('scripts/mixins/job_special') }
-----------------------------------
local entity = {}

local warbles =
{
    xi.mobSkill.FIRE_MEEBLE_WARBLE,
    xi.mobSkill.BLIZZARD_MEEBLE_WARBLE,
    xi.mobSkill.THUNDER_MEEBLE_WARBLE,
    xi.mobSkill.STONE_MEEBLE_WARBLE,
    xi.mobSkill.WATER_MEEBLE_WARBLE,
    xi.mobSkill.AERO_MEEBLE_WARBLE,
}

local doWarble
doWarble = function(mob)
    if mob:isEngaged() then
        mob:useMobAbility(warbles[math.randomInt(1, #warbles)])

        -- Again in 30s
        mob:timer(30000, function(mobArg)
            doWarble(mobArg)
        end)
    end
end

entity.onMobInitialize = function(mob)
    -- Clod Spikes: Become active during Hundred Fists. Deals earth damage and inflicts a potent
    -- Slow effect on any player who physically strikes the Breadwinner.
    -- The Slow effect is strong enough to overwite Haste II.
    mob:addListener('TAKE_DAMAGE', 'BREADWINNDER_TAKE_DAMAGE', function(mobArg, amount, attacker, attackType, damageType)
        if mobArg:hasStatusEffect(xi.effect.HUNDRED_FISTS) then
            attacker:addStatusEffect(xi.effect.SLOW, { power = 30 * 100, duration = 60, origin = mob })
        end
    end)
end

entity.onMobSpawn = function(mob)
    xi.mix.jobSpecial.config(mob, {
        specials =
        {
            { id = xi.mobSkill.HUNDRED_FISTS_1, hpp = 50, duration = 45 },
        },
    })
end

entity.onMobEngage = function(mob, target)
    -- After 30s, start warbling
    mob:timer(30000, function(mobArg)
        doWarble(mobArg)
    end)
end

return entity
