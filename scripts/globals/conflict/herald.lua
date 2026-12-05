-----------------------------------
-- Conflict (Ballista) Herald: sign-ups, discharges, rewards and the warps out.
-----------------------------------
require('scripts/globals/conflict/constants')
require('scripts/globals/conflict/utils')
require('scripts/globals/conflict/zoneinfo')
-----------------------------------
xi = xi or {}
xi.conflict = xi.conflict or {}
xi.conflict.herald = xi.conflict.herald or {}

-- The lowest level admitted to each bracket. The uncapped match, cap 0, starts at 61 rather than
-- the 66 a flat cap-minus-nine would give.
local minimumEntryLevel =
{
    [30] =  1,
    [40] = 31,
    [50] = 41,
    [60] = 51,
    [ 0] = 61,
}

-- Param 0 of the trigger picks the Herald's line. The four lowest are menu entries, the rest refusals.
local heraldStatus =
{
    NOTHING_ON_OFFER   = 0,
    JOIN_OWN_NATION    = 1,  -- [Sign up for your own nation.]
    JOIN_AS_GUEST      = 2,  -- [Sign up as a guest, placed on the side with the fewest members.]
    JOIN_TEMPORARILY   = 3,  -- [Sign up temporarily, sorted by main job before the match.]
    FILL_EMPTY_SLOT    = 4,  -- [Sign up to fill an empty slot while the match is under way.]
    NATIONS_TOO_EVEN   = 5,  -- There is little or no difference in the number of participants...
    OPPONENT_TOO_FEW   = 6,  -- Due to the lack of participants for the opposing nation...
    OWN_NATION_FULL    = 7,  -- No openings remain in the requested nation's forces...
    BOTH_NATIONS_FULL  = 8,  -- No openings remain in either nation's forces...
    RE_ENTRY_BARRED    = 9,  -- ...your re-entry into the coming match has been restricted...
    BELOW_MINIMUM_LVL  = 10, -- ...we are only allowed to accept applicants of at least level $0.
    APPLICATION_QUEUED = 11, -- Your temporary entry application is currently being processed.
    NO_LICENSE         = 12, -- Only adventurers who possess a Ballista License can participate.
}

-- What the Herald answers an application with. The numbers overlap the ones above but the lines
-- behind them do not, and the client says nothing at all for a number that is not listed here.
local signupReply =
{
    ENTRY_CLOSED      = 0,  -- The entry period has come to a close. Your application was not accepted.
    REFUSED           = 3,  -- I am sorry. We are unable to accept your entry.
    NATIONS_TOO_EVEN  = 5,  -- There is little or no difference in the number of participants...
    OPPONENT_TOO_FEW  = 6,  -- Due to the lack of participants for the opposing nation...
    OWN_NATION_FULL   = 7,  -- No openings remain in the requested nation's forces...
    BOTH_NATIONS_FULL = 8,  -- No openings remain in either nation's forces...
    ACCEPTED          = 11, -- Your application has been accepted. You are now a member of...
}

-- The Herald's parting words, carried in bits 8 to 10 of param 2 and kept for the claim.
local reward =
{
    WIN    = 1, -- Congratulations! Here is your reward. Use it wisely!
    LOSS   = 2, -- I wish you better luck during the next match. Here is your parting gift.
    DRAW   = 3, -- Both nations fought well. Let me return your participation fee.
    REFUND = 4, -- Let me return your participation fee.
}

local teleportZoneByOption =
{
    [10] = xi.zone.JUGNER_FOREST,
    [11] = xi.zone.PASHHOW_MARSHLANDS,
    [12] = xi.zone.MERIPHATAUD_MOUNTAINS,
}

local heraldOption =
{
    TEMPORARY_ENTRY     = 1,
    SIGN_UP             = 2,
    DISCHARGE_MID_GAME  = 3,
    DISCHARGE_PRE_GAME  = 4,
    CLAIM_REWARD_FIRST  = 5,
    CLAIM_REWARD_LAST   = 8,
    WARP_HOME           = 9,
    SIGN_UP_NAMED_FIRST = 14,
    SIGN_UP_NAMED_LAST  = 15,
    SIGN_UP_OTHER       = 16, -- TODO: How does this line differ from SIGN_UP?
}

xi.conflict.herald.option = heraldOption

