-----------------------------------
-- Conflict (Ballista): the licence quest and the earring menu, built from each nation's hidden quest file.
-----------------------------------
require('scripts/globals/conflict/constants')
-----------------------------------
xi = xi or {}
xi.conflict = xi.conflict or {}

-- Where each nation receives visitors, and the director events every visitor shares.
local hosts =
{
    [xi.nation.SANDORIA] =
    {
        questName    = 'BallistaLicenseSanDoria',
        zone         = xi.zone.NORTHERN_SAN_DORIA,
        director     = 'Excenmille',
        menu         = 32,
        remark       = 35,
        beforeLeader = 30,
        leaderZone   = xi.zone.CHATEAU_DORAGUILLE,
        leaders      = { '_6h4' },
        -- The king's door sends the visitor's nation in param 0.
        leaderParams = true,
    },

    [xi.nation.BASTOK] =
    {
        questName    = 'BallistaLicenseBastok',
        zone         = xi.zone.METALWORKS,
        director     = 'Invincible_Shield',
        menu         = 820,
        remark       = 824,
        beforeLeader = 825,
        leaderZone   = xi.zone.METALWORKS,
        leaders      = { '_6ld', 'Iron_Eater' },
        leaderParams = false,
    },

    [xi.nation.WINDURST] =
    {
        questName    = 'BallistaLicenseWindurst',
        zone         = xi.zone.HEAVENS_TOWER,
        director     = 'Mhabi_Molkot',
        menu         = 420,
        remark       = 424,
        beforeLeader = 425,
        leaderZone   = xi.zone.HEAVENS_TOWER,
        -- Kupipi's events 426 to 428 take her pose from param 6, which retail leaves at 0.
        leaders      = { 'Kupipi' },
        leaderParams = false,
    },
}

-- NPCs who also run a Trust quest, which comes first while it is under way.
local trustGivers =
{
    ['Excenmille'] = { log = xi.questLog.SANDORIA, id = xi.quest.id.sandoria.TRUST_SANDORIA },
    ['Kupipi'    ] = { log = xi.questLog.WINDURST, id = xi.quest.id.windurst.TRUST_WINDURST },
}

local allLetters =
{
    xi.keyItem.LETTER_TO_THE_SAN_CONFLICT_CMD1,
    xi.keyItem.LETTER_TO_THE_SAN_CONFLICT_CMD2,
    xi.keyItem.LETTER_TO_THE_BAS_CONFLICT_CMD1,
    xi.keyItem.LETTER_TO_THE_BAS_CONFLICT_CMD2,
    xi.keyItem.LETTER_TO_THE_WIN_CONFLICT_CMD1,
    xi.keyItem.LETTER_TO_THE_WIN_CONFLICT_CMD2,
}

-- A Trust giver's lines are all progressEvents, or their own default event would take turns with them.
local function trigger(quest, npcName, isProgress, eventId, ...)
    local trust = trustGivers[npcName]
    if not trust then
        if isProgress then
            return quest:progressEvent(eventId, ...)
        end

        return quest:event(eventId, ...)
    end

    local event = quest:progressEvent(eventId, ...)

    return function(player)
        if player:getQuestStatus(trust.log, trust.id) == xi.questStatus.QUEST_ACCEPTED then
            return
        end

        return event
    end
end

-- Adds an NPC's trigger to a section, creating the zone's table on first use.
local function addTrigger(section, zoneId, npcName, handler)
    section[zoneId]          = section[zoneId] or { onEventFinish = {} }
    section[zoneId][npcName] = handler
end

local function addFinish(section, zoneId, eventId, handler)
    section[zoneId]                        = section[zoneId] or { onEventFinish = {} }
    section[zoneId].onEventFinish[eventId] = handler
end

