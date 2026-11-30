/*
===========================================================================

  Copyright (c) 2010-2015 Darkstar Dev Teams

  This program is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program.  If not, see http://www.gnu.org/licenses/

===========================================================================
*/

#include "common/database.h"
#include "common/earth_time.h"
#include "common/logging.h"
#include "common/mmo.h"
#include "common/settings.h"
#include "data/enums/allegiance.h"
#include "data/enums/conflict_entry_type.h"
#include "data/enums/conflict_state.h"
#include "data/enums/job.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <compare>
#include <cstring>
#include <limits>
#include <tuple>

#include <fmt/ranges.h>

#include "data_loader.h"
#include "search.h"

namespace
{

constexpr uint32 acceptingRequestsFlag = 0x10000000;
constexpr uint32 unityMask             = 0x0FC00000;
constexpr uint32 monstrosityFlag       = 0x00100000;
constexpr uint32 monstrosityMask       = 0x00300000; // The search sends both bits, only monstrosityFlag marks a character in Monstrosity.
constexpr uint32 requiredFlags         = acceptingRequestsFlag | monstrosityFlag;

// equal for categories that have nothing to sort on
auto compareBy(const SearchType type, const SearchEntity& left, const SearchEntity& right) -> std::strong_ordering
{
    switch (type)
    {
        case SearchType::Name:
            return left.name <=> right.name;
        case SearchType::Area:
            return left.zone <=> right.zone;
        case SearchType::Nation:
            return left.nation <=> right.nation;
        case SearchType::Job:
            return left.mjob <=> right.mjob;
        case SearchType::Level:
            return left.mlvl <=> right.mlvl;
        case SearchType::Race:
            return left.race <=> right.race;
        case SearchType::Rank:
            return left.rank <=> right.rank;
        default:
            return std::strong_ordering::equal;
    }
}

} // namespace

/************************************************************************
 *                                                                       *
 *  Returns the auction house sale history for a given item.             *
 *                                                                       *
 ************************************************************************/

auto CDataLoader::GetAHItemHistory(uint16 ItemID, bool stack) const -> std::vector<AuctionHouseHistory>
{
    std::vector<AuctionHouseHistory> HistoryList;

    const auto rset = db::preparedStmt("SELECT sale, sell_date, seller_name, buyer_name "
                                       "FROM auction_house "
                                       "WHERE itemid = ? AND stack = ? AND buyer_name IS NOT NULL "
                                       "ORDER BY sell_date DESC "
                                       "LIMIT 10",
                                       ItemID,
                                       stack);

    if (rset && rset->rowsCount())
    {
        while (rset->next())
        {
            AuctionHouseHistory history{};

            history.Price = rset->get<uint32>("sale");
            history.Data  = rset->get<uint32>("sell_date");

            history.Name1 = rset->get<std::string>("seller_name");
            history.Name2 = rset->get<std::string>("buyer_name");

            HistoryList.emplace_back(std::move(history));
        }
        std::ranges::reverse(HistoryList);
    }
    return HistoryList;
}

/************************************************************************
 *                                                                       *
 *  The list of items sold in this category                              *
 *                                                                       *
 ************************************************************************/

