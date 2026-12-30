/*
===========================================================================

  Copyright (c) 2025 LandSandBoat Dev Teams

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

#include "base.h"

#include "common/types/flag.h"
#include "data/enums/allegiance.h"

#include <array>

class CBaseEntity;
class CCharEntity;

// https://github.com/atom0s/XiPackets/tree/main/world/server/0x00E6
// This packet is sent by the server to inform the client of information related to PvP content. (ie. Ballista)
namespace GP_SERV_COMMAND_BALLISTA
{

// The match as one player sees it.
struct ScoreboardState
{
    int32                HeldPetras{};
    std::array<int32, 2> Scores{};
    uint8                ViewerTeamIdx{};
    std::array<uint8, 2> RoundsWon{};
    uint8                GamePhase{};
    bool                 IsDecided{}; // A Best of Three that has ended.
    bool                 HasGateBreach{};

    std::array<xi::Allegiance, 2> Teams{};
};

// Mode=2 General Scoreboard / Information Update
class SCOREBOARD final : public GP_SERV_PACKET<PacketS2C::GP_SERV_COMMAND_BALLISTA, SCOREBOARD>
{
public:
    struct PacketData
    {
        uint16_t Flags : 6;      // PS2: Flags
        uint16_t Mode : 10;      // PS2: Mode
        uint16_t Size;           // PS2: (New; did not exist.)
        int32_t  PetraCount;     // PS2: (New; did not exist.)
        int32_t  Score[3];       // PS2: (New; did not exist.)
        int16_t  Scoreboard[2];  // PS2: (New; did not exist.)
        uint8_t  MatchPoints[3]; // PS2: (New; did not exist.)
        uint8_t  MatchSet;       // PS2: (New; did not exist.)
        uint32_t Flammes;        // PS2: (New; did not exist.)
        int32_t  FlammeFlg;      // PS2: (New; did not exist.)
    };

    // The board shows while 0x037 BallistaFlg holds a side, so leaving a match hides it.
    explicit SCOREBOARD(const CCharEntity* PChar);
    explicit SCOREBOARD(const ScoreboardState& state);

private:
    void fill(const ScoreboardState& state);
};

// Mode=3 Scout Response
class SCOUT final : public GP_SERV_PACKET<PacketS2C::GP_SERV_COMMAND_BALLISTA, SCOUT>
{
public:
    struct PacketData
    {
        uint16_t Flags : 6;       // PS2: Flags
        uint16_t Mode : 10;       // PS2: Mode
        uint16_t Size;            // PS2: (New; did not exist.)
        uint32_t RookUniqueNo;    // PS2: (New; did not exist.)
        uint32_t RookActIndex;    // PS2: (New; did not exist.)
        float    RookPosition[4]; // PS2: (New; did not exist.)
        float    RookDistance;    // PS2: (New; did not exist.)
    };

    // Answers a scout with where the nearest rook stands and how far off it is.
    SCOUT(const CBaseEntity* PRook, float distanceToRook);
};

} // namespace GP_SERV_COMMAND_BALLISTA
