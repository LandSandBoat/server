-----------------------------------
-- Starlight Celebration 2007
-- Source: https://www.playonline.com/pcd/topics/ff11/detail/2679/detail.html
-- Source: https://www.playonline.com/pcd/topics/ff11us/detail/2681/detail.html
-- Source: https://wikiwiki.jp/ffxi/%E3%82%A4%E3%83%99%E3%83%B3%E3%83%88/%E6%98%9F%E8%8A%92%E7%A5%AD2007
-- Source: https://wikiwiki.jp/ffxi/%E3%82%A4%E3%83%99%E3%83%B3%E3%83%88/%E6%98%9F%E8%8A%92%E7%A5%AD2007/%E5%90%84%E3%82%AB%E3%83%BC%E3%83%89%E3%81%A7%E3%82%82%E3%82%89%E3%81%88%E3%82%8B%E3%82%82%E3%81%AE
-- Source: https://wikiwiki.jp/ffxi/%E3%82%A4%E3%83%99%E3%83%B3%E3%83%88/%E6%98%9F%E8%8A%92%E7%A5%AD2007/%E6%94%BB%E7%95%A5%E3%81%AE%E3%83%9D%E3%82%A4%E3%83%B3%E3%83%88
-- Source: https://wiki.ffo.jp/html/6588.html
-----------------------------------
local games = {}

local vars =
{
    CANCEL_AFTER    = '[Starlight2007]CancelAfter',
    GIVE_UP_OFFERED = '[Starlight2007]GiveUpOffered',
    JOB_FIRST       = '[Starlight2007]JobFirst',
    RANK            = '[Starlight2007]Rank',
    REQUIREMENTS    = '[Starlight2007]Requirements',
}

-- Offsets from STARLIGHT_MOOGLE_OFFSET.
local text =
{
    MAKE_A_PARTY   = 4,
    INTRO_LAST     = 5,
    GIVE_UP_OFFER  = 9,
    GIVE_UP_DONE   = 11,
    NOT_THE_PERSON = 12,
    NEW_HINT       = 13,
    PRESENT_FOUND  = 14,
    CARD_EXPLAINED = 15,
    MATCH_FOUND    = 16,
    HAND_THE_CARD  = 17,
    HELPER_REWARD  = 18,
    MORE_PRESENTS  = 19,
    CARD_REDEEMED  = 20,
    WRONG_PERSON   = 21,
    ONE_CARD       = 22,
}

local completionRewards =
{
    xi.item.RABBIT_BELT,
    xi.item.WORM_BELT,
    xi.item.MANDRAGORA_BELT,
    xi.item.KINGDOM_STABLES_COLLAR,
    xi.item.REPUBLIC_STABLES_MEDAL,
    xi.item.FEDERATION_STABLES_SCARF,
}

local cardFurnishings =
{
    xi.item.DREAM_PLATTER,
    xi.item.DREAM_COFFER,
    xi.item.DREAM_STOCKING,
}

-- Fireworks and sweets are always in the draw.
local cardConsumables =
{
    [xi.item.MAGELLAN_CARD] =
    {
        { xi.item.SPARKLING_HAND,           12 },
        { xi.item.BRILLIANT_SNOW,           12 },
        { xi.item.POPSTAR,                  12 },
        { xi.item.SERVING_OF_BLACK_PUDDING,  1 },
        { xi.item.GATEAU_AUX_FRAISES,        1 },
        { xi.item.ROLL_OF_BUCHE_AU_CHOCOLAT, 1 },
    },

    [xi.item.ANDROMEDA_CARD] =
    {
        { xi.item.SPARKLING_HAND, 99 },
        { xi.item.BRILLIANT_SNOW, 99 },
        { xi.item.POPSTAR,        99 },
        { xi.item.CANDY_CANE,      1 },
        { xi.item.CANDY_RING,      1 },
        { xi.item.ROAST_TURKEY,    1 },
    },
}

-- Requirements pack the level band, the race and the job into one value.
local function getRequirementParams(requirements)
    return
    {
        (requirements - 1) % 2,
        math.floor((requirements - 1) / 2) % 8,
        math.floor((requirements - 1) / 16),
    }
end

-- The client hint lines at offsets 6 to 8 choose their words from number slots that only a client event can fill.
-- The server sends the same lines as chat.
local levelHints =
{
    'level 37 or lower',
    'level 38 or higher',
}

local raceHints =
{
    [xi.race.HUME_M  ] = 'a male Hume',
    [xi.race.HUME_F  ] = 'a female Hume',
    [xi.race.ELVAAN_M] = 'a male Elvaan',
    [xi.race.ELVAAN_F] = 'a female Elvaan',
    [xi.race.TARU_M  ] = 'a male Tarutaru',
    [xi.race.TARU_F  ] = 'a female Tarutaru',
    [xi.race.MITHRA  ] = 'a Mithra',
    [xi.race.GALKA   ] = 'a Galka',
}