auto CDataLoader::GetAHItemsToCategory(uint8 ahCategoryID, const std::vector<AuctionQueryParam>& params) const -> std::vector<AuctionHouseItem>
{
    ShowDebugFmt("Try find category: {}", ahCategoryID);

    struct SortableItem
    {
        AuctionHouseItem item;
        int64            level;
        int64            itemLevel;
        int64            superiorLevel;
        int64            damage;
        int64            delay;
        int64            defense;
        int64            resistance;
        std::string      sortName;
    };

    std::vector<SortableItem> rows;

    const auto rset = [&]
    {
        if (settings::get<bool>("search.OMIT_NO_HISTORY"))
        {
            return db::preparedStmt("SELECT item_basic.itemid, item_basic.stackSize, COUNT(*)-SUM(stack), SUM(stack), "
                                    "CAST(item_basic.sortname AS CHAR(255)) AS sortname, item_equipment.level, item_equipment.ilevel, item_equipment.su_level, item_equipment.jobs, item_weapon.dmg, item_weapon.delay, item_defense.value AS defense, item_resistance.resistance, item_race.value AS races "
                                    "FROM (SELECT item_basic.* FROM item_basic "
                                    "INNER JOIN auction_house_items ON item_basic.itemid = auction_house_items.itemid) AS item_basic "
                                    "LEFT JOIN auction_house ON item_basic.itemId = auction_house.itemid AND auction_house.buyer_name IS NULL "
                                    "LEFT JOIN item_equipment ON item_basic.itemid = item_equipment.itemid "
                                    "LEFT JOIN item_weapon ON item_basic.itemid = item_weapon.itemid "
                                    "LEFT JOIN item_mods AS item_defense ON item_basic.itemid = item_defense.itemId AND item_defense.modId = 1 "
                                    "LEFT JOIN item_mods AS item_race ON item_basic.itemid = item_race.itemId AND item_race.modId = 276 "
                                    "LEFT JOIN (SELECT itemId, MAX(value) AS resistance FROM item_mods WHERE modId BETWEEN 15 AND 22 GROUP BY itemId) AS item_resistance ON item_basic.itemid = item_resistance.itemId "
                                    "WHERE aH = ? "
                                    "GROUP BY item_basic.itemid "
                                    "ORDER BY item_basic.itemid",
                                    ahCategoryID);
        }

        return db::preparedStmt("SELECT item_basic.itemid, item_basic.stackSize, COUNT(*)-SUM(stack), SUM(stack), "
                                "CAST(item_basic.sortname AS CHAR(255)) AS sortname, item_equipment.level, item_equipment.ilevel, item_equipment.su_level, item_equipment.jobs, item_weapon.dmg, item_weapon.delay, item_defense.value AS defense, item_resistance.resistance, item_race.value AS races "
                                "FROM item_basic "
                                "LEFT JOIN auction_house ON item_basic.itemId = auction_house.itemid AND auction_house.buyer_name IS NULL "
                                "LEFT JOIN item_equipment ON item_basic.itemid = item_equipment.itemid "
                                "LEFT JOIN item_weapon ON item_basic.itemid = item_weapon.itemid "
                                "LEFT JOIN item_mods AS item_defense ON item_basic.itemid = item_defense.itemId AND item_defense.modId = 1 "
                                "LEFT JOIN item_mods AS item_race ON item_basic.itemid = item_race.itemId AND item_race.modId = 276 "
                                "LEFT JOIN (SELECT itemId, MAX(value) AS resistance FROM item_mods WHERE modId BETWEEN 15 AND 22 GROUP BY itemId) AS item_resistance ON item_basic.itemid = item_resistance.itemId "
                                "WHERE aH = ? "
                                "GROUP BY item_basic.itemid "
                                "ORDER BY item_basic.itemid",
                                ahCategoryID);
    }();

    uint32 requiredJobs  = 0;
    uint32 requiredRaces = 0;
    for (const auto& param : params)
    {
        if (!param.hasValue || param.value < 1 || param.value > 32)
        {
            continue;
        }

        if (param.type == AuctionParam::Job)
        {
            requiredJobs |= 1U << (param.value - 1);
        }
        else if (param.type == AuctionParam::Race)
        {
            requiredRaces |= 1U << (param.value - 1);
        }
    }

    FOR_DB_MULTIPLE_RESULTS(rset)
    {
        if (requiredJobs != 0 && (rset->getOrDefault<uint32>("jobs", 0) & requiredJobs) != requiredJobs)
        {
            continue;
        }

        // EQUIPMENT_ONLY_RACE, 0 means every race can wear it
        const auto races = rset->getOrDefault<uint32>("races", 0);
        if (requiredRaces != 0 && races != 0 && (races & requiredRaces) != requiredRaces)
        {
            continue;
        }

        AuctionHouseItem item{};

        item.ItemID = rset->get<uint16>("itemid");

        item.SingleAmount = rset->getOrDefault<uint32>("COUNT(*)-SUM(stack)", 0);
        item.StackAmount  = rset->getOrDefault<uint32>("SUM(stack)", 0);
        item.Category     = ahCategoryID;

        if (rset->get<uint32>("stackSize") == 1)
        {
            item.StackAmount = -1;
        }

        // INT64_MIN stands in for NULL, which MariaDB treats as the lowest value; delay is signed, so -1 is a real value.
        rows.push_back(SortableItem{
            .item          = item,
            .level         = rset->getOrDefault<int64>("level", std::numeric_limits<int64>::min()),
            .itemLevel     = rset->getOrDefault<int64>("ilevel", std::numeric_limits<int64>::min()),
            .superiorLevel = rset->getOrDefault<int64>("su_level", std::numeric_limits<int64>::min()),
            .damage        = rset->getOrDefault<int64>("dmg", std::numeric_limits<int64>::min()),
            .delay         = rset->getOrDefault<int64>("delay", std::numeric_limits<int64>::min()),
            .defense       = rset->getOrDefault<int64>("defense", std::numeric_limits<int64>::min()),
            .resistance    = rset->getOrDefault<int64>("resistance", std::numeric_limits<int64>::min()),
            .sortName      = rset->get<std::string>("sortname"),
        });
    }

    const auto compareKey = [](const SortableItem& lhs, const SortableItem& rhs, const AuctionParam key) -> std::weak_ordering
    {
        switch (key)
        {
            case AuctionParam::Level:
                // Retail breaks level ties by item level, then superior level.
                return std::tie(lhs.level, lhs.itemLevel, lhs.superiorLevel) <=> std::tie(rhs.level, rhs.itemLevel, rhs.superiorLevel);
            case AuctionParam::Damage:
                return lhs.damage <=> rhs.damage;
            case AuctionParam::Delay:
                return lhs.delay <=> rhs.delay;
            case AuctionParam::Defense:
                return lhs.defense <=> rhs.defense;
            case AuctionParam::Resistance:
                // Highest single elemental resistance
                return lhs.resistance <=> rhs.resistance;
            case AuctionParam::Name:
                // utf8mb4_general_ci weighs a letter as its capital, so 'a' sorts before '_'.
                return std::lexicographical_compare_three_way(
                    lhs.sortName.begin(),
                    lhs.sortName.end(),
                    rhs.sortName.begin(),
                    rhs.sortName.end(),
                    [](const char a, const char b)
                    {
                        return std::toupper(static_cast<unsigned char>(a)) <=> std::toupper(static_cast<unsigned char>(b));
                    });
            default:
                return std::weak_ordering::equivalent;
        }
    };

    // Stable, so the itemid order from the query breaks the remaining ties.
    std::ranges::stable_sort(
        rows,
        [&](const SortableItem& lhs, const SortableItem& rhs)
        {
            for (const auto& param : params)
            {
                const auto order = compareKey(lhs, rhs, param.type);
                if (order == 0)
                {
                    continue;
                }

                if (param.descending)
                {
                    return order > 0;
                }

                return order < 0;
            }

            return false;
        });

    std::vector<AuctionHouseItem> ItemList;
    ItemList.reserve(rows.size());
    for (const auto& row : rows)
    {
        ItemList.push_back(row.item);
    }

    return ItemList;
}