-- Priority entry is closed to anyone who fought in the previous match, which ran two days earlier.
local function sitsOutPriorityEntry(player, conflict)
    local lastMatch = player:getCharVar('[Conflict]LastMatch')
    local start     = conflict:getStartTime()

    return conflict:getSignupState() == xi.conflictSignupState.NATIONS and
        lastMatch >= start - 2 * xi.conflict.vanaTime.MINUTES_PER_DAY and
        lastMatch < start
end

-- The line turning this player away outright, or NOTHING_ON_OFFER when none applies. The client
-- picks what it sends, so the application reads these again.
local function entryRefusal(player, conflict)
    if player:getMainLvl() < (minimumEntryLevel[conflict:getLevelCap()] or 1) then
        return heraldStatus.BELOW_MINIMUM_LVL
    end

    if not player:hasKeyItem(xi.keyItem.BALLISTA_LICENSE) then
        return heraldStatus.NO_LICENSE
    end

    if conflict:hasPlayerLeft(player) then
        return heraldStatus.RE_ENTRY_BARRED
    end

    return heraldStatus.NOTHING_ON_OFFER
end

-- What the Herald can offer this player, which the client renders as the menu.
-- match: { entry, nation1, nation2, members1, members2, maxTeamSize }
local function signupStatusFor(player, conflict, match)
    if match.entry then
        return heraldStatus.APPLICATION_QUEUED
    end

    local refusal = entryRefusal(player, conflict)
    if refusal ~= heraldStatus.NOTHING_ON_OFFER then
        return refusal
    end

    local signupState = conflict:getSignupState()
    local allowances  = xi.conflict.getTeamEntryAllowances(conflict)

    if
        allowances[0] == xi.conflict.entryAllowance.FULL and
        allowances[1] == xi.conflict.entryAllowance.FULL
    then
        return heraldStatus.BOTH_NATIONS_FULL
    end

    if
        signupState == xi.conflictSignupState.FILL and
        (match.members1 < match.maxTeamSize or match.members2 < match.maxTeamSize)
    then
        return heraldStatus.FILL_EMPTY_SLOT
    end

    if signupState == xi.conflictSignupState.GUEST then
        return heraldStatus.JOIN_AS_GUEST
    end

    if signupState == xi.conflictSignupState.TEMPORARY then
        return heraldStatus.JOIN_TEMPORARILY
    end

    if signupState ~= xi.conflictSignupState.NATIONS then
        return heraldStatus.NOTHING_ON_OFFER
    end

    local playerNation = player:getNation()
    local teamIdx

    if playerNation == match.nation1 then
        teamIdx = 0
    elseif playerNation == match.nation2 then
        teamIdx = 1
    end

    -- Guest entry is not open yet, so an outsider has nowhere to go.
    if
        not teamIdx or
        allowances[teamIdx] == xi.conflict.entryAllowance.RESTRICTED_DIFF
    then
        return heraldStatus.NATIONS_TOO_EVEN
    end

    if allowances[teamIdx] == xi.conflict.entryAllowance.FULL then
        return heraldStatus.OWN_NATION_FULL
    end

    if allowances[teamIdx] == xi.conflict.entryAllowance.RESTRICTED_START then
        return heraldStatus.OPPONENT_TOO_FEW
    end

    return heraldStatus.JOIN_OWN_NATION
end

