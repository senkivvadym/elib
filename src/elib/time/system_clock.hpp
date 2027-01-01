// Copyright (c) 2024-2026 Vadym Senkiv
// SPDX-License-Identifier: BSL-1.0

/*!
  \file system_clock.hpp
  \ingroup elib_time
  SPMC system tick clock backed by a relaxed atomic counter.
*/

#pragma once

#include <chrono>
#include "elib/config.hpp"

namespace elib::time
{
  /*!
    System tick clock backed by an atomic counter.

    Follows a single-producer, multiple-consumer (SPMC) contract: only one
    context (e.g., SysTick or a timer ISR) may call `increment()`, `set()`, or
    `reset()`. Any context may safely read via `ticks()`, `now()`,
    `duration_from_now()`, and `has_passed()`.

    \note Uses relaxed atomic loads/stores to avoid read-modify-write instructions
          (such as `ldrex`/`strex`) that are not lock-free on Cortex-M0/M0+.
    \warning Calling `set()` or `reset()` while consumers hold timestamps can
             cause unsigned wraparound in elapsed checks.
  */
  class system_clock
  {
  public:
    //! \name Clock Traits
    //! @{

    //! Standard `std::chrono` clock trait.
    using period                    = config::system_clock_period;
    using rep                       = config::system_clock_rep;
    using duration                  = std::chrono::duration<rep, period>;
    using time_point                = std::chrono::time_point<system_clock>;
    static constexpr bool is_steady = false;
    //! @}

    //! Start time point and target interval pair for elapsed checks.
    struct duration_from
    {
      time_point start;  //!< Reference start timestamp.
      duration interval; //!< Target elapsed interval.
    };

    //! Advances the tick counter by one (single-producer context only).
    static void increment() noexcept;

    //! Sets the tick counter to \p reps (single-producer context only).
    static void set(rep reps) noexcept;

    //! Resets the tick counter to zero (single-producer context only).
    static void reset() noexcept;

    //! Returns the current raw tick count (safe from any context).
    static rep ticks() noexcept;

    //! Returns the current time point (safe from any context).
    static time_point now() noexcept;

    //! Captures a `duration_from` starting at `now()` for \p interval.
    static duration_from duration_from_now(duration interval);

    //! Returns `true` if `duration.interval` has elapsed since `duration.start`.
    static bool has_passed(const duration_from& duration);

    //! Returns `true` if at least \p ticks have elapsed since \p start.
    static bool has_passed(const time_point& start, rep ticks);
  };
}
