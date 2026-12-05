-----------------------------------
-- ID: 4204
-- Petra Eater
-- Swallows every Petra the user is carrying, so they can sprint again.
-----------------------------------
---@type TItem
local itemObject = {}

itemObject.onItemCheck = function(target, item, caster)
    local entry = target:getConflictEntry()
    if not entry or entry:getHeldPetras() == 0 then
        return xi.msg.basic.ITEM_NO_PETRAS
    end

    return 0
end

itemObject.onItemUse = function(target, user)
    local entry = target:getConflictEntry()
    if entry then
        entry:addPetras(-entry:getHeldPetras())
    end
end

return itemObject
