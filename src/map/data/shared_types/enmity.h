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

#include <glaze/glaze.hpp>

#include <optional>

namespace xi::data::shared
{

struct Enmity
{
    std::optional<int32> cumulative;
    std::optional<int32> volatile_;
};

} // namespace xi::data::shared

template <>
struct glz::meta<xi::data::shared::Enmity>
{
    using T                     = xi::data::shared::Enmity;
    static constexpr auto value = glz::object("cumulative", &T::cumulative, "volatile", &T::volatile_);
};
