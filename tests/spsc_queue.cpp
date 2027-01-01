#include <catch2/catch_test_macros.hpp>
#include <elib/spsc_queue.hpp>

#include <array>
#include <atomic>
#include <cstdint>
#include <memory>
#include <thread>
#include <type_traits>
#include <vector>

TEST_CASE("elib::spsc_queue: default state", "[spsc_queue]")
{
  elib::spsc_queue<int, 1> queue;

  REQUIRE(queue.empty());
  REQUIRE_FALSE(queue.full());
  REQUIRE(queue.size() == 0);
  REQUIRE(queue.front() == nullptr);
  REQUIRE(queue.pop() == false);
  REQUIRE(queue.capacity() == 1);
}

TEST_CASE("elib::spsc_queue: basic FIFO", "[spsc_queue]")
{
  elib::spsc_queue<int, 4> queue;

  SECTION("push + pop")
  {
    REQUIRE(queue.push(1));
    REQUIRE(queue.front());
    REQUIRE(*(queue.front()) == 1);

    REQUIRE(queue.push(2));
    REQUIRE(queue.push(3));
    REQUIRE(queue.push(4));
    REQUIRE_FALSE(queue.push(5));

    REQUIRE(queue.front());
    REQUIRE(*(queue.front()) == 1);

    int popped = 0;
    REQUIRE(queue.pop(popped));
    REQUIRE(popped == 1);

    REQUIRE(queue.pop(popped));
    REQUIRE(popped == 2);

    REQUIRE(queue.pop(popped));
    REQUIRE(popped == 3);

    REQUIRE(queue.pop(popped));
    REQUIRE(popped == 4);

    REQUIRE_FALSE(queue.pop(popped));
    REQUIRE(popped == 4);
  }
}

TEST_CASE("elib::spsc_queue: full", "[spsc_queue]")
{
  elib::spsc_queue<int, 4> queue;

  for (std::uint32_t i = 0; i < queue.capacity(); i++)
  {
    REQUIRE(queue.push(static_cast<int>(i)));
  }
  REQUIRE(queue.full());

  queue.pop();
  REQUIRE_FALSE(queue.full());
}

TEST_CASE("elib::spsc_queue: empty", "[spsc_queue]")
{
  elib::spsc_queue<char, 8> queue;

  SECTION("empty after push")
  {
    REQUIRE(queue.push(0));
    REQUIRE_FALSE(queue.empty());

    REQUIRE(queue.pop());
    REQUIRE(queue.empty());
  }

  SECTION("empty on full")
  {
    for (std::uint32_t i = 0; i < queue.capacity(); i++)
    {
      REQUIRE(queue.push(static_cast<char>(i)));
    }
    REQUIRE_FALSE(queue.empty());

    for (std::uint32_t i = 0; i < queue.capacity(); i++)
    {
      REQUIRE(queue.pop());
    }
    REQUIRE(queue.empty());
  }
}

TEST_CASE("elib::spsc_queue: size", "[spsc_queue]")
{
  elib::spsc_queue<unsigned short, 16> queue;

  SECTION("after push")
  {
    REQUIRE(queue.push(99));
    REQUIRE(queue.size() == 1);
    REQUIRE(queue.pop());
    REQUIRE(queue.size() == 0);
  }

  SECTION("at full")
  {
    for (std::uint32_t i = 1; i <= queue.capacity(); i++)
    {
      REQUIRE(queue.push(static_cast<unsigned short>(i)));
      REQUIRE(queue.size() == i);
    }
    REQUIRE(queue.size() == queue.capacity());

    for (std::uint32_t i = 1; i <= queue.capacity(); i++)
    {
      REQUIRE(queue.pop());
      REQUIRE(queue.size() == (queue.capacity() - i));
    }
    REQUIRE(queue.size() == 0);
  }
}

TEST_CASE("elib::spsc_queue: clear", "[spsc_queue]")
{
  elib::spsc_queue<double, 32> queue;

  SECTION("after push")
  {
    REQUIRE(queue.push(10.24));
    REQUIRE(queue.size() == 1);
    queue.clear();
    REQUIRE(queue.size() == 0);
    REQUIRE(queue.empty());
  }

  SECTION("at full")
  {
    for (std::uint32_t i = 1; i <= queue.capacity(); i++)
    {
      REQUIRE(queue.push(static_cast<double>(i)));
    }
    REQUIRE(queue.size() == queue.capacity());

    queue.clear();
    REQUIRE(queue.size() == 0);
    REQUIRE(queue.empty());
  }

  SECTION("push and pop after clear")
  {
    REQUIRE(queue.push(1.0));
    REQUIRE(queue.push(2.0));
    REQUIRE(queue.push(3.0));
    queue.clear();

    REQUIRE(queue.empty());
    REQUIRE(queue.front() == nullptr);
    REQUIRE_FALSE(queue.pop());

    REQUIRE(queue.push(42.5));
    REQUIRE(queue.size() == 1);
    REQUIRE(queue.front() != nullptr);
    REQUIRE(*queue.front() == 42.5);

    double out = 0.0;
    REQUIRE(queue.pop(out));
    REQUIRE(out == 42.5);
    REQUIRE(queue.empty());
  }
}

