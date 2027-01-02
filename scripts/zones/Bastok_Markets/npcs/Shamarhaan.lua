-----------------------------------
-- Area: Bastok Markets
--  NPC: Shamarhaan
-- !pos -285.382 -12.021 -84.743 235
-----------------------------------
---@type TNpcEntity
local entity = {}

local function perform(npc, emote, nextEmote)
    npc:sendEmote(npc, emote, xi.emoteMode.MOTION, false)

    npc:timer(8000, function(npcArg)
        perform(npcArg, nextEmote, emote)
    end)
end

entity.onSpawn = function(npc)
    perform(npc, xi.emote.CHEER, xi.emote.LAUGH)
end

return entity
