-----------------------------------
-- Instance entrance: instant
-- Used by Legion.
--
-- A trade opens it, and there is no wait. Each player goes in when their event ends.
-----------------------------------
local registrations = require('scripts/globals/instance/entrance/registrations')
-----------------------------------

---@type TInstanceEntranceType
return
{
    messages = { 'MEMBER_NO_REQS', 'AREA_FULL' },

    onTraded = function(player, registration, params)
        registration.isAtDoor = true

        if registrations.create(player, registration) then
            player:startEvent(registration.entrance.events.leader, unpack(params))
        end
    end,

    -- There is nothing to pick in the event.
    onEventUpdate = function(player, csid, option, npc, entrance)
    end,

    onReady = function(player, registration, instance)
        registrations.takeIn(player, registration, instance, {})
    end,

    onEventFinish = function(player, csid, option, entrance)
        registrations.enter(player)
    end,
}