TEST_CASE("elib::spsc_queue: wrap-around", "[spsc_queue]")
{
  SECTION("iteration")
  {
    elib::spsc_queue<int, 4> queue;
    for (std::uint32_t i = 0; i < queue.capacity(); i++)
    {
      REQUIRE(queue.push(static_cast<int>(i)));
    }
    REQUIRE(queue.size() == queue.capacity());

    for (int i = 0; i < 32; i++)
    {
      int popped = -1;
      REQUIRE(queue.pop(popped));
      REQUIRE(popped == i);
      REQUIRE(queue.push(i + static_cast<int>(queue.capacity())));
      REQUIRE(queue.size() == queue.capacity());
    }

    for (int expected = 32; expected < 36; expected++)
    {
      int popped = -1;
      REQUIRE(queue.pop(popped));
      REQUIRE(popped == expected);
    }
    REQUIRE(queue.empty());
  }

  SECTION("capacity=1")
  {
    elib::spsc_queue<short, 1> queue;

    for (short i = 0; i < 16; i++)
    {
      REQUIRE(queue.push(i));
      REQUIRE(queue.full());
      REQUIRE_FALSE(queue.push(static_cast<short>(i + 1)));

      short popped = -1;
      REQUIRE(queue.pop(popped));
      REQUIRE(popped == i);
      REQUIRE(queue.empty());
    }
  }
}

TEST_CASE("elib::spsc_queue: front and const front", "[spsc_queue]")
{
  elib::spsc_queue<int, 4> queue;
  const auto& cqueue = queue;

  REQUIRE(cqueue.front() == nullptr);

  const int first  = 10;
  const int second = 20;
  REQUIRE(queue.push(first));
  REQUIRE(queue.push(second));

  REQUIRE(queue.front() != nullptr);
  REQUIRE(*queue.front() == 10);
  REQUIRE(cqueue.front() != nullptr);
  REQUIRE(*cqueue.front() == 10);

  // In-place mutation via non-const front()
  *queue.front() = 15;
  REQUIRE(*cqueue.front() == 15);

  REQUIRE(queue.pop());
  REQUIRE(cqueue.front() != nullptr);
  REQUIRE(*cqueue.front() == 20);

  REQUIRE(queue.pop());
  REQUIRE(cqueue.front() == nullptr);
  REQUIRE(queue.empty());
}

TEST_CASE("elib::spsc_queue: emplace and frame payload", "[spsc_queue]")
{
  struct can_fd_frame
  {
    std::uint32_t id{0};
    std::uint8_t len{0};
    std::array<std::uint8_t, 64> data{};

    can_fd_frame() = default;
    can_fd_frame(std::uint32_t frame_id, std::uint8_t frame_len, std::uint8_t fill_byte)
      : id{frame_id}
      , len{frame_len}
    {
      data.fill(fill_byte);
    }
  };

  elib::spsc_queue<can_fd_frame, 4> queue;

  REQUIRE(queue.emplace(0x123U, std::uint8_t{64}, std::uint8_t{0xAA}));
  REQUIRE(queue.emplace(0x456U, std::uint8_t{8}, std::uint8_t{0x55}));
  REQUIRE(queue.size() == 2);

  const auto* frame = queue.front();
  REQUIRE(frame != nullptr);
  REQUIRE(frame->id == 0x123U);
  REQUIRE(frame->len == 64);
  REQUIRE(frame->data[0] == 0xAA);
  REQUIRE(frame->data[63] == 0xAA);
  REQUIRE(queue.pop());

  can_fd_frame out{};
  REQUIRE(queue.pop(out));
  REQUIRE(out.id == 0x456U);
  REQUIRE(out.len == 8);
  REQUIRE(out.data[0] == 0x55);
  REQUIRE(queue.empty());
}

