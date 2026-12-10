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

#pragma once

#include "common/cbasetypes.h"
#include "common/types/maybe.h"

#include <string>

class CZone;

// One leg's passenger window in the zone it crosses, telling the handler when to put its riders ashore.
struct Voyage
{
    CZone*      zone{};          // zone where the crossing is occuring
    std::string name;            // run name, passed to onTransportEvent
    uint32      offset{};        // seconds the cycle is shifted by, so legs sharing a ship take their turn
    uint32      every{};         // cycle length in seconds
    uint32      disembarkFrom{}; // seconds into the cycle when riders are put ashore
    uint32      boardingEnds{};  // seconds into the cycle when the ship stops taking passengers
    bool        reverse{};       // client plays the zone's scenery path backwards

    // Seconds into the current cycle.
    auto intoCycle(const uint32 now) const -> uint32
    {
        const auto elapsed = static_cast<int64>(now) - offset;
        const auto phase   = elapsed % every;
        return static_cast<uint32>(phase < 0 ? phase + every : phase);
    }

    // When the leg in progress stopped taking passengers.
    auto departedAt(const uint32 now) const -> uint32
    {
        return now - (intoCycle(now) + every - boardingEnds) % every;
    }

    // Seconds from departure until riders are put ashore.
    auto duration() const -> uint32
    {
        return (disembarkFrom + every - boardingEnds) % every;
    }

    auto carrying(const uint32 now) const -> bool
    {
        const auto into = intoCycle(now);

        // Airship passenger windows wrap past the end of their cycle.
        if (boardingEnds <= disembarkFrom)
        {
            return into >= boardingEnds && into < disembarkFrom;
        }

        return into >= boardingEnds || into < disembarkFrom;
    }

    auto latestCompletedAt(const uint32 now) const -> int64
    {
        const auto elapsed  = static_cast<int64>(now) - offset - disembarkFrom;
        const auto sinceEnd = elapsed % every;
        return static_cast<int64>(now) - (sinceEnd < 0 ? sinceEnd + every : sinceEnd);
    }
};

// A crossing finishes when none of its shared voyage windows are active.
struct VoyageEndState
{
    auto update(int64 latestCompletedAt, bool carrying) -> bool
    {
        // Startup and clock rewinds establish a baseline without completing a voyage.
        if (!lastCompletedAt_.has_value() || latestCompletedAt < *lastCompletedAt_)
        {
            pending_ = false;
        }
        else if (latestCompletedAt > *lastCompletedAt_)
        {
            pending_ = true;
        }

        lastCompletedAt_ = latestCompletedAt;

        if (!pending_ || carrying)
        {
            return false;
        }

        pending_ = false;
        return true;
    }

private:
    Maybe<int64> lastCompletedAt_;
    bool         pending_{};
};