xi.conflict.herald.onTrigger = function(player, npc)
    if npc:getLocalVar(xi.conflict.localVar.GIVING_SPEECH) ~= 0 then
        return
    end

    local zoneInfo = xi.conflict.getZoneInfo(player:getZoneID())
    if not zoneInfo then
        return
    end

    local conflict = npc:getZone():getConflict()
    if not conflict then
        player:startEvent(zoneInfo.events.HERALD)
        return
    end

    local nation1, nation2   = conflict:getTeamNations()
    local members1, members2 = conflict:getTeamCounts()
    local entry              = player:getConflictEntry()
    local state              = conflict:getState()

    local params = {}

    params[0] = signupStatusFor(player, conflict,
    {
        entry       = entry,
        nation1     = nation1,
        nation2     = nation2,
        members1    = members1,
        members2    = members2,
        maxTeamSize = conflict:getMaxTeamSize(),
    })

    -- Param 1: the state in bits 0 to 3, numbered as the client numbers it, then the level cap.
    params[1] = state

    -- Bits 11 and 12 carry the match style as one field, and the client tests the pair against 3.
    params[1] = params[1] + (conflict:getType() == xi.conflictType.BEST_OF_THREE and 3 or 1) * 0x800

    if conflict:hasItemRestriction() then
        params[1] = params[1] + 0x2000
    end

    params[1] = params[1] + bit.lshift(conflict:getLevelCap(), 4)

    -- Param 2: the player's nation, then the two competing nations.
    params[2] = player:getNation() + bit.lshift(nation1, 2) + bit.lshift(nation2, 4)

    -- The first talk reads differently, and every later one sets this bit.
    if
        player:getLocalVar(xi.conflict.localVar.HERALD_CHAT) == 1 or
        state == xi.conflictState.POST_GAME
    then
        params[2] = params[2] + 0x40
    else
        player:setLocalVar(xi.conflict.localVar.HERALD_CHAT, 1)
    end

    -- The player can afford the fee.
    if player:getGil() >= conflict:getSignupFee() then
        params[2] = params[2] + 0x80
    end

    -- The client turns a priority applicant away itself when they fought in the previous match.
    if sitsOutPriorityEntry(player, conflict) then
        params[2] = params[2] + 0x1000
    end

    if entry then
        -- An application for the second team. The first team leaves it clear.
        if entry:getTeamIndex() == 1 then
            params[2] = params[2] + 0x4000
        end

        if entry:isTempEntry() then
            params[2] = params[2] + 0x100000
        end
    end

    -- Bits 13, 15 and 16 offer the warp home for points, the Instawarp and the Instaport.
    if not entry or state ~= xi.conflictState.SIGN_UP then
        if player:getCurrency('ballista_point') >= xi.conflict.teleportCost then
            params[2] = params[2] + 0x2000
        end

        if player:hasKeyItem(xi.keyItem.BALLISTA_INSTAWARP) then
            params[2] = params[2] + 0x8000
        end

        if player:hasKeyItem(xi.keyItem.BALLISTA_INSTAPORT) then
            params[2] = params[2] + 0x10000
        end

        -- When temporary entries open, for a player the nations have no room for. The client works
        -- out the time itself.
        -- TODO: Capture needed. Bit 19 was seen with status 5, and statuses 6 to 8 are an extension.
        if
            params[0] == heraldStatus.NATIONS_TOO_EVEN or
            params[0] == heraldStatus.OPPONENT_TOO_FEW or
            params[0] == heraldStatus.OWN_NATION_FULL or
            params[0] == heraldStatus.BOTH_NATIONS_FULL
        then
            params[2] = params[2] + 0x80000
        end
    end

    -- The match is over, so there is a reward or a refund to collect.
    if entry and state > xi.conflictState.ACTIVE then
        -- getWinningTeam is nil both for a draw and for a match that never ran, so the state tells the two apart.
        local winningTeam = conflict:getWinningTeam()
        local rewardKind  = reward.LOSS
        if state == xi.conflictState.CANCELLED then
            rewardKind = reward.REFUND
        elseif winningTeam == entry:getTeamIndex() then
            rewardKind = reward.WIN
        elseif not winningTeam then
            rewardKind = reward.DRAW
        end

        player:setLocalVar(xi.conflict.localVar.REWARD, rewardKind)

        -- TODO: Capture needed. Bit 21 adds the experience line. Retail pays only some entrants, winners
        -- and losers alike, by a rule no source gives, so no one is paid until a capture settles it.
        params[2] = params[2] + bit.lshift(rewardKind, 8)
    end

    -- Param 3: the members still seated, then everyone who joined, which the cancellation line reads.
    local entrants1, entrants2 = conflict:getTeamEntrantCounts()
    params[3] = members1 + bit.lshift(members2, 8) + bit.lshift(entrants1, 16) + bit.lshift(entrants2, 24)

    -- Param 4 is unused by the client.

    -- The client prints the two team scores in every state, so a best of three sends no rounds here.
    params[6], params[7] = conflict:getTeamScores()

    player:startEvent(zoneInfo.events.HERALD, params)
end

