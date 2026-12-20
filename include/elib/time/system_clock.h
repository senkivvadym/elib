/////////////////////////////////////////////////////////////
//          Copyright Vadym Senkiv 2025.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)
/////////////////////////////////////////////////////////////

#pragma once

#include <chrono>
#include "elib/config.h"

namespace elib::time
{
  /**
   * @brief System tick clock backed by an atomic counter.
   *
   * @note Thread/ISR safety follows a single-producer, multiple-consumer (SPMC) contract:
   *       only one context (e.g. SysTick or a timer ISR) may call increment(), set(),
   *       or reset(). Multiple threads/ISRs may safely read via ticks(), now(),
   *       duration_from_now(), and has_passed().
   * @note Uses relaxed atomic loads/stores to avoid read-modify-write instructions
   *       (such as ldrex/strex) that are not lock-free on Cortex-M0/M0+.
   * @note Calling set() or reset() while consumers hold timestamps can cause unsigned
   *       wraparound in elapsed checks.
   */
  class system_clock
  {
  public:
    using period                    = config::system_clock_period;
    using rep                       = config::system_clock_rep;
    using duration                  = std::chrono::duration<rep, period>;
    using time_point                = std::chrono::time_point<system_clock>;
    static constexpr bool is_steady = false;

    /** @brief Start time point and target interval pair for elapsed checks. */
    struct duration_from
    {
      time_point start;
      duration interval;
    };

    /** @brief Advances the tick counter by one. Single-producer context only. */
    static void increment() noexcept;

    /** @brief Sets the tick counter to @p reps. Single-producer context only. */
    static void set(rep reps) noexcept;

    /** @brief Resets the tick counter to zero. Single-producer context only. */
    static void reset() noexcept;

    /** @brief Returns the current raw tick count. Safe from any context. */
    static rep ticks() noexcept;

    /** @brief Returns the current time point. Safe from any context. */
    static time_point now() noexcept;

    /** @brief Captures a duration_from starting at now() for the given @p interval. */
    static duration_from duration_from_now(duration interval);

    /** @brief Returns true if @p duration.interval has elapsed since @p duration.start. */
    static bool has_passed(const duration_from& duration);

    /** @brief Returns true if at least @p ticks have elapsed since @p start. */
    static bool has_passed(const time_point& start, rep ticks);
  };
}
