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

// A past-due repeating event fires once, and scheduling honours timer::time_offset.

#include "map/conflict_timeline.h"

#include "common/timer.h"

#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <functional>
#include <tuple>
#include <vector>

using namespace std::chrono_literals;

namespace
{

// Restores the global timer offset, so a test that shifts time cannot leak into the rest of the run.
class ScopedTimeOffset
{
public:
    explicit ScopedTimeOffset(const timer::duration offset)
    : saved_(timer::time_offset)
    {
        timer::add_offset(offset);
    }

    ~ScopedTimeOffset()
    {
        timer::time_offset = saved_;
    }

    ScopedTimeOffset(const ScopedTimeOffset&)                    = delete;
    auto operator=(const ScopedTimeOffset&) -> ScopedTimeOffset& = delete;
    ScopedTimeOffset(ScopedTimeOffset&&)                         = delete;
    auto operator=(ScopedTimeOffset&&) -> ScopedTimeOffset&      = delete;

private:
    timer::duration saved_;
};

// Appends a marker each time it runs, and never asks to stop repeating.
auto record(std::vector<int>& log, const int marker) -> Fn<bool()>
{
    return [&log, marker]() -> bool
    {
        log.emplace_back(marker);
        return false;
    };
}

} // namespace

TEST_CASE("Timeline fires events in timestamp order", "[timeline]")
{
    const auto now = timer::now();

    auto timeline = conflict::Timeline();
    auto fired    = std::vector<int>();

    // Added out of order on purpose.
    std::ignore = timeline.AddEvent(now + 30s, record(fired, 3), conflict::ForceAdd::Yes);
    std::ignore = timeline.AddEvent(now + 10s, record(fired, 1), conflict::ForceAdd::Yes);
    std::ignore = timeline.AddEvent(now + 20s, record(fired, 2), conflict::ForceAdd::Yes);

    REQUIRE(timeline.size() == 3);

    timeline.Tick(now + 60s);

    CHECK((fired == std::vector<int>{ 1, 2, 3 }));
    CHECK(timeline.empty());
}

TEST_CASE("Timeline breaks timestamp ties by insertion order", "[timeline]")
{
    const auto now = timer::now();

    auto timeline = conflict::Timeline();
    auto fired    = std::vector<int>();

    std::ignore = timeline.AddEvent(now + 10s, record(fired, 1), conflict::ForceAdd::Yes);
    std::ignore = timeline.AddEvent(now + 10s, record(fired, 2), conflict::ForceAdd::Yes);
    std::ignore = timeline.AddEvent(now + 10s, record(fired, 3), conflict::ForceAdd::Yes);

    timeline.Tick(now + 10s);

    CHECK((fired == std::vector<int>{ 1, 2, 3 }));
}

TEST_CASE("Timeline runs priority events ahead of regular ones at the same time", "[timeline]")
{
    const auto now = timer::now();

    auto timeline = conflict::Timeline();
    auto fired    = std::vector<int>();

    std::ignore = timeline.AddEvent(now + 10s, record(fired, 1), conflict::ForceAdd::Yes);
    std::ignore = timeline.AddPriorityEvent(now + 10s, record(fired, 0));
    std::ignore = timeline.AddEvent(now + 10s, record(fired, 2), conflict::ForceAdd::Yes);

    timeline.Tick(now + 10s);

    CHECK((fired == std::vector<int>{ 0, 1, 2 }));
}

TEST_CASE("Timeline does not fire events that are not yet due", "[timeline]")
{
    const auto now = timer::now();

    auto timeline = conflict::Timeline();
    auto fired    = std::vector<int>();

    std::ignore = timeline.AddEvent(now + 10s, record(fired, 1), conflict::ForceAdd::Yes);
    std::ignore = timeline.AddEvent(now + 60s, record(fired, 2), conflict::ForceAdd::Yes);

    timeline.Tick(now + 30s);

    CHECK((fired == std::vector<int>{ 1 }));
    CHECK(timeline.size() == 1);
}

