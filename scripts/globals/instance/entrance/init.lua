-----------------------------------
-- The NPCs that lead to instances
--
-- An instance names its NPC in its settings:
--
-- entrance =
-- {
--     zone        = xi.zone.PASHHOW_MARSHLANDS_S,
--     npc         = 'Corroded_Door',
--     events      = { leader = 3, others = 4 },
--     destination = 1, -- The position of the zone in the messages of the client, from 0
-- },
--
-- Instances that name the same NPC share it. One of them describes it, the others need just zone and npc.
-- Their client has a menu, and menuOption says which option each instance is. A few clients answer with an id instead: clientId.
--
-- Optional:
--
-- closed       The message when nothing is open, from IDs.lua of the zone. Without it, NOTHING_HAPPENS
-- type         xi.instance.entranceType. Without it, MENU
-- enterOption  The option that the event of the leader ends with when the party goes in. Without it, 4. Only for MENU
-- readyParam   The last parameter of the event update that lets the party in. Only for a MENU whose client asks through updates
-----------------------------------
xi = xi or {}
xi.instance = xi.instance or {}

xi.instance.entranceType =
{
    MENU    = 1,
    INSTANT = 2,
}

local registrations = require('scripts/globals/instance/entrance/registrations')
local selection     = require('scripts/globals/instance/entrance/selection')
-----------------------------------

xi.instance.entrance = xi.instance.entrance or {}

local types =
{
    [xi.instance.entranceType.MENU]    = require('scripts/globals/instance/entrance/types/menu'),
    [xi.instance.entranceType.INSTANT] = require('scripts/globals/instance/entrance/types/instant'),
}

-- By zone and name of the NPC.
---@type table<xi.zone, table<string, TInstanceEntrance>>
local entrances = {}

-----------------------------------
-- When the server starts
-----------------------------------

---@param first any
---@param second any
---@return boolean
local function isSame(first, second)
    if type(first) ~= 'table' or type(second) ~= 'table' then
        return first == second
    end

    local isInSecond = utils.all(first, function(key, value)
        return second[key] == value
    end)

    local isInFirst = utils.all(second, function(key, value)
        return first[key] == value
    end)

    return isInSecond and isInFirst
end

-- Adds an instance to the entrance it names.
---@param content TInstance
xi.instance.entrance.add = function(content)
    local own = content:findEntrance()
    assert(own and own.zone and own.npc, 'it names no entrance')

    entrances[own.zone] = entrances[own.zone] or {}
    local entrance = entrances[own.zone][own.npc] or { instances = {} }

    -- Merges what this instance says about the NPC with what the others said, if they agree on all of it.
    for key, value in pairs(own) do
        local known = entrance[key]
        assert(known == nil or isSame(known, value), string.format('it does not agree with another instance on the %s of %s', key, own.npc))
    end

    for key, value in pairs(own) do
        entrance[key] = value
    end

    entrances[own.zone][own.npc] = entrance
    table.insert(entrance.instances, content)
end

