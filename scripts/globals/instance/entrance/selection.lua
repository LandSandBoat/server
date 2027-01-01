-----------------------------------
-- What the leader can pick at an entrance
-- Only for the files in entrance/. Instance scripts do not use it.
-----------------------------------
require('scripts/globals/instance/base')
-----------------------------------
local selection = {}

-- The instances this leader can enter, or the key item they lack. A trade only opens those with readTrade, and the menu only the others.
---@param player CBaseEntity
---@param entrance TInstanceEntrance
---@param isTrade boolean
---@return TInstance[] open
---@return xi.keyItem? missingKeyItem
selection.findOpen = function(player, entrance, isTrade)
    local open = {}
    local missingKeyItem

    -- Sorts out every instance of the entrance that this player can not lead.
    for _, content in ipairs(entrance.instances) do
        if
            not content.isBroken and
            (content.readTrade ~= nil) == isTrade and
            content:admits(player, true)
        then
            local isAllowed, keyItem = content:allows('canRegister', player)
            if isAllowed then
                table.insert(open, content)
            else
                missingKeyItem = missingKeyItem or keyItem
            end
        end
    end

    return open, missingKeyItem
end

-- The instance the leader picked. Nil when they can not enter it.
---@param player CBaseEntity
---@param entrance TInstanceEntrance
---@param menuOption integer
---@param option integer What the client sent
---@return TInstance?
selection.pick = function(player, entrance, menuOption, option)
    -- Clients answer with an id or with a menu option. Without either, there is only one instance.
    for _, content in ipairs(selection.findOpen(player, entrance, false)) do
        if content.clientId > 0 then
            if content.clientId == bit.band(option, 0xFFF) then
                return content
            end
        elseif content.menuOption == 0 or content.menuOption == menuOption then
            return content
        end
    end
end

-- Adds the eventParams of the instances to the parameters of the entrance event.
---@param player CBaseEntity
---@param open TInstance[]
---@param params integer[]
---@return integer[]
selection.addEventParams = function(player, open, params)
    -- Each instance can set some of the parameters, by position.
    for _, content in ipairs(open) do
        if content.eventParams then
            for position, value in pairs(content:eventParams(player)) do
                params[position] = value
            end
        end
    end

    return params
end

return selection
