// Copyright (c) 2024-2026 Vadym Senkiv
// SPDX-License-Identifier: BSL-1.0

#include <elib/time/system_clock.hpp>
#include <atomic>

namespace elib::time
{
  static std::atomic<system_clock::rep> sys_clock_tick{0};
  static_assert(std::atomic<system_clock::rep>::is_always_lock_free || sizeof(system_clock::rep) <= sizeof(std::uintptr_t),
                "system_clock::rep must be lock-free or fit in a machine word");

  void system_clock::increment() noexcept
  {
    const auto next = static_cast<rep>(sys_clock_tick.load(std::memory_order_relaxed) + 1u);
    sys_clock_tick.store(next, std::memory_order_relaxed);
  }

  void system_clock::set(rep reps) noexcept
  {
    sys_clock_tick.store(reps, std::memory_order_relaxed);
  }

  void system_clock::reset() noexcept
  {
    set(0);
  }

  system_clock::rep system_clock::ticks() noexcept
  {
    return sys_clock_tick.load(std::memory_order_relaxed);
  }

  system_clock::time_point system_clock::now() noexcept
  {
    return time_point{duration{ticks()}};
  }

  system_clock::duration_from system_clock::duration_from_now(duration interval)
  {
    return duration_from{now(), interval};
  }

  bool system_clock::has_passed(const duration_from& duration)
  {
    return (now() - duration.start) >= duration.interval;
  }

  bool system_clock::has_passed(const time_point& start, rep ticks)
  {
    return (now() - start).count() >= ticks;
  }
}