TEST_CASE("elib::spsc_queue: move-only type", "[spsc_queue]")
{
  elib::spsc_queue<std::unique_ptr<int>, 4> queue;

  REQUIRE(queue.push(std::make_unique<int>(7)));
  REQUIRE(queue.emplace(new int{42}));
  REQUIRE(queue.size() == 2);

  REQUIRE(queue.front() != nullptr);
  REQUIRE(**queue.front() == 7);

  std::unique_ptr<int> out;
  REQUIRE(queue.pop(out));
  REQUIRE(out != nullptr);
  REQUIRE(*out == 7);

  REQUIRE(queue.pop(out));
  REQUIRE(out != nullptr);
  REQUIRE(*out == 42);
  REQUIRE(queue.empty());
}

TEST_CASE("elib::spsc_queue: non-copyable and non-movable", "[spsc_queue]")
{
  using queue_t = elib::spsc_queue<int, 4>;

  STATIC_REQUIRE_FALSE(std::is_copy_constructible_v<queue_t>);
  STATIC_REQUIRE_FALSE(std::is_copy_assignable_v<queue_t>);
  STATIC_REQUIRE_FALSE(std::is_move_constructible_v<queue_t>);
  STATIC_REQUIRE_FALSE(std::is_move_assignable_v<queue_t>);
}

template<std::uint32_t Capacity>
void run_stress(std::uint32_t iterations)
{
  struct test_data
  {
    std::uint32_t seq;
    std::array<std::uint8_t, 64> data;
  };

  auto data_generator = [](std::uint32_t seq) {
    test_data data{seq};
    for (std::uint32_t i = 0; i < data.data.size(); i++)
    {
      data.data[i] = static_cast<std::uint8_t>((seq * 31u + i) & 0xFFu);
    }

    return data;
  };

  auto data_validator = [](std::uint32_t expected_seq, const test_data& data) {
    if (data.seq != expected_seq)
      return false;

    for (std::uint32_t i = 0; i < data.data.size(); i++)
    {
      if (data.data[i] != static_cast<std::uint8_t>((expected_seq * 31u + i) & 0xFFu))
      {
        return false;
      }
    }

    return true;
  };

  std::atomic<bool> start{false};
  std::atomic<bool> stop{false};
  elib::spsc_queue<test_data, Capacity> queue;
  bool test_ok           = true;
  std::uint32_t produced = 0;
  std::uint32_t consumed = 0;

  std::thread producer{[&]() {
    while (!start.load(std::memory_order_acquire))
    {
      std::this_thread::yield();
      continue;
    }

    for (std::uint32_t seq = 0; seq < iterations; ++seq)
    {
      const auto tdata = data_generator(seq);

      while (!queue.push(tdata))
      {
        if (stop.load(std::memory_order_relaxed))
          return;
      }
      ++produced;
    }
  }};

  std::thread consumer{[&]() {
    while (!start.load(std::memory_order_acquire))
    {
      std::this_thread::yield();
      continue;
    }

    test_data out{};
    for (std::uint32_t seq = 0; seq < iterations; ++seq)
    {
      while (!queue.pop(out))
      {
        if (stop.load(std::memory_order_relaxed))
          return;
      }

      ++consumed;
      if (!data_validator(seq, out))
      {
        test_ok = false;
        break;
      }
    }
    stop.store(true, std::memory_order_release);
  }};

  start.store(true, std::memory_order_release);
  consumer.join();
  producer.join();

  REQUIRE(test_ok);
  REQUIRE(produced == iterations);
  REQUIRE(consumed == iterations);
  REQUIRE(queue.empty());
  REQUIRE(queue.size() == 0);
  REQUIRE(queue.front() == nullptr);
}

TEST_CASE("elib::spsc_queue: wrap-around stress test", "[spsc_queue]")
{
  SECTION("capacity=1")
  {
    run_stress<1>(250000);
  }

  SECTION("capacity=4")
  {
    run_stress<4>(125000);
  }

  SECTION("capacity=8")
  {
    run_stress<8>(100000);
  }
}

struct lifetime_log
{
  std::uint32_t constructed{0};
  std::uint32_t destroyed{0};
  std::vector<std::uint32_t> destroyed_ids{};
};

struct tracked_item
{
  std::uint32_t id;
  lifetime_log* log;

  tracked_item() = delete;

  tracked_item(std::uint32_t item_id, lifetime_log* item_log)
    : id{item_id}
    , log{item_log}
  {
    ++log->constructed;
  }

  tracked_item(const tracked_item& other)
    : id{other.id}
    , log{other.log}
  {
    ++log->constructed;
  }

  tracked_item(tracked_item&& other) noexcept
    : id{other.id}
    , log{other.log}
  {
    ++log->constructed;
  }