---@param entrance TInstanceEntrance
xi.instance.entrance.check = function(entrance)
    local text = zones[entrance.zone].text

    entrance.type        = entrance.type or xi.instance.entranceType.MENU
    entrance.destination = entrance.destination or 0
    entrance.enterOption = entrance.enterOption or 4
    entrance.closed      = assert(entrance.closed or text.NOTHING_HAPPENS, 'its zone has no NOTHING_HAPPENS in IDs.lua')

    -- It is nil when another process runs the zone, and in tests.
    local zone = GetZone(entrance.zone)
    assert(not zone or #zone:queryEntitiesByName(entrance.npc) > 0, 'there is no such NPC in the zone')

    assert(entrance.events and entrance.events.leader and entrance.events.others, 'no instance has its events')

    for _, name in ipairs(types[entrance.type].messages) do
        assert(text[name], string.format('its zone has no %s in IDs.lua', name))
    end

    -- The client has to know which instance the leader picked.
    local takenBy = {}
    for _, content in ipairs(entrance.instances) do
        if content.readTrade then
            assert(types[entrance.type].onTraded, string.format('a trade opens %s, which this type of entrance can not do', content.name))
        else
            assert(types[entrance.type].onTrigger, string.format('only a trade opens this type of entrance, and %s has no readTrade', content.name))

            -- Instances of one class can share an option, such as assaults.
            local key   = content.clientId > 0 and string.format('id %d', content.clientId) or content.menuOption
            local other = takenBy[key]
            if other then
                assert(key ~= 0 and other.parent == content.parent and content.parent ~= Instance, string.format('%s and %s are the same option of the menu', content.name, other.name))
            end

            takenBy[key] = content
        end
    end

    -- Without a menu, there can only be one.
    for key in pairs(takenBy) do
        assert(key == 0 or not takenBy[0], 'some of its instances have a menuOption and some do not')
    end
end

-- Finds the entrances of all instances. After a mistake, an entrance stays closed.
xi.instance.entrance.loadAll = function()
    entrances = {}

    -- Finds the entrance of each script.
    for _, script in ipairs(GetInstanceScriptList()) do
        local content = xi.instance.getScript(script.zone, script.name)
        if content.run then
            local isFine, problem = pcall(xi.instance.entrance.add, content)
            if not isFine then
                LogCritical(string.format('Nobody can enter the instance %s: %s', script.name, problem))
            end
        end
    end

    -- Checks each NPC once all of its instances are known.
    for zoneId, npcs in pairs(entrances) do
        for npcName, entrance in pairs(npcs) do
            local isFine, problem = pcall(xi.instance.entrance.check, entrance)
            if not isFine then
                npcs[npcName] = nil
                LogCritical(string.format('The entrance %s in zone %d stays closed: %s', npcName, zoneId, problem))
            end
        end
    end
end

-----------------------------------
-- For InteractionGlobal
-----------------------------------

---@param npc CBaseEntity?
---@return TInstanceEntrance?
xi.instance.entrance.find = function(npc)
    if not npc then
        return nil
    end

    local inZone = entrances[npc:getZoneID()]

    return inZone and inZone[npc:getName()]
end

local handlers = {}

handlers.onTrigger = function(player, npc)
    if player:isInEvent() or registrations.isEntering(player) then
        return
    end

    local text                 = zones[player:getZoneID()].text
    local entrance             = assert(xi.instance.entrance.find(npc))
    local open, missingKeyItem = selection.findOpen(player, entrance, false)

    if #open > 0 then
        types[entrance.type].onTrigger(player, entrance, open)
    elseif missingKeyItem and text.MISSING_KEY_ITEM then
        player:messageSpecial(text.MISSING_KEY_ITEM, missingKeyItem)
    else
        player:messageSpecial(entrance.closed)
    end
end

handlers.onTrade = function(player, npc, trade)
    if player:isInEvent() or registrations.isEntering(player) then
        return
    end

    -- The first instance that takes these items opens.
    local entrance = assert(xi.instance.entrance.find(npc))
    for _, content in ipairs(selection.findOpen(player, entrance, true)) do
        local settings, params = content:readTrade(player, trade)
        if settings then
            local registration, problem = registrations.new(player, entrance, content, 0, settings)
            if registration then
                registration.isTraded = true
                types[entrance.type].onTraded(player, registration, params or {})
            elseif problem then
                player:messageSpecial(problem)
            end

            return
        end
    end
end

handlers.onEventUpdate = function(player, csid, option, npc)
    local entrance = assert(xi.instance.entrance.find(npc))
    types[entrance.type].onEventUpdate(player, csid, option, npc, entrance)

    return 0
end

handlers.onEventFinish = function(player, csid, option, npc)
    local entrance = assert(xi.instance.entrance.find(npc))
    types[entrance.type].onEventFinish(player, csid, option, entrance)
end

-- What an entrance does. Nil when the NPC is none.
---@param name 'onTrigger'|'onTrade'|'onEventUpdate'|'onEventFinish'
---@param npc CBaseEntity?
---@return function?
xi.instance.entrance.getHandler = function(name, npc)
    return xi.instance.entrance.find(npc) and handlers[name]
end

-----------------------------------
-- While a party goes in
-----------------------------------

-- The event of the others plays on the player, as on retail, so there is no NPC.
---@param player CBaseEntity
---@param csid integer
---@param npc CBaseEntity?
---@return boolean
xi.instance.entrance.isMemberEvent = function(player, csid, npc)
    local registration = player:getData().instanceRegistration

    return not npc and registration ~= nil and csid == registration.entrance.events.others
end

---@param player CBaseEntity
---@param csid integer
---@param option integer
xi.instance.entrance.onMemberEventFinish = function(player, csid, option)
    local entrance = assert(player:getData().instanceRegistration).entrance
    types[entrance.type].onEventFinish(player, csid, option, entrance)
end

-- What the class or the script put in registration.settings for the run that was just created.
---@param leader CBaseEntity
---@param content TInstance
---@return TInstanceSettings
xi.instance.entrance.getSettings = function(leader, content)
    local registration = leader:getData().instanceRegistration
    if
        registration and
        registration.state == registrations.state.CREATING and
        registration.content == content
    then
        return registration.settings
    end

    return {}
end

-- The run was created. The instance is nil when that failed.
---@param player CBaseEntity
---@param instance CInstance?
xi.instance.entrance.onReady = function(player, instance)
    local registration = player:getData().instanceRegistration
    if registration and registration.state == registrations.state.CREATING then
        registration.state = registrations.state.ENTERING
        types[registration.entrance.type].onReady(player, registration, instance)
        return
    end

    -- A GM started it with !instance, so there is no event to wait for.
    if not instance then
        return
    end

    for _, member in ipairs(player:getParty()) do
        member:setInstance(instance)
        member:enterInstance()
    end
end
