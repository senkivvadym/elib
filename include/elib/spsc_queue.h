/////////////////////////////////////////////////////////////
//          Copyright Vadym Senkiv 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)
/////////////////////////////////////////////////////////////

#pragma once

#include <cstdint>
#include <array>
#include <atomic>
#include <utility>
#include <new>
#include <cstddef>
#include <type_traits>

namespace elib
{
  /**
   * @brief A fixed-capacity, lock-free single-producer single-consumer (SPSC) queue.
   *
   * Safe for concurrent access between exactly one producer context (e.g. ISR or thread)
   * and one consumer context (e.g. main loop or another thread) without locks.
   *
   * @tparam T The type of elements stored in the queue.
   * @tparam Capacity The maximum number of elements (must be a non-zero power of 2).
   */
  template<typename T, std::uint32_t Capacity>
  class spsc_queue
  {
    static_assert(Capacity > 0, "elib::spsc_queue: Capacity must be bigger than 0!");
    static_assert((Capacity & (Capacity - 1)) == 0, "elib::spsc_queue: Capacity must be power of 2!");

    struct alignas(T) slot_type
    {
      std::byte raw[sizeof(T)];

      T* get() noexcept
      {
        return std::launder(reinterpret_cast<T*>(raw));
      }

      const T* get() const noexcept
      {
        return std::launder(reinterpret_cast<const T*>(raw));
      }

      void destruct()
      {
        if constexpr (!std::is_trivially_destructible_v<T>)
          get()->~T();
      }
    };
    using storage_type = std::array<slot_type, Capacity>;

    static constexpr std::uint32_t storage_idx(std::uint32_t idx) noexcept
    {
      return idx & (Capacity - 1);
    }

    bool is_empty_consumer(std::uint32_t read_idx) const noexcept
    {
      const auto w = write_idx_.load(std::memory_order_acquire);

      return w == read_idx;
    }

  private:
    std::atomic<std::uint32_t> read_idx_{0};
    std::atomic<std::uint32_t> write_idx_{0};
    storage_type data_{};

  public:
    using reference       = T&;
    using const_reference = const T&;
    using pointer         = T*;
    using const_pointer   = const T*;
    using value_type      = T;
    using difference_type = std::ptrdiff_t;
    using size_type       = std::uint32_t;

    /**
     * @brief Default constructor. Initializes an empty queue without constructing elements.
     */
    constexpr spsc_queue() noexcept = default;

    /**
     * @brief Destructor. Destroys any remaining elements in the queue.
     */
    ~spsc_queue()
    {
      if constexpr (!std::is_trivially_destructible_v<T>)
        clear();
    }

    spsc_queue(const spsc_queue&)            = delete;
    spsc_queue& operator=(const spsc_queue&) = delete;
    spsc_queue(spsc_queue&&)                 = delete;
    spsc_queue& operator=(spsc_queue&&)      = delete;

    /**
     * @brief Copies an element into the back of the queue (producer only).
     * @return true if successful, false if the queue is full.
     */
    [[nodiscard]] bool push(const value_type& value)
    {
      return emplace(value);
    }

    /**
     * @brief Moves an element into the back of the queue (producer only).
     * @return true if successful, false if the queue is full.
     */
    [[nodiscard]] bool push(value_type&& value)
    {
      return emplace(std::move(value));
    }

    /**
     * @brief Constructs an element in-place at the back of the queue (producer only).
     * @return true if successful, false if the queue is full.
     */
    template<typename... Args>
    [[nodiscard]] bool emplace(Args&&... args)
    {
      auto w             = write_idx_.load(std::memory_order_relaxed);
      const auto r       = read_idx_.load(std::memory_order_acquire);
      const bool is_full = (w - r) == Capacity;

      if (is_full)
        return false;

      ::new (static_cast<void*>(data_[storage_idx(w)].raw)) value_type(std::forward<Args>(args)...);
      write_idx_.store(w + 1, std::memory_order_release);

      return true;
    }

    /**
     * @brief Removes and destroys the front element (consumer only).
     * @return true if successful, false if the queue is empty.
     */
    bool pop()
    {
      auto r = read_idx_.load(std::memory_order_relaxed);
      if (is_empty_consumer(r))
        return false;

      data_[storage_idx(r)].destruct();
      read_idx_.store(r + 1, std::memory_order_release);

      return true;
    }

    /**
     * @brief Moves or copies the front element into @p out and removes it (consumer only).
     * @return true if successful, false if the queue is empty (@p out is left untouched).
     */
    [[nodiscard]] bool pop(value_type& out)
    {
      auto r = read_idx_.load(std::memory_order_relaxed);
      if (is_empty_consumer(r))
        return false;

      auto& slot = data_[storage_idx(r)];
      if constexpr (std::is_move_assignable_v<T>)
      {
        out = std::move(*slot.get());
      }
      else
      {
        out = *slot.get();
      }
      slot.destruct();
      read_idx_.store(r + 1, std::memory_order_release);

      return true;
    }

    /**
     * @brief Returns a pointer to the front element, or nullptr if empty (consumer only).
     */
    [[nodiscard]] value_type* front() noexcept
    {
      const auto r = read_idx_.load(std::memory_order_relaxed);

      if (is_empty_consumer(r))
        return nullptr;

      return data_[storage_idx(r)].get();
    }

    /**
     * @brief Returns a const pointer to the front element, or nullptr if empty (consumer only).
     */
    [[nodiscard]] const value_type* front() const noexcept
    {
      const auto r = read_idx_.load(std::memory_order_relaxed);

      if (is_empty_consumer(r))
        return nullptr;

      return data_[storage_idx(r)].get();
    }

    /**
     * @brief Discards all currently queued elements (consumer only).
     */
    void clear()
    {
      if constexpr (std::is_trivially_destructible_v<T>)
      {
        read_idx_.store(write_idx_.load(std::memory_order_acquire), std::memory_order_release);
      }
      else
      {
        auto r       = read_idx_.load(std::memory_order_relaxed);
        const auto w = write_idx_.load(std::memory_order_acquire);

        while (r != w)
        {
          data_[storage_idx(r)].destruct();
          read_idx_.store(++r, std::memory_order_release);
        }
      }
    }

    /**
     * @brief Checks whether the queue is full (approximate snapshot; producer or consumer only).
     */
    [[nodiscard]] bool full() const noexcept
    {
      return size() == Capacity;
    }

    /**
     * @brief Checks whether the queue is empty (approximate snapshot; producer or consumer only).
     */
    [[nodiscard]] bool empty() const noexcept
    {
      return size() == 0;
    }

    /**
     * @brief Returns the number of elements in the queue (approximate snapshot; producer or consumer only).
     */
    [[nodiscard]] size_type size() const noexcept
    {
      return write_idx_.load(std::memory_order_relaxed) - read_idx_.load(std::memory_order_relaxed);
    }

    /**
     * @brief Returns the fixed capacity of the queue.
     */
    [[nodiscard]] static constexpr size_type capacity() noexcept
    {
      return Capacity;
    }
  };
}