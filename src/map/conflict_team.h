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

#include "common/cbasetypes.h"

#include "data/enums/allegiance.h"
#include "data/enums/nation.h"

#include <utility>
#include <vector>

class ConflictEntry;

// Allegiance numbers the nations from San d'Oria, Nation from zero.
constexpr auto toNation(const xi::Allegiance allegiance) -> xi::Nation
{
    return static_cast<xi::Nation>(std::to_underlying(allegiance) - std::to_underlying(xi::Allegiance::SanDoria));
}

// One side of a Conflict match. The instance owns the entries, and this only points at them.
class ConflictTeam
{
public:
    explicit ConflictTeam(xi::Allegiance allegiance);

    void ResetRound();

    xi::Allegiance allegiance;
    int32          score     = 0;
    uint8          roundsWon = 0;

    std::vector<ConflictEntry*> entries;
};
