// Copyright (c) 2024-2026 Vadym Senkiv
// SPDX-License-Identifier: BSL-1.0

/*!
  \file config.h
  \ingroup elib_core
  Compile-time configuration defaults and `elib.tweaks.h` override hook.

  Applications can override limits and clock types without modifying `elib` by
  placing an `elib.tweaks.h` header on their compiler include path
  (included automatically via `__has_include("elib.tweaks.h")`).
*/

#pragma once

#include <cstdlib>
#include <cstdint>
#include <chrono>

namespace elib
{
  namespace time::config
  {
    namespace defaults
    {
      //! Default tick counter representation type for `system_clock`.
      using system_clock_rep    = std::uint32_t;
      //! Default tick period for `system_clock` (1 ms).
      using system_clock_period = std::milli;

      //! Default maximum number of concurrently registered software timers.
      inline constexpr std::size_t max_timer_num = 10;
    }

    using namespace defaults;
  }

  namespace event::config
  {
    //! Maximum number of active registered event loops.
    inline constexpr std::size_t max_event_loop_num     = 10;
    //! Upper bound on events processed per `event_loop::run()` slice.
    inline constexpr std::size_t max_event_per_call_num = 25;
  }

  namespace kernel::config
  {
    //! Maximum number of active registered tasks (excluding event loops).
    inline constexpr std::size_t max_task_num = 10;
  }
}

// Users can override Embedded Library configuration values
// by means of creating a "elib.tweaks.h" file.
//
// User has to:
// 1. Add path of a folder with the "elib.tweaks.h" to the compiler
//    include paths.
//
// NOTE: more details about library tweaks approach here:
//       https://vector-of-bool.github.io/2020/10/04/lib-configuration.html

#if __has_include("elib.tweaks.h")
#include "elib.tweaks.h"
#endif