// Return single item including category and how many are listed
auto CDataLoader::GetAHItemFromItemID(uint16 ItemID) const -> AuctionHouseItem
{
    AuctionHouseItem CAHItem = {};
    CAHItem.ItemID           = ItemID;
    CAHItem.Category         = 0;
    CAHItem.SingleAmount     = 0;
    CAHItem.StackAmount      = 0;

    const auto rset = db::preparedStmt("SELECT aH, COUNT(*)-SUM(stack), SUM(stack) "
                                       "FROM item_basic "
                                       "LEFT JOIN auction_house ON item_basic.itemId = auction_house.itemid AND auction_house.buyer_name IS NULL "
                                       "LEFT JOIN item_equipment ON item_basic.itemid = item_equipment.itemid "
                                       "LEFT JOIN item_weapon ON item_basic.itemid = item_weapon.itemid "
                                       "WHERE item_basic.itemid = ?",
                                       ItemID);
    FOR_DB_SINGLE_RESULT(rset)
    {
        CAHItem.Category     = rset->get<uint16>("aH");
        CAHItem.SingleAmount = rset->getOrDefault<uint32>("COUNT(*)-SUM(stack)", 0);
        CAHItem.StackAmount  = rset->getOrDefault<uint32>("SUM(stack)", 0);
    }
    return CAHItem;
}

/************************************************************************
 *                                                                       *
 *  Returns the number of active players in the world.                   *
 *                                                                       *
 ************************************************************************/

auto CDataLoader::GetPlayersCount(const SearchRequest& sr) const -> uint32
{
    uint8 jobid = sr.jobid;
    if (jobid > 0 && jobid < 21)
    {
        auto rset = db::preparedStmt("SELECT COUNT(*) FROM accounts_sessions LEFT JOIN char_stats USING (charid) WHERE mjob = ?", jobid);
        FOR_DB_SINGLE_RESULT(rset)
        {
            return rset->get<uint32>("COUNT(*)");
        }
    }
    else
    {
        auto rset = db::preparedStmt("SELECT COUNT(*) FROM accounts_sessions");
        FOR_DB_SINGLE_RESULT(rset)
        {
            return rset->get<uint32>("COUNT(*)");
        }
    }
    return 0;
}

