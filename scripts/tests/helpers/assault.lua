-----------------------------------
-- What the assault tests share.
-----------------------------------
local assaultHelper = {}

-- Every assault there is, by area.
assaultHelper.areas =
{
    [xi.zone.LEUJAOAM_SANCTUM] =
    {
        orders   = xi.keyItem.LEUJAOAM_ASSAULT_ORDERS,
        entrance = { zone = xi.zone.CAEDARVA_MIRE, npc = '_272', event = 140 },
        names    = { 'leujaoam_cleansing' },
    },

    [xi.zone.MAMOOL_JA_TRAINING_GROUNDS] =
    {
        orders   = xi.keyItem.MAMOOL_JA_ASSAULT_ORDERS,
        entrance = { zone = xi.zone.BHAFLAU_THICKETS, npc = '_1g2', event = 505 },
        names    = { 'imperial_agent_rescue', 'preemptive_strike' },
    },

    [xi.zone.LEBROS_CAVERN] =
    {
        orders   = xi.keyItem.LEBROS_ASSAULT_ORDERS,
        entrance = { zone = xi.zone.MOUNT_ZHAYOLM, npc = '_1p3', event = 203 },
        names    = { 'excavation_duty', 'troll_fugitives', 'wamoura_farm_raid' },
    },

    [xi.zone.PERIQIA] =
    {
        orders   = xi.keyItem.PERIQIA_ASSAULT_ORDERS,
        entrance = { zone = xi.zone.CAEDARVA_MIRE, npc = '_273', event = 143 },
        names    = { 'seagull_grounded', 'requiem' },
    },

    [xi.zone.ILRUSI_ATOLL] =
    {
        orders   = xi.keyItem.ILRUSI_ASSAULT_ORDERS,
        entrance = { zone = xi.zone.ARRAPAGO_REEF, npc = '_jic', event = 219 },
        names    = { 'golden_salvage', 'extermination' },
    },
}

-- capIndex is the level cap the leader picks: 1 is 70, 2 is 60 and 3 is 50. Returns the player, the instance and the area.
---@param name string
---@param capIndex integer?
---@return CClientEntityPair player
---@return CInstance instance
---@return table area
function assaultHelper.enter(name, capIndex)
    for zoneId, area in pairs(assaultHelper.areas) do
        if utils.contains(name, area.names) then
            local entrance = area.entrance

            xi.test.world:setSetting('main.ASSAULT_MINIMUM', 1)

            local player = xi.test.world:spawnPlayer({ zone = entrance.zone, job = xi.job.WAR, level = 75 })
            player:addAssault(xi.assault.mission[string.upper(name)])
            player:addKeyItem(area.orders)
            player:addKeyItem(xi.keyItem.ASSAULT_ARMBAND)

            player.entities:gotoAndTrigger(entrance.npc)
            player.events:update(entrance.event, bit.lshift(1, 18) + (capIndex or 0))
            xi.test.world:tick(xi.tick.TIME)
            player.events:finish(entrance.event, 4)
            xi.test.world:tick()
            player.assert:inZone(zoneId)

            -- What a player gets on arrival is handed out shortly after the zone change.
            for _ = 1, 3 do
                xi.test.world:tick()
            end

            player:setUnkillable(true)

            local instance = assert(player:getInstance(), 'No instance')
            assert(instance:getName() == name, string.format('Got %s', instance:getName()))

            return player, instance, area
        end
    end

    error(string.format('%s is in no area', name))
end

---@param instance CInstance
---@param pattern string
---@return CBaseEntity[]
function assaultHelper.findAlive(instance, pattern)
    local found = {}
    for _, mob in pairs(instance:getMobs()) do
        if mob:isAlive() and string.find(mob:getName(), pattern) then
            table.insert(found, mob)
        end
    end

    return found
end

-- Kills them one at a time. The run may not be won before the last one.
---@param player CClientEntityPair
---@param instance CInstance
---@param mobs CBaseEntity[]
function assaultHelper.killAll(player, instance, mobs)
    for index, mob in ipairs(mobs) do
        assert(not instance:completed(), string.format('Won with %d left', #mobs - index + 1))
        player:claimAndKillMob(mob)
    end

    -- Some only count once the body is gone.
    xi.test.world:skipTime(30)
end

return assaultHelper
