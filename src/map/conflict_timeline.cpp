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

#include "conflict_timeline.h"

#include <chrono>
#include <utility>

namespace conflict
{

void Timeline::Tick(const timer::time_point tick)
{
    // An action may schedule more work, and a forced add can land in the past.
    constexpr auto maxEventsPerTick = 256;

    for (auto fired = 0; fired < maxEventsPerTick && !events.empty(); ++fired)
    {
        if (events.top().time > tick)
        {
            break;
        }

        auto timelineEvent = events.pop();

        const auto generationBefore = generation;
        const auto shouldStop       = timelineEvent.action();

        // The action emptied the timeline, so this event went with it and must not come back.
        if (generation != generationBefore)
        {
            return;
        }

        if (shouldStop || timelineEvent.repeatInterval == timer::duration::zero())
        {
            continue;
        }

        // A backlog of missed intervals coalesces into this one fire, and each counts as a repeat.
        const auto missed = (tick - timelineEvent.time) / timelineEvent.repeatInterval;

        if (timelineEvent.repeatsLeft)
        {
            // Compared in the wide type, so a huge backlog cannot wrap and keep an expired event.
            if (*timelineEvent.repeatsLeft <= missed + 1)
            {
                continue;
            }

            *timelineEvent.repeatsLeft -= static_cast<uint32>(missed + 1);
        }

        timelineEvent.time += (missed + 1) * timelineEvent.repeatInterval;

        timelineEvent.eventId = nextEventId++;
        events.push(std::move(timelineEvent));
    }
}

void Timeline::Clean()
{
    ++generation;
    events.clear();
}

auto Timeline::AddEvent(const timer::time_point tp, Fn<bool()> action, const ForceAdd forceAdd, const timer::duration repeatInterval, const Maybe<uint32> repeatTimes) -> Maybe<uint32>
{
    return Schedule(TimelineEvent{
                        .eventId        = nextEventId++,
                        .priority       = 1,
                        .time           = tp,
                        .action         = std::move(action),
                        .repeatInterval = repeatInterval,
                        .repeatsLeft    = repeatTimes,
                    },
                    forceAdd);
}

auto Timeline::AddPriorityEvent(const timer::time_point tp, Fn<bool()> action) -> Maybe<uint32>
{
    return Schedule(TimelineEvent{
                        .eventId  = nextEventId++,
                        .priority = 0,
                        .time     = tp,
                        .action   = std::move(action),
                    },
                    ForceAdd::Yes);
}

auto Timeline::Schedule(TimelineEvent timelineEvent, const ForceAdd forceAdd) -> Maybe<uint32>
{
    const auto now = timer::now();

    if (!forceAdd && timelineEvent.time < now)
    {
        // A one-shot event that is already late is simply dropped.
        if (timelineEvent.repeatInterval == timer::duration::zero())
        {
            return std::nullopt;
        }

        // Skipped occurrences count against the remaining repeats.
        auto skipped = (now - timelineEvent.time) / timelineEvent.repeatInterval;
        timelineEvent.time += skipped * timelineEvent.repeatInterval;

        // Strictly in the future, or it fires on the next tick as a past-due replay.
        if (timelineEvent.time <= now)
        {
            timelineEvent.time += timelineEvent.repeatInterval;
            ++skipped;
        }

        if (timelineEvent.repeatsLeft)
        {
            // Compared in the wide type, so a huge backlog cannot wrap and keep an expired event.
            if (*timelineEvent.repeatsLeft <= skipped)
            {
                return std::nullopt;
            }

            *timelineEvent.repeatsLeft -= static_cast<uint32>(skipped);
        }
    }

    const auto eventId = timelineEvent.eventId;
    events.push(std::move(timelineEvent));

    return eventId;
}

auto Timeline::empty() const noexcept -> bool
{
    return events.empty();
}

auto Timeline::size() const noexcept -> std::size_t
{
    return events.size();
}

auto ToVanaTimestamp(const vanadiel_time::duration& sinceEpoch) -> uint32
{
    return static_cast<uint32>(std::chrono::floor<VanaMinutes>(sinceEpoch).count());
}

auto GetTimePointFromVanaTimestamp(const uint32 vanaTimestamp) -> timer::time_point
{
    const auto vanaTp = vanadiel_time::time_point{ VanaMinutes{ vanaTimestamp } };

    return timer::from_utc(vanadiel_time::to_earth_time(vanaTp));
}

auto GetCurrentVanaTimestamp() -> uint32
{
    return ToVanaTimestamp(vanadiel_time::now().time_since_epoch());
}

auto GetVanaTimestampAt(const uint32 hour, const uint32 minute, const int32 addedDays) -> uint32
{
    const auto midnight = std::chrono::floor<VanaDays>(vanadiel_time::now().time_since_epoch());

    return ToVanaTimestamp(midnight + VanaDays{ addedDays } + VanaHours{ hour } + VanaMinutes{ minute });
}

auto GetVanaTimestampFromDate(const int32 year, const uint32 month, const uint32 day) -> uint32
{
    return ToVanaTimestamp(VanaYears{ year } + VanaMonths{ month - 1 } + VanaDays{ day - 1 });
}

} // namespace conflict
