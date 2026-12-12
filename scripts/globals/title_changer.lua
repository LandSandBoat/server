-----------------------------------
-- Title Changer NPC Functions
-----------------------------------
xi = xi or {}
xi.titleChanger = xi.titleChanger or {}

-- The last title each title changer set, by NPC id: { name = player name, title = title id, paid = bool }.
-- The next customer hears it sung first. Kept until the server restarts.
xi.titleChanger.lastSong = xi.titleChanger.lastSong or {}

-- Event option for "Let the bard decide your title."
local bardsChoiceOption = 0xFFFFFFFF

local function toSigned(value)
    if value >= 0x80000000 then
        return value - 0x100000000
    end

    return value
end

-- A set bit hides an entry from the row's title list. Bit 0 is the list's "None." and stays clear.
-- A row with no titles to show is 0xFFFFFFFE, which also hides its price on the first menu.
local function titleMask(player, titleGroup)
    local mask = 0xFFFFFFFE

    if titleGroup then
        for i, title in ipairs(titleGroup.title) do
            if player:hasTitle(title) then
                mask = mask - bit.lshift(1, i)
            end
        end
    end

    return mask
end

-- The titles "Let the bard decide your title." can choose from: every held title in the NPC's lists but the current one.
local function bardsChoices(player, titleInfo)
    local currentTitle = player:getTitle()
    local choices      = {}

    for _, titleGroup in ipairs(titleInfo) do
        for _, title in ipairs(titleGroup.title) do
            if title ~= currentTitle and player:hasTitle(title) then
                table.insert(choices, title)
            end
        end
    end

    return choices
end

-----------------------------------
-- public title changer functions
-----------------------------------

xi.titleChanger.onTrigger = function(player, npc, eventId, titleInfo)
    local lastSong = xi.titleChanger.lastSong[npc:getID()] or { name = '', title = 0, paid = false }

    -- Bit 31 shows "Let the bard decide your title.", and bit 30 is set when the last song was paid for.
    -- The rest is the title of the last song, sung first when not 0.
    local songParam = lastSong.title
    if #bardsChoices(player, titleInfo) > 0 then
        songParam = songParam + 0x80000000
    end

    if lastSong.paid then
        songParam = songParam + 0x40000000
    end

    player:startEventString(
        eventId,
        lastSong.name,
        lastSong.name,
        lastSong.name,
        lastSong.name,
        titleMask(player, titleInfo[1]),
        titleMask(player, titleInfo[2]),
        titleMask(player, titleInfo[3]),
        titleMask(player, titleInfo[4]),
        titleMask(player, titleInfo[5]),
        titleMask(player, titleInfo[6]),
        songParam,
        player:getGil()
    )
end

xi.titleChanger.onEventFinish = function(player, csid, option, npc, eventId, titleInfo)
    if csid ~= eventId then
        return
    end

    local newTitle = nil
    local paid     = false

    if option == bardsChoiceOption then
        -- Unverified: how retail picks is unknown. A capture set one of the player's other titles and charged nothing.
        local choices = bardsChoices(player, titleInfo)
        if #choices > 0 then
            newTitle = utils.randomEntry(choices)
        end
    else
        local titleGroup = titleInfo[bit.rshift(option, 8) + 1]
        local title      = titleGroup and titleGroup.title[option % 256]

        if title and player:hasTitle(title) and player:delGil(titleGroup.cost) then
            newTitle = title
            paid     = true
        end
    end

    if not newTitle then
        return
    end

    player:setTitle(newTitle)

    -- "<title>, a hero of our time! The name of <player> throughout the world will chime."
    -- The text uses only the title. Retail fills the other numbers with the paid flag and the masks of the third and fourth prices.
    local ID = zones[player:getZoneID()]
    player:messageName(
        ID.text.TITLE_CHANGE_SONG,
        player,
        newTitle,
        paid and 1 or 0,
        toSigned(titleMask(player, titleInfo[3])),
        toSigned(titleMask(player, titleInfo[4])),
        0,
        npc
    )

    xi.titleChanger.lastSong[npc:getID()] = { name = player:getName(), title = newTitle, paid = paid }
end
