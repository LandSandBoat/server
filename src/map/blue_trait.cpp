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

#include "blue_trait.h"

CBlueTrait::CBlueTrait(const xi::Trait category, const xi::Trait id, const uint8 points, const bool giftOnly)
: CTrait(std::to_underlying(id))
, m_category(category)
, m_points(points)
, m_giftOnly(giftOnly)
{
}

auto CBlueTrait::getCategory() const -> xi::Trait
{
    return m_category;
}

auto CBlueTrait::getPoints() const -> uint8
{
    return m_points;
}

auto CBlueTrait::isGiftOnly() const -> bool
{
    return m_giftOnly;
}
