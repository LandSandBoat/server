-----------------------------------
-- TOAU-31: Shades of Vengeance
-- !instance 56 shades_of_vengeance
-----------------------------------
local ID = zones[xi.zone.PERIQIA]
-----------------------------------
local content = Instance:new(
{
    entrance   = { zone = xi.zone.CAEDARVA_MIRE, npc = '_273' },
    menuOption = 2,
    exitEvents = { win = 102, fail = 102 },
})

function content:canJoin(player)
    return player:getCurrentMission(xi.mission.log_id.TOAU) > xi.mission.id.toau.SHADES_OF_VENGEANCE or
        player:hasKeyItem(xi.keyItem.PERIQIA_ASSAULT_AREA_ENTRY_PERMIT)
end

function content:canRegister(player)
    return player:getCurrentMission(xi.mission.log_id.TOAU) == xi.mission.id.toau.SHADES_OF_VENGEANCE and
        player:hasKeyItem(xi.keyItem.PERIQIA_ASSAULT_AREA_ENTRY_PERMIT)
end

function content:onFirstEnter(instance, player)
    if player:hasKeyItem(xi.keyItem.PERIQIA_ASSAULT_AREA_ENTRY_PERMIT) then
        player:messageSpecial(ID.text.FADES_INTO_NOTHINGNESS, xi.keyItem.PERIQIA_ASSAULT_AREA_ENTRY_PERMIT)
        player:delKeyItem(xi.keyItem.PERIQIA_ASSAULT_AREA_ENTRY_PERMIT)
    end

    player:addTempItem(xi.item.CAGE_OF_DVUCCA_FIREFLIES)
    player:messageSpecial(ID.text.TIME_TO_COMPLETE, instance:getTimeLimit() / 60)
end

-- Three of the ten are enough (FFO Wiki, FFXIclopedia). BG Wiki says it takes a random amount.
function content:onMobDefeated(instance, mob)
    instance:setProgress(instance:getProgress() + 1)
    if instance:getProgress() == 3 then
        instance:complete()
    end
end

return content
