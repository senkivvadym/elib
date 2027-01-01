#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <type_traits>
#include <vector>
#include <elib/event_loop.hpp>
#include <elib/task.hpp>

namespace
{
  struct recording_task
  {
    int id;
    std::vector<int>& log;
    int calls = 0;

    void operator()()
    {
      ++calls;
      log.push_back(id);
    }
  };

  struct const_task
  {
    mutable int calls = 0;

    void operator()() const
    {
      ++calls;
    }
  };
}

TEST_CASE("elib::static_task_pool: capacity and assignment traits", "[task]")
{
  std::vector<int> log;
  recording_task t1{1, log};
  recording_task t2{2, log};

  elib::static_task_pool single{t1};
  STATIC_REQUIRE(decltype(single)::capacity() == 1);
  REQUIRE(single.capacity() == 1);

  elib::static_task_pool multi{t1, t2, []() {}};
  STATIC_REQUIRE(decltype(multi)::capacity() == 3);
  REQUIRE(multi.capacity() == 3);

  using pool_t = decltype(multi);
  STATIC_REQUIRE_FALSE(std::is_copy_assignable_v<pool_t>);
  STATIC_REQUIRE_FALSE(std::is_move_assignable_v<pool_t>);
}

TEST_CASE("elib::static_task_pool: process_all runs every task in order", "[task]")
{
  std::vector<int> log;
  recording_task t1{1, log};
  recording_task t2{2, log};
  recording_task t3{3, log};

  elib::static_task_pool pool{t1, t2, t3};

  pool.process_all();
  REQUIRE(log == std::vector<int>{1, 2, 3});
  REQUIRE(t1.calls == 1);
  REQUIRE(t2.calls == 1);
  REQUIRE(t3.calls == 1);

  pool.process_all();
  REQUIRE(log == std::vector<int>{1, 2, 3, 1, 2, 3});
}

TEST_CASE("elib::static_task_pool: process_next round-robin and wrap-around", "[task]")
{
  std::vector<int> log;
  recording_task t1{1, log};
  recording_task t2{2, log};
  recording_task t3{3, log};

  elib::static_task_pool pool{t1, t2, t3};

  pool.process_next();
  REQUIRE(log == std::vector<int>{1});

  pool.process_next();
  REQUIRE(log == std::vector<int>{1, 2});

  // process_all should not disturb the round-robin cursor
  pool.process_all();
  REQUIRE(log == std::vector<int>{1, 2, 1, 2, 3});

  pool.process_next();
  REQUIRE(log == std::vector<int>{1, 2, 1, 2, 3, 3});

  // Wraps back to index 0
  pool.process_next();
  REQUIRE(log == std::vector<int>{1, 2, 1, 2, 3, 3, 1});
}

TEST_CASE("elib::static_task_pool: single task pool", "[task]")
{
  std::vector<int> log;
  recording_task t1{7, log};

  elib::static_task_pool pool{t1};

  pool.process_next();
  pool.process_next();
  REQUIRE(log == std::vector<int>{7, 7});
  REQUIRE(t1.calls == 2);
}

TEST_CASE("elib::static_task_pool: non-owning lvalues, const lvalues, and owning rvalues", "[task]")
{
  std::vector<int> log;
  recording_task lval{1, log};
  const const_task c_lval{};
  int lambda_runs = 0;

  elib::static_task_pool pool{
    lval,
    c_lval,
    [&log, &lambda_runs, local = 10]() mutable {
      ++lambda_runs;
      log.push_back(local++);
    }};

  pool.process_all();
  REQUIRE(lval.calls == 1);
  REQUIRE(c_lval.calls == 1);
  REQUIRE(lambda_runs == 1);
  REQUIRE(log == std::vector<int>{1, 10});

  pool.process_all();
  REQUIRE(lval.calls == 2);
  REQUIRE(c_lval.calls == 2);
  REQUIRE(lambda_runs == 2);
  REQUIRE(log == std::vector<int>{1, 10, 1, 11});
}

TEST_CASE("elib::static_task_pool: explicit reference template arguments", "[task]")
{
  std::vector<int> log;
  recording_task t1{1, log};
  recording_task t2{2, log};

  elib::static_task_pool<recording_task&, recording_task&> pool{t1, t2};

  pool.process_next();
  pool.process_next();
  REQUIRE(log == std::vector<int>{1, 2});
}

TEST_CASE("elib::static_task_pool: composition with event_loop", "[task][event_loop]")
{
  elib::event_loop<int, 8> loop;
  std::vector<int> received;
  int other_calls = 0;

  elib::static_task_pool pool{
    [&]() {
      loop.dispatch([&](int value) { received.push_back(value); }, 2);
    },
    [&]() { ++other_calls; }};

  REQUIRE(loop.push(10));
  REQUIRE(loop.push(20));
  REQUIRE(loop.push(30));

  pool.process_next();
  REQUIRE(received == std::vector<int>{10, 20});
  REQUIRE(other_calls == 0);

  pool.process_next();
  REQUIRE(other_calls == 1);

  pool.process_next();
  REQUIRE(received == std::vector<int>{10, 20, 30});
}
