xi = xi or {}
xi.magic = xi.magic or {}

-----------------------------------
-- Spell flag bits
-----------------------------------

---@enum xi.spellFlag
xi.magic.spellFlag =
{
    NONE           = 0x00,
    -- 0x01 is available
    WIPE_SHADOWS   = 0x02, -- Wipe shadows even if single target and miss/resist (example: "Maiden's Virelai")
    IGNORE_SHADOWS = 0x04, -- Ignore shadows and hit player anyways (example: Mobs "Death" spell)
    NO_START_MSG   = 0x08, -- Doesn't emit "<caster> starts casting <spell>"
    NO_FINISH_MSG  = 0x10, -- Doesn't emit finish message when magic state completes
}
