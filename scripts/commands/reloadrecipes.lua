-----------------------------------
-- func: reloadrecipes
-- desc: Reloads crafting recipes from data/synth_recipes.yaml
-----------------------------------
---@type TCommand
local commandObj = {}

commandObj.cmdprops =
{
    permission = 5,
    parameters = ''
}

commandObj.onTrigger = function(player)
    ReloadSynthRecipes()
end

return commandObj
