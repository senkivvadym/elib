#include <catch2/catch_test_macros.hpp>
#include <elib/circular_buffer.hpp>
#include <algorithm>
#include <iterator>
#include <vector>

TEST_CASE("elib::circular_buffer: Default construction", "[circular_buffer]") {
    elib::circular_buffer<int, 4> buf;

    REQUIRE(buf.empty());
    REQUIRE_FALSE(buf.full());
    REQUIRE(buf.size() == 0);
    REQUIRE(buf.capacity() == 4);
}

TEST_CASE("elib::circular_buffer: Push and pop elements", "[circular_buffer]") {
    elib::circular_buffer<int, 4> buf;

    REQUIRE(buf.push_back(1));
    REQUIRE(buf.push_back(2));
    REQUIRE(buf.push_back(3));

    REQUIRE(buf.size() == 3);
    REQUIRE(buf.front() == 1);
    REQUIRE(buf.back() == 3);

    REQUIRE(buf.pop_front());
    REQUIRE(buf.front() == 2);
    REQUIRE(buf.size() == 2);
}

TEST_CASE("elib::circular_buffer: Push until full", "[circular_buffer]") {
    elib::circular_buffer<int, 3> buf;

    REQUIRE(buf.push_back(10));
    REQUIRE(buf.push_back(20));
    REQUIRE(buf.push_back(30));

    REQUIRE(buf.full());
    REQUIRE_FALSE(buf.push_back(40)); // should fail

    REQUIRE(buf.front() == 10);
    REQUIRE(buf.back() == 30);
}

TEST_CASE("elib::circular_buffer: Push over old elements", "[circular_buffer]") {
    elib::circular_buffer<int, 3> buf;

    buf.push_back(1);
    buf.push_back(2);
    buf.push_back(3);

    REQUIRE(buf.full());

    buf.push_over(4); // should overwrite oldest element
    REQUIRE(buf.size() == 3);
    REQUIRE(buf.front() == 2);
    REQUIRE(buf.back() == 4);
}

TEST_CASE("elib::circular_buffer: Iterator traversal works", "[circular_buffer]") {
    elib::circular_buffer<int, 5> buf;

    buf.push_back(1);
    buf.push_back(2);
    buf.push_back(3);

    std::vector<int> values;
    std::copy(buf.begin(), buf.end(), std::back_inserter(values));

    REQUIRE(values == std::vector<int>{1, 2, 3});
}

TEST_CASE("elib::circular_buffer: Iterator wrap-around works", "[circular_buffer]") {
    elib::circular_buffer<int, 5> buf;

    buf.push_back(10);
    buf.push_back(20);
    buf.push_back(30);
    buf.pop_front(); // remove 10
    buf.pop_front(); // remove 20

    buf.push_back(40);
    buf.push_back(50);
    buf.push_back(60);
    buf.push_back(70);

    std::vector<int> values;
    std::copy(buf.begin(), buf.end(), std::back_inserter(values));

    REQUIRE(values == std::vector<int>{30, 40, 50, 60, 70});
}

TEST_CASE("elib::circular_buffer: Initializer list construction", "[circular_buffer]") {
    elib::circular_buffer<int, 5> buf{1, 2, 3};

    REQUIRE(buf.size() == 3);
    REQUIRE(buf.front() == 1);
    REQUIRE(buf.back() == 3);
}

TEST_CASE("elib::circular_buffer: Array construction", "[circular_buffer]") {
    int arr[] = {10, 20, 30};
    elib::circular_buffer<int, 5> buf(arr);

    REQUIRE(buf.size() == 3);
    REQUIRE(buf.front() == 10);
    REQUIRE(buf.back() == 30);
}

TEST_CASE("elib::circular_buffer: Move semantics", "[circular_buffer]") {
    elib::circular_buffer<int, 5> buf;
    buf.push_back(1);
    buf.push_back(2);

    elib::circular_buffer<int, 5> buf2 = std::move(buf);

    REQUIRE(buf2.size() == 2);
    REQUIRE(buf2.front() == 1);
    REQUIRE(buf2.back() == 2);
}

TEST_CASE("elib::circular_buffer: std::next works", "[circular_buffer]") {
    elib::circular_buffer<int, 5> buf;
    buf.push_back(100);
    buf.push_back(200);
    buf.push_back(300);

    auto it = std::next(buf.begin(), 1);
    REQUIRE(*it == 200);
}

