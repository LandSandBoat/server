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

#pragma once

#include "common/cbasetypes.h"

#include <array>
#include <vector>

struct SearchRequest;

enum class AuctionParam : uint8
{
    Level      = 2,
    Race       = 3,
    Job        = 4,
    Damage     = 5,
    Delay      = 6,
    Defense    = 7,
    Resistance = 8,
    Name       = 9,
};

// Race and Job carry a value and filter the list, the others sort it.
struct AuctionQueryParam
{
    AuctionParam type       = AuctionParam::Name;
    bool         hasValue   = false;
    bool         descending = false;
    uint16       value      = 0;
};

struct AuctionHouseItem
{
    uint16 ItemID;
    uint32 SingleAmount;
    uint32 StackAmount;
    uint16 Category;
};

struct AuctionHouseHistory
{
    uint32      Price;
    uint32      Data;
    std::string Name1;
    std::string Name2;
};

struct SearchEntity
{
    std::string name           = {};
    uint32      id             = 0;
    uint8       mjob           = 0;
    uint8       mlvl           = 0;
    uint8       sjob           = 0;
    uint8       slvl           = 0;
    uint8       masterLvl      = 0;
    uint8       nation         = 0;
    uint8       rank           = 0;
    uint8       race           = 0;
    uint16      zone           = 0;
    uint16      prevzone       = 0;
    uint32      flags1         = 0;
    uint32      flags2         = 0;
    uint32      linkshellid1   = 0;
    uint32      linkshellid2   = 0;
    uint8       linkshellrank1 = 0;
    uint8       linkshellrank2 = 0;
    bool        mentor         = false;
    uint8       seacom_type    = 0;
    uint8       languages      = 0;
    bool        gmHidden       = false;
    bool        disconnecting  = false;
    bool        muted          = false;
    uint8       unityLeader    = 0;

    // Conflict (Ballista). The allegiance is zero for anyone not in a match.
    uint8 allegiance    = 0;
    bool  combatEnabled = false;
};

/************************************************************************
 *                                                                       *
 *                                                                       *
 *                                                                       *
 ************************************************************************/

class CDataLoader
{
public:
    auto GetPlayersCount(const SearchRequest& sr) const -> uint32;
    auto GetAHItemHistory(uint16 ItemID, bool stack) const -> std::vector<AuctionHouseHistory>;
    auto GetPartyList(uint32 PartyID, uint32 AllianceID) const -> std::vector<SearchEntity>;
    auto GetLinkshellList(uint32 LinkshellID) const -> std::vector<SearchEntity>;
    auto GetPlayersList(SearchRequest sr, int* count) const -> std::vector<SearchEntity>;
    auto GetSearchComment(uint32 playerId) const -> std::string;
    auto GetAHItemsToCategory(uint8 ahCategoryID, const std::vector<AuctionQueryParam>& params) const -> std::vector<AuctionHouseItem>;
    auto GetAHItemFromItemID(uint16 ItemID) const -> AuctionHouseItem;
    void ExpireAHItems(uint16 expireAgeInDays) const;
};