namespace
{

// The search queries spell these match states and entry types out as numbers.
static_assert(std::to_underlying(xi::ConflictState::SignUp) == 2);
static_assert(std::to_underlying(xi::ConflictState::Preparing) == 3);
static_assert(std::to_underlying(xi::ConflictState::Active) == 4);
static_assert(std::to_underlying(xi::ConflictEntryType::Locked) == 1);
static_assert(std::to_underlying(xi::ConflictEntryType::Temporary) == 2);

constexpr auto conflictMask        = uint32{ 0x000F0000 };
constexpr auto conflictTeamShift   = 17;
constexpr auto conflictFormingFlag = uint32{ 1 } << 16;

// A Ballista participant is shown under their match allegiance, so the search needs their match.
constexpr auto kConflictJoin = std::string_view{
    "LEFT JOIN ("
    "    SELECT ce.charid AS conflict_charid, ci.zoneid, MIN(ce.allegiance) AS allegiance, "
    "           MIN(ci.combat_enabled) AS combat_enabled "
    "    FROM conflict_entries ce "
    "    JOIN conflict_instances ci USING(instanceid) "
    "    WHERE ci.scheduled = 1 AND ci.state IN (2, 3, 4) AND ce.type IN (1, 2) "
    "    GROUP BY ce.charid, ci.zoneid "
    ") AS conflict ON chars.charid = conflict.conflict_charid AND chars.pos_zone = conflict.zoneid "
};

constexpr auto kEveryoneParts = std::array<std::string_view, 3>{
    "SELECT charid, partyid, charname, pos_zone, pos_prevzone, nation, rank_sandoria, rank_bastok, unity_leader, "
    "rank_windurst, race, mjob, sjob, mlvl, slvl, languages, settings, seacom_type, disconnecting, gmHiddenEnabled, muted, "
    "linkshellid1, linkshellid2, conflict.allegiance, conflict.combat_enabled "
    "FROM accounts_sessions "
    "LEFT JOIN accounts_parties USING (charid) "
    "LEFT JOIN chars USING (charid) "
    "LEFT JOIN char_look USING (charid) "
    "LEFT JOIN char_stats USING (charid) "
    "LEFT JOIN char_profile USING(charid) "
    "LEFT JOIN char_flags USING(charid) ",
    kConflictJoin,
    "WHERE charname IS NOT NULL "
    "AND (? = 0 OR mjob = ?) "
    "AND (? = 0 OR (seacom_type & 0xF0) = ?) "
    "ORDER BY charname ASC",
};

constexpr auto kByIdsParts = std::array<std::string_view, 3>{
    "SELECT charid, partyid, charname, pos_zone, pos_prevzone, nation, rank_sandoria, rank_bastok, unity_leader, "
    "rank_windurst, race, mjob, sjob, mlvl, slvl, languages, settings, seacom_type, disconnecting, gmHiddenEnabled, muted, "
    "linkshellid1, linkshellid2, conflict.allegiance, conflict.combat_enabled "
    "FROM JSON_TABLE(?, '$[*]' COLUMNS (charid INT UNSIGNED PATH '$')) AS ids "
    "JOIN accounts_sessions USING (charid) "
    "LEFT JOIN accounts_parties USING (charid) "
    "LEFT JOIN chars USING (charid) "
    "LEFT JOIN char_look USING (charid) "
    "LEFT JOIN char_stats USING (charid) "
    "LEFT JOIN char_profile USING(charid) "
    "LEFT JOIN char_flags USING(charid) ",
    kConflictJoin,
    "WHERE charname IS NOT NULL "
    "AND (? = 0 OR mjob = ?) "
    "AND (? = 0 OR (seacom_type & 0xF0) = ?) "
    "ORDER BY charname ASC",
};

constexpr auto kPartyParts = std::array<std::string_view, 3>{
    "SELECT charid, partyid, charname, pos_zone, nation, rank_sandoria, rank_bastok, rank_windurst, race, settings, mjob, sjob, mlvl, slvl, languages, seacom_type, disconnecting, "
    "conflict.allegiance, conflict.combat_enabled "
    "FROM accounts_sessions "
    "LEFT JOIN accounts_parties USING(charid) "
    "LEFT JOIN chars USING(charid) "
    "LEFT JOIN char_look USING(charid) "
    "LEFT JOIN char_stats USING(charid) "
    "LEFT JOIN char_profile USING(charid) "
    "LEFT JOIN char_flags USING(charid) ",
    kConflictJoin,
    "WHERE IF (allianceid <> 0, allianceid IN (SELECT allianceid FROM accounts_parties WHERE charid = ?) , partyid = ?) "
    "ORDER BY charname ASC "
    "LIMIT 64",
};

constexpr auto kEveryoneText = db::joinText<db::textSize(kEveryoneParts)>(kEveryoneParts);
constexpr auto kByIdsText    = db::joinText<db::textSize(kByIdsParts)>(kByIdsParts);
constexpr auto kPartyText    = db::joinText<db::textSize(kPartyParts)>(kPartyParts);

// Applied after filtering, since these bits sit inside the range a search can filter on.
// Capture needed: which of the 0x000F0000 bits means what
void applyConflictOverlay(SearchEntity& player)
{
    // Zero is the absent row from the outer join, not a nation. Capture needed: how the Diorama's
    // Wyverns and Griffons show, so they show as no side for now.
    if (player.allegiance < std::to_underlying(xi::Allegiance::SanDoria) || player.allegiance > std::to_underlying(xi::Allegiance::Windurst))
    {
        return;
    }

    // Every side is non-zero, so a fighting San d'Oria player still shows once the forming bit clears.
    player.flags2 |= static_cast<uint32>(player.allegiance - std::to_underlying(xi::Allegiance::SanDoria) + 1) << conflictTeamShift;

    // Still preparing rather than fighting.
    if (!player.combatEnabled)
    {
        player.flags2 |= conflictFormingFlag;
    }
}

} // namespace

/************************************************************************
 *                                                                       *
 *  Returns the list of characters found in the world that match the     *
 *  search request.                                                      *
 *          Job ID is 0 for none specified.                              *
 ************************************************************************/