TEST_CASE("elib::circular_buffer: pop back", "[circular_buffer]") {
    elib::circular_buffer<int, 3> buf;
    buf.push_back(1);
    buf.push_back(2);
    buf.push_back(3);

    REQUIRE(buf.size() == 3);
    REQUIRE(buf.back() == 3);

    REQUIRE(buf.pop_back());
    REQUIRE(buf.back() == 2);

    REQUIRE(buf.pop_back());
    REQUIRE(buf.back() == 1);

    REQUIRE(buf.pop_back());
    REQUIRE_FALSE(buf.pop_back());
}

TEST_CASE("elib::circular_buffer: push front", "[circular_buffer]") {
    elib::circular_buffer<int, 3> buf;

    REQUIRE(buf.push_front(1));
    REQUIRE(buf.front() == 1);

    REQUIRE(buf.push_front(2));
    REQUIRE(buf.front() == 2);

    REQUIRE(buf.push_front(3));
    REQUIRE(buf.front() == 3);

    REQUIRE(buf.size() == 3);

    buf.pop_front();
    REQUIRE(buf.push_front(4));
    REQUIRE(buf.front() == 4);
}

TEST_CASE("elib::circular_buffer: push front & pop back", "[circular_buffer]") {
    elib::circular_buffer<int, 3> buf;

    REQUIRE(buf.push_front(1));
    REQUIRE(buf.push_front(2));
    REQUIRE(buf.push_front(3));

    REQUIRE(buf.size() == 3);
    REQUIRE(buf.back() == 1);

    REQUIRE(buf.pop_back());
    REQUIRE(buf.back() == 2);
    REQUIRE(buf.size() == 2);

    REQUIRE(buf.pop_back());
    REQUIRE(buf.back() == 3);
    REQUIRE(buf.size() == 1);

    REQUIRE(buf.pop_back());
    REQUIRE(buf.empty());
}

TEST_CASE("elib::circular_buffer: Iterator bidirectional traversal", "[circular_buffer]") {
    elib::circular_buffer<int, 5> buf;
    buf.push_back(10);
    buf.push_back(20);
    buf.push_back(30);

    auto it = buf.end();

    REQUIRE(it == buf.end());

    --it;
    REQUIRE(*it == 30);

    --it;
    REQUIRE(*it == 20);

    --it;
    REQUIRE(*it == 10);

    REQUIRE(it == buf.begin());

    // Going back up
    ++it;
    REQUIRE(*it == 20);
}

TEST_CASE("elib::circular_buffer: Reverse Iteration", "[circular_buffer]") {
    elib::circular_buffer<int, 5> buf;
    buf.push_back(1);
    buf.push_back(2);
    buf.push_back(3);

    std::vector<int> reverse_values;
    for (auto it = std::make_reverse_iterator(buf.end()); it != std::make_reverse_iterator(buf.begin()); ++it) {
        reverse_values.push_back(*it);
    }

    REQUIRE(reverse_values == std::vector<int>{3, 2, 1});
}

TEST_CASE("elib::circular_buffer: push_front wrap-around", "[circular_buffer]") {
    elib::circular_buffer<int, 3> buf;

    REQUIRE(buf.push_front(1)); // [1]
    REQUIRE(buf.push_front(2)); // [2, 1]
    REQUIRE(buf.push_front(3)); // [3, 2, 1]

    REQUIRE(buf.full());
    REQUIRE(buf.front() == 3);
    REQUIRE(buf.back() == 1);

    // Verify order
    auto it = buf.begin();
    REQUIRE(*it++ == 3);
    REQUIRE(*it++ == 2);
    REQUIRE(*it++ == 1);
    REQUIRE(it == buf.end());
}

TEST_CASE("elib::circular_buffer: erase elements", "[circular_buffer]") {
    elib::circular_buffer<int, 5> buf{10, 20, 30, 40, 50};

    // Erase closer to front (shifts front elements right)
    auto it = buf.erase(std::next(buf.begin(), 1)); // erase 20
    REQUIRE(buf.size() == 4);
    REQUIRE(*it == 30);
    REQUIRE(buf.front() == 10);

    // Erase closer to back (shifts back elements left)
    it = buf.erase(std::next(buf.begin(), 2)); // erase 40
    REQUIRE(buf.size() == 3);
    REQUIRE(*it == 50);
    REQUIRE(buf.back() == 50);

    // Erase first element
    it = buf.erase(buf.begin());
    REQUIRE(buf.size() == 2);
    REQUIRE(*it == 30);
    REQUIRE(buf.front() == 30);

    // Erase last element
    it = buf.erase(std::next(buf.begin())); // erase 50
    REQUIRE(buf.size() == 1);
    REQUIRE(it == buf.end());
    REQUIRE(buf.front() == 30);
    REQUIRE(buf.back() == 30);
}

