// Copyright (c) 2024-2026 Vadym Senkiv
// SPDX-License-Identifier: BSL-1.0

/*!
  \file event_loop.h
  \ingroup elib_scheduler
  Fixed-capacity SPSC event loop for bare-metal embedded systems.

  Combines an `elib::spsc_queue` with automatic `elib::task` registration.
  Instances are pinned in memory (non-copyable, non-movable) so producers such
  as an ISR can safely hold a reference.

  Concurrency contract:
  - **SPSC only**: At most one producer context may call `push()`, and one
    consumer context executes `run()` and `clear()`.
  - Multiple concurrent producers (including re-entrant pushes from the handler)
    require external synchronization.
  - Construction, destruction, `set_handler()`, and `set_max_events_per_call()`
    are **not** ISR/thread-safe.

  \note Queued events require no heap allocation, but `handler_type` is
        `std::function`, which may allocate if a callable exceeds SBO.

  \code{.cpp}
  struct motor_event { int speed; };

  void setup()
  {
    static elib::event_loop<motor_event, 16> motor_loop;
    motor_loop.set_handler([](const motor_event& e) {
      hal::set_pwm(e.speed);
    });
    motor_loop.set_max_events_per_call(5);
    [[maybe_unused]] bool ok = motor_loop.push({100});
  }
  \endcode
*/

#pragma once

#include <elib/task.h>
#include <elib/spsc_queue.h>
#include <elib/config.h>
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <type_traits>
#include <utility>

namespace elib
{
  /*!
    Type-safe SPSC event queue registered as a cooperative kernel task.

    \tparam Event Element type stored in the queue.
    \tparam EventQueueSize Fixed queue capacity; must be a non-zero power of 2
            fitting in `std::uint32_t`.
  */
  template<typename Event, std::size_t EventQueueSize>
  class event_loop final : public elib::task
  {
    static_assert(EventQueueSize > 0, "elib::event_loop: EventQueueSize must be greater than 0!");
    static_assert(EventQueueSize <= std::numeric_limits<std::uint32_t>::max(), "elib::event_loop: EventQueueSize must fit in std::uint32_t!");
    static_assert((EventQueueSize & (EventQueueSize - 1)) == 0, "elib::event_loop: EventQueueSize must be a power of 2!");

  public:
    //! \name Member Types
    //! @{

    //! Event payload and handler callback type aliases.
    using event_type   = Event;
    using handler_type = std::function<void(const Event&)>;
    //! @}

    /*!
      Constructs the event loop and registers it with `elib::kernel`.

      \note Triggers `ELIB_ASSERT` if the kernel registry is full. Not ISR/thread-safe.
    */
    event_loop() = default;

    event_loop(const event_loop&)            = delete;
    event_loop& operator=(const event_loop&) = delete;
    event_loop(event_loop&&)                 = delete;
    event_loop& operator=(event_loop&&)      = delete;

    /*!
      Sets the callback invoked for each processed event.

      An empty \p handler installs a safe no-op fallback.

      \note Not ISR/thread-safe; configure before enabling the producer.
    */
    void set_handler(handler_type handler)
    {
      handler_ = handler ? std::move(handler) : empty_handler;
    }

    /*!
      Sets the maximum number of events processed per `run()` slice (burst mode).

      \param count Clamped to `[1, elib::event::config::max_event_per_call_num]`.
                   Use `1` for lowest latency or `>1` to drain bursts faster.
      \note Not ISR/thread-safe.
    */
    void set_max_events_per_call(std::size_t count)
    {
      max_events_per_call_ = std::clamp(count, std::size_t{1}, event::config::max_event_per_call_num);
    }

    //! Returns the maximum number of events processed per `run()` slice.
    [[nodiscard]] std::size_t max_events_per_call() const noexcept
    {
      return max_events_per_call_;
    }

    /*!
      Copies \p event into the queue (single producer only).

      \note ISR-safe only if no other context calls `push()` concurrently and
            `Event`'s copy construction is ISR-safe.
      \return `true` if queued, `false` if the queue is full.
    */
    [[nodiscard]] bool push(const Event& event)
    {
      return events_.push(event);
    }

    /*!
      Moves \p event into the queue (single producer only).

      \note ISR-safe only if no other context calls `push()` concurrently and
            `Event`'s move construction is ISR-safe.
      \return `true` if queued, `false` if the queue is full.
    */
    [[nodiscard]] bool push(Event&& event)
    {
      return events_.push(std::move(event));
    }

    //! Discards all pending events in the queue (consumer only).
    void clear()
    {
      events_.clear();
    }

    //! \name Capacity (Approximate Snapshots)
    //! @{

    //! Checks whether the queue is empty (producer or consumer only).
    [[nodiscard]] bool empty() const noexcept { return events_.empty(); }
    //! Checks whether the queue is full (producer or consumer only).
    [[nodiscard]] bool full() const noexcept { return events_.full(); }
    //! Returns the approximate number of queued events (producer or consumer only).
    [[nodiscard]] std::size_t size() const noexcept { return events_.size(); }
    //! Returns the fixed capacity of the queue.
    [[nodiscard]] static constexpr std::size_t capacity() noexcept { return EventQueueSize; }
    //! @}

    /*!
      Processes up to `max_events_per_call()` events (consumer only).

      \note Driven by `elib::kernel::process_all()`; do not call manually.
    */
    void run() override
    {
      for (std::size_t count = max_events_per_call_; count > 0; --count)
      {
        Event* front = events_.front();
        if (!front)
          break;

        if constexpr (std::is_move_constructible_v<Event>)
        {
          Event pending(std::move(*front));
          events_.pop();
          handler_(pending);
        }
        else
        {
          Event pending(*front);
          events_.pop();
          handler_(pending);
        }
      }
    }

  private:
    static void empty_handler(const Event&) {}

    handler_type handler_{empty_handler};
    std::size_t max_events_per_call_{1};
    spsc_queue<Event, static_cast<std::uint32_t>(EventQueueSize)> events_;
  };
}