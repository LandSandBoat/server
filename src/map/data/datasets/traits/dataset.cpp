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

#include "data/datasets/traits/dataset.h"

#include "data/datasets/traits/yaml.h"
#include "data/yaml/read.h"

#include <fmt/format.h>

#include <algorithm>
#include <ranges>
#include <set>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

namespace xi::data::datasets::traits
{

namespace
{

constexpr uint8       kPointsPerBlueRank = 8;
constexpr uint8       kGiftRanks         = 2;
constexpr std::size_t kTraitMaskBits     = 18 * 8; // CCharEntity::m_TraitList, sent in 0x0AC

auto resolveMods(const wire::Mods& mods) -> std::vector<std::pair<xi::Mod, int16>>
{
    std::vector<std::pair<xi::Mod, int16>> resolved;
    for (const auto& [mod, value] : yaml::resolveKeys(std::optional{ mods }))
    {
        resolved.emplace_back(mod, value);
    }

    std::ranges::sort(resolved);
    return resolved;
}

auto resolveJobRank(const wire::JobRankEntry& entry) -> wire::JobRank
{
    if (const auto* level = std::get_if<uint8>(&entry))
    {
        return wire::JobRank{ .level = *level };
    }

    return std::get<wire::JobRank>(entry);
}

auto resolveBlueMagic(const wire::Document& document, const std::string& name, const wire::JobTrait& trait, const wire::BlueMagic& source) -> std::vector<BlueTraitData>
{
    const auto category = static_cast<xi::Trait>(trait.id);

    if (!trait.ranks || !trait.ranks->contains(source.max_rank))
    {
        throw std::runtime_error(fmt::format("trait '{}' blue_magic max_rank has no entry under ranks", name));
    }

    const auto gifts = source.gifts.value_or(true);

    if (gifts && source.replaced_by)
    {
        throw std::runtime_error(fmt::format("trait '{}' blue_magic has replaced_by but not gifts: false", name));
    }

    const auto lastRank = [&]() -> uint8
    {
        if (!gifts)
        {
            return source.max_rank;
        }

        return std::min<uint8>(trait.ranks->rbegin()->first, source.max_rank + kGiftRanks);
    }();

    std::vector<BlueTraitData> records;

    uint8      points  = 0;
    const auto addRank = [&](const xi::Trait id, const uint8 rank, const wire::Mods& mods, const bool giftOnly)
    {
        points += kPointsPerBlueRank;
        for (const auto& [mod, value] : resolveMods(mods))
        {
            records.emplace_back(BlueTraitData{
                .Category = category,
                .Id       = id,
                .Rank     = rank,
                .Points   = points,
                .GiftOnly = giftOnly,
                .Mod      = mod,
                .Value    = value,
            });
        }
    };

    for (const auto& [rank, mods] : *trait.ranks)
    {
        if (rank <= lastRank)
        {
            addRank(category, rank, mods, rank > source.max_rank);
        }
    }

    if (source.replaced_by)
    {
        const auto next = document.traits.find(source.replaced_by->Value);
        if (next == document.traits.end())
        {
            throw std::runtime_error(fmt::format("trait '{}' blue_magic replaced_by '{}' has no ranks", name, source.replaced_by->Value));
        }

        const auto& replacement = next->second;
        if (!replacement.ranks || replacement.ranks->empty())
        {
            throw std::runtime_error(fmt::format("trait '{}' blue_magic replaced_by '{}' has no ranks", name, source.replaced_by->Value));
        }

        const auto& [rank, mods] = *replacement.ranks->begin();
        addRank(static_cast<xi::Trait>(replacement.id), rank, mods, false);
    }

    return records;
}

} // namespace

auto Dataset::decode(const std::string_view text) -> Records
{
    const auto document = yaml::read<YamlDocument>(text);

    Records records;

    for (const auto& [name, trait] : document.traits)
    {
        yaml::verifyNamedMapEntry<xi::Trait>(name, trait.id);

        if (trait.id >= kTraitMaskBits)
        {
            throw std::runtime_error(fmt::format("trait '{}' id {} does not fit the {}-bit trait mask", name, trait.id, kTraitMaskBits));
        }

        std::set<uint8> usedRanks;
        for (const auto& [job, ranks] : yaml::resolveKeys(trait.jobs))
        {
            const auto jobName = EnumTraits<xi::Job>::toName(job);
            if (job == xi::Job::NONE)
            {
                throw std::runtime_error(fmt::format("trait '{}' lists job '{}'", name, jobName));
            }

            for (const auto& [rank, source] : ranks)
            {
                const auto entry = resolveJobRank(source);
                usedRanks.insert(rank);

                // blueutils marks blue magic traits with level 0
                if (entry.level == 0)
                {
                    throw std::runtime_error(fmt::format("trait '{}' job '{}' has a rank at level 0", name, jobName));
                }

                // a trait with no ranks has its effect in code or scripts
                std::vector<std::pair<xi::Mod, int16>> mods{ { xi::Mod::NONE, 0 } };
                if (trait.ranks)
                {
                    const auto rankMods = trait.ranks->find(rank);
                    if (rankMods == trait.ranks->end())
                    {
                        throw std::runtime_error(fmt::format("trait '{}' job '{}' rank {} has no entry under ranks", name, jobName, rank));
                    }

                    mods = resolveMods(rankMods->second);
                    if (mods.empty())
                    {
                        mods.emplace_back(xi::Mod::NONE, 0);
                    }
                }

                for (const auto& [mod, value] : mods)
                {
                    records.Jobs.emplace_back(TraitData{
                        .Id      = static_cast<xi::Trait>(trait.id),
                        .Job     = job,
                        .Level   = entry.level,
                        .Rank    = rank,
                        .Mod     = mod,
                        .Value   = value,
                        .Merit   = yaml::resolveEnum(trait.merit),
                        .Content = yaml::resolveEnum(entry.content),
                    });
                }
            }
        }

        if (trait.blue_magic)
        {
            for (const auto& entry : resolveBlueMagic(document, name, trait, *trait.blue_magic))
            {
                if (entry.Id == entry.Category)
                {
                    usedRanks.insert(entry.Rank);
                }

                records.Blue.emplace_back(entry);
            }
        }

        if (trait.ranks)
        {
            for (const auto& rank : *trait.ranks | std::views::keys)
            {
                if (!usedRanks.contains(rank))
                {
                    throw std::runtime_error(fmt::format("trait '{}' rank {} is not given to any job or blue magic", name, rank));
                }
            }
        }
    }

    // battleutils::AddTraits keeps the first rank it meets, so higher ranks come first
    std::ranges::sort(records.Jobs,
                      {},
                      [](const TraitData& entry)
                      {
                          return std::tuple{ entry.Job, entry.Id, -static_cast<int>(entry.Rank), entry.Mod };
                      });

    std::ranges::sort(records.Blue,
                      {},
                      [](const BlueTraitData& entry)
                      {
                          return std::tuple{ entry.Category, entry.Points, entry.Mod };
                      });

    return records;
}

} // namespace xi::data::datasets::traits
