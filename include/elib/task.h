// Copyright (c) 2024-2026 Vadym Senkiv
// SPDX-License-Identifier: BSL-1.0

/*!
  \file task.h
  \ingroup elib_scheduler
  RAII, manual, and adapter task wrappers for `elib::kernel`.
*/

#pragma once

#include <elib/kernel.h>
#include <elib/assert.h>

namespace elib
{
  /*!
    RAII task that registers with `elib::kernel` on construction and unregisters on destruction.

    \note Triggers `ELIB_ASSERT` if the kernel task registry is full.
  */
  class task : public kernel::task_base
  {
  public:
    //! Constructs and registers the task with the kernel.
    task();
    //! Unregisters the task from the kernel.
    virtual ~task() override;

    task(const task&) = delete;
    task& operator=(const task&) = delete;

    //! Updates the kernel registry slot to point to this moved instance.
    task(task&& other);
    //! Unregisters the current slot and transfers registration from \p other.
    task& operator=(task&& other);
  };

  /*!
    Task with explicit registration lifecycle managed via `start()` and `stop()`.

    Useful for transient tasks or tasks that should remain inactive at startup.
  */
  class manual_task : public kernel::task_base
  {
  public:
    manual_task() = default;
    //! Unregisters the task from the kernel if active.
    virtual ~manual_task() override;

    manual_task(const manual_task&)            = delete;
    manual_task& operator=(const manual_task&) = delete;

    //! Updates the kernel registry slot to point to this moved instance.
    manual_task(manual_task&& other);
    //! Unregisters the current slot and transfers registration from \p other.
    manual_task& operator=(manual_task&& other);

    /*!
      Registers the task with the kernel.

      \return `true` on success, `false` if the registry is full.
    */
    bool start();

    //! Unregisters the task from the kernel.
    void stop();
  };

  /*!
    Adapter wrapping any object exposing `void process()` as an `elib::manual_task`.

    \tparam Handler Type providing a `void process()` member function.
  */
  template<typename Handler>
  class generic_task : public manual_task
  {
  public:
    /*!
      Constructs the adapter for \p handler.

      \param handler Object to invoke from `run()`; must outlive this task.
      \param autoStart If `true`, calls `start()` immediately and triggers `ELIB_ASSERT` if full.
    */
    generic_task(Handler& handler, bool autoStart = true)
      : handler_{handler}
    {
      if (autoStart)
      {
        [[maybe_unused]] const bool result = start();

        ELIB_ASSERT(result, "elib::GenericTask: unable to start task! Try to increase maximum number of active tasks.");
      }
    }

    //! Invokes `handler.process()`.
    virtual void run() override
    {
      handler_.process();
    }

  private:
    Handler& handler_;
  };
}