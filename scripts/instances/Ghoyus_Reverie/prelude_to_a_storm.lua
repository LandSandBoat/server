-----------------------------------
-- Mission: Prelude to a Storm
-- https://ffxiclopedia.fandom.com/wiki/Prelude_to_a_Storm
--
-- Players talk to Pesoso to start it, and again to finish it. In between are three rooms, where the mobs respawn.
-- TODO: The last mob of the first two rooms runs to the next door and blows it open
-----------------------------------
local ID = zones[xi.zone.GHOYUS_REVERIE]
-----------------------------------
local content = InstanceCrystalWar:new(
{
    entrance =
    {
        zone   = xi.zone.XARCABARD_S,
        npc    = 'Spell-worked_Snow',
        events = { leader = 27, others = 11 },
        closed = zones[xi.zone.XARCABARD_S].text.NO_RESPONSE,
    },

    keyItem      = xi.keyItem.MAGELIGHT_SIGNAL_FLARE,
    mission      = xi.mission.id.wotg.PRELUDE_TO_A_STORM,
    requiredVars = { Status = { 1 } },
    exitEvents   = { win = 10000, fail = 10000 },
})

-- The kills that each room takes are from two captures: about 20, 40 and 50.
content.steps =
{
    {
        name   = 'briefing',
        groups = {},
        waits  = true,
    },

    {
        name  = 'room_1',
        kills = 20,
    },

    {
        name  = 'room_2',
        kills = 40,
        opens = { '_ll3' },
    },

    {
        name   = 'room_3',
        groups = { 'room_2', 'room_3' },
        kills  = 50,
        opens  = { '_ll2' },
    },

    {
        name   = 'report',
        groups = {},
        waits  = true,
    },
}

local event =
{
    BRIEFING = 7,
    NOT_YET  = 8,
    REPORT   = 9,
}

function content:onStep(instance, step, data)
    data.kills = 0

    if step.kills then
        self:setGoal(instance, function()
            return data.kills >= step.kills
        end)
    elseif step.name == 'report' then
        self:broadcast(instance, ID.text.ALL_HOSTILES_CLEARED)
    end
end

function content:onMobDefeated(instance, mob, data)
    data.kills = data.kills + 1
end

function content:onTrigger(instance, player, npc)
    if npc:getName() ~= 'Pesoso' then
        return
    end

    local step = assert(self:getStep(instance))
    if step.name == 'briefing' then
        player:startEvent(event.BRIEFING)
    elseif step.name == 'report' then
        player:startEvent(event.REPORT)
    else
        player:startEvent(event.NOT_YET)
    end
end

function content:onEventFinish(instance, player, csid, option, npc)
    local step = assert(self:getStep(instance))
    if csid == event.BRIEFING and step.name == 'briefing' then
        self:goToStep(instance, 'room_1')
    elseif csid == event.REPORT and step.name == 'report' then
        instance:complete()
    end
end

return content
