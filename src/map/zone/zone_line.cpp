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

#include "zone/zone_line.h"

#include "common/utils.h"

#include <algorithm>
#include <cmath>

// Spawns players across 8 fixed slots along the target zoneline area.
// Spacing is calculated from the documented invisible box representing the zoneline
auto ZoneLine::nextSpawnPosition() -> position_t
{
    const float scale    = std::max(ScaleX, ScaleZ);               // Spawn area length
    const float spacing  = (scale - 1.0f) / 8.0f;                  // Distance between slots
    const float offset   = (spawnSlot - 4) * spacing;              // Offset from center (slot 4)
    const float rotation = rotationToRadian(Destination.rotation); // Direction to apply offset

    spawnSlot = (spawnSlot + 1) % 8;

    return {
        Destination.x + offset * std::sin(rotation),
        Destination.y,
        Destination.z + offset * std::cos(rotation),
        0,
        Destination.rotation,
    };
}
