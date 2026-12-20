// Copyright (c) 2024-2026 Vadym Senkiv
// SPDX-License-Identifier: BSL-1.0

/*!
  \file timer.h
  \ingroup elib_time
  Cooperative software timers backed by a fixed-size static registry.
*/

#pragma once

#include <cstdint>
#include <functional>
#include <elib/config.h>
#include <elib/time/system_clock.h>

namespace elib::time
{
  /*!
    Move-only RAII handle for a cooperative software timer.

    Backed by a static registry of `elib::time::config::max_timer_num` slots
    driven by `system_clock` and `process_timers()` (called by `elib::kernel::process_all()`).
    Destroying a handle automatically unregisters its timer slot.

    \note `on_timeout` is `std::function`, which may allocate if a callable exceeds SBO.
  */
  class timer
  {
  public:
    //! \name Member Types
    //! @{

    //! Timer clock, interval, handle ID, and callback type aliases.
    using clock         = system_clock;
    using interval_type = system_clock::duration;
    using id_type       = std::uint32_t;
    using on_timeout    = std::function<void()>;
    //! @}

    //! \name Registry & Scheduler
    //! @{

    /*!
      Registers a repeating timer slot without starting it.

      \note If the registry is full, triggers `ELIB_ASSERT_DEBUG` and returns an invalid handle.
    */
    static timer register_timer(interval_type interval, on_timeout callback);

    /*!
      Registers and immediately starts a one-shot timer that unregisters itself after firing.

      \return `true` on success, `false` if the registry is full.
    */
    static bool single_shot(interval_type interval, on_timeout callback);

    /*!
      Fires at most one expired active timer per call in round-robin order.

      \note Typically called by `elib::kernel::process_all()`.
    */
    static void process_timers();

    //! Clears and unregisters all timer slots in the global registry.
    static void unregister_timers();
    //! @}

    //! Constructs an empty, invalid timer handle.
    timer();
    //! Unregisters the timer slot owned by this handle.
    ~timer();

    timer(const timer&)            = delete;
    timer& operator=(const timer&) = delete;

    //! Transfers ownership of the timer handle from \p other (leaving \p other invalid).
    timer(timer&& other) noexcept;
    //! Unregisters the current handle and transfers ownership from \p other.
    timer& operator=(timer&& other) noexcept;

    //! Sets the timer period (requires a valid handle).
    void set_interval(interval_type interval);
    //! Returns the configured timer period.
    interval_type interval() const;

    //! Replaces the timeout callback if `valid()` is `true`.
    void set_callback(on_timeout callback);

    //! Returns the underlying registry slot ID (or sentinel max value if invalid).
    id_type id() const;

    //! Starts or restarts the timer from `clock::now()`.
    void start();
    //! Stops the timer without releasing its registry slot.
    void stop();

    //! Releases the timer slot and marks this handle invalid.
    void unregister();

    //! Returns `true` if `valid()` and the timer is currently active.
    bool running() const;
    //! Returns `true` if this handle owns a registered timer slot.
    bool valid() const;

  private:
    explicit timer(id_type id);

    id_type id_;
  };
}