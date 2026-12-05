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

#include "lua_timeline.h"

#include "common/logging.h"

#include "conflict_timeline.h"

#include <chrono>
#include <utility>

using namespace std::chrono_literals;

namespace
{

// A callback that errors stops repeating, so a broken script cannot spam the log every interval.
auto toTimelineAction(sol::function eventFunc) -> Fn<bool()>
{
    return [eventFunc = std::move(eventFunc)]() -> bool
    {
        const auto result = eventFunc();
        if (!result.valid())
        {
            const auto err = result.get<sol::error>();
            ShowErrorFmt("Timeline event failed: {}", err.what());

            return true;
        }

        return result.get<sol::optional<bool>>().value_or(false);
    };
}

} // namespace

CLuaTimeline::CLuaTimeline(conflict::Timeline* timeline, const uint32 timestamp)
: timeline_(timeline)
, vanaTimestamp_(timestamp)
{
    if (timeline == nullptr)
    {
        ShowErrorFmt("CLuaTimeline created with a null Timeline.");
    }
}

auto CLuaTimeline::addVanaTime(const int32 hours, const sol::optional<int32> minutes) -> CLuaTimeline*
{
    // Widened first, so a large hour count cannot overflow. Negative offsets move it back.
    const auto delta = static_cast<int64>(hours) * 60 + minutes.value_or(0);
    vanaTimestamp_   = static_cast<uint32>(static_cast<int64>(vanaTimestamp_) + delta);

    return this;
}

auto CLuaTimeline::addVanaMinutes(const int32 vanaMinutes) -> CLuaTimeline*
{
    vanaTimestamp_ += vanaMinutes;

    return this;
}

auto CLuaTimeline::setTimestamp(const uint32 timestamp) -> CLuaTimeline*
{
    vanaTimestamp_ = timestamp;
    offset_        = {};

    return this;
}

auto CLuaTimeline::getTimestamp() const -> uint32
{
    return vanaTimestamp_;
}

auto CLuaTimeline::offsetSeconds(const int32 seconds) -> CLuaTimeline*
{
    offset_ += std::chrono::seconds{ seconds };

    return this;
}

auto CLuaTimeline::resetOffset() -> CLuaTimeline*
{
    offset_ = {};

    return this;
}

auto CLuaTimeline::eventTime() const -> timer::time_point
{
    return conflict::GetTimePointFromVanaTimestamp(vanaTimestamp_) + offset_;
}

auto CLuaTimeline::addEvent(sol::function eventFunc) const -> Maybe<uint32>
{
    return timeline_->AddEvent(eventTime(), toTimelineAction(std::move(eventFunc)), conflict::ForceAdd::Yes);
}

auto CLuaTimeline::addSkippableEvent(sol::function eventFunc) const -> Maybe<uint32>
{
    return timeline_->AddEvent(eventTime(), toTimelineAction(std::move(eventFunc)), conflict::ForceAdd::No);
}

auto CLuaTimeline::addImportantEvent(sol::function eventFunc) const -> Maybe<uint32>
{
    return timeline_->AddPriorityEvent(eventTime(), toTimelineAction(std::move(eventFunc)));
}

auto CLuaTimeline::addRepeatingEvent(sol::table options, sol::function eventFunc) const -> bool
{
    const auto getU32 = [&](const char* key) -> uint32
    {
        return options.get<sol::optional<uint32>>(key).value_or(0);
    };

    auto repeatInterval = std::chrono::milliseconds{ 0 };

    // A Vana'diel minute is 2.4 Earth seconds.
    repeatInterval += static_cast<int64>(getU32("vanaMinutes")) * 2400ms;
    repeatInterval += static_cast<int64>(getU32("vanaHours")) * 60 * 2400ms;
    repeatInterval += std::chrono::duration_cast<std::chrono::milliseconds>(static_cast<int64>(getU32("seconds")) * 1s);
    repeatInterval += std::chrono::duration_cast<std::chrono::milliseconds>(static_cast<int64>(getU32("minutes")) * 1min);

    if (repeatInterval <= 0ms)
    {
        ShowWarningFmt("Could not add a repeating event, because no interval was given.");
        return false;
    }

    // Absent means repeat until the action returns true.
    const auto repeatTimes = [&]() -> Maybe<uint32>
    {
        if (const auto times = options.get<sol::optional<uint32>>("times"))
        {
            return *times;
        }

        return std::nullopt;
    }();

    const auto forceAdd = [&]
    {
        if (const auto force = options.get<sol::optional<bool>>("force"))
        {
            return conflict::ForceAdd{ *force };
        }

        return conflict::ForceAdd{ !options.get<sol::optional<bool>>("skip").value_or(false) };
    }();

    // A repeating event is stopped by returning true from its action, not by its id.
    return timeline_->AddEvent(eventTime(),
                               toTimelineAction(std::move(eventFunc)),
                               forceAdd,
                               repeatInterval,
                               repeatTimes)
        .has_value();
}

//======================================================//

void CLuaTimeline::Register()
{
    SOL_USERTYPE("CTimeline", CLuaTimeline);

    // The setters chain, and returns_self hands back the caller's own userdata rather than a new one.
    lua[className]["addVanaMinutes"] = sol::policies(&CLuaTimeline::addVanaMinutes, sol::returns_self());
    lua[className]["addVanaTime"]    = sol::policies(&CLuaTimeline::addVanaTime, sol::returns_self());
    lua[className]["setTimestamp"]   = sol::policies(&CLuaTimeline::setTimestamp, sol::returns_self());
    SOL_REGISTER("getTimestamp", CLuaTimeline::getTimestamp);
    lua[className]["offsetSeconds"] = sol::policies(&CLuaTimeline::offsetSeconds, sol::returns_self());
    lua[className]["resetOffset"]   = sol::policies(&CLuaTimeline::resetOffset, sol::returns_self());
    SOL_REGISTER("addEvent", CLuaTimeline::addEvent);
    SOL_REGISTER("addSkippableEvent", CLuaTimeline::addSkippableEvent);
    SOL_REGISTER("addImportantEvent", CLuaTimeline::addImportantEvent);
    SOL_REGISTER("addRepeatingEvent", CLuaTimeline::addRepeatingEvent);
}
