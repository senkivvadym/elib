// Copyright (c) 2024-2026 Vadym Senkiv
// SPDX-License-Identifier: BSL-1.0

/*!
  \file kernel.h
  \ingroup elib_scheduler
  Cooperative round-robin scheduler for bare-metal systems.

  Maintains a fixed-size registry of active tasks and distributes CPU slices fairly:
  - `elib::kernel::task_base`: Raw interface for executable units.
  - `elib::task`: RAII base class that registers on construction and unregisters on destruction.
  - `elib::event_loop`: Specialized task that processes queued events.

  Each `process_all()` call runs at most one expired software timer first, then executes
  the next registered task in round-robin order.

  \code{.cpp}
  class led_blinker : public elib::task
  {
  public:
    void run() override
    {
      if (timer_expired)
        toggle_led();
    }
  };

  led_blinker blinker;
  elib::event_loop<int, 4> loop;

  int main()
  {
    setup();
    while (true)
    {
      elib::kernel::process_all();
    }
  }
  \endcode
*/

#pragma once

#include <cstddef>

namespace elib::kernel
{
  /*!
    Abstract interface for any executable unit scheduled by the kernel.

    \note Application code typically inherits from `elib::task`, `elib::manual_task`,
          or `elib::generic_task` rather than `task_base` directly.
  */
  class task_base
  {
  public:
    virtual ~task_base() = default;

    /*!
      Task execution slice invoked by the scheduler.

      \warning Must be non-blocking; delays stall all timers and tasks.
    */
    virtual void run() = 0;
  };

  /*!
    Registers \p task in the global execution registry.

    Duplicate registrations are ignored and succeed.

    \return `true` if registered (or already present), `false` if the registry is full.
  */
  bool register_task(task_base& task);

  /*!
    Removes \p task from the global execution registry.

    \note Safe to call if \p task is not currently registered.
  */
  void unregister_task(task_base& task);

  /*!
    Returns the maximum number of concurrently registered tasks.

    Equal to `elib::kernel::config::max_task_num + elib::event::config::max_event_loop_num`.
  */
  std::size_t task_max_num();

  /*!
    Runs the next registered task in round-robin order.

    \note Typically driven via `process_all()`.
  */
  void process_tasks();

  /*!
    Master cooperative scheduler step to call continuously from the main loop.

    Runs `elib::time::timer::process_timers()` followed by `process_tasks()`.
  */
  void process_all();

  namespace impl
  {
    // Internal helper updating the registry slot when a task object is moved.
    void move_task(task_base& from, task_base& to);
  }
}