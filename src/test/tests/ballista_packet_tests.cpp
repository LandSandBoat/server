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

#include "map/entities/base_entity.h"
#include "map/packets/s2c/0x0e6_ballista.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <array>
#include <bit>
#include <cstddef>

namespace
{

// The scout response only reads identity and position from this stand-in.
class TestRook final : public CBaseEntity
{
public:
    TestRook(const uint32 _id, const uint16 _targid, const float x, const float y, const float z)
    {
        id      = _id;
        targid  = _targid;
        name    = "Rook";
        loc.p.x = x;
        loc.p.y = y;
        loc.p.z = z;
    }

    auto Tick(timer::time_point) -> Task<void> override
    {
        co_return;
    }

    void PostTick() override
    {
    }
};

// Bytes 2 and 3 are the sync counter, which the packet does not own.
template <std::size_t N>
void checkBytes(const CBasicPacket& packet, const std::array<uint8, N>& expected)
{
    for (auto offset = std::size_t{ 0 }; offset < N; ++offset)
    {
        if (offset == 2 || offset == 3)
        {
            continue;
        }

        INFO("offset " << offset);
        CHECK(packet.ref<uint8>(offset) == expected[offset]);
    }
}

constexpr auto kRookPositionOffset = 0x10;
constexpr auto kRookDistanceOffset = 0x20;

} // namespace

TEST_CASE("Ballista scoreboard matches retail", "[packets][conflict]")
{
    // Match state: petras held (0x08), team scores (0x0C, 0x10), the viewer's side (0x18), rounds won
    // (0x1C), the set counter (0x1F) and Gate Breach (0x24). The rest is fixed.
    constexpr auto expected = std::to_array<uint8>({
        0xE6,
        0x14,
        0x00,
        0x00,
        0x81,
        0x00,
        0x24,
        0x00,
        0x05,
        0x00,
        0x00,
        0x00,
        0x00,
        0x00,
        0x00,
        0x00,
        0x01,
        0x00,
        0x00,
        0x00,
        0x00,
        0x00,
        0x00,
        0x00,
        0x01,
        0x00,
        0x08,
        0x00,
        0x00,
        0x00,
        0x00,
        0x00,
        0x48,
        0x00,
        0x00,
        0x00,
        0x08,
        0x00,
        0x00,
        0x00,
    });

    const auto packet = GP_SERV_COMMAND_BALLISTA::SCOREBOARD(GP_SERV_COMMAND_BALLISTA::ScoreboardState{
        .HeldPetras    = 5,
        .Scores        = { 0, 1 },
        .ViewerTeamIdx = 1,
        .RoundsWon     = { 0, 0 },
        .GamePhase     = 0,
        .HasGateBreach = true,
        .Teams         = { xi::Allegiance::Wyverns, xi::Allegiance::Griffons },
    });

    checkBytes(packet, expected);
}

TEST_CASE("Ballista scoreboard leaves Gate Breach off in a nation match", "[packets][conflict]")
{
    // Retail, Bastok against Windurst, sent while the viewer held a Gate Breach.
    constexpr auto expected = std::to_array<uint8>({
        0xE6,
        0x14,
        0x00,
        0x00,
        0x81,
        0x00,
        0x24,
        0x00,
        0x00,
        0x00,
        0x00,
        0x00,
        0x05,
        0x00,
        0x00,
        0x00,
        0x05,
        0x00,
        0x00,
        0x00,
        0x00,
        0x00,
        0x00,
        0x00,
        0x00,
        0x00,
        0x06,
        0x00,
        0x00,
        0x00,
        0x00,
        0x00,
        0x48,
        0x00,
        0x00,
        0x00,
        0x00,
        0x00,
        0x00,
        0x00,
    });

    const auto packet = GP_SERV_COMMAND_BALLISTA::SCOREBOARD(GP_SERV_COMMAND_BALLISTA::ScoreboardState{
        .Scores        = { 5, 5 },
        .ViewerTeamIdx = 0,
        .HasGateBreach = true,
        .Teams         = { xi::Allegiance::Bastok, xi::Allegiance::Windurst },
    });

    checkBytes(packet, expected);
}

TEST_CASE("Ballista scoreboard shows the match points once a Best of Three is decided", "[packets][conflict]")
{
    // Retail: two rounds won, then the double final round, with the last round's petras at 5 to 0.
    constexpr auto expected = std::to_array<uint8>({
        0xE6,
        0x14,
        0x00,
        0x00,
        0x81,
        0x00,
        0x24,
        0x00,
        0x00,
        0x00,
        0x00,
        0x00,
        0x04,
        0x00,
        0x00,
        0x00,
        0x00,
        0x00,
        0x00,
        0x00,
        0x00,
        0x00,
        0x00,
        0x00,
        0x01,
        0x00,
        0x06,
        0x00,
        0x04,
        0x00,
        0x00,
        0x00,
        0x48,
        0x00,
        0x00,
        0x00,
        0x00,
        0x00,
        0x00,
        0x00,
    });

    const auto packet = GP_SERV_COMMAND_BALLISTA::SCOREBOARD(GP_SERV_COMMAND_BALLISTA::ScoreboardState{
        .Scores        = { 5, 0 },
        .ViewerTeamIdx = 1,
        .RoundsWon     = { 4, 0 },
        .GamePhase     = 5,
        .IsDecided     = true,
        .Teams         = { xi::Allegiance::Bastok, xi::Allegiance::Windurst },
    });

    checkBytes(packet, expected);
}