TEST_CASE("elib::circular_buffer: insert elements", "[circular_buffer]") {
    elib::circular_buffer<int, 5> buf;

    // Insert into empty
    auto it = buf.insert(buf.end(), 10);
    REQUIRE(buf.size() == 1);
    REQUIRE(*it == 10);

    // Insert at back
    it = buf.insert(buf.end(), 20);
    REQUIRE(buf.size() == 2);
    REQUIRE(*it == 20);

    // Insert at front
    it = buf.insert(buf.begin(), 5);
    REQUIRE(buf.size() == 3);
    REQUIRE(*it == 5);
    REQUIRE(buf.front() == 5);

    // Insert in middle (closer to front)
    it = buf.insert(std::next(buf.begin(), 1), 7);
    REQUIRE(buf.size() == 4);
    REQUIRE(*it == 7);
    REQUIRE(*std::next(buf.begin(), 2) == 10);

    // Insert in middle (closer to back)
    it = buf.insert(std::next(buf.begin(), 3), 15);
    REQUIRE(buf.size() == 5);
    REQUIRE(*it == 15);
    REQUIRE(buf.back() == 20);

    // Insert when full (should safely return end())
    it = buf.insert(buf.begin(), 1);
    REQUIRE(it == buf.end());
    REQUIRE(buf.size() == 5); // no change in size
}

TEST_CASE("elib::circular_buffer: insert with wrap-around", "[circular_buffer]") {
    elib::circular_buffer<int, 5> buf;
    buf.push_back(1);
    buf.push_back(2);
    buf.push_back(3);
    buf.pop_front();
    buf.pop_front(); // Physical buffer is wrapped
    buf.push_back(4);
    buf.push_back(5);
    buf.push_back(6);
    // Logical state is now: [3, 4, 5, 6]

    // Insert element closer to front, forcing wrap-around of displaced front elements
    auto it = buf.insert(std::next(buf.begin(), 1), 99);
    REQUIRE(buf.size() == 5);
    REQUIRE(*it == 99);

    std::vector<int> expected = {3, 99, 4, 5, 6};
    std::vector<int> actual;
    for(auto v : buf) actual.push_back(v);

    REQUIRE(actual == expected);
}

TEST_CASE("elib::circular_buffer: linear search", "[circular_buffer]") {
    elib::circular_buffer<int, 5> buf;
    buf.push_back(1);
    buf.push_back(2);
    buf.push_back(3);
    buf.pop_front();
    buf.pop_front(); // Physical buffer is wrapped
    buf.push_back(4);
    buf.push_back(5);
    buf.push_back(6);

    SECTION("non const it")
    {
        auto it = std::find(buf.begin(), buf.end(), 4);
        REQUIRE(it != buf.end());
    }


    SECTION("const it")
    {
        auto it = std::find(buf.cbegin(), buf.cend(), 5);
        REQUIRE(it != buf.cend());
    }
}

TEST_CASE("elib::circular_buffer: Pointer and size constructor", "[circular_buffer]") {
    int arr[] = {100, 200, 300};
    elib::circular_buffer<int, 5> buf(arr, 3);

    REQUIRE(buf.size() == 3);
    REQUIRE(buf.front() == 100);
    REQUIRE(buf.back() == 300);
}

TEST_CASE("elib::circular_buffer: Copy semantics", "[circular_buffer]") {
    elib::circular_buffer<int, 5> buf1;
    buf1.push_back(10);
    buf1.push_back(20);

    // Copy Constructor
    elib::circular_buffer<int, 5> buf2(buf1);
    REQUIRE(buf2.size() == 2);
    REQUIRE(buf2.front() == 10);
    REQUIRE(buf2.back() == 20);

    // Copy Assignment
    elib::circular_buffer<int, 5> buf3;
    buf3 = buf1;
    REQUIRE(buf3.size() == 2);
    REQUIRE(buf3.front() == 10);
    REQUIRE(buf3.back() == 20);
}

