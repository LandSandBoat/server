-----------------------------------
-- A Nation on the Brink
-- Wings of the Goddess M14
-- !instance 8603
-----------------------------------
local ID = zones[xi.zone.EVERBLOOM_HOLLOW]
-----------------------------------
local instanceObject = {}

local groupSize = 5

-- Gwajboj, then the six beastman groups, are one contiguous run of entity ids.
local firstBeastman = ID.mob.ANOTB.ORCS_WEST
local lastBeastman  = ID.mob.ANOTB.YAGUDO_WEST + groupSize - 1

-- Every enemy resists sleep and bind. These are the extras each family completely resisted on retail.
-- TODO: Light sleep was never tried, and bind only on the Nickel Quadav, Hexspinner and Gwajboj.
local extraImmunities =
{
    ['Nickel_Quadav']     = { xi.immunity.GRAVITY, xi.immunity.SILENCE },
    ['Ruby_Quadav']       = { xi.immunity.SILENCE },
    ['Orcish_Hexspinner'] = { xi.immunity.GRAVITY, xi.immunity.SILENCE },
    ['Orcish_Gladiator']  = {},
    ['Yagudo_Missionary'] = { xi.immunity.GRAVITY },
    ['Yagudo_Abbot']      = { xi.immunity.SILENCE },
    ['One-eyed_Gwajboj']  = { xi.immunity.GRAVITY, xi.immunity.SILENCE },
}

-- Allied routes follow the captains' tracks on retail, and each ends on its vanguard.
local pathToOrcs =
{
    -151.6, 19.6, -151.2,
    -142.5, 18.8, -141.8,
    -131.1, 19.4, -134.4,
    -121.8, 19.5, -124.3,
    -111.9, 19.5, -114.8,
    -94.4,  15.7, -102.2,
    -79.9,  11.2, -100.1,
    -62.6,  10.9, -104.5,
    -45.3,  10.5, -138.0,
}

local pathToQuadavs =
{
    -159.6, 18.5, -144.7,
    -157.3, 16.8, -141.6,
    -157.0, 15.9, -132.8,
    -159.9, 18.6, -124.6,
    -165.0, 19.7, -117.4,
    -172.2, 19.1, -112.1,
    -177.1, 19.4, -104.5,
    -184.5, 19.4,  -97.8,
    -190.5, 19.7,  -91.1,
    -198.8, 19.6,  -83.0,
}

local pathToYagudos =
{
    -164.4, 19.7, -157.2,
    -168.6, 19.8, -165.7,
    -173.1, 19.0, -172.8,
    -180.4, 16.8, -176.0,
    -189.6, 13.4, -179.3,
    -199.5, 10.3, -177.5,
    -207.3, 10.7, -185.4,
    -216.0, 10.2, -192.3,
    -218.5,  9.8, -198.4,
    -211.3,  9.7, -214.6,
}

-- Each reserve walks towards the allies' camp once its own vanguard is wiped.
local orcReservePath =
{
    -20.4,  17.4,  -54.8,
    -30.1,  19.3,  -50.8,
    -49.0,  19.5,  -50.5,
    -57.0,  17.5,  -60.6,
    -59.4,  14.2,  -68.5,
    -60.0,  11.8,  -77.3,
    -61.8,  10.9,  -84.6,
    -64.7,   9.9,  -94.3,
    -68.0,  10.0,  -96.4,
    -82.5,  11.6,  -99.5,
    -88.6,  13.5, -102.0,
    -106.5, 19.1, -110.9,
    -125.0, 19.5, -117.0,
}

local quadavReservePath =
{
    -141.3, 14.8,  -55.0,
    -140.5, 16.5,  -60.2,
    -149.1, 19.5,  -69.1,
    -159.5, 19.6,  -88.0,
}

local yagudoReservePath =
{
    -174.7,  9.9, -249.8,
    -179.5,  9.7, -237.8,
    -184.9,  8.8, -229.7,
    -200.6, 10.6, -221.9,
    -207.7, 10.4, -223.9,
    -217.5,  9.8, -206.8,
    -218.3,  9.8, -201.0,
    -205.2, 10.6, -184.1,
    -178.0, 17.6, -175.2,
    -173.3, 18.8, -173.3,
}

