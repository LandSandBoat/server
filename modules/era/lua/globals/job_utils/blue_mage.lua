-----------------------------------
-- Module: Blue Mage Job Adjustments
-----------------------------------
require('modules/module_utils')
-----------------------------------
local m = Module:new('era_job_utils_blue_mage', xi.pre(xi.expansion.ABYSSEA))

-- Azure Lore: Remove skillchains and magic bursts with blue magic, added in the July 12, 2011 version update
-- Source: https://forum.square-enix.com/ffxi/threads/11230?p=141692#post141692
-- Source: https://forum.square-enix.com/ffxi/threads/11231?p=141693#post141693
m:addOverride('xi.effects.azure_lore.onEffectGain', function(target, effect)
end)