auto CDataLoader::GetPlayersList(SearchRequest sr, int* count) const -> std::vector<SearchEntity>
{
    std::vector<SearchEntity> PlayersList;

    if (sr.friendsOnly && sr.characterIds.empty())
    {
        return PlayersList;
    }

    if (sr.requestListOnly && sr.characterNames.empty())
    {
        return PlayersList;
    }

    // Split the query so searches done by character id can start from the ids.
    auto& ids = sr.characterIds;
    std::ranges::sort(ids);
    ids.erase(std::unique(ids.begin(), ids.end()), ids.end());

    constexpr auto everyone = db::Query(kEveryoneText.text);
    constexpr auto byIds    = db::Query(kByIdsText.text);

    // The second statement's ids are still bound as a JSON array for JSON_TABLE.
    const auto rset = ids.empty()
                          ? db::preparedStmt(everyone, sr.jobid, sr.jobid, sr.commentType, sr.commentType)
                          : db::preparedStmt(byIds, fmt::format("[{}]", fmt::join(ids, ",")), sr.jobid, sr.jobid, sr.commentType, sr.commentType);
    if (rset && rset->rowsCount())
    {
        while (rset->next())
        {
            SearchEntity player{};

            player.name = rset->get<std::string>("charname");

            if (sr.requestListOnly && !std::ranges::contains(sr.characterNames, player.name))
            {
                continue;
            }

            player.id       = rset->get<uint32>("charid");
            player.zone     = rset->get<uint16>("pos_zone");
            player.prevzone = rset->get<uint16>("pos_prevzone");
            player.nation   = rset->get<uint8>("nation");
            player.mjob     = rset->get<uint8>("mjob");
            player.sjob     = rset->get<uint8>("sjob");
            player.mlvl     = rset->get<uint8>("mlvl");
            player.slvl     = rset->get<uint8>("slvl");
            player.race     = rset->get<uint8>("race");

            // TODO: Use a nation enum?
            switch (player.nation)
            {
                case 0:
                    player.rank = rset->get<uint8>("rank_sandoria");
                    break;
                case 1:
                    player.rank = rset->get<uint8>("rank_bastok");
                    break;
                case 2:
                    player.rank = rset->get<uint8>("rank_windurst");
                    break;
                default:
                    ShowWarningFmt("Inconsistent player nation allegiance : {}", player.nation);
                    player.rank = static_cast<uint8>(0U);
                    break;
            }

            uint32    settingsInt    = rset->get<uint32>("settings");
            SAVE_CONF playerSettings = {};
            std::memcpy(&playerSettings, &settingsInt, sizeof(uint32));

            player.zone          = (player.zone == 0 ? player.prevzone : player.zone);
            player.languages     = rset->get<uint8>("languages");
            player.mentor        = playerSettings.MentorFlg;
            player.linkshellid1  = rset->get<uint32>("linkshellid1");
            player.linkshellid2  = rset->get<uint32>("linkshellid2");
            player.seacom_type   = rset->get<uint8>("seacom_type");
            player.disconnecting = rset->get<bool>("disconnecting");
            player.gmHidden      = rset->get<bool>("gmHiddenEnabled");
            player.muted         = rset->get<bool>("muted");
            player.unityLeader   = rset->get<uint8>("unity_leader");
            const auto partyid   = rset->getOrDefault<uint32>("partyid", 0);

            if (player.mentor)
            {
                player.flags1 |= 0x0001;
            }

            if (partyid == player.id)
            {
                player.flags1 |= 0x0008;
            }

            if (player.seacom_type)
            {
                player.flags1 |= 0x0010;
            }

            if (playerSettings.AutoPartyFlg)
            {
                player.flags1 |= 0x0020;
            }

            if (playerSettings.AwayFlg)
            {
                player.flags1 |= 0x0100;
            }

            if (player.disconnecting)
            {
                player.flags1 |= 0x0800;
            }

            if (partyid != 0)
            {
                player.flags1 |= 0x2000;
            }

            if (playerSettings.AnonymityFlg)
            {
                player.flags1 |= 0x4000;
            }

            if (playerSettings.InviteFlg)
            {
                player.flags1 |= 0x8000;
            }

            if (player.muted)
            {
                player.flags1 |= 0x20000000;
            }

            if (playerSettings.RecruitFlg)
            {
                player.flags1 |= acceptingRequestsFlag;
            }

            player.flags2 = player.flags1;
            player.flags2 |= (static_cast<uint32>(player.unityLeader) << 22) & unityMask;

            player.allegiance    = rset->getOrDefault<uint8>("allegiance", 0);
            player.combatEnabled = rset->getOrDefault<bool>("combat_enabled", false);

            // A character in Monstrosity is listed as MON/MON at its monster level.
            if (player.mjob == static_cast<uint8>(xi::Job::MON))
            {
                player.sjob = player.mjob;
                player.slvl = player.mlvl;
                player.flags2 |= monstrosityFlag;
            }

            // filter by area
            if (sr.zoneid[0] != 0 && !std::ranges::contains(sr.zoneid, player.zone))
            {
                continue;
            }

            // filter by linkshell ID
            if (sr.lsId.has_value())
            {
                auto searchedLsId = sr.lsId.value();
                if (searchedLsId == 0)
                {
                    // lsId of 0 is automatic fail, it means the requester did not have a linkshell equipped
                    continue;
                }

                if (player.linkshellid1 != searchedLsId && player.linkshellid2 != searchedLsId)
                {
                    // Current player does not match the given LS ID
                    continue;
                }
            }

            // filter anon players if job/nation/race/rank/level search
            if ((player.flags1 & 0x4000) &&
                (sr.jobid > 0 || sr.nation != 255 || sr.race != 255 || sr.minRank > 0 || sr.maxRank > 0 || sr.minlvl > 0 || sr.maxlvl > 0 || sr.minMasterLvl > 0))
            {
                continue;
            }

            // filter by job
            if (sr.jobid > 0 && sr.jobid != player.mjob)
            {
                continue;
            }

            // filter by nation
            if (sr.nation != 255 && sr.nation != player.nation)
            {
                continue;
            }

            // filter by race
            if (sr.race != 255)
            {
                const bool raceMismatch = (sr.race == 0 && player.race != 1 && player.race != 2) || // hume (male/female)
                                          (sr.race == 1 && player.race != 3 && player.race != 4) || // elvaan (male/female)
                                          (sr.race == 2 && player.race != 5 && player.race != 6) || // tarutaru (male/female)
                                          (sr.race == 3 && player.race != 7) ||                     // mithra (female only)
                                          (sr.race == 4 && player.race != 8);                       // galka (male only)
                if (raceMismatch)
                {
                    continue;
                }
            }

            // filter by rank
            if (sr.minRank > 0 && sr.maxRank >= sr.minRank)
            {
                if (player.rank < sr.minRank || player.rank > sr.maxRank)
                {
                    continue;
                }
            }

            // filter by flag (away, seek party etc.)
            if (sr.flags != 0)
            {
                // Unity ID is a 6 bit field, the remaining bits are independent flags
                const uint32 searchUnityId = (sr.flags & unityMask) >> 22;
                if (searchUnityId != 0 && player.unityLeader != searchUnityId)
                {
                    continue;
                }

                const uint32 required = sr.flags & requiredFlags;
                if ((player.flags2 & required) != required)
                {
                    continue;
                }

                // /sea ballista sends every Ballista bit and wants anyone in a scheduled match, whichever side.
                if ((sr.flags & conflictMask) != 0 && (player.allegiance < std::to_underlying(xi::Allegiance::SanDoria) || player.allegiance > std::to_underlying(xi::Allegiance::Windurst)))
                {
                    continue;
                }

                // Keywords such as INV carry several bits and match on any of them
                const uint32 otherFlags = sr.flags & ~(unityMask | requiredFlags | monstrosityMask | conflictMask);
                if (otherFlags != 0 && !(player.flags2 & otherFlags))
                {
                    continue;
                }
            }

            // filter by level
            if (sr.minlvl > 0 && sr.maxlvl >= sr.minlvl)
            {
                if (player.mlvl < sr.minlvl || player.mlvl > sr.maxlvl)
                {
                    continue;
                }
            }

            // master levels are not stored yet, so masterLvl is always 0 and any range excludes everyone
            if (sr.minMasterLvl > 0 && sr.maxMasterLvl >= sr.minMasterLvl)
            {
                if (player.masterLvl < sr.minMasterLvl || player.masterLvl > sr.maxMasterLvl)
                {
                    continue;
                }
            }

            // filter by name
            if (sr.nameLen > 0)
            {
                std::string dbname;
                dbname.insert(0, player.name);

                // can't be this name, too long
                if (sr.nameLen > dbname.length())
                {
                    continue;
                }
                bool validName = true;
                for (int i = 0; i < sr.nameLen; i++)
                {
                    // convert to lowercase for both
                    if (tolower(sr.name[i]) != tolower(player.name[i]))
                    {
                        validName = false;
                        break;
                    }
                }
                if (!validName)
                {
                    continue;
                }
            }

            if (player.gmHidden)
            {
                continue;
            }

            // Past every filter, so the team colour cannot widen what a search matches.
            applyConflictOverlay(player);

            PlayersList.emplace_back(std::move(player));
        }

        // the client lists its sort categories first, rows already arrive by name
        std::ranges::stable_sort(PlayersList,
                                 [&sr](const SearchEntity& left, const SearchEntity& right) -> bool
                                 {
                                     for (const auto& [type, descending] : sr.sortOrder)
                                     {
                                         const auto order = compareBy(type, left, right);
                                         if (order == 0)
                                         {
                                             continue;
                                         }

                                         if (descending)
                                         {
                                             return order > 0;
                                         }

                                         return order < 0;
                                     }

                                     return false;
                                 });

        const auto totalResults = PlayersList.size(); // gives ALL matching criteria (total)
        if (totalResults > 0)
        {
            *count = static_cast<int>(totalResults);
        }

        constexpr std::size_t maxVisibleResults = 40;
        if (PlayersList.size() > maxVisibleResults)
        {
            PlayersList.resize(maxVisibleResults);
        }

        ShowInfoFmt("Found {} results, displaying {}", totalResults, PlayersList.size());
    }

    return PlayersList;
}

