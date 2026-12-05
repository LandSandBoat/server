-----------------------------------
-- Effect Source Types
-----------------------------------
xi = xi or {}

---@enum xi.effectSourceType
xi.effectSourceType =
{
    NONE           = 0,
    EQUIPPED_ITEM  = 1,
    TEMPORARY_ITEM = 2,
    MOB            = 3,
    FOOD           = 4,
    CORSAIR_ROLL   = 5,
    USED_ITEM      = 6,
}
