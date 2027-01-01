-----------------------------------
-- Instance class: battles of the missions and quests of Wings of the Goddess
--
-- Everyone needs the key item, except party members who have finished the quest or mission before.
-- https://ffxiclopedia.fandom.com/wiki/Blood_of_Heroes
-----------------------------------
require('scripts/globals/instance/base')
-----------------------------------

---@class TInstanceCrystalWar
InstanceCrystalWar = Instance:extend()

local wotg       = xi.mission.log_id.WOTG
local crystalWar = xi.questLog.CRYSTAL_WAR

-----------------------------------
-- Helpers, only for this file
-----------------------------------

-- Whether a player has the key item, and their quest or mission is where the battle comes next.
---@param player CBaseEntity
---@param content TInstanceCrystalWar
---@return boolean
local function isReady(player, content)
    if not player:hasKeyItem(content.keyItem) then
        return false
    end

    -- TODO: Without requiredVars, the quest is not scripted yet, and the key item is enough.
    return utils.all(content.requiredVars or {}, function(name, allowed)
        if content.quest then
            return player:getQuestStatus(crystalWar, content.quest) == xi.questStatus.QUEST_ACCEPTED and
                utils.contains(xi.quest.getVar(player, crystalWar, content.quest, name), allowed)
        end

        return player:getCurrentMission(wotg) == content.mission and
            utils.contains(xi.mission.getVar(player, wotg, content.mission, name), allowed)
    end)
end

-----------------------------------
-- Questions from the entrance
-- Instance asks these of the class and of the script. Both have to agree.
-----------------------------------

function InstanceCrystalWar:canJoin(player)
    if isReady(player, self) then
        return true
    end

    if self.quest then
        return player:hasCompletedQuest(crystalWar, self.quest)
    end

    return player:hasCompletedMission(wotg, self.mission)
end

function InstanceCrystalWar:canRegister(player)
    return isReady(player, self)
end

-----------------------------------
-- For the entrance
-----------------------------------

-- The menu shows the name of the mission in the second place, and of the quest in the third.
function InstanceCrystalWar:eventParams(player)
    return { [2] = self.mission or 0, [3] = self.quest or 0 }
end

-----------------------------------
-- Hooks
-- Each runs after the one of Instance, and before the one of the script.
-----------------------------------

function InstanceCrystalWar:onLoad()
    assert(self.keyItem, 'it has no key item')
    assert(self.quest or self.mission, 'it has no quest or mission')
end

function InstanceCrystalWar:onFirstEnter(instance, player)
    local text = zones[self.zone].text

    if player:hasKeyItem(self.keyItem) then
        player:delKeyItem(self.keyItem)
        player:messageSpecial(text.KEYITEM_LOST, self.keyItem)
    end

    player:messageSpecial(text.TIME_TO_COMPLETE, instance:getTimeLimit() / 60)
end