/************************************************************************
 *                                                                       *
 *  Returns the list of characters in a given party/alliance group.      *
 *                                                                       *
 ************************************************************************/

auto CDataLoader::GetPartyList(uint32 PartyID, uint32 AllianceID) const -> std::vector<SearchEntity>
{
    std::vector<SearchEntity> PartyList;

    constexpr auto query = db::Query(kPartyText.text);

    auto rset = db::preparedStmt(query,
                                 (!AllianceID ? PartyID : AllianceID),
                                 (!PartyID ? AllianceID : PartyID));
    FOR_DB_MULTIPLE_RESULTS(rset)
    {
        SearchEntity player{};

        player.name   = rset->get<std::string>("charname");
        player.id     = rset->get<uint32>("charid");
        player.zone   = rset->get<uint16>("pos_zone");
        player.nation = rset->get<uint8>("nation");
        player.mjob   = rset->get<uint8>("mjob");
        player.sjob   = rset->get<uint8>("sjob");
        player.mlvl   = rset->get<uint8>("mlvl");
        player.slvl   = rset->get<uint8>("slvl");
        player.race   = rset->get<uint8>("race");

        // TODO: Use a nation enum?
        switch (player.nation)
        {
            case 0:
                player.rank = rset->get<uint8>("rank_sandoria");
                break;
            case 1:
                player.rank = rset->get<uint8>("rank_bastok");
                break;
            case 2:
                player.rank = rset->get<uint8>("rank_windurst");
                break;
            default:
                ShowWarningFmt("Inconsistent player nation allegiance : {}", player.nation);
                player.rank = static_cast<uint8>(0U);
                break;
        }

        uint32    settingsInt    = rset->get<uint32>("settings");
        SAVE_CONF playerSettings = {};
        std::memcpy(&playerSettings, &settingsInt, sizeof(uint32));

        player.languages     = rset->get<uint8>("languages");
        player.mentor        = playerSettings.MentorFlg;
        player.seacom_type   = rset->get<uint8>("seacom_type");
        player.disconnecting = rset->get<bool>("disconnecting");

        if (player.mentor)
        {
            player.flags1 |= 0x0001;
        }
        if (PartyID == player.id)
        {
            player.flags1 |= 0x0008;
        }
        if (player.seacom_type)
        {
            player.flags1 |= 0x0010;
        }
        if (playerSettings.AwayFlg)
        {
            player.flags1 |= 0x0100;
        }
        if (player.disconnecting)
        {
            player.flags1 |= 0x0800;
        }
        if (PartyID != 0)
        {
            player.flags1 |= 0x2000;
        }
        if (playerSettings.AnonymityFlg)
        {
            player.flags1 |= 0x4000;
        }
        if (playerSettings.InviteFlg)
        {
            player.flags1 |= 0x8000;
        }

        player.allegiance    = rset->getOrDefault<uint8>("allegiance", 0);
        player.combatEnabled = rset->getOrDefault<bool>("combat_enabled", false);

        player.flags2 = player.flags1;
        applyConflictOverlay(player);

        PartyList.emplace_back(std::move(player));
    }
    return PartyList;
}