local jobHints =
{
    [xi.job.WAR] = 'a warrior',
    [xi.job.MNK] = 'a monk',
    [xi.job.WHM] = 'a white mage',
    [xi.job.BLM] = 'a black mage',
    [xi.job.RDM] = 'a red mage',
    [xi.job.THF] = 'a thief',
    [xi.job.PLD] = 'a paladin',
    [xi.job.DRK] = 'a dark knight',
    [xi.job.BST] = 'a beastmaster',
    [xi.job.BRD] = 'a bard',
    [xi.job.RNG] = 'a ranger',
    [xi.job.SAM] = 'a samurai',
    [xi.job.NIN] = 'a ninja',
    [xi.job.DRG] = 'a dragoon',
    [xi.job.SMN] = 'a summoner',
    [xi.job.BLU] = 'a blue mage',
    [xi.job.COR] = 'a corsair',
    [xi.job.PUP] = 'a puppetmaster',
    [xi.job.DNC] = 'a dancer',
    [xi.job.SCH] = 'a scholar',
}

-- Rank 1 names the level and rank 3 names everything.
-- Rank 2 adds the race, or the job when the job was the first match.
local function showHints(player, rank)
    local requirementSet = getRequirementParams(player:getCharVar(vars.REQUIREMENTS))
    local jobFirst       = player:getCharVar(vars.JOB_FIRST) == 1

    if rank >= 1 then
        player:printToPlayer(fmt('The recipient for this present was supposed to be {}.', levelHints[requirementSet[1] + 1]), xi.msg.channel.SAY, 'Moogle')
    end

    if rank == 3 or (rank == 2 and not jobFirst) then
        player:printToPlayer(fmt('And I\'m pretty sure we were looking for {}.', raceHints[requirementSet[2] + 1]), xi.msg.channel.SAY, 'Moogle')
    end

    if rank == 3 or (rank == 2 and jobFirst) then
        player:printToPlayer(fmt('Someone who was trained as {}...', jobHints[requirementSet[3] + 1]), xi.msg.channel.SAY, 'Moogle')
    end
end

games.onTrade = function(player, npc, trade)
    -- A player in a Mog House can still reach a hidden Moogle.
    if xi.events.starlightCelebration.activeMode ~= 2007 then
        return
    end

    local zoneId   = player:getZoneID()
    local textBase = zones[zoneId].text.STARLIGHT_MOOGLE_OFFSET
    local cardId   = xi.item.MAGELLAN_CARD

    if trade:getItemQty(cardId) == 0 then
        cardId = xi.item.ANDROMEDA_CARD
    end

    if trade:getItemQty(cardId) == 0 then
        return
    end

    if not npcUtil.tradeMatches(trade, { { cardId, 1 } }) then
        player:showText(npc, textBase + text.ONE_CARD)
        return
    end

    if trade:getItem():getSignature() ~= player:getName() then
        player:showText(npc, textBase + text.WRONG_PERSON)
        return
    end

    local rewards = {}

    -- A furnishing or upgrade the player already holds leaves the draw.
    for _, itemId in ipairs(cardFurnishings) do
        if not player:hasItem(itemId) then
            table.insert(rewards, { itemId, 1 })
        end
    end

    -- Each upgrade needs the plain piece.
    if
        player:hasItem(xi.item.DREAM_ROBE) and
        not player:hasItem(xi.item.DREAM_ROBE_P1)
    then
        table.insert(rewards, { xi.item.DREAM_ROBE_P1, 1 })
    end

    local canUpgradeBoots = player:hasItem(xi.item.DREAM_BOOTS) and not player:hasItem(xi.item.DREAM_BOOTS_P1)

    if canUpgradeBoots then
        table.insert(rewards, { xi.item.DREAM_BOOTS_P1, 1 })
    end

    for _, consumable in ipairs(cardConsumables[cardId]) do
        table.insert(rewards, consumable)
    end

    local reward

    -- An Andromeda Card always upgrades the boots.
    if cardId == xi.item.ANDROMEDA_CARD and canUpgradeBoots then
        reward = { xi.item.DREAM_BOOTS_P1, 1 }
    else
        reward = utils.randomEntry(rewards) -- Capture needed
    end

    -- A reward that cannot be held keeps the card, and the next trade draws again.
    if npcUtil.giveItem(player, { reward }, { fromTrade = true }) then
        player:tradeComplete()
        player:showText(npc, textBase + text.CARD_REDEEMED)
    end
end

