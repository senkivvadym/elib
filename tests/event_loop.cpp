#include <catch2/catch_test_macros.hpp>
#include <array>
#include <atomic>
#include <cstdint>
#include <memory>
#include <thread>
#include <type_traits>
#include <vector>
#include <elib/event_loop.hpp>
#include <elib/config.hpp>

// specific event type for testing
struct test_event
{
  int id;
  int value;
};

TEST_CASE("elib::event_loop basic functionality", "[event_loop]")
{
  // Clear any static state if necessary, though destructors should handle cleanup
  // Setup
  elib::event_loop<test_event, 8> loop;
  int received_id  = 0;
  int received_val = 0;
  int call_count   = 0;

  auto handler = [&](const test_event& e) {
    received_id  = e.id;
    received_val = e.value;
    call_count++;
  };

  SECTION("Pushing and processing a single event")
  {
    bool pushed = loop.push({1, 100});
    REQUIRE(pushed == true);

    // Before processing
    REQUIRE(call_count == 0);

    // Process
    REQUIRE(loop.dispatch(handler) == 1);

    // After processing
    REQUIRE(call_count == 1);
    REQUIRE(received_id == 1);
    REQUIRE(received_val == 100);
  }

  SECTION("Emplacing and processing a single event")
  {
    struct constructed_event
    {
      int id;
      int value;

      constructed_event(int i, int v)
        : id(i)
        , value(v)
      {
      }
    };

    elib::event_loop<constructed_event, 8> constructed_loop;
    REQUIRE(constructed_loop.emplace(2, 200));

    int emplace_calls = 0;
    REQUIRE(constructed_loop.dispatch([&](const constructed_event& e) {
      received_id  = e.id;
      received_val = e.value;
      ++emplace_calls;
    }) == 1);
    REQUIRE(emplace_calls == 1);
    REQUIRE(received_id == 2);
    REQUIRE(received_val == 200);
  }

  SECTION("Buffer clears after processing")
  {
    REQUIRE(loop.push({1, 100}));
    REQUIRE(loop.dispatch(handler) == 1);
    REQUIRE(call_count == 1);

    // Call again - buffer should be empty, handler should not run
    REQUIRE(loop.dispatch(handler) == 0);
    REQUIRE(call_count == 1);
  }
}

TEST_CASE("elib::event_loop max events per call", "[event_loop]")
{
  elib::event_loop<int, 32> loop;
  int process_count = 0;

  auto handler = [&](const int&) {
    process_count++;
  };

  SECTION("default: up to max_event_per_call_num events per call")
  {
    const std::size_t count = elib::event::config::max_event_per_call_num + 1;
    for (std::size_t i = 0; i < count; ++i)
      REQUIRE(loop.push(static_cast<int>(i)));

    // First pass: processes up to max_event_per_call_num
    REQUIRE(loop.dispatch(handler) == elib::event::config::max_event_per_call_num);
    REQUIRE(process_count == elib::event::config::max_event_per_call_num);

    // Second pass: processes remaining event
    REQUIRE(loop.dispatch(handler) == 1);
    REQUIRE(process_count == count);
  }

  SECTION("custom: 1 event per call")
  {
    // Push 3 events
    REQUIRE(loop.push(1));
    REQUIRE(loop.push(2));
    REQUIRE(loop.push(3));

    // First pass: Should process only 1
    REQUIRE(loop.dispatch(handler, 1) == 1);
    REQUIRE(process_count == 1);

    // Second pass: Should process 2nd
    REQUIRE(loop.dispatch(handler, 1) == 1);
    REQUIRE(process_count == 2);

    // Third pass: Should process 3rd
    REQUIRE(loop.dispatch(handler, 1) == 1);
    REQUIRE(process_count == 3);
  }

  SECTION("custom: valid")
  {
    const std::size_t count = elib::event::config::max_event_per_call_num / 2;
    for (std::size_t i = 0; i < count; ++i)
      REQUIRE(loop.push(static_cast<int>(i)));

    // One pass should clear them all
    REQUIRE(loop.dispatch(handler, count) == count);
    REQUIRE(process_count == count);
  }

  SECTION("custom: zero limit processes no events")
  {
    REQUIRE(loop.push(1));
    REQUIRE(loop.dispatch(handler, 0) == 0);

    REQUIRE(process_count == 0);
    REQUIRE(loop.size() == 1);

    REQUIRE(loop.dispatch(handler) == 1);
    REQUIRE(process_count == 1);
  }

  SECTION("custom: over max_event_per_call_num processes up to limit")
  {
    const std::size_t count = elib::event::config::max_event_per_call_num + 1;
    for (std::size_t i = 0; i < count; ++i)
    {
      REQUIRE(loop.push(static_cast<int>(i)));
    }

    // dispatch does not clamp limit to max_event_per_call_num
    REQUIRE(loop.dispatch(handler, count) == count);

    REQUIRE(process_count == count);
    REQUIRE(loop.empty());
  }
}