local function handleSignupRequest(player, npc, zoneInfo, conflict, option)
    local params = {}

    -- The client picks the line it sends, so the trigger's gates hold again here. This event has
    -- one refusal line for all of them.
    if entryRefusal(player, conflict) ~= heraldStatus.NOTHING_ON_OFFER then
        params[0] = signupReply.REFUSED
        return params
    end

    local signupState = conflict:getSignupState()
    if
        signupState == xi.conflictSignupState.TEMPORARY and
        option ~= heraldOption.TEMPORARY_ENTRY
    then
        params[0] = signupReply.REFUSED
        return params
    end

    local members1, members2 = conflict:getTeamCounts()
    params[4] = members1
    params[5] = members2

    if signupState == xi.conflictSignupState.FILL then
        local maxTeamSize = conflict:getMaxTeamSize()
        if members1 >= maxTeamSize and members2 >= maxTeamSize then
            params[0] = signupReply.BOTH_NATIONS_FULL
            return params
        end
    end

    if
        members1 >= xi.conflict.maxTeamMembers and
        members2 >= xi.conflict.maxTeamMembers
    then
        params[0] = signupReply.BOTH_NATIONS_FULL
        return params
    end

    if sitsOutPriorityEntry(player, conflict) then
        params[0] = signupReply.REFUSED
        return params
    end

    local allowances = xi.conflict.getTeamEntryAllowances(conflict)

    local teamIdx
    if signupState == xi.conflictSignupState.NATIONS then
        local nation1, nation2 = conflict:getTeamNations()
        local playerNation     = player:getNation()
        if nation1 == playerNation then
            teamIdx = 0
        elseif nation2 == playerNation then
            teamIdx = 1
        else
            -- A non-competing nation cannot join yet.
            params[0] = signupReply.ENTRY_CLOSED
            return params
        end

        if allowances[teamIdx] == xi.conflict.entryAllowance.RESTRICTED_START then
            params[0] = signupReply.OPPONENT_TOO_FEW
            return params
        elseif allowances[teamIdx] == xi.conflict.entryAllowance.RESTRICTED_DIFF then
            params[0] = signupReply.NATIONS_TOO_EVEN
            return params
        end
    else
        -- Join the side with fewer members.
        teamIdx = members1 > members2 and 1 or 0
    end

    if allowances[teamIdx] == xi.conflict.entryAllowance.FULL then
        params[0] = signupReply.OWN_NATION_FULL
        return params
    end

    local signupFee = conflict:getSignupFee()
    if
        player:getGil() < signupFee or
        not conflict:addPlayer(player, teamIdx)
    then
        if signupState == xi.conflictSignupState.NATIONS then
            params[0] = signupReply.NATIONS_TOO_EVEN
        elseif signupState == xi.conflictSignupState.TEMPORARY then
            params[0] = signupReply.REFUSED
        else
            params[0] = signupReply.ENTRY_CLOSED
        end

        return params
    end

    params[0] = signupReply.ACCEPTED

    local entry = player:getConflictEntry()
    if not entry then
        return params
    end

    -- Param 7: bits 0-1 the seated nation, bit 3 a temporary entry, bits 16 and up the fee.
    -- TODO: Bit 2 names the player who reads the oath at the opening ceremony.
    params[7] = entry:getTeamNation() + bit.lshift(signupFee, 16)

    if entry:isTempEntry() then
        params[7] = params[7] + 0x8
    end

    params[4], params[5] = conflict:getTeamCounts()

    if signupState == xi.conflictSignupState.FILL then
        xi.conflict.showText(conflict, npc, zoneInfo.text.A_NEW_PARTICIPANT, entry:getTeamNation())
    end

    return params
end

xi.conflict.herald.onEventUpdate = function(player, csid, option, npc)
    -- A menu never moves the player, so ignore the position the client sends back.
    player:setLocalVar('noPosUpdate', 1)

    local zoneInfo = xi.conflict.getZoneInfo(player:getZoneID())
    if not zoneInfo or csid ~= zoneInfo.events.HERALD then
        return
    end

    -- TODO: Options 14 and 15 sign up for one named side. They are refused until that side is
    -- checked against the player's nation.
    if
        option == heraldOption.SIGN_UP_NAMED_FIRST or
        option == heraldOption.SIGN_UP_NAMED_LAST
    then
        player:updateEvent({ [0] = signupReply.REFUSED })
    elseif
        option == heraldOption.TEMPORARY_ENTRY or
        option == heraldOption.SIGN_UP or
        option == heraldOption.SIGN_UP_OTHER
    then
        local conflict = player:getZone():getConflict()
        if not conflict then
            return
        end

        player:updateEvent(handleSignupRequest(player, npc, zoneInfo, conflict, option))
    elseif option == heraldOption.WARP_HOME then
        local canPay =
            player:hasKeyItem(xi.keyItem.BALLISTA_INSTAWARP) or
            player:getCurrency('ballista_point') >= xi.conflict.teleportCost

        player:updateEvent(canPay and 1 or 0)
    elseif teleportZoneByOption[option] then
        -- The ticket cannot be spent from inside a match.
        local canTeleport =
            not player:getConflictEntry() and
            player:hasKeyItem(xi.keyItem.BALLISTA_INSTAPORT)

        player:updateEvent(canTeleport and 1 or 0)
    end
