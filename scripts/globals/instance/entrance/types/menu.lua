-----------------------------------
-- Instance entrance: menu
-- Used by assaults, Nyzul Isle, the battles of ToAU, WotG and SoA missions and quests, Delve and Moblin Maze Mongers.
--
-- The leader picks an instance in the entrance event, which waits until the run is created. When the event ends, everyone goes in.
-- Until then the leader can back out, and nobody goes in. The items of a trade are gone by then.
-- Most clients wait for the registration packet (0x0BF). Where the entrance has a readyParam, the client asks through event updates instead.
-----------------------------------
local registrations = require('scripts/globals/instance/entrance/registrations')
local selection     = require('scripts/globals/instance/entrance/selection')
-----------------------------------

-- What the client is told
local settings =
{
    packet = { REFUSED = 1, FAILED = 3, ENTERING = 4 },
    update = { ACCEPTED = 1, REFUSED = 3, WAIT_OFFSET = 3 }, -- To wait, it gets the readyParam plus the offset
}

local state = registrations.state

---@param player CBaseEntity
---@param entrance TInstanceEntrance
---@param open TInstance[]
---@return integer[]
local function getEventParams(player, entrance, open)
    local hasMenu = utils.any(entrance.instances, function(_, content)
        return content.menuOption > 0
    end)

    if not hasMenu then
        return selection.addEventParams(player, open, { 0, 0, 0, 0, 0, 0, 0, 0 })
    end

    -- The menu hides every option whose bit is set, so this clears the bits of those that are open.
    local hidden = bit.bnot(1)
    for _, content in ipairs(open) do
        hidden = bit.band(hidden, bit.bnot(bit.lshift(1, content.menuOption)))
    end

    return selection.addEventParams(player, open, { 0, hidden, 0, 0, entrance.destination, 1, 0 })
end

---@param player CBaseEntity
---@param entrance TInstanceEntrance
---@param answer integer
local function sendAnswer(player, entrance, answer)
    local params = getEventParams(player, entrance, selection.findOpen(player, entrance, false))
    params[8] = answer

    player:updateEvent(unpack(params))
end

---@param player CBaseEntity
---@param registration TInstanceRegistration
---@return integer
local function getAnswer(player, registration)
    if registration.state == state.CREATING then
        return registration.entrance.readyParam + settings.update.WAIT_OFFSET
    elseif player:getInstance() then
        return registration.entrance.readyParam
    end

    return settings.update.REFUSED
end

-- The leader backed out or is gone, so nobody goes in.
---@param player CBaseEntity Anyone of the party who is still there
---@param registration TInstanceRegistration
local function cancel(player, registration)
    local instance = player:getInstance()
    if instance and registration.state == state.ENTERING then
        instance:fail()
    end

    registrations.forEachMember(player, registration, function(member)
        member:getData().instanceRegistration = nil

        -- The leader ended their event themselves.
        if member:getID() ~= registration.leaderId then
            member:release()
        end
    end)
end

---@param leader CBaseEntity
---@param registration TInstanceRegistration
local function enter(leader, registration)
    -- The run can be over before anyone went in.
    local instance = leader:getInstance()
    if not instance then
        cancel(leader, registration)
        return
    end

    -- After an error, everyone still goes in.
    local isFine, problem = pcall(registration.content.run, registration.content, 'onConfirmed', instance, leader)

    registrations.forEachMember(leader, registration, function(member)
        member:getData().instanceRegistration = nil
        member:enterInstance()
    end)

    assert(isFine, problem)
end

---@param member CBaseEntity
---@param registration TInstanceRegistration
local function onTimeout(member, registration)
    if member:getID() == registration.leaderId then
        enter(member, registration)
        return
    end

    local leader = GetPlayerByID(registration.leaderId)
    if
        not leader or
        leader:getZoneID() ~= member:getZoneID() or
        leader:getData().instanceRegistration ~= registration
    then
        cancel(member, registration)
    end
end

---@type TInstanceEntranceType
return
{
    messages = { 'MEMBER_NO_REQS', 'CANNOT_ENTER' },

    onTrigger = function(player, entrance, open)
        player:getData().instanceRegistration = nil
        player:startEvent(entrance.events.leader, unpack(getEventParams(player, entrance, open)))
    end,

    onTraded = function(player, registration, params)
        player:getData().instanceRegistration = registration
        player:startEvent(registration.entrance.events.leader, unpack(params))
    end,

    onEventUpdate = function(player, csid, option, npc, entrance)
        if csid ~= entrance.events.leader then
            return
        end

        local current = player:getData().instanceRegistration
        if current and current.state ~= state.PICKED then
            if entrance.readyParam then
                sendAnswer(player, entrance, getAnswer(player, current))
            end

            return
        end

        -- After a trade, the instance is already known. Otherwise the picked option starts at bit 18.
        local registration = current
        local problem
        local content = not current and selection.pick(player, entrance, bit.band(bit.rshift(option, 18), 0xF), option)
        if content then
            registration, problem = registrations.new(player, entrance, content, option, {})
        end

        local isAccepted = false
        if registration then
            registration.npcId  = npc:getID()
            isAccepted, problem = registrations.create(player, registration)
        end

        if problem then
            player:messageText(npc, problem, false)
        end

        if entrance.readyParam then
            sendAnswer(player, entrance, isAccepted and settings.update.ACCEPTED or settings.update.REFUSED)
        elseif not isAccepted then
            player:instanceEntry(npc, settings.packet.REFUSED)
        end
    end,

    onReady = function(player, registration, instance)
        -- The leader left the entrance event, so nobody goes in.
        local npc = player:isInEvent() and player:getEventTarget()
        if not npc or npc:getID() ~= registration.npcId then
            player:getData().instanceRegistration = nil
            if instance then
                instance:fail()
            end

            return
        end

        if not instance then
            player:messageText(player, zones[player:getZoneID()].text.CANNOT_ENTER, false)
            if not registration.entrance.readyParam then
                player:instanceEntry(npc, settings.packet.FAILED)
            end

            return
        end

        registrations.assign(player, registration, instance, onTimeout)

        registrations.forEachMember(player, registration, function(member)
            if member:getID() ~= player:getID() then
                member:release()
                member:startEvent(registration.entrance.events.others, registration.entrance.destination)
                member:instanceEntry(npc, settings.packet.ENTERING)
            elseif not registration.entrance.readyParam then
                member:instanceEntry(npc, settings.packet.ENTERING)
            end
        end)
    end,

    onEventFinish = function(player, csid, option, entrance)
        local registration = player:getData().instanceRegistration
        if not registration or csid ~= entrance.events.leader then
            return
        end

        -- onReady cleans up, as it finds the event closed.
        if registration.state == state.CREATING then
            return
        end

        if option == entrance.enterOption and registration.state == state.ENTERING then
            enter(player, registration)
        else
            cancel(player, registration)
        end
    end,
}
