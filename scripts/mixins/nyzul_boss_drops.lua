-----------------------------------
-- Armor of the bosses on every 20th floor of Nyzul Isle
-----------------------------------
require('scripts/globals/mixins')
-----------------------------------
xi = xi or {}
xi.mix = xi.mix or {}
g_mixins = g_mixins or {}

-- JP wiki, FFXIclopedia, BG Wiki, which has Denali Gamashes on floor 40
local armorByFloor =
{
    [ 20] = { xi.item.ASKAR_GAMBIERAS, xi.item.DENALI_GAMASHES,   xi.item.GOLIARD_CLOGS   },
    [ 40] = { xi.item.ASKAR_DIRS,      xi.item.DENALI_KECKS,      xi.item.GOLIARD_TREWS   },
    [ 60] = { xi.item.ASKAR_MANOPOLAS, xi.item.DENALI_WRISTBANDS, xi.item.GOLIARD_CUFFS   },
    [ 80] = { xi.item.ASKAR_KORAZIN,   xi.item.DENALI_JACKET,     xi.item.GOLIARD_SAIO    },
    [100] = { xi.item.ASKAR_ZUCCHETTO, xi.item.DENALI_BONNET,     xi.item.GOLIARD_CHAPEAU },
}

g_mixins.nyzul_boss_drop = function(nyzulMob)
    nyzulMob:addListener('ITEM_DROPS', 'NYZUL_BOSS_DROPS', function(mob, loot)
        local armor = armorByFloor[mob:getInstance():getLocalVar('Nyzul_Current_Floor')]
        if not armor then
            return
        end

        -- FFXIDB: 109 pieces in 443 kills without Treasure Hunter, 1613 in 2613 with level 3 or more, 40% of them Askar
        loot:addGroup(xi.drop_rate.VERY_COMMON,
        {
            { item = armor[1], weight = 40 },
            { item = armor[2], weight = 30 },
            { item = armor[3], weight = 30 },
        })
    end)
end

return g_mixins.nyzul_boss_drop