-- Each column is its captain, then two escorts.
local fronts =
{
    {
        column      = { ID.mob.ANOTB.ALLIES, ID.mob.ANOTB.ALLIES + 3, ID.mob.ANOTB.ALLIES + 4 },
        departAt    = 115,
        path        = pathToOrcs,
        vanguard    = ID.mob.ANOTB.ORCS_WEST,
        reserve     = ID.mob.ANOTB.ORCS_EAST,
        reservePath = orcReservePath,
        supplies    = { xi.item.DUSTY_POTION, xi.item.DUSTY_ETHER, xi.item.DUSTY_SCROLL_OF_RERAISE },
        text        =
        {
            march    = ID.text.RONGELOUTS_MARCH,
            supplies = ID.text.RONGELOUTS_SUPPLIES,
            defeated = ID.text.RONGELOUTS_DEFEATED,
            gwajboj  = ID.text.RONGELOUTS_GWAJBOJ_APPEARS,
            fallen   = ID.text.RONGELOUTS_HAS_FALLEN,
        },
        -- TODO: Capture needed. Retail has two more Rongelouts lines and one Zazarg line that no capture shows.
        shouts      = {},
        vars        = { departed = 'Departed1', reserve = 'ReserveDeparted1', supplies = 'NextSupplies1' },
    },
    {
        column      = { ID.mob.ANOTB.ALLIES + 1, ID.mob.ANOTB.ALLIES + 5, ID.mob.ANOTB.ALLIES + 6 },
        departAt    = 120,
        path        = pathToQuadavs,
        vanguard    = ID.mob.ANOTB.QUADAVS_NORTH,
        reserve     = ID.mob.ANOTB.QUADAVS_SOUTH,
        reservePath = quadavReservePath,
        supplies    = { xi.item.BOTTLE_OF_MONARCHS_DRINK, xi.item.BOTTLE_OF_BARBARIANS_DRINK, xi.item.BOTTLE_OF_ORACLES_DRINK },
        text        =
        {
            march    = ID.text.ZAZARG_MARCH,
            supplies = ID.text.ZAZARG_SUPPLIES,
            defeated = ID.text.ZAZARG_DEFEATED,
            gwajboj  = ID.text.ZAZARG_GWAJBOJ_APPEARS,
            fallen   = ID.text.ZAZARG_HAS_FALLEN,
        },
        shouts      = { [xi.mobSkill.ORBITAL_EARTHREND] = ID.text.ZAZARG_ORBITAL_EARTHREND },
        vars        = { departed = 'Departed2', reserve = 'ReserveDeparted2', supplies = 'NextSupplies2' },
    },
    {
        column      = { ID.mob.ANOTB.ALLIES + 2, ID.mob.ANOTB.ALLIES + 7, ID.mob.ANOTB.ALLIES + 8 },
        departAt    = 125,
        path        = pathToYagudos,
        vanguard    = ID.mob.ANOTB.YAGUDO_SOUTH,
        reserve     = ID.mob.ANOTB.YAGUDO_WEST,
        reservePath = yagudoReservePath,
        supplies    = { xi.item.BOTTLE_OF_SPYS_DRINK, xi.item.BOTTLE_OF_FIGHTERS_DRINK, xi.item.BOTTLE_OF_ASSASSINS_DRINK },
        text        =
        {
            march    = ID.text.ROMAA_MIHGO_MARCH,
            supplies = ID.text.ROMAA_MIHGO_SUPPLIES,
            defeated = ID.text.ROMAA_MIHGO_DEFEATED,
            gwajboj  = ID.text.ROMAA_MIHGO_GWAJBOJ_APPEARS,
            fallen   = ID.text.ROMAA_MIHGO_HAS_FALLEN,
        },
        shouts      =
        {
            [xi.mobSkill.COBRA_CLAMP_2386] = ID.text.ROMAA_MIHGO_COBRA_CLAMP,
            [xi.mobSkill.PERFECT_DODGE_1]  = ID.text.ROMAA_MIHGO_PERFECT_DODGE,
        },
        vars        = { departed = 'Departed3', reserve = 'ReserveDeparted3', supplies = 'NextSupplies3' },
    },
}