games.onTrigger = function(player, npc)
    -- A player in a Mog House can still reach a hidden Moogle.
    if xi.events.starlightCelebration.activeMode ~= 2007 then
        return
    end

    local zoneId       = player:getZoneID()
    local textBase     = zones[zoneId].text.STARLIGHT_MOOGLE_OFFSET
    local requirements = player:getCharVar(vars.REQUIREMENTS)
    local storedRank   = player:getCharVar(vars.RANK)
    local membersHere  = 0
    local partner

    -- Only party members in this area count. A Mog House shares the area of its city.
    for _, member in ipairs(player:getParty()) do
        if member:getZoneID() == zoneId then
            membersHere = membersHere + 1

            if member:getID() ~= player:getID() then
                partner = member
            end
        end
    end

    if requirements == 0 then
        -- Two level bands, eight races and sexes, and twenty jobs.
        -- Dancer and Scholar are the last two jobs and need Wings of the Goddess.
        if xi.settings.main.ENABLE_WOTG == 1 then
            requirements = math.randomInt(1, 320)
        else
            requirements = math.randomInt(1, 288)
        end

        player:setCharVar(vars.REQUIREMENTS, requirements)
        player:setCharVar(vars.CANCEL_AFTER, 1, JstMidnight())

        for offset = 0, text.INTRO_LAST do
            player:showText(npc, textBase + offset)
        end

        -- The introduction already asks for a party.
        if membersHere ~= 2 then
            return
        end
    end

    -- A solo player may give up after the next JST midnight.
    -- Talking again takes the offer. The choice menu in the client text is not sent.
    -- Capture needed
    if
        player:getPartySize() == 1 and
        player:getCharVar(vars.CANCEL_AFTER) == 0
    then
        if player:getLocalVar(vars.GIVE_UP_OFFERED) == 0 then
            showHints(player, storedRank)
            player:showText(npc, textBase + text.GIVE_UP_OFFER)
            player:setLocalVar(vars.GIVE_UP_OFFERED, 1)
            return
        end

        player:setLocalVar(vars.GIVE_UP_OFFERED, 0)
        player:setCharVar(vars.REQUIREMENTS, 0)
        player:setCharVar(vars.RANK, 0)
        player:setCharVar(vars.JOB_FIRST, 0)
        player:showText(npc, textBase + text.GIVE_UP_DONE)
        return
    end

    player:setLocalVar(vars.GIVE_UP_OFFERED, 0)

    if membersHere ~= 2 then
        showHints(player, storedRank)
        player:showText(npc, textBase + text.MAKE_A_PARTY)
        return
    end

    local requirementSet = getRequirementParams(requirements)
    local jobMatches     = partner:getMainJob() == requirementSet[3] + 1
    local partnerMatches =
    {
        (partner:getMainLvl() <= 37 and 0 or 1) == requirementSet[1],
        partner:getRace() == requirementSet[2] + 1,
        jobMatches,
    }

    -- The rank counts the matches in any order.
    local rank = 1

    for _, isMatch in ipairs(partnerMatches) do
        if isMatch then
            rank = rank + 1
        end
    end

    -- All three hints match.
    if rank == 4 then
        local reward = xi.item.DREAM_BOOTS

        -- A belt or collar the player already holds stays in the pool, and talking again draws again.
        -- A player who holds all seven rewards cannot finish a match.
        -- Capture needed
        if player:hasItem(xi.item.DREAM_BOOTS) then
            reward = utils.randomEntry(completionRewards)
        end

        -- The reward and the Andromeda Card each need a slot.
        if player:hasItem(reward) or player:getFreeSlotsCount() < 2 then
            player:messageSpecial(zones[zoneId].text.ITEM_CANNOT_BE_OBTAINED, reward)
            return
        end

        player:addItem({ id = xi.item.ANDROMEDA_CARD, signature = partner:getName(), silent = true })
        player:addItem({ id = reward, silent = true })
        player:setCharVar(vars.REQUIREMENTS, 0)
        player:setCharVar(vars.RANK, 0)
        player:setCharVar(vars.JOB_FIRST, 0)
        player:showText(npc, textBase + text.MATCH_FOUND)
        player:showText(npc, textBase + text.HAND_THE_CARD)
        player:messageSpecial(zones[zoneId].text.ITEM_OBTAINED, xi.item.ANDROMEDA_CARD)
        player:showText(npc, textBase + text.HELPER_REWARD)
        player:messageSpecial(zones[zoneId].text.ITEM_OBTAINED, reward)
        player:showText(npc, textBase + text.MORE_PRESENTS)
        return
    end

    if rank <= storedRank then
        player:showText(npc, textBase + text.NOT_THE_PERSON)
        showHints(player, storedRank)
        return
    end

    if not player:addItem({ id = xi.item.MAGELLAN_CARD, signature = partner:getName(), silent = true }) then
        player:messageSpecial(zones[zoneId].text.ITEM_CANNOT_BE_OBTAINED, xi.item.MAGELLAN_CARD)
        return
    end

    player:setCharVar(vars.RANK, rank)

    -- The job was the only match.
    if rank == 2 and jobMatches then
        player:setCharVar(vars.JOB_FIRST, 1)
    end

    player:showText(npc, textBase + text.NEW_HINT)
    showHints(player, rank)
    player:showText(npc, textBase + text.PRESENT_FOUND)
    player:showText(npc, textBase + text.CARD_EXPLAINED)
    player:messageSpecial(zones[zoneId].text.ITEM_OBTAINED, xi.item.MAGELLAN_CARD)
end

return games
