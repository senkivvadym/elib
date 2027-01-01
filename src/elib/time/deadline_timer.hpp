// Copyright (c) 2024-2026 Vadym Senkiv
// SPDX-License-Identifier: BSL-1.0

/*!
  \file deadline_timer.hpp
  \ingroup elib_time
  Lightweight countdown timer tracking a target deadline timestamp.
*/

#pragma once

namespace elib::time
{
  /*!
    Tracks whether a target deadline relative to `Clock::now()` has expired.

    \tparam Clock Clock type providing `rep`, `duration`, `time_point`, and `static now()`.
  */
  template<typename Clock>
  class deadline_timer
  {
  public:
    //! \name Member Types
    //! @{

    //! Tick count and duration aliases derived from \p Clock.
    using tick          = typename Clock::rep;
    using duration_type = typename Clock::duration;
    //! @}

    //! Constructs a deadline timer initialized to the clock epoch.
    deadline_timer()  = default;

    //! Constructs a deadline timer expiring \p deadline ticks from `Clock::now()`.
    deadline_timer(tick deadline)
      : deadline_{Clock::now() + deadline}
    {
    }

    //! Constructs a deadline timer expiring after \p deadline from `Clock::now()`.
    deadline_timer(duration_type deadline)
      : deadline_{Clock::now() + deadline}
    {
    }

    ~deadline_timer() = default;

    //! Sets the deadline to \p Ticks from `Clock::now()`.
    void setDeadline(tick Ticks)
    {
      deadline_ = Clock::now() + Ticks;
    }

    //! Sets the deadline to \p deadline from `Clock::now()`.
    void setDeadline(duration_type deadline)
    {
      deadline_ = Clock::now() + deadline;
    }

    //! Returns `true` if `Clock::now()` has reached or passed the deadline.
    bool hasExpired() const
    {
      return deadline_ <= Clock::now();
    }

    //! Returns `deadline - Clock::now()` (negative if expired when `rep` is signed).
    duration_type remainingTime() const
    {
      return deadline_ - Clock::now();
    }

  private:
    typename Clock::time_point deadline_;
  };
}

