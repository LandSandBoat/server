/*
===========================================================================

  Copyright (c) 2026 LandSandBoat Dev Teams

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

#include "0x0e6_ballista.h"

#include "conflict_entry.h"
#include "conflict_instance.h"
#include "conflict_team.h"
#include "entities/base_entity.h"
#include "entities/char_entity.h"

#include "common/logging.h"

namespace GP_SERV_COMMAND_BALLISTA
{

SCOREBOARD::SCOREBOARD(const CCharEntity* PChar)
{
    auto& packet = this->data();

    // The client drops this packet unless Flags is 1.
    packet.Flags = 1;
    packet.Mode  = 2;
    packet.Size  = sizeof(PacketData);

    if (PChar == nullptr || PChar->conflictEntry == nullptr)
    {
        ShowErrorFmt("Sending a Ballista scoreboard to a player who is not in a match.");
        return;
    }

    const auto* entry    = PChar->conflictEntry;
    const auto* instance = entry->GetInstance();
    const auto* team0    = instance->GetTeam(0);
    const auto* team1    = instance->GetTeam(1);

    fill(ScoreboardState{
        .HeldPetras    = static_cast<int32>(entry->GetHeldPetras()),
        .Scores        = { team0->score, team1->score },
        .ViewerTeamIdx = entry->GetTeamIndex(),
        .RoundsWon     = { static_cast<uint8>(team0->roundsWon), static_cast<uint8>(team1->roundsWon) },
        .GamePhase     = instance->GetPhase(),
        .IsDecided     = instance->GetSettings().type == xi::ConflictType::BestOfThree && instance->GetState() >= xi::ConflictState::PostGame,
        .HasGateBreach = entry->HasGateBreach(),
        .Teams         = { team0->allegiance, team1->allegiance },
    });
}

SCOREBOARD::SCOREBOARD(const ScoreboardState& state)
{
    auto& packet = this->data();

    packet.Flags = 1;
    packet.Mode  = 2;
    packet.Size  = sizeof(PacketData);

    fill(state);
}

void SCOREBOARD::fill(const ScoreboardState& state)
{
    auto& packet = this->data();

    packet.PetraCount = state.HeldPetras;

    // Once a Best of Three is decided, retail shows the match points in place of the petras.
    if (state.IsDecided)
    {
        packet.Score[0] = state.RoundsWon[0];
        packet.Score[1] = state.RoundsWon[1];
    }
    else
    {
        packet.Score[0] = state.Scores[0];
        packet.Score[1] = state.Scores[1];
    }

    // Which team's flag hangs on the viewer's side of the board.
    packet.Scoreboard[0] = static_cast<int16_t>(state.ViewerTeamIdx != 0);

    // The client takes the opposing icon from these bits less the viewer's own nation.
    const auto nationBits = [&]() -> int16_t
    {
        auto bits = int16_t{ 0 };
        for (const auto team : state.Teams)
        {
            switch (team)
            {
                case xi::Allegiance::SanDoria:
                    bits |= 1;
                    break;
                case xi::Allegiance::Bastok:
                    bits |= 2;
                    break;
                case xi::Allegiance::Windurst:
                    bits |= 4;
                    break;
                default:
                    break;
            }
        }

        return bits;
    }();

    // A match between non-nations, as in Diorama, sends 8.
    packet.Scoreboard[1] = [&]() -> int16_t
    {
        if (nationBits == 0)
        {
            return 8;
        }

        return nationBits;
    }();

    packet.MatchPoints[0] = state.RoundsWon[0];
    packet.MatchPoints[1] = state.RoundsWon[1];

    // Retail sends the phase itself, and 0 once the match is decided. The client shows (MatchSet + 1) / 2.
    packet.MatchSet = [&]() -> uint8
    {
        if (state.IsDecided)
        {
            return 0;
        }

        return state.GamePhase;
    }();

    // A Brenner field. Ballista sends it unchanged throughout.
    packet.Flammes = 0x48;

    // TODO: Capture needed. Retail turned this to 8 with a first Gate Breach in a non-nation match, kept
    // it after the throw cleared it, and set 0 a second before the next. A nation match sends 0 throughout.
    packet.FlammeFlg = [&]() -> int32_t
    {
        if (state.HasGateBreach && nationBits == 0)
        {
            return 8;
        }

        return 0;
    }();
}

SCOUT::SCOUT(const CBaseEntity* PRook, const float distanceToRook)
{
    auto& packet = this->data();

    packet.Flags = 1;
    packet.Mode  = 3;
    packet.Size  = sizeof(PacketData);

    if (PRook == nullptr)
    {
        return;
    }

    packet.RookUniqueNo = PRook->id;
    packet.RookActIndex = PRook->targid;

    packet.RookPosition[0] = PRook->loc.p.x;
    packet.RookPosition[1] = PRook->loc.p.y;
    packet.RookPosition[2] = PRook->loc.p.z;
    packet.RookPosition[3] = distanceToRook;

    packet.RookDistance = distanceToRook;
}

} // namespace GP_SERV_COMMAND_BALLISTA
