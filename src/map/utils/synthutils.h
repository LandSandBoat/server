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

/************************************************************************
 *                                                                       *
 *  Methods required for the synthesis to work                           *
 *                                                                       *
 ************************************************************************/

#include "common/cbasetypes.h"

#include <vector>

class CCharEntity;
struct SynthOffer;

namespace xi::data
{

struct SynthRecipeData;

}

namespace synthutils
{

void LoadSynthRecipes();

// Recipes the guild recipe menu lists for a craft (1 woodworking to 8 cooking), in menu order.
auto getMenuRecipes(uint16 craft, uint8 minLevel, uint8 maxLevel) -> std::vector<const xi::data::SynthRecipeData*>;

void startSynth(CCharEntity* PChar, const SynthOffer& offer);
void sendSynthDone(CCharEntity* PChar);
void doSynthCriticalFail(CCharEntity* PChar);

}; // namespace synthutils