/************************************************************************
 *                                                                       *
 *  Returns the list of characters in a given linkshell.                 *
 *                                                                       *
 ************************************************************************/

auto CDataLoader::GetLinkshellList(uint32 LinkshellID) const -> std::vector<SearchEntity>
{
    std::vector<SearchEntity> LinkshellList;

    auto rset = db::preparedStmt("SELECT charid, partyid, charname, pos_zone, nation, rank_sandoria, rank_bastok, rank_windurst, race, settings, mjob, sjob, "
                                 "mlvl, slvl, linkshellid1, linkshellid2, "
                                 "linkshellrank1, linkshellrank2, disconnecting "
                                 "FROM accounts_sessions "
                                 "LEFT JOIN accounts_parties USING (charid) "
                                 "LEFT JOIN chars USING (charid) "
                                 "LEFT JOIN char_look USING (charid) "
                                 "LEFT JOIN char_stats USING (charid) "
                                 "LEFT JOIN char_profile USING(charid) "
                                 "LEFT JOIN char_flags USING(charid) "
                                 "WHERE linkshellid1 = ? OR linkshellid2 = ? "
                                 "ORDER BY charname ASC "
                                 "LIMIT 64",
                                 LinkshellID,
                                 LinkshellID);
    FOR_DB_MULTIPLE_RESULTS(rset)
    {
        SearchEntity player{};

        player.name   = rset->get<std::string>("charname");
        player.id     = rset->get<uint32>("charid");
        player.zone   = rset->get<uint16>("pos_zone");
        player.nation = rset->get<uint8>("nation");
        player.mjob   = rset->get<uint8>("mjob");
        player.sjob   = rset->get<uint8>("sjob");
        player.mlvl   = rset->get<uint8>("mlvl");
        player.slvl   = rset->get<uint8>("slvl");
        player.race   = rset->get<uint8>("race");

        // TODO: Use a nation enum?
        switch (player.nation)
        {
            case 0:
                player.rank = rset->get<uint8>("rank_sandoria");
                break;
            case 1:
                player.rank = rset->get<uint8>("rank_bastok");
                break;
            case 2:
                player.rank = rset->get<uint8>("rank_windurst");
                break;
            default:
                ShowWarningFmt("Inconsistent player nation allegiance : {}", player.nation);
                player.rank = static_cast<uint8>(0U);
                break;
        }

        player.linkshellid1   = rset->get<uint32>("linkshellid1");
        player.linkshellid2   = rset->get<uint32>("linkshellid2");
        player.linkshellrank1 = rset->get<uint8>("linkshellrank1");
        player.linkshellrank2 = rset->get<uint8>("linkshellrank2");
        player.disconnecting  = rset->get<bool>("disconnecting");

        const auto partyid = rset->getOrDefault<uint32>("partyid", 0);

        uint32    settingsInt    = rset->get<uint32>("settings");
        SAVE_CONF playerSettings = {};
        std::memcpy(&playerSettings, &settingsInt, sizeof(uint32));

        if (partyid == player.id)
        {
            player.flags1 |= 0x0008;
        }
        if (playerSettings.AwayFlg)
        {
            player.flags1 |= 0x0100;
        }

        if (player.disconnecting)
        {
            player.flags1 |= 0x0800;
        }

        if (partyid != 0)
        {
            player.flags1 |= 0x2000;
        }
        if (playerSettings.AnonymityFlg)
        {
            player.flags1 |= 0x4000;
        }
        if (playerSettings.InviteFlg)
        {
            player.flags1 |= 0x8000;
        }

        player.flags2 = player.flags1;

        LinkshellList.emplace_back(std::move(player));
    }

    return LinkshellList;
}