-- data: nation, offer, reOffer, carrying, reported, received, and two visits of { nation, letter, received, handOver }.
-- Prog: 0 not offered, 1 declined, 2 carrying letters, 3 reported back, 4 received by own leader.
xi.conflict.licenseQuest = function(quest, data)
    local home = hosts[data.nation]

    -- Bits in Stage. A commander takes the letter only once their leader has received the visitor.
    for i, visit in ipairs(data.visits) do
        visit.seenBit      = i - 1
        visit.deliveredBit = i + 1
    end

    local deliveredBits = { data.visits[1].deliveredBit, data.visits[2].deliveredBit }

    local function isUnlicensedCitizen(player)
        return player:getNation() == data.nation and
            not player:hasKeyItem(xi.keyItem.BALLISTA_LICENSE)
    end

    -- The rank in your own nation is the bar for everything past the refusal.
    local function isApplicant(player)
        return isUnlicensedCitizen(player) and player:getRank(data.nation) >= xi.conflict.minimumRank
    end

    local function isCarryingLetters(player)
        return player:hasKeyItem(data.visits[1].letter) or
            player:hasKeyItem(data.visits[2].letter)
    end

    local function acceptOffer(player, csid, option)
        if option == 0 then
            quest:setVar(player, 'Prog', 1)
            return
        end

        if option ~= 1 then
            return
        end

        -- Letters from a run under another nation are never accepted, so the sign-up clears them all.
        for _, letter in ipairs(allLetters) do
            player:delKeyItem(letter)
        end

        npcUtil.giveKeyItem(player, { data.visits[1].letter, data.visits[2].letter })

        quest:setVar(player, 'Prog', 2)
        quest:setVar(player, 'Stage', 0)
    end

    local sections = {}

    -- The offer.
    local offer =
    {
        check = function(player, vars)
            return isApplicant(player) and vars.Prog == 0
        end,
    }

    -- Observed on retail: params 0 and 1 are 0, the Ajido-Marujido variant with the intro and menu.
    addTrigger(offer, home.zone, home.director, trigger(quest, home.director, true, data.offer))
    addFinish(offer, home.zone, data.offer, acceptOffer)
    table.insert(sections, offer)

    -- The offer again, once turned down or once another nation's sign-up has taken the letters.
    local reOffer =
    {
        check = function(player, vars)
            if vars.Prog == 2 then
                return isApplicant(player) and
                    not isCarryingLetters(player) and
                    not quest:isVarBitsSet(player, 'Stage', unpack(deliveredBits))
            end

            return isApplicant(player) and vars.Prog == 1
        end,
    }

    addTrigger(reOffer, home.zone, home.director, trigger(quest, home.director, true, data.reOffer))
    addFinish(reOffer, home.zone, data.reOffer, acceptOffer)
    table.insert(sections, reOffer)

    -- Still carrying a letter, so there is nothing to report yet.
    local carrying =
    {
        check = function(player)
            return isApplicant(player) and isCarryingLetters(player)
        end,
    }

    addTrigger(carrying, home.zone, home.director, trigger(quest, home.director, false, data.carrying))
    table.insert(sections, carrying)

    for _, visit in ipairs(data.visits) do
        local host = hosts[visit.nation]

        -- Their leader receives the visitor before the letter is taken.
        local unseen =
        {
            check = function(player)
                return isApplicant(player) and
                    player:hasKeyItem(visit.letter) and
                    not quest:isVarBitsSet(player, 'Stage', visit.seenBit)
            end,
        }

        for _, leader in ipairs(host.leaders) do
            if host.leaderParams then
                addTrigger(unseen, host.leaderZone, leader, trigger(quest, leader, true, visit.received, data.nation))
            else
                addTrigger(unseen, host.leaderZone, leader, trigger(quest, leader, true, visit.received))
            end
        end

        addTrigger(unseen, host.zone, host.director, trigger(quest, host.director, false, host.beforeLeader))
        addFinish(unseen, host.leaderZone, visit.received, function(player)
            quest:setVarBit(player, 'Stage', visit.seenBit)
        end)

        table.insert(sections, unseen)

        -- The letter changes hands.
        local handOver =
        {
            check = function(player)
                return isApplicant(player) and
                    player:hasKeyItem(visit.letter) and
                    quest:isVarBitsSet(player, 'Stage', visit.seenBit)
            end,
        }

        addTrigger(handOver, host.zone, host.director, trigger(quest, host.director, true, visit.handOver))
        addFinish(handOver, host.zone, visit.handOver, function(player)
            player:delKeyItem(visit.letter)
            player:messageSpecial(zones[host.zone].text.HAND_OVER_KEYITEM, visit.letter)
            quest:setVarBit(player, 'Stage', visit.deliveredBit)
        end)

        table.insert(sections, handOver)

        -- Nothing to hand over, so a remark on the visitor's nation.
        local remark =
        {
            check = function(player)
                return isUnlicensedCitizen(player) and
                    not player:hasKeyItem(visit.letter)
            end,
        }

        addTrigger(remark, host.zone, host.director, trigger(quest, host.director, false, host.remark, data.nation))
        table.insert(sections, remark)
    end

    -- Both letters delivered, so report back.
    local reported =
    {
        check = function(player, vars)
            return isApplicant(player) and
                (vars.Prog == 2 or vars.Prog == 3) and
                not isCarryingLetters(player) and
                quest:isVarBitsSet(player, 'Stage', unpack(deliveredBits))
        end,
    }

    addTrigger(reported, home.zone, home.director, trigger(quest, home.director, true, data.reported))
    addFinish(reported, home.zone, data.reported, function(player)
        quest:setVar(player, 'Prog', 3)
    end)

    table.insert(sections, reported)

    -- Your own leader receives you, only once you have reported back.
    local received =
    {
        check = function(player, vars)
            return isApplicant(player) and vars.Prog == 3
        end,
    }

    for _, leader in ipairs(home.leaders) do
        addTrigger(received, home.leaderZone, leader, trigger(quest, leader, true, data.received))
    end

    addFinish(received, home.leaderZone, data.received, function(player)
        quest:setVar(player, 'Prog', 4)
    end)

    table.insert(sections, received)

    -- The licence.
    local licence =
    {
        check = function(player, vars)
            return isApplicant(player) and vars.Prog == 4
        end,
    }

    -- TODO: Comment on the last match result (menu bits 2-4) and chevrons (bits 9-10).
    addTrigger(licence, home.zone, home.director, trigger(quest, home.director, true, home.menu, bit.lshift(data.nation, 5)))
    addFinish(licence, home.zone, home.menu, function(player, csid, option)
        -- The hand-over branch returns 3.
        if option == 3 and quest:complete(player) then
            -- The licence is for life, so the other nations' runs have nothing left to track.
            for nation, host in pairs(hosts) do
                if nation ~= data.nation then
                    HiddenQuest:new(host.questName):cleanup(player)
                end
            end
        end
    end)

    table.insert(sections, licence)

    quest.sections = sections
