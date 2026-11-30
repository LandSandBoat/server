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

#include "data/enums/job.h"
#include "data/enums/job_point.h"
#include "data/enums/mod.h"
#include "data/enums/spell.h"
#include "map/data/datasets/job_points/dataset.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace
{

using JobPointsDataset = xi::data::datasets::job_points::Dataset;

auto slurp(const std::string& path) -> std::string
{
    std::ifstream input(path, std::ios::binary);
    return { std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>() };
}

auto giftsAt(const xi::data::JobPointJobData& job, const uint16 spent) -> std::vector<xi::data::JobPointGiftData>
{
    std::vector<xi::data::JobPointGiftData> gifts;
    for (const auto& gift : job.Gifts)
    {
        if (gift.JobPointsSpent == spent)
        {
            gifts.emplace_back(gift);
        }
    }

    return gifts;
}

auto valueOf(const std::vector<xi::data::JobPointGiftData>& gifts, const xi::Mod mod) -> int16
{
    const auto it = std::ranges::find(gifts, mod, &xi::data::JobPointGiftData::Mod);
    REQUIRE(it != gifts.end());
    return it->Value;
}

} // namespace

TEST_CASE("job_points: decodes categories and gifts", "[data][jobpoints]")
{
    const auto jobPoints = JobPointsDataset::decode(slurp("data/job_points.yaml"));

    REQUIRE(jobPoints.size() == 22);
    for (const auto& [job, data] : jobPoints)
    {
        CHECK(data.Categories.size() == 10);
        CHECK(std::ranges::is_sorted(data.Gifts, {}, &xi::data::JobPointGiftData::JobPointsSpent));
    }

    const auto& warrior = jobPoints.at(xi::Job::WAR);
    CHECK(warrior.Categories.front() == xi::JobPoint::MightyStrikesEffect);
    CHECK(warrior.Categories.back() == xi::JobPoint::DoubleAttackEffect);
    CHECK(warrior.Gifts.front().JobPointsSpent == 5);

    const auto firstGifts = giftsAt(warrior, 5);
    CHECK(firstGifts.size() == 2);
    CHECK(valueOf(firstGifts, xi::Mod::DEF) == 10);
    CHECK(valueOf(firstGifts, xi::Mod::CAPACITY_BONUS) == 5);

    CHECK(jobPoints.at(xi::Job::RUN).Categories.front() == xi::JobPoint::ElementalSforzoEffect);
    CHECK(static_cast<uint16>(xi::JobPoint::FlourishIEffect) == 0x265);
    CHECK(static_cast<uint16>(xi::JobPoint::JigDuration) == 0x266);
}

TEST_CASE("job_points: Superior gifts at 50, 100, 500, 1200 and 2100", "[data][jobpoints]")
{
    const auto jobPoints = JobPointsDataset::decode(slurp("data/job_points.yaml"));

    for (const auto& [job, data] : jobPoints)
    {
        std::vector<uint16> superiorAt;
        for (const auto& gift : data.Gifts)
        {
            if (gift.Mod == xi::Mod::SUPERIOR_LEVEL)
            {
                CHECK(gift.Value == 1);
                superiorAt.emplace_back(gift.JobPointsSpent);
            }
        }

        CAPTURE(xi::data::EnumTraits<xi::Job>::toName(job));
        CHECK(superiorAt == std::vector<uint16>{ 50, 100, 500, 1200, 2100 });
    }
}

TEST_CASE("job_points: COR magic accuracy and evasion gifts", "[data][jobpoints]")
{
    const auto  jobPoints = JobPointsDataset::decode(slurp("data/job_points.yaml"));
    const auto& corsair   = jobPoints.at(xi::Job::COR);

    CHECK(valueOf(giftsAt(corsair, 60), xi::Mod::MEVA) == 5);
    CHECK(valueOf(giftsAt(corsair, 80), xi::Mod::MACC) == 5);
}

TEST_CASE("job_points: BLU magic defense gifts", "[data][jobpoints]")
{
    const auto jobPoints = JobPointsDataset::decode(slurp("data/job_points.yaml"));

    CHECK(valueOf(giftsAt(jobPoints.at(xi::Job::BLU), 45), xi::Mod::MDEF) == 5);
}

TEST_CASE("job_points: gift spells by job points spent", "[data][jobpoints]")
{
    const auto  jobPoints = JobPointsDataset::decode(slurp("data/job_points.yaml"));
    const auto& scholar   = jobPoints.at(xi::Job::SCH).GiftSpells;

    REQUIRE(scholar.size() == 16);
    CHECK(scholar.front().JobPointsSpent == 100);
    CHECK(scholar.front().Spell == xi::Spell::SandstormIi);
    CHECK(scholar.back().JobPointsSpent == 1200);
    CHECK(scholar.back().Spell == xi::Spell::LuminohelixIi);
    CHECK(jobPoints.at(xi::Job::WAR).GiftSpells.empty());
}

TEST_CASE("job_points: duplicate gift spell throws", "[data][jobpoints]")
{
    const auto valid = std::string{ "job_points:\n  blm:\n    categories:\n      manafont_effect: {id: 0x080}\n    gifts:\n      100:\n        spells: [death]\n" };

    CHECK_NOTHROW(JobPointsDataset::decode(valid));
    CHECK_THROWS(JobPointsDataset::decode(valid + "      200:\n        spells: [death]\n"));
}

TEST_CASE("job_points: Hasso and Seigan Effect is the zanshin cap", "[data][jobpoints]")
{
    const auto  jobPoints = JobPointsDataset::decode(slurp("data/job_points.yaml"));
    const auto& samurai   = jobPoints.at(xi::Job::SAM);

    for (const auto spent : std::array<uint16, 2>{ 100, 1200 })
    {
        const auto gifts = giftsAt(samurai, spent);
        CHECK(valueOf(gifts, xi::Mod::ZANSHIN_CAP) == 5);
        CHECK(std::ranges::find(gifts, xi::Mod::ZANSHIN, &xi::data::JobPointGiftData::Mod) == gifts.end());
    }
}

TEST_CASE("job_points: category outside its job throws", "[data][jobpoints]")
{
    const auto valid = std::string{ "job_points:\n  mnk:\n    categories:\n      hundred_fists_effect: {id: 0x040}\n" };

    CHECK_NOTHROW(JobPointsDataset::decode(valid));
    CHECK_THROWS(JobPointsDataset::decode(valid + "      mighty_strikes_effect: {id: 0x020}\n"));
}

TEST_CASE("job_points: gift above 2100 job points throws", "[data][jobpoints]")
{
    const auto valid = std::string{ "job_points:\n  war:\n    categories:\n      mighty_strikes_effect: {id: 0x020}\n    gifts:\n      2100:\n        mods:\n          str: 1\n" };

    CHECK_NOTHROW(JobPointsDataset::decode(valid));
    CHECK_THROWS(JobPointsDataset::decode(valid + "      2101:\n        mods:\n          str: 1\n"));
}