auto CDataLoader::GetSearchComment(uint32 playerId) const -> std::string
{
    auto rset = db::preparedStmt("SELECT seacom_message FROM accounts_sessions WHERE charid = ?", playerId);
    FOR_DB_SINGLE_RESULT(rset)
    {
        return rset->get<std::string>("seacom_message");
    }
    return std::string();
}

namespace
{

struct ListingToExpire
{
    uint32      saleID     = 0;
    uint32      itemID     = 0;
    uint8       itemStack  = 0;
    uint8       ahStack    = 0;
    uint32      sellerID   = 0;
    std::string sellerName = "?";
};

} // namespace

void CDataLoader::ExpireAHItems(uint16 expireAgeInDays) const
{
    ShowInfoFmt("Expiring auction house listings over {} days old", expireAgeInDays);

    const auto cutoff = earth_time::timestamp() - static_cast<uint32>(expireAgeInDays) * 86400u;
    const auto rset0  = db::preparedStmt("SELECT T0.id,T0.itemid,T1.stacksize, T0.stack, T0.seller FROM auction_house T0 INNER JOIN item_basic T1 ON "
                                         "T0.itemid = T1.itemid WHERE T0.buyer_name IS NULL AND T0.date <= ?",
                                         cutoff);

    if (!rset0)
    {
        ShowErrorFmt("Failed to query expired auction house listings");
        return;
    }

    const auto expiredAuctions = rset0->rowsCount();

    if (expiredAuctions > 0)
    {
        std::vector<ListingToExpire> listingsToExpire;
        while (rset0->next())
        {
            // Collect the items we're going to expire
            const uint32 saleID    = rset0->get<uint32>("id");
            const uint32 itemID    = rset0->get<uint32>("itemid");
            const uint8  itemStack = rset0->get<uint8>("stacksize");
            const uint8  ahStack   = rset0->get<uint8>("stack");
            const uint32 sellerID  = rset0->get<uint32>("seller");
            // NOTE: seller name left out for now, we'll populate this later

            listingsToExpire.emplace_back(ListingToExpire{ saleID, itemID, itemStack, ahStack, sellerID, "?" });
        }

        for (auto listing : listingsToExpire)
        {
            // Populate name now
            const auto rset1 = db::preparedStmt("SELECT charname FROM chars WHERE charid = ?", listing.sellerID);
            FOR_DB_SINGLE_RESULT(rset1)
            {
                listing.sellerName = rset1->get<std::string>("charname");
            }

            // the listing must leave the auction house before its item is returned
            db::transaction(
                [&]()
                {
                    const auto rset2 = db::preparedStmt("DELETE FROM auction_house WHERE id = ? AND buyer_name IS NULL", listing.saleID);
                    if (!rset2 || !rset2->rowsAffected())
                    {
                        return;
                    }

                    const auto rset3 = db::preparedStmt("INSERT INTO delivery_box (charid, charname, box, itemid, itemsubid, quantity, senderid, sender) VALUES "
                                                        "(?, ?, 1, ?, 0, ?, 0, 'AH-Jeuno')",
                                                        listing.sellerID,
                                                        listing.sellerName,
                                                        listing.itemID,
                                                        listing.ahStack == 1 ? listing.itemStack : 1);
                    if (!rset3 || !rset3->rowsAffected())
                    {
                        throw std::runtime_error(fmt::format("AH: could not return expired listing {} to seller {}", listing.saleID, listing.sellerID));
                    }
                });
        }
    }
    ShowInfoFmt("Sent {} expired auction house listings back to sellers", expiredAuctions);
}