end

-- Lends and takes back the earring at the licence holder's own director. The other two remark on the holder's nation.
xi.conflict.earringQuest = function(quest, nation)
    local home  = hosts[nation]
    local trust = trustGivers[home.director]

    local section =
    {
        check = function(player)
            return player:getNation() == nation and
                player:hasKeyItem(xi.keyItem.BALLISTA_LICENSE)
        end,
    }

    addTrigger(section, home.zone, home.director, function(player)
        if
            trust and
            player:getQuestStatus(trust.log, trust.id) == xi.questStatus.QUEST_ACCEPTED
        then
            return
        end

        -- Option 1 lends the earring out, option 2 takes it back.
        -- TODO: Comment on the last match result (menu bits 2-4) and chevrons (bits 9-10).
        return quest:progressEvent(home.menu, bit.lshift(nation, 5) + (player:hasKeyItem(xi.keyItem.BALLISTA_EARRING) and 3 or 1))
    end)

    addFinish(section, home.zone, home.menu, function(player, csid, option)
        if option == 1 and not player:hasKeyItem(xi.keyItem.BALLISTA_EARRING) then
            npcUtil.giveKeyItem(player, xi.keyItem.BALLISTA_EARRING)
        elseif option == 2 and player:hasKeyItem(xi.keyItem.BALLISTA_EARRING) then
            player:delKeyItem(xi.keyItem.BALLISTA_EARRING)
            player:messageSpecial(zones[home.zone].text.RETURN_THE_KEYITEM, xi.keyItem.BALLISTA_EARRING)
        end
    end)

    -- Param 1 marks a licence holder.
    for otherNation, host in pairs(hosts) do
        if otherNation ~= nation then
            addTrigger(section, host.zone, host.director, trigger(quest, host.director, false, host.remark, nation, 1))
        end
    end

    quest.sections = { section }
end
