-----------------------------------
-- Instance class: Assault
--
-- local content = InstanceAssault:new(
-- {
--     suggestedLevel = 70,    -- Shown at the entrance. A lower level cap gives no unappraised item.
--     points         = 1000,  -- For a win, before bonuses
--     releaseGrid    = 'F-9', -- Map grid of the Rune of Release, for the message after a win
--     runeOfRelease  = { -490.000, -9.695, -329.000, 0 },
--     ancientLockbox = { -490.000, -9.985, -326.000, 0 },
-- })
--
-- content.loot =
-- {
--     appraisalReward = { ... }, -- Unappraised items for whoever opens the lockbox
--     bonusLoot       = { ... }, -- Items that go to the treasure pool
-- }
--
-- Both are groups for utils.selectFromLootGroups(). The name of the instance says which orders it needs, see xi.assault.mission.
-----------------------------------
require('scripts/globals/instance/base')
-----------------------------------

xi.assault = xi.assault or {}
-----------------------------------

---@class TInstanceAssault
InstanceAssault = Instance:extend(
{
    staysAfterWin = true, -- Players leave through the Rune of Release
    exitEvents    = { win = 102, fail = 102 },
    menuOption    = 1,    -- The orders say which assault it is
})

-- The name of the instance says which orders it needs.
---@return integer
function InstanceAssault:getAssaultId()
    return xi.assault.mission[string.upper(self.name)]
end

-----------------------------------
-- Helpers, only for this file
-----------------------------------

---@param instance CInstance
local function despawnMobs(instance)
    for _, mob in pairs(instance:getMobs()) do
        DespawnMob(mob:getID(), instance)
    end
end

