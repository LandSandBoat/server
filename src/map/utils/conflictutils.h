/*
===========================================================================

  Copyright (c) 2021 Eden Dev Teams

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

#include "conflict_instance.h"

namespace conflictutils
{

// Replaces the zone's match. Returns nullptr when the match cannot be created or the zone is mid-tick.
[[nodiscard]] auto CreateConflictInstance(ConflictSettings settings) -> ConflictInstance*;

// The next scheduled match, which is today's if today is a match day. Cached per match.
[[nodiscard]] auto GetNextBallistaSettings() -> const ConflictSettings&;

constexpr auto kMatchLengthVanaMinutes = static_cast<uint32>(conflict::VanaMinutes{ conflict::VanaDays{ 1 } }.count());

using RestrictNormalItems = xi::Flag<struct RestrictNormalItemsTag>;

// The size of the temporary item container in a match.
[[nodiscard]] auto GetTempItemSlots(RestrictNormalItems restrictNormalItems) -> uint8;

// Seeds the matches bracketing now, once the zones and Vana'diel time are up.
void Initialize();

// Reaps finished matches and plans the next one. A live match is advanced by its zone's tick.
void Tick(timer::time_point tick);

} // namespace conflictutils
