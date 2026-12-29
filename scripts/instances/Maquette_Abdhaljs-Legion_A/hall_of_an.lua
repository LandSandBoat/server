-----------------------------------
-- Legion: Hall of An
-- https://wiki.ffo.jp/html/26238.html
-- !additem 3528
--
-- Players get ready in an antechamber. The first one through the portal starts the battle for everyone.
-- When the time is up, everyone is moved back to the antechamber, and leaves from there.
-- TODO: The music. On the way into the hall, a capture changes to track 195 and 4 seconds later to 187
-----------------------------------
local ID = zones[xi.zone.MAQUETTE_ABDHALJS_LEGION_A]
-----------------------------------
local content = Instance:new(
{
    entrance =
    {
        zone   = xi.zone.ROLANBERRY_FIELDS,
        npc    = 'Legion_Tome',
        events = { leader = 8009, others = 8003 },
        type   = xi.instance.entranceType.INSTANT,
    },

    experimental = true,
    exitEvents   = { win = 10001, fail = 10001 },
    needs        = { level = 75 },
    alliance     = true,
})

content.warps =
{
    antechamber = { -220.000, 12.000, 350.000, 64 },
    hall        = { -220.000, 12.367, 265.000, 64 },
    portal      = { -220.000, 12.000, 333.000, 0 },
    tome        = { -220.000, 12.000, 355.000, 0 },
}

content.steps =
{
    {
        name   = 'antechamber',
        groups = {},
        waits  = true,
    },

    {
        name   = 'wave_1',
        points = 60,
    },

    {
        name   = 'wave_2',
        points = 390,
        delay  = 60,
    },

    -- Players can stay in the hall until the time is up.
    {
        name   = 'wave_3',
        points = 330,
        delay  = 60,
        waits  = true,
    },

    {
        name   = 'over',
        groups = {},
        waits  = true,
    },
}

-- The number of this hall in the client.
local hall = 0

local event =
{
    PORTAL      = 10002,
    TOME        = 10003,
    HALL_PORTAL = 10004,
    TO_HALL     = 10010,
    BACK        = 10015,
}

local duration = { BATTLE = utils.minutes(30), ANTECHAMBER = utils.minutes(5) }

-- TODO: The pass says which hall it is for. Mayuyu sells it
function content:readTrade(player, trade)
    if npcUtil.tradeHasExactly(trade, xi.item.LEGION_PASS) then
        return {}, { xi.item.LEGION_PASS, 753, VanadielTime(), 0, 0, 1 }
    end
end

function content:onCreated(instance, leader)
    GetNPCByID(ID.npc.ANTECHAMBER_PORTAL, instance):setPos(self.warps.portal)
    GetNPCByID(ID.npc.HALL_PORTAL, instance):setPos(self.warps.hall)
    GetNPCByID(ID.npc.LEGION_TOME, instance):setPos(self.warps.tome)
end

function content:onTrigger(instance, player, npc)
    if npc:getID() == ID.npc.ANTECHAMBER_PORTAL then
        if assert(self:getStep(instance)).name == 'over' then
            return
        end

        player:startEvent(event.PORTAL, hall, player:getCurrency('legion_point'))
    elseif npc:getID() == ID.npc.HALL_PORTAL then
        player:startEvent(event.HALL_PORTAL, hall, player:getCurrency('legion_point'))
    elseif npc:getID() == ID.npc.LEGION_TOME then
        player:startEvent(event.TOME, hall, player:getCurrency('legion_point'))
    end
end

function content:onStep(instance, step)
    if step.name == 'wave_1' then
        self:setTimeLeft(instance, duration.BATTLE + duration.ANTECHAMBER)
        self:broadcast(instance, ID.text.BATTLE_BEGINS, 0)
        self:broadcast(instance, ID.text.TIME_TO_COMPLETE, duration.BATTLE / 60)
    elseif step.name == 'over' then
        self:broadcast(instance, ID.text.TIME_EXPIRED)
        for _, player in pairs(instance:getChars()) do
            player:startEvent(event.BACK)
        end

        self:broadcast(instance, ID.text.BATTLE_CONCLUDED, duration.ANTECHAMBER / 60)
    end
end

function content:onStepDone(instance, step)
    if not step.points then
        return
    end

    for _, player in pairs(instance:getChars()) do
        player:addCurrency('legion_point', step.points)
        player:messageSpecial(ID.text.LEGION_POINTS_OBTAINED, 0, step.points, player:getCurrency('legion_point'))
    end
end

function content:onTick(instance, elapsed)
    local step = self:getStep(instance)
    if
        step and
        step.points and
        self:getTimeLeft(instance) <= duration.ANTECHAMBER
    then
        self:goToStep(instance, 'over')
    end
end

function content:onEventUpdate(instance, player, csid, option, npc)
    if csid == event.TO_HALL then
        player:setPos(self.warps.hall)
    elseif csid == event.BACK then
        player:setPos(self.warps.antechamber)
    end
end

function content:onEventFinish(instance, player, csid, option, npc)
    local step = assert(self:getStep(instance))
    if
        csid == event.PORTAL and
        option == 1 and
        step.name ~= 'over'
    then
        if step.name == 'antechamber' then
            self:goToStep(instance, 'wave_1')
        end

        player:messageSpecial(ID.text.ENTERING_HALL, hall)
        player:startEvent(event.TO_HALL)
    elseif
        (csid == event.TOME and option == 1) or
        (csid == event.HALL_PORTAL and option == 999)
    then
        player:startEvent(self.exitEvents.fail)
    end
end

return content
