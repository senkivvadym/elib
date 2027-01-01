#include <catch2/catch_test_macros.hpp>

#include <array>

#include <elib/optional.hpp>
#include <elib/expected.hpp>
#include <elib/span.hpp>
#include <elib/function_ref.hpp>
#include <elib/inplace_function.hpp>
#include <elib/inplace_vector.hpp>
#include <elib/algorithm.hpp>
#include <algorithm>
#include <type_traits>

TEST_CASE("elib::span availble & compiles", "[external]")
{
  std::array<int, 10> array{};
  elib::span<int> span(array);

  REQUIRE(span.size() == array.size());
}

TEST_CASE("elib::optional availble & compiles", "[external]")
{
  elib::optional<int> optional{};
  REQUIRE_FALSE(optional.has_value());

  optional = 1;
  REQUIRE(optional.has_value());
}

TEST_CASE("elib::expected availble & compiles", "[external]")
{
  elib::expected<int, double> expected{1};
  REQUIRE(expected.has_value());
  REQUIRE(expected);

  expected = elib::unexpected<double>{3.14};
  REQUIRE_FALSE(expected);
  REQUIRE_FALSE(expected.has_value());
}

TEST_CASE("elib::function_ref availble & compiles", "[external]")
{
  const auto callback = [](int& i) { i++; };

  elib::function_ref<void(int&)> function{callback};

  int number = 0;
  function(number);
  REQUIRE(number == 1);
}

TEST_CASE("elib::inplace_function availble & compiles", "[external]")
{
  const auto callback = [](int& i) { i++; };

  elib::inplace_function<void(int&), 4> function{callback};

  int number = 0;
  function(number);
  REQUIRE(number == 1);
}

TEST_CASE("elib::inplace_vector available & compiles", "[external]")
{
  elib::inplace_vector<int, 4> vec;
  REQUIRE(vec.empty());
  REQUIRE(vec.capacity() == 4);

  vec.push_back(1);
  vec.emplace_back(2);
  vec.push_back(3);
  REQUIRE(vec.size() == 3);
  REQUIRE(vec.front() == 1);
  REQUIRE(vec.back() == 3);

  vec.erase(vec.begin() + 1);
  REQUIRE(vec.size() == 2);
  REQUIRE(vec[0] == 1);
  REQUIRE(vec[1] == 3);
}

TEST_CASE("elib SG14 algorithm aliases available & compile", "[external]")
{
  SECTION("unstable_remove and unstable_remove_if")
  {
    std::array<int, 5> arr{1, 2, 3, 2, 4};
    auto new_end = elib::unstable_remove(arr.begin(), arr.end(), 2);
    REQUIRE(new_end - arr.begin() == 3);
    REQUIRE(std::count(arr.begin(), new_end, 2) == 0);

    auto odd_end = elib::unstable_remove_if(arr.begin(), new_end, [](int v) { return (v % 2) != 0; });
    REQUIRE(odd_end - arr.begin() == 1);
    REQUIRE(*arr.begin() == 4);
  }

  SECTION("destroy")
  {
    struct tracker
    {
      int* destroyed;
      explicit tracker(int* d)
        : destroyed(d)
      {
      }
      ~tracker()
      {
        if (destroyed != nullptr)
        {
          ++(*destroyed);
        }
      }
    };

    int destroyed_count = 0;
    std::aligned_storage_t<sizeof(tracker), alignof(tracker)> raw[2];
    auto* items = reinterpret_cast<tracker*>(raw);

    ::new (static_cast<void*>(items + 0)) tracker(&destroyed_count);
    ::new (static_cast<void*>(items + 1)) tracker(&destroyed_count);

    elib::destroy(items, items + 2);
    REQUIRE(destroyed_count == 2);
  }
}
