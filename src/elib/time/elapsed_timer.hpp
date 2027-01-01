// Copyright (c) 2024-2026 Vadym Senkiv
// SPDX-License-Identifier: BSL-1.0

/*!
  \file elapsed_timer.hpp
  \ingroup elib_time
  Lightweight stopwatch utility for measuring elapsed durations.
*/

#pragma once

namespace elib::time
{
  /*!
    Tracks elapsed time since `start()` or `reset()` using \p Clock.

    \tparam Clock Clock type providing `duration` and `static now()`.
    \note Beware counter wraparound during long intervals with high-frequency 32-bit clocks.
  */
  template<typename Clock>
  class elapsed_timer
  {
  public:
    //! \name Member Types
    //! @{

    //! Clock and duration aliases derived from \p Clock.
    using clock_type    = Clock;
    using duration_type = typename Clock::duration;
    //! @}

    //! Constructs an inactive timer with a default-initialized start point.
    elapsed_timer()  = default;
    ~elapsed_timer() = default;

    //! Returns `true` if `start()` has been called without a subsequent `stop()`.
    bool is_active() const
    {
      return is_active_;
    }

    //! Marks the timer active and captures `Clock::now()` as the start point.
    void start()
    {
      is_active_   = true;
      start_point_ = Clock::now();
    }

    //! Marks the timer inactive and resets the start point to epoch.
    void stop()
    {
      is_active_   = false;
      start_point_ = {};
    }

    //! Updates the start point to `Clock::now()` without changing the active flag.
    void reset()
    {
      start_point_ = Clock::now();
    }

    //! Returns the elapsed duration since the captured start point.
    duration_type elapsed() const
    {
      return Clock::now() - start_point_;
    }

    //! Returns `true` if at least \p duration has elapsed since the captured start point.
    bool elapsed(duration_type duration) const
    {
      return elapsed() >= duration;
    }

  private:
    typename Clock::time_point start_point_{};
    bool is_active_{};
  };
}