-- A column takes on its own vanguard, then its own reserve, then whichever beastmen are left.
for _, front in ipairs(fronts) do
    front.targetOrder = { front.vanguard, front.reserve }

    for _, other in ipairs(fronts) do
        if other ~= front then
            table.insert(front.targetOrder, other.reserve)
        end
    end

    for _, other in ipairs(fronts) do
        if other ~= front then
            table.insert(front.targetOrder, other.vanguard)
        end
    end
end

-- Allies stop for any enemy this close, on the march or in camp.
local engageRange = 15

local vars =
{
    GWAJBOJ_REVEALED = 'GwajbojRevealed',
}

-- TODO: Capture needed. One handout was seen, 69 seconds after Gwajboj appeared, so the 5-minute timer is a guess.
-- The 20-yalm reach comes from that handout's packet.
local suppliesInterval = 300
local suppliesRange    = 20

-- The y value of each point is left alone so nobody is nudged through the floor.
local function sendGroup(members, path)
    for _, mob in ipairs(members) do
        local offsetPath = {}

        for i = 1, #path do
            offsetPath[i] = i % 3 == 2 and path[i] or path[i] + math.randomFloat(-1.5, 1.5)
        end

        mob:pathThrough(offsetPath, xi.pathflag.SCRIPT)
    end
end

local function aliveMembers(instance, first, last)
    local members = {}

    for entityId = first, last do
        local mob = GetMobByID(entityId, instance)
        if mob and mob:isAlive() then
            table.insert(members, mob)
        end
    end

    return members
end

-- Gwajboj counts once he has shown himself.
local function nearbyEnemies(instance, leader)
    local enemies = {}

    for _, mob in ipairs(aliveMembers(instance, ID.mob.ANOTB.GWAJBOJ, lastBeastman)) do
        if
            mob:getStatus() ~= xi.status.DISAPPEAR and
            leader:checkDistance(mob) < engageRange
        then
            table.insert(enemies, mob)
        end
    end

    return enemies
end

local function nextTarget(instance, front)
    for _, first in ipairs(front.targetOrder) do
        local enemy = aliveMembers(instance, first, first + groupSize - 1)[1]
        if enemy then
            return enemy
        end
    end

    return aliveMembers(instance, ID.mob.ANOTB.GWAJBOJ, ID.mob.ANOTB.GWAJBOJ)[1]
end

local function handOutSupplies(instance, front, captain)
    local pos = captain:getPos()

    -- Retail sends the captain's position and the range in hundredths of a yalm.
    captain:showText(captain, front.text.supplies, math.floor(pos.x * 1000), math.floor(pos.y * 1000), math.floor(pos.z * 1000), suppliesRange * 100, true, false, 2)

    for _, member in ipairs(instance:getChars()) do
        if member:isAlive() and captain:checkDistance(member) < suppliesRange then
            for _, itemId in ipairs(front.supplies) do
                if member:addTempItem(itemId) then
                    member:messageSpecial(ID.text.SUPPLIES_OBTAINED, itemId)
                end
            end
        end
    end
end

