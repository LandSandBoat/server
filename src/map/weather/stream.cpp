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

#include "stream.h"

namespace xi::weather
{

namespace
{

// Retail uses the 1999 version of std::mt19937. Only the way it starts from a seed is different.
struct Seed1999
{
    using result_type = uint32;

    uint32 value{};

    template <class Iterator>
    void generate(Iterator first, const Iterator last)
    {
        for (; first != last; ++first)
        {
            const auto high = value & 0xFFFF0000;
            value           = 69069 * value + 1;
            *first          = high | value >> 16;
            value           = 69069 * value + 1;
        }
    }
};

} // namespace

WeatherStream::WeatherStream()
: generator_([]
             {
                 Seed1999 seed{ 4357 };
                 return std::mt19937(seed);
             }())
{
}

auto WeatherStream::roll(const uint32 index) -> Roll
{
    const auto first = static_cast<std::size_t>(index) * 3;
    while (numbers_.size() < first + 3)
    {
        numbers_.emplace_back(generator_());
    }

    return {
        .weather  = numbers_[first],
        .duration = numbers_[first + 1],
        .fade     = numbers_[first + 2],
    };
}

} // namespace xi::weather