TEST_CASE("elib::event_loop: non-copyable and non-movable", "[event_loop]")
{
  using loop_t = elib::event_loop<int, 4>;

  STATIC_REQUIRE_FALSE(std::is_copy_constructible_v<loop_t>);
  STATIC_REQUIRE_FALSE(std::is_copy_assignable_v<loop_t>);
  STATIC_REQUIRE_FALSE(std::is_move_constructible_v<loop_t>);
  STATIC_REQUIRE_FALSE(std::is_move_assignable_v<loop_t>);
}

TEST_CASE("elib::event_loop: observers and clear", "[event_loop]")
{
  elib::event_loop<int, 4> loop;
  int call_count = 0;
  auto handler   = [&](const int&) { ++call_count; };

  STATIC_REQUIRE(decltype(loop)::capacity() == 4);
  REQUIRE(loop.capacity() == 4);
  REQUIRE(loop.empty());
  REQUIRE_FALSE(loop.full());
  REQUIRE(loop.size() == 0);

  REQUIRE(loop.push(1));
  REQUIRE(loop.push(2));
  REQUIRE_FALSE(loop.empty());
  REQUIRE_FALSE(loop.full());
  REQUIRE(loop.size() == 2);

  REQUIRE(loop.push(3));
  REQUIRE(loop.push(4));
  REQUIRE(loop.full());
  REQUIRE(loop.size() == 4);
  REQUIRE_FALSE(loop.push(5));

  loop.clear();
  REQUIRE(loop.empty());
  REQUIRE_FALSE(loop.full());
  REQUIRE(loop.size() == 0);

  REQUIRE(loop.dispatch(handler) == 0);
  REQUIRE(call_count == 0);
}

