// Copyright (c) 2024-2026 Vadym Senkiv
// SPDX-License-Identifier: BSL-1.0

/*!
  \file core_clock.hpp
  \ingroup elib_time
  High-resolution clock backed by a hardware cycle counter.
*/

#pragma once

#include <chrono>

namespace elib::time
{
  /*!
    `std::chrono`-compatible clock backed by a 32-bit hardware cycle counter.

    \tparam clockFrequency Counter tick frequency in Hz.
    \tparam CycleCounter Type providing `static core_clock::rep get() noexcept`
            returning the current counter value.

    \warning Because `rep` is 32-bit, long intervals overflow quickly
             (e.g., at 170 MHz the counter wraps every ~25.26 seconds).
             Use `system_clock` for longer intervals.
  */
  template<std::size_t clockFrequency, typename CycleCounter>
  class core_clock
  {
  public:
    //! \name Clock Traits
    //! @{

    //! Standard `std::chrono` clock trait.
    using period                    = std::ratio<1, clockFrequency>;
    using rep                       = std::uint32_t;
    using duration                  = std::chrono::duration<rep, period>;
    using time_point                = std::chrono::time_point<core_clock>;
    static constexpr bool is_steady = true;
    //! @}

    //! Start time point and target interval pair for elapsed checks.
    struct duration_from
    {
      time_point start;  //!< Reference start timestamp.
      duration interval; //!< Target elapsed interval.
    };

    //! Returns the current cycle-counter time point.
    static time_point now() noexcept
    {
      return time_point{duration{CycleCounter::get()}};
    }

    //! Captures a `duration_from` starting at `now()` for \p duration.
    static duration_from duration_from_now(duration duration)
    {
      return duration_from{now(), duration};
    }

    //! Returns `true` if `duration.interval` has elapsed since `duration.start`.
    static bool has_paased(const duration_from& duration)
    {
      return (now() - duration.start) >= duration.interval;
    }

    //! Returns `true` if at least \p ticks have elapsed since \p start.
    static bool has_passed(const time_point& start, rep ticks)
    {
      return (now() - start).count() >= ticks;
    }

    //! Busy-waits until \p duration has elapsed.
    static void delay(duration duration)
    {
      const auto delay = duration_from_now(duration);

      while (!has_paased(delay));
    }

    //! Busy-waits until \p ticks counter ticks have elapsed.
    static void delay(rep ticks)
    {
      delay(duration{ticks});
    }
  };
}