  tracked_item& operator=(const tracked_item& other) = default;
  tracked_item& operator=(tracked_item&& other) noexcept = default;

  ~tracked_item()
  {
    ++log->destroyed;
    log->destroyed_ids.push_back(id);
  }
};

struct copy_only_item
{
  int value{0};

  copy_only_item() = default;
  explicit copy_only_item(int v)
    : value{v}
  {
  }

  copy_only_item(const copy_only_item&)            = default;
  copy_only_item& operator=(const copy_only_item&) = default;
  copy_only_item(copy_only_item&&)                 = delete;
  copy_only_item& operator=(copy_only_item&&)      = delete;
};

TEST_CASE("elib::spsc_queue: object lifetime and non-trivial types", "[spsc_queue]")
{
  STATIC_REQUIRE_FALSE(std::is_default_constructible_v<tracked_item>);
  STATIC_REQUIRE_FALSE(std::is_trivially_destructible_v<tracked_item>);
  STATIC_REQUIRE_FALSE(std::is_move_assignable_v<copy_only_item>);

  SECTION("default construction creates zero elements")
  {
    lifetime_log log{};
    {
      elib::spsc_queue<tracked_item, 4> queue;
      REQUIRE(queue.empty());
      REQUIRE(log.constructed == 0);
      REQUIRE(log.destroyed == 0);
    }
    REQUIRE(log.constructed == 0);
    REQUIRE(log.destroyed == 0);
  }

  SECTION("destructor on pop and pop(out)")
  {
    lifetime_log log{};
    {
      elib::spsc_queue<tracked_item, 4> queue;
      REQUIRE(queue.emplace(1u, &log));
      REQUIRE(queue.emplace(2u, &log));
      REQUIRE(log.constructed == 2);
      REQUIRE(log.destroyed == 0);

      REQUIRE(queue.pop());
      REQUIRE(log.destroyed == 1);
      REQUIRE(log.destroyed_ids == std::vector<std::uint32_t>{1u});

      tracked_item out{99u, &log};
      REQUIRE(queue.pop(out));
      REQUIRE(out.id == 2u);
      REQUIRE(log.destroyed == 2);
      REQUIRE(log.destroyed_ids == std::vector<std::uint32_t>{1u, 2u});
    }
    REQUIRE(log.constructed == log.destroyed);
  }

  SECTION("destructor on multi-element clear including wrap-around")
  {
    lifetime_log log{};
    {
      elib::spsc_queue<tracked_item, 4> queue;
      REQUIRE(queue.emplace(1u, &log));
      REQUIRE(queue.emplace(2u, &log));
      REQUIRE(queue.pop()); // advance read_idx_ so subsequent pushes wrap around
      REQUIRE(queue.emplace(3u, &log));
      REQUIRE(queue.emplace(4u, &log));
      REQUIRE(queue.emplace(5u, &log));
      REQUIRE(queue.full());

      log.destroyed_ids.clear();
      queue.clear();

      REQUIRE(queue.empty());
      REQUIRE(log.destroyed_ids == std::vector<std::uint32_t>{2u, 3u, 4u, 5u});

      // Verify reuse after clear
      REQUIRE(queue.emplace(6u, &log));
      REQUIRE(queue.front() != nullptr);
      REQUIRE(queue.front()->id == 6u);
    }
    REQUIRE(log.constructed == log.destroyed);
    REQUIRE(log.destroyed_ids.back() == 6u);
  }

  SECTION("elements destroyed in FIFO order on queue destruction")
  {
    lifetime_log log{};
    {
      elib::spsc_queue<tracked_item, 4> queue;
      REQUIRE(queue.emplace(10u, &log));
      REQUIRE(queue.emplace(20u, &log));
      REQUIRE(queue.emplace(30u, &log));
      REQUIRE(log.constructed == 3);
      REQUIRE(log.destroyed == 0);
    }
    REQUIRE(log.destroyed == 3);
    REQUIRE(log.destroyed_ids == std::vector<std::uint32_t>{10u, 20u, 30u});
  }

  SECTION("copy-only type pop(out) fallback")
  {
    elib::spsc_queue<copy_only_item, 2> queue;
    const copy_only_item a{11};
    REQUIRE(queue.push(a));
    REQUIRE(queue.emplace(22));

    copy_only_item out{};
    REQUIRE(queue.pop(out));
    REQUIRE(out.value == 11);
    REQUIRE(queue.pop(out));
    REQUIRE(out.value == 22);
    REQUIRE(queue.empty());
  }
}

