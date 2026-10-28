-----------------------------------
-- Area: Sacrificial Chamber
-- Name: A Shantotto Ascension Mission 13, Project: Shantottofication
-- !pos 300 -1.85 355 163
-----------------------------------
require('scripts/missions/asa/helpers')
-----------------------------------
local sacrificialChamberID = zones[xi.zone.SACRIFICIAL_CHAMBER]
-----------------------------------

local content = BattlefieldMission:new({
    zoneId        = xi.zone.SACRIFICIAL_CHAMBER,
    battlefieldId = xi.battlefield.id.PROJECT_SHANTOTTOFICATION,
    canLoseExp    = false,
    isMission     = true,
    allowTrusts   = true,
    maxPlayers    = 6,
    timeLimit     = utils.minutes(30),
    index         = 3,
    entryNpc      = '_4j0',
    exitNpcs      = { '_4j2', '_4j3', '_4j4' },
    missionArea   = xi.mission.log_id.ASA,
    mission       = xi.mission.id.asa.PROJECT_SHANTOTTOFICATION,

    grantXP = 750,
})

-- The single buff each tablet gives on entry, in tablet order. Retail showed the status icons only.
-- TODO: Capture needed, powers are from the JP wiki.
local tabletBuffs =
{
    -- Retail shows all six bar icons, but bar effects exclude each other here, so these ride on the Battlefield effect.
    [xi.keyItem.TABLET_OF_HEXES_GREED  ] = { mod    = xi.mod.FIRE_MEVA,       power = 150 },
    [xi.keyItem.TABLET_OF_HEXES_ENVY   ] = { mod    = xi.mod.ICE_MEVA,        power = 150 },
    [xi.keyItem.TABLET_OF_HEXES_MALICE ] = { mod    = xi.mod.WIND_MEVA,       power = 150 },
    [xi.keyItem.TABLET_OF_HEXES_DECEIT ] = { mod    = xi.mod.EARTH_MEVA,      power = 150 },
    [xi.keyItem.TABLET_OF_HEXES_PRIDE  ] = { mod    = xi.mod.THUNDER_MEVA,    power = 150 },
    [xi.keyItem.TABLET_OF_HEXES_BALE   ] = { mod    = xi.mod.WATER_MEVA,      power = 150 },
    [xi.keyItem.TABLET_OF_HEXES_DESPAIR] = { effect = xi.effect.STR_BOOST_II, power = 150 },
    -- The JP wiki gives VIT to the 8th tablet and DEX to the 9th, but retail gave DEX Boost for Regret.
    [xi.keyItem.TABLET_OF_HEXES_REGRET ] = { effect = xi.effect.DEX_BOOST_II, power = 150 },
    [xi.keyItem.TABLET_OF_HEXES_RAGE   ] = { effect = xi.effect.VIT_BOOST_II, power = 150 },
    [xi.keyItem.TABLET_OF_HEXES_AGONY  ] = { effect = xi.effect.AGI_BOOST_II, power = 150 },
    [xi.keyItem.TABLET_OF_HEXES_DOLOR  ] = { effect = xi.effect.MND_BOOST_II, power = 150 },
    [xi.keyItem.TABLET_OF_HEXES_RANCOR ] = { effect = xi.effect.INT_BOOST_II, power = 150 },
    [xi.keyItem.TABLET_OF_HEXES_STRIFE ] = { effect = xi.effect.CHR_BOOST_II, power = 150 },
    -- A percentage, so 200 triples the pool.
    [xi.keyItem.TABLET_OF_HEXES_PENURY ] = { effect = xi.effect.MAX_HP_BOOST, power = 200 },
    [xi.keyItem.TABLET_OF_HEXES_BLIGHT ] = { effect = xi.effect.MAX_MP_BOOST, power = 200 },
    -- TODO: The JP wiki says this Reraise leaves no weakness, but the engine always applies it.
    [xi.keyItem.TABLET_OF_HEXES_DEATH  ] = { effect = xi.effect.RERAISE,      power = 3   },
}

function content:entryRequirement(player, npc, isRegistrant, trade)
    return xi.asa.helpers.countKeyItems(player, xi.asa.helpers.tabletsOfHexes) > 0
end

-- The fight stays open after the mission for another Tonberry key, but not while one is held.
-- The key is checked last, so the other fights behind this door never show its refusal.
function content:checkRequirements(player, npc, isRegistrant, trade)
    if not Battlefield.checkRequirements(self, player, npc, isRegistrant, trade) then
        return false
    end

    if
        player:getCurrentMission(xi.mission.log_id.ASA) ~= xi.mission.id.asa.PROJECT_SHANTOTTOFICATION and
        not player:hasCompletedMission(xi.mission.log_id.ASA, xi.mission.id.asa.PROJECT_SHANTOTTOFICATION)
    then
        return false
    end

    if player:hasKeyItem(xi.keyItem.TONBERRY_KEY) then
        player:messageSpecial(sacrificialChamberID.text.CANNOT_ENTER_WITH_KEY, xi.keyItem.TONBERRY_KEY)
        return false
    end

    return true
end

function content:onBattlefieldEnter(player, battlefield)
    local door = GetNPCByID(sacrificialChamberID.npc.MAHOGANY_DOOR)
    if door then
        player:messageText(door, sacrificialChamberID.text.ABSORB_ANCIENT_RUNES)
    end

    BattlefieldMission.onBattlefieldEnter(self, player, battlefield)

    player:setLocalVar('asaTabletsPending', xi.asa.helpers.countKeyItems(player, xi.asa.helpers.tabletsOfHexes))
end

-- Waits for the Battlefield effect, which non-registrants only get after onBattlefieldEnter.
function content:onBattlefieldTick(battlefield, tick)
    Battlefield.onBattlefieldTick(self, battlefield, tick)

    for _, player in pairs(battlefield:getPlayers()) do
        local battlefieldEffect = player:getStatusEffect(xi.effect.BATTLEFIELD)
        if
            player:getLocalVar('asaTabletsPending') ~= 0 and
            battlefieldEffect
        then
            player:setLocalVar('asaTabletsPending', 0)

            -- TODO: The JP wiki says the buffs also reach the player's trusts.
            for keyItem, buff in pairs(tabletBuffs) do
                if player:hasKeyItem(keyItem) then
                    if buff.mod then
                        battlefieldEffect:addMod(buff.mod, buff.power)
                    else
                        -- Lost on zoning, so the buffs cannot be carried out of the chamber.
                        player:addStatusEffect(buff.effect, { power = buff.power, duration = utils.minutes(30), origin = player, flag = xi.effectFlag.ON_ZONE })
                    end
                end
            end

            xi.asa.helpers.delKeyItems(player, xi.asa.helpers.tabletsOfHexes)
            player:updateHealth()
        end
    end
end

function content:onEventFinishWin(player, csid, option, npc)
    BattlefieldMission.onEventFinishWin(self, player, csid, option, npc)

    npcUtil.giveKeyItem(player, xi.keyItem.TONBERRY_KEY)
end

content.groups =
{
    {
        mobs           = { 'Shantotto', 'D_Shantotto' },
        superlinkGroup = 1,
        allDeath       = function(battlefield, mob)
            battlefield:setStatus(xi.battlefield.status.WON)
        end,
    },
}

return content:register()