TEST_CASE("Timeline coalesces a past-due repeating event into a single fire", "[timeline]")
{
    const auto now = timer::now();

    auto timeline = conflict::Timeline();
    auto fired    = std::vector<int>();

    std::ignore = timeline.AddEvent(now + 1s, record(fired, 1), conflict::ForceAdd::Yes, 1s);

    // Ten intervals have elapsed since the event was due. It must report once, not ten times.
    timeline.Tick(now + 10s);

    CHECK((fired == std::vector<int>{ 1 }));

    // ...and it is still scheduled, strictly in the future.
    REQUIRE(timeline.size() == 1);

    timeline.Tick(now + 11s);

    CHECK((fired == std::vector<int>{ 1, 1 }));
}

TEST_CASE("Timeline repeats a bounded event exactly the requested number of times", "[timeline]")
{
    const auto now = timer::now();

    auto timeline = conflict::Timeline();
    auto fired    = std::vector<int>();

    std::ignore = timeline.AddEvent(now + 1s, record(fired, 1), conflict::ForceAdd::Yes, 1s, 3);

    for (auto second = 1; second <= 10; ++second)
    {
        timeline.Tick(now + std::chrono::seconds(second));
    }

    CHECK(fired.size() == 3);
    CHECK(timeline.empty());
}

TEST_CASE("Timeline counts a coalesced backlog against a bounded event's repeats", "[timeline]")
{
    const auto now = timer::now();

    auto timeline = conflict::Timeline();
    auto fired    = std::vector<int>();

    std::ignore = timeline.AddEvent(now + 1s, record(fired, 1), conflict::ForceAdd::Yes, 1s, 5);

    // Three of the five occurrences are due, so they fire as one and leave two.
    timeline.Tick(now + 3s);

    for (auto second = 4; second <= 10; ++second)
    {
        timeline.Tick(now + std::chrono::seconds(second));
    }

    CHECK(fired.size() == 3);
    CHECK(timeline.empty());
}

TEST_CASE("Timeline retires a bounded event whose whole run was missed", "[timeline]")
{
    const auto now = timer::now();

    auto timeline = conflict::Timeline();
    auto fired    = std::vector<int>();

    std::ignore = timeline.AddEvent(now + 1s, record(fired, 1), conflict::ForceAdd::Yes, 1s, 5);

    timeline.Tick(now + 10s);

    CHECK(fired.size() == 1);
    CHECK(timeline.empty());
}

TEST_CASE("Timeline fires a zero-count repeating event once", "[timeline]")
{
    const auto now = timer::now();

    auto timeline = conflict::Timeline();
    auto fired    = std::vector<int>();

    std::ignore = timeline.AddEvent(now + 1s, record(fired, 1), conflict::ForceAdd::Yes, 1s, 0);

    for (auto second = 1; second <= 10; ++second)
    {
        timeline.Tick(now + std::chrono::seconds(second));
    }

    CHECK(fired.size() == 1);
    CHECK(timeline.empty());
}

TEST_CASE("Timeline repeats an unbounded event until its action stops it", "[timeline]")
{
    const auto now = timer::now();

    auto timeline = conflict::Timeline();
    auto runs     = 0;

    std::ignore = timeline.AddEvent(
        now + 1s,
        [&runs]() -> bool
        {
            ++runs;
            return runs == 4;
        },
        conflict::ForceAdd::Yes,
        1s);

    for (auto second = 1; second <= 10; ++second)
    {
        timeline.Tick(now + std::chrono::seconds(second));
    }

    CHECK(runs == 4);
    CHECK(timeline.empty());
}

TEST_CASE("Timeline drops a skippable one-shot event that is already late", "[timeline]")
{
    const auto now = timer::now();

    auto timeline = conflict::Timeline();
    auto fired    = std::vector<int>();

    const auto skipped = timeline.AddEvent(now - 10s, record(fired, 1), conflict::ForceAdd::No);
    const auto forced  = timeline.AddEvent(now - 10s, record(fired, 2), conflict::ForceAdd::Yes);

    CHECK_FALSE(skipped.has_value());
    CHECK(forced.has_value());

    timeline.Tick(now);

    CHECK((fired == std::vector<int>{ 2 }));
}