TEST_CASE("elib::circular_buffer: Clear method", "[circular_buffer]") {
    elib::circular_buffer<int, 3> buf{1, 2, 3};

    REQUIRE(buf.size() == 3);
    REQUIRE(buf.full());

    buf.clear();

    REQUIRE(buf.empty());
    REQUIRE(buf.size() == 0);
    REQUIRE(buf.capacity() == 3);
}

TEST_CASE("elib::circular_buffer: True constexpr evaluation", "[circular_buffer]") {
    STATIC_REQUIRE([]() {
        elib::circular_buffer<int, 5> buf{1, 2, 3};
        auto buf2 = buf; // Test constexpr copy constructor
        buf2.push_back(4);
        buf2.pop_front();
        return buf2.size() == 3 && buf2.front() == 2 && buf2.back() == 4;
    }());
}

TEST_CASE("elib::circular_buffer: push_slot_back", "[circular_buffer]") {
    elib::circular_buffer<int, 3> buf;

    // Allocate first slot
    auto* ptr1 = buf.push_slot_back();
    REQUIRE(ptr1 != nullptr);
    *ptr1 = 10;
    REQUIRE(buf.size() == 1);
    REQUIRE(buf.front() == 10);
    REQUIRE(buf.back() == 10);

    // Allocate second and third slots
    auto* ptr2 = buf.push_slot_back();
    REQUIRE(ptr2 != nullptr);
    *ptr2 = 20;

    auto* ptr3 = buf.push_slot_back();
    REQUIRE(ptr3 != nullptr);
    *ptr3 = 30;

    REQUIRE(buf.size() == 3);
    REQUIRE(buf.full());
    REQUIRE(buf.front() == 10);
    REQUIRE(buf.back() == 30);

    // Buffer is full, should return nullptr
    auto* ptr4 = buf.push_slot_back();
    REQUIRE(ptr4 == nullptr);
    REQUIRE(buf.size() == 3); // Size remains unchanged
}

TEST_CASE("elib::circular_buffer: push_slot_front", "[circular_buffer]") {
    elib::circular_buffer<int, 3> buf;

    // Allocate first slot at front
    auto* ptr1 = buf.push_slot_front();
    REQUIRE(ptr1 != nullptr);
    *ptr1 = 10;
    REQUIRE(buf.size() == 1);
    REQUIRE(buf.front() == 10);
    REQUIRE(buf.back() == 10);

    // Allocate second and third slots at front
    auto* ptr2 = buf.push_slot_front();
    REQUIRE(ptr2 != nullptr);
    *ptr2 = 20;

    auto* ptr3 = buf.push_slot_front();
    REQUIRE(ptr3 != nullptr);
    *ptr3 = 30;

    REQUIRE(buf.size() == 3);
    REQUIRE(buf.full());
    // 30 was pushed last to the front, so it should be the first element
    REQUIRE(buf.front() == 30);
    REQUIRE(buf.back() == 10);

    // Buffer is full, should return nullptr
    auto* ptr4 = buf.push_slot_front();
    REQUIRE(ptr4 == nullptr);
    REQUIRE(buf.size() == 3);
}

TEST_CASE("elib::circular_buffer: push_slot wrap-around", "[circular_buffer]") {
    elib::circular_buffer<int, 3> buf;

    // Fill the buffer and pop to shift the internal first_idx_
    buf.push_back(1);
    buf.push_back(2);
    buf.push_back(3);
    buf.pop_front(); // Removes 1
    buf.pop_front(); // Removes 2

    REQUIRE(buf.size() == 1);
    REQUIRE(buf.front() == 3);

    // push_slot_back should now physically wrap around the internal array
    auto* ptr1 = buf.push_slot_back();
    REQUIRE(ptr1 != nullptr);
    *ptr1 = 4;

    auto* ptr2 = buf.push_slot_back();
    REQUIRE(ptr2 != nullptr);
    *ptr2 = 5;

    REQUIRE(buf.full());
    REQUIRE(buf.front() == 3);
    REQUIRE(buf.back() == 5);

    // Verify logical order via iterators
    auto it = buf.begin();
    REQUIRE(*it++ == 3);
    REQUIRE(*it++ == 4);
    REQUIRE(*it++ == 5);
    REQUIRE(it == buf.end());
}