TEST_CASE("Ballista scoreboard names the two nations of a nation match", "[packets][conflict]")
{
    const auto packet = GP_SERV_COMMAND_BALLISTA::SCOREBOARD(GP_SERV_COMMAND_BALLISTA::ScoreboardState{
        .Teams = { xi::Allegiance::SanDoria, xi::Allegiance::Windurst },
    });

    constexpr auto sanDoriaBit = int16_t{ 1 };
    constexpr auto windurstBit = int16_t{ 4 };

    // Scoreboard[1] sits at 0x1A, after the header, Flags, Size, PetraCount and Score.
    CHECK(packet.ref<int16_t>(0x1A) == (sanDoriaBit | windurstBit));
}

TEST_CASE("Ballista scoreboard places every field", "[packets][conflict]")
{
    const auto packet = GP_SERV_COMMAND_BALLISTA::SCOREBOARD(GP_SERV_COMMAND_BALLISTA::ScoreboardState{
        .HeldPetras    = 3,
        .Scores        = { 7, 11 },
        .ViewerTeamIdx = 1,
        .RoundsWon     = { 2, 1 },
        .GamePhase     = 3,
        .HasGateBreach = false,
        .Teams         = { xi::Allegiance::SanDoria, xi::Allegiance::Bastok },
    });

    CHECK(packet.ref<int32_t>(0x08) == 3);
    CHECK(packet.ref<int32_t>(0x0C) == 7);
    CHECK(packet.ref<int32_t>(0x10) == 11);
    CHECK(packet.ref<int16_t>(0x18) == 1);
    CHECK(packet.ref<uint8_t>(0x1C) == 2);
    CHECK(packet.ref<uint8_t>(0x1D) == 1);
    CHECK(packet.ref<uint8_t>(0x1F) == 3);
}

TEST_CASE("Ballista scout response matches retail", "[packets][conflict]")
{
    // Match state: the rook's id (0x08), targid (0x0C), position (0x10) and the distance to it (0x1C, 0x20).
    constexpr auto expected = std::to_array<uint8>({
        0xE6,
        0x12,
        0x00,
        0x00,
        0xC1,
        0x00,
        0x20,
        0x00,
        0x0D,
        0xB0,
        0x02,
        0x01,
        0x0D,
        0x00,
        0x00,
        0x00,
        0xC1,
        0xCA,
        0xFF,
        0xC2,
        0xC3,
        0xF5,
        0x20,
        0xC1,
        0x4C,
        0x37,
        0x75,
        0x43,
        0xA2,
        0x07,
        0x99,
        0x42,
        0xA2,
        0x07,
        0x99,
        0x42,
    });

    const auto rook = TestRook(0x0102B00D,
                               0x000D,
                               std::bit_cast<float>(uint32{ 0xC2FFCAC1 }),
                               std::bit_cast<float>(uint32{ 0xC120F5C3 }),
                               std::bit_cast<float>(uint32{ 0x4375374C }));

    const auto packet = GP_SERV_COMMAND_BALLISTA::SCOUT(&rook, std::bit_cast<float>(uint32{ 0x429907A2 }));

    checkBytes(packet, expected);
}

TEST_CASE("Ballista scout response", "[packets][conflict]")
{
    // A height well away from both horizontal coordinates, so a swapped axis cannot pass.
    const auto rook = TestRook(0x1234567, 1, 100.0f, -8.0f, -250.0f);

    SECTION("carries the position as X, Y, Z")
    {
        const auto packet = GP_SERV_COMMAND_BALLISTA::SCOUT(&rook, 30.0f);

        CHECK(packet.ref<float>(kRookPositionOffset + 0) == Catch::Approx(100.0f));
        CHECK(packet.ref<float>(kRookPositionOffset + 4) == Catch::Approx(-8.0f));
        CHECK(packet.ref<float>(kRookPositionOffset + 8) == Catch::Approx(-250.0f));
    }

    SECTION("sends the distance unscaled")
    {
        for (const auto realDistance : { 1.0f, 5.5f, 30.0f, 76.5148f, 120.0f })
        {
            const auto packet = GP_SERV_COMMAND_BALLISTA::SCOUT(&rook, realDistance);

            CHECK(packet.ref<float>(kRookDistanceOffset) == Catch::Approx(realDistance));
        }
    }

    SECTION("repeats the distance in the fourth position slot")
    {
        const auto packet = GP_SERV_COMMAND_BALLISTA::SCOUT(&rook, 42.0f);

        CHECK(packet.ref<float>(kRookPositionOffset + 12) == Catch::Approx(packet.ref<float>(kRookDistanceOffset)));
    }

    SECTION("answers an absent rook with an empty response")
    {
        const auto packet = GP_SERV_COMMAND_BALLISTA::SCOUT(nullptr, 0.0f);

        CHECK(packet.ref<uint32>(0x08) == 0);
        CHECK(packet.ref<float>(kRookDistanceOffset) == 0.0f);
    }
}
