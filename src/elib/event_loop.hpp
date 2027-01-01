// Copyright (c) 2024-2026 Vadym Senkiv
// SPDX-License-Identifier: BSL-1.0

/*!
  \file event_loop.hpp
  \ingroup elib_scheduler
  Fixed-capacity SPSC event loop for bare-metal embedded systems.

  Wraps an `elib::spsc_queue` with a zero-allocation template `dispatch()` loop.
  Instances are pinned in memory (non-copyable, non-movable) so producers such
  as an ISR can safely hold a reference.

  Concurrency contract:
  - **SPSC only**: At most one producer context may call `push()` / `emplace()`,
    and one consumer context executes `dispatch()` and `clear()`.
  - Multiple concurrent producers (including re-entrant pushes from the handler)
    require external synchronization.
  - Construction and destruction are **not** ISR/thread-safe.

  \code{.cpp}
  struct motor_event { int speed; };

  void isr_or_producer(elib::event_loop<motor_event, 16>& motor_loop)
  {
    [[maybe_unused]] bool ok = motor_loop.push({100});
  }

  void consumer(elib::event_loop<motor_event, 16>& motor_loop)
  {
    std::size_t n = motor_loop.dispatch([](const motor_event& e) {
      hal::set_pwm(e.speed);
    }, 5);
    (void)n;
  }
  \endcode
*/

#pragma once

#include <elib/spsc_queue.hpp>
#include <elib/config.hpp>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <utility>

namespace elib
{
  /*!
    Type-safe, standalone SPSC event queue with inline-dispatched handlers.

    \tparam Event Element type stored in the queue.
    \tparam EventQueueSize Fixed queue capacity; must be a non-zero power of 2
            fitting in `std::uint32_t`.
  */
  template<typename Event, std::size_t EventQueueSize>
  class event_loop
  {
    static_assert(EventQueueSize > 0, "elib::event_loop: EventQueueSize must be greater than 0!");
    static_assert(EventQueueSize <= std::numeric_limits<std::uint32_t>::max(), "elib::event_loop: EventQueueSize must fit in std::uint32_t!");
    static_assert((EventQueueSize & (EventQueueSize - 1)) == 0, "elib::event_loop: EventQueueSize must be a power of 2!");

  public:
    //! \name Member Types
    //! @{

    //! Event payload type alias.
    using event_type = Event;
    //! @}

    //! Constructs an empty event loop. Not ISR/thread-safe.
    event_loop() = default;

    event_loop(const event_loop&)            = delete;
    event_loop& operator=(const event_loop&) = delete;
    event_loop(event_loop&&)                 = delete;
    event_loop& operator=(event_loop&&)      = delete;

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

    /*!
      Constructs an event in-place inside the queue (single producer only).

      \note ISR-safe only if no other context calls `push()` or `emplace()`
            concurrently and `Event`'s construction from \p args is ISR-safe.
      \return `true` if queued, `false` if the queue is full.
    */
    template<typename... Args>
    [[nodiscard]] bool emplace(Args&&... args)
    {
      return events_.emplace(std::forward<Args>(args)...);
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
      Dispatches up to \p limit pending events to \p handler (consumer only, non-re-entrant).

      Each event is moved (or copied, if not move-constructible) onto the consumer
      stack and popped before \p handler is invoked, freeing the queue slot early
      and ensuring the event is destroyed before the next iteration runs.

      \note For large `Event` types on constrained stacks, keep stack usage in mind.
      \param handler Callable invoked with each dispatched event (`Event&` / `const Event&`).
      \param limit Maximum number of events to dispatch in this call (`0` is a no-op).
      \return Number of events actually dispatched.
    */
    template<typename Handler>
    std::size_t dispatch(Handler&& handler, std::size_t limit = event::config::max_event_per_call_num)
    {
      std::size_t dispatched = 0;

      while (dispatched < limit)
      {
        Event* front = events_.front();
        if (!front)
          break;

        if constexpr (std::is_move_constructible_v<Event>)
        {
          Event pending(std::move(*front));
          events_.pop();
          handler(pending);
        }
        else
        {
          Event pending(*front);
          events_.pop();
          handler(pending);
        }

        ++dispatched;
      }

      return dispatched;
    }

  private:
    spsc_queue<Event, static_cast<std::uint32_t>(EventQueueSize)> events_;
  };
}