---@param content TInstanceAssault
---@param instance CInstance
local function pay(content, instance)
    local assaultId = content:getAssaultId()
    local area      = xi.assault.missionToArea[assaultId]
    local players   = instance:getChars()

    -- Each player above three costs everyone 10%.
    local basePoints = content.points * (1 - math.max((#players - 3) * 0.1, 0))

    for _, player in pairs(players) do
        -- Paid once, even to someone who logs out and comes back.
        if player:getCharVar('assaultEntered') == assaultId then
            local points    = basePoints
            local promotion = 1

            -- Leader
            if player:getCharVar('Assault_Armband') == 1 then
                points = points * 1.1
            end

            -- First win
            if not player:hasCompletedAssault(assaultId) then
                points    = points * 1.5
                promotion = 5
            end

            points = math.floor(points)

            -- 100 of these were paid at the entrance.
            player:addAssaultPoint(area, math.max(points - 100, 0))
            player:messageSpecial(zones[content.zone].text.ASSAULT_POINTS_OBTAINED, points)

            player:setCharVar('AssaultPromotion', player:getCharVar('AssaultPromotion') + promotion)
            player:setCharVar('AssaultComplete', 1)
            player:setCharVar('assaultEntered', 0)
            player:setCharVar('Assault_Armband', 0)
        end
    end

    despawnMobs(instance)
end

---@param content TInstanceAssault
---@param player CBaseEntity
---@param npc CBaseEntity
---@param instance CInstance
local function openLockbox(content, player, npc, instance)
    if npc:getLocalVar('open') ~= 0 then
        return
    end

    -- A run below the suggested level gives no unappraised item.
    if instance:getLevelCap() >= content.suggestedLevel then
        -- Rolled once. A player without room for it can try again, and gets the same item.
        if npc:getLocalVar('UnappraisedItem') == 0 then
            local rolled = utils.selectFromLootGroups(player, content.loot.appraisalReward)
            npc:setLocalVar('UnappraisedItem', rolled[1] and rolled[1].itemId or 0)
        end

        local itemId = npc:getLocalVar('UnappraisedItem')
        if itemId ~= 0 then
            local text = zones[content.zone].text

            if player:getFreeSlotsCount() == 0 then
                player:messageSpecial(text.ITEM_CANNOT_BE_OBTAINED, itemId)
                return
            end

            player:addItem({ id = itemId, appraisal = content:getAssaultId() })

            for _, member in pairs(instance:getChars()) do
                member:messageName(text.PLAYER_OBTAINS_ITEM, player, itemId)
            end
        end
    end

    npc:entityAnimationPacket(xi.animationString.OPEN_CRATE_GLOW)
    npc:setLocalVar('open', 1)
    npc:setUntargetable(true)

    npc:timer(15000, function(npcArg)
        npcArg:entityAnimationPacket(xi.animationString.STATUS_DISAPPEAR)
    end)

    npc:timer(16000, function(npcArg)
        npcArg:setStatus(xi.status.DISAPPEAR)
    end)

    for _, entry in ipairs(utils.selectFromLootGroups(player, content.loot.bonusLoot)) do
        player:addTreasure(entry.itemId, npc)
    end
end

-----------------------------------
-- Questions from the entrance
-- Instance asks these of the class and of the script. Both have to agree.
-----------------------------------

function InstanceAssault:canJoin(player)
    local assaultId = self:getAssaultId()
    local area      = xi.assault.missionToArea[assaultId]

    return player:getCurrentAssault() == assaultId and
        player:hasKeyItem(xi.assault.areaData[area].orders) and
        player:getCharVar('assaultEntered') == 0 and
        player:getCharVar('AssaultFailed') == 0 and
        player:getCharVar('AssaultComplete') == 0 and
        player:getMainLvl() >= 50
end

function InstanceAssault:canRegister(player)
    return player:hasKeyItem(xi.keyItem.ASSAULT_ARMBAND), xi.keyItem.ASSAULT_ARMBAND
end

function InstanceAssault:prepare(player, registration)
    local text = zones[player:getZoneID()].text

    if
        player:getGMLevel() == 0 and
        #registration.members < xi.settings.main.ASSAULT_MINIMUM
    then
        player:messageSpecial(text.MEMBER_TOO_FAR - 1, xi.settings.main.ASSAULT_MINIMUM)
        return false
    end

    if player:checkSoloPartyAlliance() == 2 then
        player:messageText(player, text.MEMBER_NO_REQS + 1, false)
        return false
    end

    -- The two low bits are the level cap.
    registration.settings.levelCap = xi.assault.levelCapByIndex[bit.band(registration.option, 0x03)]

    return true
end

-----------------------------------
-- For the entrance
-----------------------------------

-- The Runic Seal of the area.
---@return TInstanceEntrance
function InstanceAssault:getEntrance()
    return xi.assault.areaData[xi.assault.missionToArea[self:getAssaultId()]].entrance
end

function InstanceAssault:eventParams(player)
    return { [1] = player:getCurrentAssault(), [4] = self.suggestedLevel }
end

-----------------------------------
-- Hooks
-- Each runs after the one of Instance, and before the one of the script.
-----------------------------------

function InstanceAssault:onLoad()
    assert(self:getAssaultId(), string.format('xi.assault.mission has no %s', string.upper(self.name)))
    assert(string.find(self.releaseGrid, '^%u%-%d+$'), string.format('its releaseGrid \'%s\' is not a map grid such as F-9', self.releaseGrid))

    for _, kind in ipairs({ 'appraisalReward', 'bonusLoot' }) do
        for _, group in ipairs(assert(self.loot and self.loot[kind], string.format('its loot has no %s', kind))) do
            for _, entry in ipairs(group) do
                -- An item that does not exist is nil.
                assert(entry.itemId and entry.weight, string.format('its %s has an unknown item or no weight', kind))
            end
        end
    end
end

function InstanceAssault:onCreated(instance, leader, data)
    local ID = zones[self.zone]

    -- There is no level cap in the settings when a GM started it.
    instance:setLevelCap(data.settings.levelCap or xi.assault.levelCapByIndex[0])

    GetNPCByID(ID.npc.RUNE_OF_RELEASE, instance):setPos(self.runeOfRelease)
    GetNPCByID(ID.npc.ANCIENT_LOCKBOX, instance):setPos(self.ancientLockbox)
end

function InstanceAssault:onConfirmed(instance, leader)
    leader:setCharVar('Assault_Armband', 1)
    leader:delKeyItem(xi.keyItem.ASSAULT_ARMBAND)
end

function InstanceAssault:onFirstEnter(instance, player)
    local text      = zones[self.zone].text
    local assaultId = self:getAssaultId()
    local area      = xi.assault.missionToArea[assaultId]

    player:setCharVar('assaultEntered', assaultId)

    -- Entering pays 100 points without a message.
    player:addAssaultPoint(area, 100)

    player:messageSpecial(text.ASSAULT_START_OFFSET + assaultId, assaultId)
    player:messageSpecial(text.TIME_TO_COMPLETE, instance:getTimeLimit() / 60)
end

-- The levels in the YAML are for players of level 75. A level cap lowers the mobs by as much as the players.
function InstanceAssault:onMobSpawn(instance, mob)
    local levelCap = instance:getLevelCap()
    if levelCap < 75 then
        mob:setMobLevel(mob:getMainLvl() - (75 - levelCap))
    end
end

function InstanceAssault:onTrigger(instance, player, npc, data)
    if not instance:completed() or data.isReleased then
        return
    end

    if npc:getName() == 'Ancient_Lockbox' then
        openLockbox(self, player, npc, instance)
    elseif npc:getName() == 'Rune_of_Release' then
        player:startEvent(100, xi.assault.missionToArea[self:getAssaultId()])
    end
end

function InstanceAssault:onEventFinish(instance, player, csid, option, npc, data)
    if
        csid == 100 and
        option == 1 and
        instance:completed() and
        not data.isReleased
    then
        pay(self, instance)
        self:release(instance)
    end
end

function InstanceAssault:onComplete(instance)
    local ID           = zones[self.zone]
    local letter, line = string.match(self.releaseGrid, '^(%u)%-(%d+)$')

    GetNPCByID(ID.npc.RUNE_OF_RELEASE, instance):setStatus(xi.status.NORMAL)
    GetNPCByID(ID.npc.ANCIENT_LOCKBOX, instance):setStatus(xi.status.NORMAL)

    self:broadcast(instance, ID.text.RUNE_UNLOCKED_POS, string.byte(letter) - string.byte('A'), tonumber(line))
end

function InstanceAssault:onFail(instance)
    despawnMobs(instance)
end

-- A win only counts once someone ends the run at the Rune of Release.
function InstanceAssault:onTimeUp(instance)
    self:broadcast(instance, zones[self.zone].text.MISSION_FAILED, 10, 10)
end

function InstanceAssault:onLeave(instance, player)
    if player:getCharVar('assaultEntered') == self:getAssaultId() then
        player:setCharVar('assaultEntered', 0)
        player:setCharVar('AssaultFailed', 1)
    end
end