TEST_CASE("Timeline skips a late repeating event forward instead of dropping it", "[timeline]")
{
    const auto now = timer::now();

    auto timeline = conflict::Timeline();
    auto fired    = std::vector<int>();

    // Due 10 intervals ago, but it repeats, so it belongs on the heap at its next future occurrence.
    REQUIRE(timeline.AddEvent(now - 10s, record(fired, 1), conflict::ForceAdd::No, 1s).has_value());

    timeline.Tick(now);

    CHECK(fired.empty());

    timeline.Tick(now + 1s);

    CHECK((fired == std::vector<int>{ 1 }));
}

TEST_CASE("Timeline drops a late repeating event whose repeats are exhausted", "[timeline]")
{
    const auto now = timer::now();

    auto timeline = conflict::Timeline();
    auto fired    = std::vector<int>();

    // Three repeats requested, but ten intervals have already passed.
    const auto eventId = timeline.AddEvent(now - 10s, record(fired, 1), conflict::ForceAdd::No, 1s, 3);

    CHECK_FALSE(eventId.has_value());
    CHECK(timeline.empty());
}

TEST_CASE("Timeline Clean drops pending events and is idempotent", "[timeline]")
{
    const auto now = timer::now();

    auto timeline = conflict::Timeline();
    auto fired    = std::vector<int>();

    std::ignore = timeline.AddEvent(now + 10s, record(fired, 1), conflict::ForceAdd::Yes);
    std::ignore = timeline.AddEvent(now + 20s, record(fired, 2), conflict::ForceAdd::Yes);

    timeline.Clean();
    CHECK(timeline.empty());

    timeline.Clean();
    CHECK(timeline.empty());

    timeline.Tick(now + 60s);

    CHECK(fired.empty());
}

TEST_CASE("Timeline schedules against the offset clock, not raw steady_clock", "[timeline]")
{
    auto timeline = conflict::Timeline();
    auto fired    = std::vector<int>();

    {
        // Jump an hour forward the way the Lua test harness does.
        const auto shifted = ScopedTimeOffset(1h);

        // Late on the shifted clock, but an hour in the future on raw steady_clock::now().
        const auto eventId = timeline.AddEvent(timer::now() - 10s, record(fired, 1), conflict::ForceAdd::No);

        CHECK(!eventId.has_value());
    }

    CHECK(timeline.empty());
}

TEST_CASE("Timeline stops draining when an action empties it", "[timeline]")
{
    auto timeline = conflict::Timeline();
    auto fired    = std::vector<int>();

    const auto now = timer::now();

    // A repeating event that cleans the timeline from inside its own action must not be re-queued.
    std::ignore = timeline.AddEvent(
        now - 1s,
        [&]() -> bool
        {
            fired.emplace_back(1);
            timeline.Clean();

            return false;
        },
        conflict::ForceAdd::Yes,
        1s);

    std::ignore = timeline.AddEvent(now - 1s, record(fired, 2), conflict::ForceAdd::Yes);

    timeline.Tick(now);

    CHECK((fired == std::vector<int>{ 1 }));
    CHECK(timeline.empty());
}

TEST_CASE("Timeline does not spin on an action that schedules past-due work", "[timeline]")
{
    auto timeline = conflict::Timeline();
    auto fired    = 0;

    const auto now = timer::now();

    // Each firing queues itself again, already due, which an unbounded drain would chase forever.
    auto requeue = std::function<void()>();
    requeue      = [&]()
    {
        std::ignore = timeline.AddEvent(
            now - 1s,
            [&]() -> bool
            {
                ++fired;
                requeue();

                return true;
            },
            conflict::ForceAdd::Yes);
    };

    requeue();
    timeline.Tick(now);

    // One tick stops at its cap and leaves the next firing queued.
    CHECK(fired == 256);
    CHECK(timeline.size() == 1);
}