TEST_CASE("elib::event_loop: event type support and per-iteration lifetime", "[event_loop]")
{
  SECTION("non-default-constructible move-only event via push(Event&&)")
  {
    struct move_only_event
    {
      std::unique_ptr<int> value;

      explicit move_only_event(int v)
        : value(std::make_unique<int>(v))
      {
      }

      move_only_event(const move_only_event&)            = delete;
      move_only_event& operator=(const move_only_event&) = delete;
      move_only_event(move_only_event&&) noexcept        = default;
      move_only_event& operator=(move_only_event&&)      = delete;
    };

    elib::event_loop<move_only_event, 4> loop;
    std::vector<int> received;
    auto handler = [&](const move_only_event& e) {
      REQUIRE(e.value != nullptr);
      received.push_back(*e.value);
    };

    REQUIRE(loop.push(move_only_event{10}));
    REQUIRE(loop.emplace(20));
    REQUIRE(loop.dispatch(handler, 4) == 2);

    REQUIRE(received.size() == 2);
    REQUIRE(received[0] == 10);
    REQUIRE(received[1] == 20);
  }

  SECTION("copy-only event")
  {
    struct copy_only_event
    {
      int value;

      explicit copy_only_event(int v)
        : value(v)
      {
      }

      copy_only_event(const copy_only_event&)            = default;
      copy_only_event& operator=(const copy_only_event&) = delete;
      copy_only_event(copy_only_event&&)                 = delete;
      copy_only_event& operator=(copy_only_event&&)      = delete;
    };

    elib::event_loop<copy_only_event, 4> loop;
    std::vector<int> received;
    auto handler = [&](const copy_only_event& e) {
      received.push_back(e.value);
    };

    const copy_only_event e1{7};
    const copy_only_event e2{9};
    REQUIRE(loop.push(e1));
    REQUIRE(loop.push(e2));
    loop.dispatch(handler, 4);

    REQUIRE(received.size() == 2);
    REQUIRE(received[0] == 7);
    REQUIRE(received[1] == 9);
  }

  SECTION("each event is destroyed before the next iteration handler runs")
  {
    static int alive_count = 0;
    alive_count            = 0;

    struct lifetime_event
    {
      int id;

      explicit lifetime_event(int i)
        : id(i)
      {
        ++alive_count;
      }

      lifetime_event(const lifetime_event& other)
        : id(other.id)
      {
        ++alive_count;
      }

      lifetime_event(lifetime_event&& other) noexcept
        : id(other.id)
      {
        ++alive_count;
      }

      lifetime_event& operator=(const lifetime_event&) = delete;
      lifetime_event& operator=(lifetime_event&&)      = delete;

      ~lifetime_event()
      {
        --alive_count;
      }
    };

    elib::event_loop<lifetime_event, 4> loop;
    std::vector<int> alive_during_handler;
    auto handler = [&](const lifetime_event&) {
      alive_during_handler.push_back(alive_count);
    };

    REQUIRE(loop.push(lifetime_event{1}));
    REQUIRE(loop.push(lifetime_event{2}));
    REQUIRE(alive_count == 2);

    loop.dispatch(handler, 4);

    // First handler: local pending (1) + queued event 2 (1) = 2 alive.
    // Second handler: event 1 was already destroyed, only local pending (1) is alive.
    REQUIRE(alive_during_handler.size() == 2);
    REQUIRE(alive_during_handler[0] == 2);
    REQUIRE(alive_during_handler[1] == 1);
    REQUIRE(alive_count == 0);
  }
}

TEST_CASE("elib::event_loop: concurrent single-producer single-consumer", "[event_loop]")
{
  struct payload_event
  {
    std::uint32_t seq;
    std::array<std::uint8_t, 16> data;
  };

  constexpr std::uint32_t iterations = 20000;
  std::atomic<bool> start{false};
  std::atomic<bool> stop{false};

  elib::event_loop<payload_event, 16> loop;

  std::uint32_t expected_seq = 0;
  std::uint32_t consumed     = 0;
  bool test_ok               = true;

  auto handler = [&](const payload_event& e) {
    if (e.seq != expected_seq)
    {
      test_ok = false;
      stop.store(true, std::memory_order_release);
      return;
    }

    for (std::uint32_t i = 0; i < e.data.size(); ++i)
    {
      if (e.data[i] != static_cast<std::uint8_t>((expected_seq * 31u + i) & 0xFFu))
      {
        test_ok = false;
        stop.store(true, std::memory_order_release);
        return;
      }
    }

    ++expected_seq;
    ++consumed;
  };

  std::uint32_t produced = 0;
  std::thread producer{[&]() {
    while (!start.load(std::memory_order_acquire))
      std::this_thread::yield();

    for (std::uint32_t seq = 0; seq < iterations; ++seq)
    {
      payload_event event{seq, {}};
      for (std::uint32_t i = 0; i < event.data.size(); ++i)
        event.data[i] = static_cast<std::uint8_t>((seq * 31u + i) & 0xFFu);

      while (!loop.push(event))
      {
        if (stop.load(std::memory_order_relaxed))
          return;
        std::this_thread::yield();
      }
      ++produced;
    }
  }};

  std::size_t dispatched_total = 0;
  start.store(true, std::memory_order_release);
  while (consumed < iterations && !stop.load(std::memory_order_acquire))
  {
    dispatched_total += loop.dispatch(handler, 4);
  }
  stop.store(true, std::memory_order_release);
  producer.join();

  REQUIRE(test_ok);
  REQUIRE(produced == iterations);
  REQUIRE(consumed == iterations);
  REQUIRE(dispatched_total == iterations);
  REQUIRE(loop.empty());
  REQUIRE(loop.size() == 0);
}