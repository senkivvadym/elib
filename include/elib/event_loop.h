/////////////////////////////////////////////////////////////
//          Copyright Vadym Senkiv 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)
/////////////////////////////////////////////////////////////

/**
 * @file event_loop.h
 * @brief A lightweight, fixed-capacity SPSC event loop system for bare-metal embedded C++.
 *
 * This library provides a type-safe Single-Producer, Single-Consumer (SPSC) mechanism.
 * Modules can declare their own private event loops, which automatically register
 * themselves to the central Kernel registry.
 *
 * Key Features:
 * - **Fixed-Capacity SPSC Queue**: Uses `elib::spsc_queue` (no dynamic allocation for queued events;
 *   note that `handler_type` is `std::function`, which may allocate if a callable exceeds SBO).
 * - **Automatic Registration**: Inherits from `elib::task`; registers on construction, unregisters on destruction.
 * - **Non-Copyable / Non-Movable**: Fixed in memory so a producer (e.g. an ISR) can safely hold a reference.
 * - **Tunable Scheduling**: Supports processing single events (latency focus) or event bursts (throughput focus).
 *
 * Concurrency Model:
 * - **SPSC only**: At most one producer context may call `push()` (e.g. a single non-nested ISR or thread),
 *   and a single consumer context executes `run()` and `clear()`.
 * - Multiple concurrent producers (including an ISR plus main-loop code or `handler_` re-pushing into
 *   the same loop) are **not** safe without external synchronization.
 * - Construction, destruction, `set_handler()`, and `set_max_events_per_call()` are **not** ISR/thread-safe.
 *
 * Usage Example:
 * @code
 * #include <elib/event_loop.h>
 *
 * struct motor_event { int speed; };
 *
 * void setup()
 * {
 *   static elib::event_loop<motor_event, 16> motor_loop;
 *
 *   // 1. Configure logic (before enabling producer)
 *   motor_loop.set_handler([](const motor_event& e) {
 *     hal::set_pwm(e.speed);
 *   });
 *
 *   // 2. Optional: Allow processing up to 5 events per kernel tick to clear bursts
 *   motor_loop.set_max_events_per_call(5);
 *
 *   // 3. Push event (safe from a single ISR producer)
 *   [[maybe_unused]] bool ok = motor_loop.push({100});
 * }
 * @endcode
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
  /**
   * @brief A type-safe SPSC event queue and processor.
   *
   * @tparam Event The type of data to store in the queue.
   * @tparam EventQueueSize The capacity of the internal SPSC queue
   *         (must be a non-zero power of 2 and fit in `std::uint32_t`).
   */
  template<typename Event, std::size_t EventQueueSize>
  class event_loop final : public elib::task
  {
    static_assert(EventQueueSize > 0, "elib::event_loop: EventQueueSize must be greater than 0!");
    static_assert(EventQueueSize <= std::numeric_limits<std::uint32_t>::max(), "elib::event_loop: EventQueueSize must fit in std::uint32_t!");
    static_assert((EventQueueSize & (EventQueueSize - 1)) == 0, "elib::event_loop: EventQueueSize must be a power of 2!");

  public:
    using event_type   = Event;
    using handler_type = std::function<void(const Event&)>;

    /**
     * @brief Constructs an event_loop and registers it with the elib::kernel.
     * @note If the Kernel registry is full, this will trigger an ELIB_ASSERT (if enabled).
     *       Not ISR/thread-safe.
     */
    event_loop() = default;

    event_loop(const event_loop&)            = delete;
    event_loop& operator=(const event_loop&) = delete;
    event_loop(event_loop&&)                 = delete;
    event_loop& operator=(event_loop&&)      = delete;

    /**
     * @brief Sets the callback to be executed when an event is processed.
     * @param handler The function to call.
     * @note If `nullptr` (or empty std::function) is passed, a default no-op handler
     *       is set to prevent runtime crashes. Not ISR/thread-safe; configure before
     *       enabling the producer or while inactive.
     */
    void set_handler(handler_type handler)
    {
      handler_ = handler ? std::move(handler) : empty_handler;
    }

    /**
     * @brief Configures the "Burst Mode" for this loop.
     *
     * Controls how many events are popped and processed during a single execution
     * slice of the Kernel.
     *
     * @param count Number of events [1, event::config::max_event_per_call_num].
     * - **1 (Default)**: Best for system responsiveness (fair sharing).
     * - **>1**: Best for clearing backlogs quickly, but consumes more CPU time per slice.
     *
     * @note The value is automatically clamped to the global safety limit.
     *       Not ISR/thread-safe.
     */
    void set_max_events_per_call(std::size_t count)
    {
      max_events_per_call_ = std::clamp(count, std::size_t{1}, event::config::max_event_per_call_num);
    }

    /**
     * @brief Returns the configured maximum number of events processed per call.
     */
    [[nodiscard]] std::size_t max_events_per_call() const noexcept
    {
      return max_events_per_call_;
    }

    /**
     * @brief Pushes an event into the queue (single producer only).
     * @note Safe to call from an ISR only if no other context calls `push()` concurrently
     *       and `Event`'s copy construction is ISR-safe.
     * @return true if successful, false if the queue is full.
     */
    [[nodiscard]] bool push(const Event& event)
    {
      return events_.push(event);
    }

    /**
     * @brief Pushes an event into the queue using move semantics (single producer only).
     * @note Safe to call from an ISR only if no other context calls `push()` concurrently
     *       and `Event`'s move construction is ISR-safe.
     * @return true if successful, false if the queue is full.
     */
    [[nodiscard]] bool push(Event&& event)
    {
      return events_.push(std::move(event));
    }

    /**
     * @brief Discards all pending events in the queue (consumer only).
     */
    void clear()
    {
      events_.clear();
    }

    /**
     * @brief Checks whether the queue is empty (approximate snapshot; producer or consumer only).
     */
    [[nodiscard]] bool empty() const noexcept { return events_.empty(); }

    /**
     * @brief Checks whether the queue is full (approximate snapshot; producer or consumer only).
     */
    [[nodiscard]] bool full() const noexcept { return events_.full(); }

    /**
     * @brief Returns the number of queued events (approximate snapshot; producer or consumer only).
     */
    [[nodiscard]] std::size_t size() const noexcept { return events_.size(); }

    /**
     * @brief Returns the fixed capacity of the queue.
     */
    [[nodiscard]] static constexpr std::size_t capacity() noexcept { return EventQueueSize; }

    /**
     * @brief Kernel entry point (consumer only).
     * Processes up to `max_events_per_call()` events from the queue.
     * @note Users should not call this manually; let `elib::kernel::process_all()` drive it.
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