TEST_CASE("elib::spsc_queue: concurrent zero-copy front + pop stress test", "[spsc_queue]")
{
  struct test_data
  {
    std::uint32_t seq;
    std::array<std::uint8_t, 64> data;
  };

  constexpr std::uint32_t iterations = 150000;
  std::atomic<bool> start{false};
  std::atomic<bool> stop{false};
  elib::spsc_queue<test_data, 4> queue;
  bool test_ok           = true;
  std::uint32_t produced = 0;
  std::uint32_t consumed = 0;

  std::thread producer{[&]() {
    while (!start.load(std::memory_order_acquire))
    {
      std::this_thread::yield();
    }

    for (std::uint32_t seq = 0; seq < iterations; ++seq)
    {
      test_data frame{seq, {}};
      for (std::uint32_t i = 0; i < frame.data.size(); ++i)
      {
        frame.data[i] = static_cast<std::uint8_t>((seq * 31u + i) & 0xFFu);
      }

      while (!queue.push(frame))
      {
        if (stop.load(std::memory_order_relaxed))
          return;
      }
      ++produced;
    }
  }};

  std::thread consumer{[&]() {
    while (!start.load(std::memory_order_acquire))
    {
      std::this_thread::yield();
    }

    for (std::uint32_t seq = 0; seq < iterations; ++seq)
    {
      const test_data* frame = nullptr;
      while ((frame = queue.front()) == nullptr)
      {
        if (stop.load(std::memory_order_relaxed))
          return;
      }

      bool valid = (frame->seq == seq);
      for (std::uint32_t i = 0; valid && i < frame->data.size(); ++i)
      {
        if (frame->data[i] != static_cast<std::uint8_t>((seq * 31u + i) & 0xFFu))
          valid = false;
      }

      if (!valid || !queue.pop())
      {
        test_ok = false;
        break;
      }
      ++consumed;
    }
    stop.store(true, std::memory_order_release);
  }};

  start.store(true, std::memory_order_release);
  consumer.join();
  producer.join();

  REQUIRE(test_ok);
  REQUIRE(produced == iterations);
  REQUIRE(consumed == iterations);
  REQUIRE(queue.empty());
}

TEST_CASE("elib::spsc_queue: concurrent clear stress test", "[spsc_queue]")
{
  struct test_data
  {
    std::uint32_t seq;
    std::array<std::uint8_t, 64> data;
  };

  constexpr std::uint32_t iterations = 150000;
  std::atomic<bool> start{false};
  std::atomic<bool> producer_done{false};
  std::atomic<bool> stop{false};
  elib::spsc_queue<test_data, 8> queue;
  bool test_ok            = true;
  std::uint32_t popped    = 0;
  std::uint32_t clears    = 0;

  std::thread producer{[&]() {
    while (!start.load(std::memory_order_acquire))
    {
      std::this_thread::yield();
    }

    for (std::uint32_t seq = 1; seq <= iterations; ++seq)
    {
      test_data frame{seq, {}};
      for (std::uint32_t i = 0; i < frame.data.size(); ++i)
      {
        frame.data[i] = static_cast<std::uint8_t>((seq * 31u + i) & 0xFFu);
      }

      while (!queue.push(frame))
      {
        if (stop.load(std::memory_order_relaxed))
          return;
      }
    }
    producer_done.store(true, std::memory_order_release);
  }};

  std::thread consumer{[&]() {
    while (!start.load(std::memory_order_acquire))
    {
      std::this_thread::yield();
    }

    std::uint32_t last_seq = 0;
    test_data out{};
    while (!producer_done.load(std::memory_order_acquire) || !queue.empty())
    {
      if (queue.size() > queue.capacity())
      {
        test_ok = false;
        break;
      }

      if ((popped & 0xFFu) == 0x7Fu)
      {
        queue.clear();
        ++clears;
      }

      if (queue.pop(out))
      {
        ++popped;
        if (out.seq <= last_seq)
        {
          test_ok = false;
          break;
        }
        for (std::uint32_t i = 0; i < out.data.size(); ++i)
        {
          if (out.data[i] != static_cast<std::uint8_t>((out.seq * 31u + i) & 0xFFu))
          {
            test_ok = false;
            break;
          }
        }
        if (!test_ok)
          break;
        last_seq = out.seq;
      }
    }
    stop.store(true, std::memory_order_release);
  }};

  start.store(true, std::memory_order_release);
  consumer.join();
  producer.join();

  REQUIRE(test_ok);
  REQUIRE(popped > 0);
  REQUIRE(clears > 0);
  REQUIRE(queue.empty());
}