-- The captain leads while alive, then whichever escort is left. A column holds to fight anything in range,
-- marches off at its time with the captain's shout, then walks the navmesh from one group to the next.
local function commandColumn(instance, front, elapsed)
    local column = {}

    for _, entityId in ipairs(front.column) do
        local mob = GetMobByID(entityId, instance)
        if mob and mob:isAlive() then
            table.insert(column, mob)
        end
    end

    local leader = column[1]

    if not leader or leader:isEngaged() then
        return
    end

    local enemies = nearbyEnemies(instance, leader)

    if #enemies > 0 then
        -- TODO: Capture needed. Nothing shows who fights whom within a front.
        for index = 1, math.max(#column, #enemies) do
            local challenger = column[(index - 1) % #column + 1]
            local enemy      = enemies[(index - 1) % #enemies + 1]

            challenger:addEnmity(enemy, math.randomInt(1, 5), math.randomInt(1, 5))
            enemy:addEnmity(challenger, math.randomInt(1, 5), math.randomInt(1, 5))
        end
    elseif instance:getLocalVar(front.vars.departed) == 0 then
        if elapsed >= front.departAt then
            instance:setLocalVar(front.vars.departed, 1)
            leader:messageText(leader, front.text.march)
            sendGroup(column, front.path)
        end
    elseif not leader:isFollowingPath() then
        -- Nil for a moment between Gwajboj's death and the instance completing.
        local target = nextTarget(instance, front)
        if not target then
            return
        end

        local pos = target:getPos()

        -- Walking pace, as on retail.
        for _, member in ipairs(column) do
            if not member:isEngaged() then
                local x = pos.x + math.randomFloat(-1.5, 1.5)
                local z = pos.z + math.randomFloat(-1.5, 1.5)

                member:pathTo(x, pos.y, z, xi.pathflag.SCRIPT)
            end
        end
    end
end

-- Status 1 is set by the cutscene at the Underpass Hatch and status 2 by clearing the battle.
instanceObject.registryRequirements = function(player)
    return player:getCurrentMission(xi.mission.log_id.WOTG) == xi.mission.id.wotg.A_NATION_ON_THE_BRINK and
        player:getMissionStatus(xi.mission.log_id.WOTG) == 1 and
        player:hasKeyItem(xi.keyItem.UNDERPASS_HATCH_KEY)
end

instanceObject.entryRequirements = function(player)
    return instanceObject.registryRequirements(player) or
        player:hasCompletedMission(xi.mission.log_id.WOTG, xi.mission.id.wotg.A_NATION_ON_THE_BRINK)
end

instanceObject.onInstanceCreated = function(instance)
    for entityId = ID.mob.ANOTB.ALLIES, lastBeastman do
        local mob = SpawnMob(entityId, instance)
        if not mob then
            return
        end

        mob:setMobMod(xi.mobMod.ALWAYS_AGGRO, 1)
        mob:setMobMod(xi.mobMod.DONT_ROAM_HOME, 1)

        if entityId < ID.mob.ANOTB.GWAJBOJ then
            mob:setRoamFlags(xi.roamFlag.SCRIPTED)
        else
            mob:addImmunity(xi.immunity.LIGHT_SLEEP)
            mob:addImmunity(xi.immunity.DARK_SLEEP)
            mob:addImmunity(xi.immunity.BIND)

            for _, immunity in ipairs(extraImmunities[mob:getName()]) do
                mob:addImmunity(immunity)
            end
        end
    end

    for _, front in ipairs(fronts) do
        local captain = GetMobByID(front.column[1], instance)
        if not captain then
            return
        end

        instance:setLocalVar(front.vars.supplies, front.departAt + suppliesInterval)

        -- The beastmen can't finish a captain off, but Gwajboj and slip damage can.
        captain:addListener('TAKE_DAMAGE', 'ANOTB_CAPTAIN_GUARD', function(mob, amount, attacker)
            local attackerId = attacker and attacker:getID() or 0

            mob:setUnkillable(attackerId >= firstBeastman and attackerId <= lastBeastman)
        end)

        captain:addListener('WEAPONSKILL_STATE_ENTER', 'ANOTB_CAPTAIN_SHOUT', function(mob, skillId)
            local shout = front.shouts[skillId]
            if shout then
                mob:messageText(mob, shout)
            end
        end)

        -- Retail sends the fall as nameless chat from an announcer entity this instance doesn't have.
        -- TODO: Retail said the defeat line in one run and skipped it in another.
        captain:addListener('DEATH', 'ANOTB_CAPTAIN_DEATH', function(mob)
            local mobInstance = mob:getInstance()
            if not mobInstance then
                return
            end

            mob:messageText(mob, front.text.defeated)

            for _, member in ipairs(mobInstance:getChars()) do
                member:messageText(member, front.text.fallen, false, 5)
            end
        end)
    end

    -- The boss stays out of sight until the beastmen are dealt with.
    local gwajboj = GetMobByID(ID.mob.ANOTB.GWAJBOJ, instance)
    if gwajboj then
        gwajboj:setStatus(xi.status.DISAPPEAR)
    end
end

instanceObject.onInstanceCreatedCallback = function(player, instance)
    xi.instance.onInstanceCreatedCallback(player, instance)
end

instanceObject.afterInstanceRegister = function(player)
    local instance = player:getInstance()
    if not instance then
        return
    end

    player:messageSpecial(ID.text.YOU_HAVE_X_MINUTES_LEFT, instance:getTimeLimit() / 60)
    player:delKeyItem(xi.keyItem.UNDERPASS_HATCH_KEY)
    player:delStatusEffectsByFlag(xi.effectFlag.DISPELABLE)

    -- Retail lends the map for the battle. Everbloom_Hollow/Zone.lua takes back only a lent one.
    if not player:hasKeyItem(xi.keyItem.MAP_OF_EVERBLOOM_HOLLOW) then
        player:addKeyItem(xi.keyItem.MAP_OF_EVERBLOOM_HOLLOW)
        player:setCharVar('ANOTB_LentMap', 1)
    end
end

-- Elapsed counts from the instance's creation, while the leader is still in the entry cutscene.
instanceObject.onInstanceTimeUpdate = function(instance, elapsed)
    if instance:completed() then
        return
    end

    xi.instance.updateInstanceTime(instance, elapsed, ID.text)

    if instance:failed() then
        return
    end

    if #aliveMembers(instance, ID.mob.ANOTB.ALLIES, ID.mob.ANOTB.GWAJBOJ - 1) == 0 then
        for _, member in ipairs(instance:getChars()) do
            member:messageText(member, ID.text.OPERATION_FAILED, false, 5)
        end

        instance:fail()
        return
    end

    if
        instance:getLocalVar(vars.GWAJBOJ_REVEALED) == 0 and
        #aliveMembers(instance, firstBeastman, lastBeastman) == 0
    then
        instance:setLocalVar(vars.GWAJBOJ_REVEALED, 1)

        local gwajboj = GetMobByID(ID.mob.ANOTB.GWAJBOJ, instance)
        if gwajboj then
            gwajboj:setStatus(xi.status.NORMAL)
            gwajboj:messageText(gwajboj, ID.text.GWAJBOJ_APPEARS)
        end

        for _, front in ipairs(fronts) do
            local captain = aliveMembers(instance, front.column[1], front.column[1])[1]
            if captain then
                captain:messageText(captain, front.text.gwajboj)
            end
        end
    end

    for _, front in ipairs(fronts) do
        if
            instance:getLocalVar(front.vars.reserve) == 0 and
            #aliveMembers(instance, front.vanguard, front.vanguard + groupSize - 1) == 0
        then
            instance:setLocalVar(front.vars.reserve, 1)
            sendGroup(aliveMembers(instance, front.reserve, front.reserve + groupSize - 1), front.reservePath)
        end

        local captain = aliveMembers(instance, front.column[1], front.column[1])[1]
        if
            captain and
            elapsed >= instance:getLocalVar(front.vars.supplies)
        then
            instance:setLocalVar(front.vars.supplies, elapsed + suppliesInterval)
            handOutSupplies(instance, front, captain)
        end

        commandColumn(instance, front, elapsed)
    end
end

-- Everbloom_Hollow/Zone.lua moves everyone out when event 10000 finishes.
instanceObject.onInstanceFailure = function(instance)
    for _, member in ipairs(instance:getChars()) do
        member:startEvent(10000, 500)
    end
end

instanceObject.onInstanceComplete = function(instance)
    for _, member in ipairs(instance:getChars()) do
        member:startEvent(10000, 300)
    end
end

return instanceObject
