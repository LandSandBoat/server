-----------------------------------
-- Area: Windurst Woods
--  NPC: Nanaa Mihgo
-- Starts and Finishes Quest: Mihgo's Amigo (R), The Tenshodo Showdown (start), Rock Racketeer (start)
-- Involved In Quest: Crying Over Onions
-- Involved in Mission 2-1
-- !pos 62 -4 240 241
-----------------------------------
local ID = zones[xi.zone.WINDURST_WOODS]
-----------------------------------
---@type TNpcEntity
local entity = {}

local trustMemory = function(player)
    local memories = 0

    -- Met her when you first came to Windurst.
    if player:hasCompletedUniqueEvent(xi.uniqueEvent.WINDURST_WOODS_ARRIVAL) then
        memories = memories + 2
    end

    -- Sold her sharp stone to the visitor from Bastok.
    if player:hasCompletedQuest(xi.questLog.WINDURST, xi.quest.id.windurst.ROCK_RACKETEER) then
        memories = memories + 4
    end

    -- Split the treasure trove of Atarefaunet's Band with her.
    -- TODO: Needs captures, the THF AF quest is guessed
    if player:hasCompletedQuest(xi.questLog.WINDURST, xi.quest.id.windurst.HITTING_THE_MARQUISATE) then
        memories = memories + 8
    end

    -- Sided with the Star Onion Brigade and spoiled her big chance.
    if player:hasCompletedQuest(xi.questLog.WINDURST, xi.quest.id.windurst.CRYING_OVER_ONIONS) then
        memories = memories + 16
    end

    -- Keeps a likeness of her.
    -- TODO: Needs captures, one statue held may be enough
    local statueOne = player:findItem(xi.item.NANAA_MIHGO_STATUE)
    local statueTwo = player:findItem(xi.item.NANAA_MIHGO_STATUE_II)
    if
        statueOne and
        statueOne:isInstalled() and
        statueTwo and
        statueTwo:isInstalled()
    then
        memories = memories + 32
    end

    -- Nearly shredded her while tussling with her Goblins.
    -- TODO: Needs captures, the AMK mission is guessed
    if player:hasCompletedMission(xi.mission.log_id.AMK, xi.mission.id.amk.ROAR_A_CAT_BURGLAR_BARES_HER_FANGS) then
        memories = memories + 64
    end

    return memories
end

entity.onTrigger = function(player, npc)
    if
        player:hasKeyItem(xi.keyItem.WINDURST_TRUST_PERMIT) and
        not player:hasSpell(xi.magic.spell.NANAA_MIHGO) and
        player:getLocalVar('TrustDialogue') == 0
    then
        local hasRank  = player:getRank(player:getNation()) >= 3
        local hasAmigo = player:hasCompletedQuest(xi.questLog.WINDURST, xi.quest.id.windurst.MIHGOS_AMIGO)

        -- 0 refuses for rank, 1 for Mihgo's Amigo, 2 for both, 3 offers the trust.
        local trustFlag = 2
        if hasRank and hasAmigo then
            trustFlag = 3
        elseif hasRank then
            trustFlag = 1
        elseif hasAmigo then
            trustFlag = 0
        end

        player:setLocalVar('TrustDialogue', 1)

        player:startEvent(865, 0, 0, 0, trustMemory(player), 0, 0, 0, trustFlag)
    end
end

entity.onEventFinish = function(player, csid, option, npc)
    if csid == 865 and option == 2 then
        player:addSpell(xi.magic.spell.NANAA_MIHGO, { silentLog = true })
        player:messageSpecial(ID.text.YOU_LEARNED_TRUST, 0, xi.magic.spell.NANAA_MIHGO)
    end
end

return entity
