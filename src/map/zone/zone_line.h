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

#include <common/cbasetypes.h>
#include <common/mmo.h>

#include "data/enums/zone.h"

#include <list>

/************************************************************************
 *                                                                       *
 *  zoneLine - unique identifier of a path from one point in a zone to   *
 *  another point in another zone. The departure area is the area,       *
 *  storing zoneLineID data. Arrival area and exact destination area     *
 *  defined in the structure.                                            *
 *                                                                       *
 ************************************************************************/

struct zoneLine_t
{
    uint32 zoneLineId{}; // 4 characters name such as 'z7b0'.

    // Where you zone from
    xi::ZoneId originZoneId{};
    position_t originPos; // Center of the zoneline box.

    // Where you end up at
    xi::ZoneId destinationZoneId{};
    position_t destinationPos;      // Center of the zoneline box
    float      destinationScaleX{}; // Box dimensions
    float      destinationScaleZ{}; // Box dimensions

    // Spawn slot cycling (0-7)
    uint8 m_spawnSlot = 0;
    auto  nextSpawnPosition() -> position_t;
};

using zoneLineList_t = std::list<zoneLine_t>;