end

-- Options 5 to 8 are the Herald paying out.
local function claimReward(player, zoneInfo)
    local conflict = player:getZone():getConflict()
    if
        not conflict or
        conflict:getState() <= xi.conflictState.ACTIVE
    then
        return
    end

    local rewardKind = player:getLocalVar(xi.conflict.localVar.REWARD)
    local entry      = player:getConflictEntry()
    if
        rewardKind == 0 or
        not entry or
        not entry:canLeave()
    then
        return
    end

    -- leave() refuses on a failed write, and the reward var stays set so the claim can be retried.
    local gilReward = entry:leave()
    if not gilReward then
        return
    end

    player:setLocalVar(xi.conflict.localVar.REWARD, 0)

    if rewardKind == reward.WIN then
        player:messageSpecial(zoneInfo.text.YOUR_NATION_REWARD, gilReward)
    elseif rewardKind == reward.DRAW then
        player:messageSpecial(zoneInfo.text.DRAW_REWARD, gilReward)
    elseif rewardKind == reward.REFUND then
        player:messageSpecial(zoneInfo.text.CANCELLATION_REFUND, gilReward)
    end

    -- Retail hands the pair to winners and losers, a version update extended it to cancelled matches,
    -- and the JP wiki calls it a prize for taking part.
    npcUtil.giveReward(player, { keyItem = { xi.keyItem.BALLISTA_INSTAWARP, xi.keyItem.BALLISTA_INSTAPORT } })
end

xi.conflict.herald.onEventFinish = function(player, csid, option, npc)
    local zoneInfo = xi.conflict.getZoneInfo(player:getZoneID())
    if not zoneInfo then
        return
    end

    if csid ~= zoneInfo.events.HERALD then
        return
    end

    if
        option == heraldOption.DISCHARGE_MID_GAME or
        option == heraldOption.DISCHARGE_PRE_GAME
    then
        local conflict = player:getZone():getConflict()
        local entry    = player:getConflictEntry()
        if not conflict or not entry then
            return
        end

        local nation = entry:getTeamNation()
        if not entry:canLeave() then
            player:messageSpecial(zoneInfo.text.DISCHARGE_DENIED, nation)
            return
        end

        local state = conflict:getState()
        if
            option == heraldOption.DISCHARGE_PRE_GAME and
            state < xi.conflictState.PREPARING
        then
            -- The fee comes back before the game starts. leave() refuses on a failed write and the
            -- entry stands, so nothing is announced then.
            local returnedGil = entry:leave()
            if not returnedGil then
                return
            end

            player:messageSpecial(zoneInfo.text.DISCHARGED, nation, returnedGil)
        elseif state == xi.conflictState.PREPARING or state == xi.conflictState.ACTIVE then
            -- No fee back once it has started, and the rest of the match hears of it.
            if not entry:leave() then
                return
            end

            player:messageSpecial(zoneInfo.text.NO_LONGER_MEMBER, nation)
            xi.conflict.messageSpecial(conflict, zoneInfo.text.ENTRY_CANCELLATION, nation)
        else
            player:messageSpecial(zoneInfo.text.DISCHARGE_DENIED, nation)
        end
    elseif
        option >= heraldOption.CLAIM_REWARD_FIRST and
        option <= heraldOption.CLAIM_REWARD_LAST
    then
        claimReward(player, zoneInfo)
    elseif option == heraldOption.WARP_HOME then
        if not xi.conflict.payFare(player, xi.keyItem.BALLISTA_INSTAWARP) then
            return
        end

        player:timer(500, function(timedPlayer)
            timedPlayer:warp()
        end)
    elseif teleportZoneByOption[option] then
        -- The same gate as the update, since a client can send the finish without it.
        if
            player:getConflictEntry() or
            not player:hasKeyItem(xi.keyItem.BALLISTA_INSTAPORT)
        then
            return
        end

        xi.conflict.teleportToZone(player, teleportZoneByOption[option])
    end
end
