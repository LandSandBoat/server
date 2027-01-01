-----------------------------------
-- A party on its way in
-- Only for the files in entrance/. Instance scripts do not use it.
--
-- A registration is made when the leader picks an instance, and is gone when the party is inside. TInstanceRegistration has its fields.
-- It is in player:getData(), a table that the server keeps for each player until they log out or change zones.
-- Only the leader has it at first. Once the run is created, everyone who goes in has the same one.
--
-- The party is checked when the leader picks, and again when the run is created.
-----------------------------------
require('scripts/globals/instance/base')
-----------------------------------
local registrations = {}

registrations.state =
{
    PICKED   = 1, -- A trade opened it, and the entrance event is playing
    CREATING = 2, -- The server creates the run
    ENTERING = 3, -- The run exists, or that failed. The events that take everyone in are playing
}

local maxDistance = 50

-- Whether a party is taking them in.
---@param member CBaseEntity
---@return boolean
registrations.isEntering = function(member)
    local registration = member:getData().instanceRegistration

    return registration ~= nil and registration.state >= registrations.state.CREATING
end

-- The ids of everyone who goes in with the leader. When the party can not enter, nil and the message that says why.
---@param player CBaseEntity
---@param content TInstance
---@return integer[]? memberIds
---@return integer? problem
local function findMembers(player, content)
    local text    = zones[player:getZoneID()].text
    local group   = content.alliance and player:getAlliance() or player:getParty()
    local members = {}

    -- Members in other zones stay behind. One in this zone who can not enter stops everyone.
    for _, member in ipairs(group) do
        if member:getZoneID() == player:getZoneID() then
            local isLeader = member:getID() == player:getID()
            if
                not content:admits(member, isLeader) or
                (not isLeader and registrations.isEntering(member))
            then
                return nil, text.MEMBER_NO_REQS
            end

            if member:checkDistance(player) > maxDistance then
                return nil, text.MEMBER_TOO_FAR or text.MEMBER_NO_REQS
            end

            table.insert(members, member:getID())
        end
    end

    if content.needs and #members < (content.needs.players or 1) then
        return nil, text.MEMBER_NO_REQS
    end

    return members
end

-- Nil when the party can not enter, with the message that says why.
---@param player CBaseEntity
---@param entrance TInstanceEntrance
---@param content TInstance
---@param option integer What the client sent
---@param settings TInstanceSettings
---@return TInstanceRegistration?
---@return integer? problem
registrations.new = function(player, entrance, content, option, settings)
    local members, problem = findMembers(player, content)
    if not members then
        return nil, problem
    end

    ---@type TInstanceRegistration
    local registration =
    {
        state    = registrations.state.PICKED,
        entrance = entrance,
        content  = content,
        option   = option,
        settings = settings,
        leaderId = player:getID(),
        members  = members,
    }

    return registration
end

-- Asks the server to create the run. onReady of the entrance type runs after that.
-- Returns false when the party can not enter, with the message that says why. There is none when prepare() told them already.
---@param player CBaseEntity
---@param registration TInstanceRegistration
---@return boolean isAccepted
---@return integer? problem
registrations.create = function(player, registration)
    player:getData().instanceRegistration = nil

    local members, problem = findMembers(player, registration.content)
    if not members or not registration.content:allows('canRegister', player) then
        return false, problem or zones[player:getZoneID()].text.MEMBER_NO_REQS
    end

    registration.members = members
    if
        not registration.content:allows('prepare', player, registration) or
        (registration.isTraded and not player:confirmTrade())
    then
        return false
    end

    registration.state = registrations.state.CREATING

    player:getData().instanceRegistration = registration
    player:createInstance(registration.content.zone, registration.content.name)

    return true
end

-- Everyone who is still on their way in with this party.
---@param player CBaseEntity
---@param registration TInstanceRegistration
---@param func fun(member: CBaseEntity)
registrations.forEachMember = function(player, registration, func)
    -- Skips those who logged out, changed zones or are already inside.
    for _, memberId in ipairs(registration.members) do
        local member = GetPlayerByID(memberId)
        if
            member and
            member:getZoneID() == player:getZoneID() and
            member:getData().instanceRegistration == registration
        then
            func(member)
        end
    end
end

-- Gives everyone their place in the run.
---@param player CBaseEntity
---@param registration TInstanceRegistration
---@param instance CInstance
---@param onTimeout fun(member: CBaseEntity, registration: TInstanceRegistration) When their event does not end in time
registrations.assign = function(player, registration, instance, onTimeout)
    -- Skips those whom another party took in since the run was asked for.
    for _, memberId in ipairs(registration.members) do
        local member = GetPlayerByID(memberId)
        if
            member and
            member:getZoneID() == player:getZoneID() and
            (memberId == registration.leaderId or not registrations.isEntering(member))
        then
            member:getData().instanceRegistration = registration
            member:setInstance(instance)
            member:timer(xi.instance.maxEventTime, function(memberArg)
                if memberArg:getData().instanceRegistration == registration then
                    onTimeout(memberArg, registration)
                end
            end)
        end
    end
end

-- Sends a player in when their event ends. When there is no run yet, they get the event of the others later.
---@param player CBaseEntity
registrations.enter = function(player)
    local registration = player:getData().instanceRegistration
    if not registration then
        return
    end

    if registration.state == registrations.state.ENTERING then
        player:getData().instanceRegistration = nil
        player:enterInstance()
    else
        registration.isAtDoor = false
    end
end

-- Plays the event that takes each player in. A leader who is still in the entrance event goes in with that one.
---@param player CBaseEntity
---@param registration TInstanceRegistration
---@param instance CInstance?
---@param params integer[] Parameters of the event
registrations.takeIn = function(player, registration, instance, params)
    if not instance then
        player:getData().instanceRegistration = nil
        player:messageSpecial(zones[player:getZoneID()].text.AREA_FULL)
        return
    end

    local isAtDoor = registration.isAtDoor and player:isInEvent()

    registrations.assign(player, registration, instance, registrations.enter)

    -- After an error, everyone still goes in.
    local isFine, problem = pcall(registration.content.run, registration.content, 'onConfirmed', instance, player)

    registrations.forEachMember(player, registration, function(member)
        if member:getID() ~= player:getID() or not isAtDoor then
            member:release()
            member:startEvent(registration.entrance.events.others, unpack(params))
        end
    end)

    assert(isFine, problem)
end

return registrations
