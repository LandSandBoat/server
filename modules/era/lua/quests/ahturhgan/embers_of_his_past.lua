-----------------------------------
-- Embers of His Past
-- Hides the quest offer and its targets before the December 9, 2008 (JST) version update.
-----------------------------------
-- Source: https://www.playonline.com/pcd/verup/ff11/detail/3891/detail.html
-- Source: https://www.playonline.com/pcd/verup/ff11us/detail/3893/detail.html
-- Source: https://wiki.ffo.jp/html/16665.html
-----------------------------------
require('modules/module_utils')
-----------------------------------
local m = Module:new('era_quest_embers_of_his_past', xi.pre(xi.expansion.WOTG))

m:addOverride('xi.server.onServerStart', function()
    super()

    xi.module.modifyInteractionEntry('scripts/quests/ahtUrhgan/Embers_of_His_Past', function(quest)
        quest.sections[1].check = function(player, status, vars)
            return false
        end
    end)
end)

m:addOverride('xi.zones.Mount_Zhayolm.Zone.onInitialize', function(zone)
    super(zone)

    for _, name in ipairs({ 'Sprightly_Footsteps', 'Withered_Petals' }) do
        local npc = zone:queryEntitiesByName(name)[1]
        if npc then
            npc:setStatus(xi.status.DISAPPEAR)
        end
    end
end)
