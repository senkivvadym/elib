// Copyright (c) 2024-2026 Vadym Senkiv
// SPDX-License-Identifier: BSL-1.0

/*!
  \file spsc_queue.hpp
  \ingroup elib_containers
  Fixed-capacity, lock-free single-producer single-consumer (SPSC) queue.
*/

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
  /*!
    Fixed-capacity, lock-free single-producer single-consumer (SPSC) queue.

    Safe for concurrent access between exactly one producer context (e.g., ISR
    or thread) and one consumer context (e.g., main loop or another thread)
    without locks or heap allocation.

    \tparam T Element type stored in the queue.
    \tparam Capacity Maximum number of elements (must be a non-zero power of 2).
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
    //! \name Member Types
    //! @{

    //! Standard container type alias.
    using reference       = T&;
    using const_reference = const T&;
    using pointer         = T*;
    using const_pointer   = const T*;
    using value_type      = T;
    using difference_type = std::ptrdiff_t;
    using size_type       = std::uint32_t;
    //! @}

    //! Constructs an empty queue without default-constructing elements.
    constexpr spsc_queue() noexcept = default;

    //! Destroys any remaining elements in the queue.
    ~spsc_queue()
    {
      if constexpr (!std::is_trivially_destructible_v<T>)
        clear();
    }

    spsc_queue(const spsc_queue&)            = delete;
    spsc_queue& operator=(const spsc_queue&) = delete;
    spsc_queue(spsc_queue&&)                 = delete;
    spsc_queue& operator=(spsc_queue&&)      = delete;

    //! \name Producer Operations
    //! @{

    /*!
      Copies \p value into the back of the queue (producer only).

      \return `true` on success, `false` if the queue is full.
    */
    [[nodiscard]] bool push(const value_type& value)
    {
      return emplace(value);
    }

    /*!
      Moves \p value into the back of the queue (producer only).

      \return `true` on success, `false` if the queue is full.
    */
    [[nodiscard]] bool push(value_type&& value)
    {
      return emplace(std::move(value));
    }

    /*!
      Constructs an element in-place at the back of the queue (producer only).

      \return `true` on success, `false` if the queue is full.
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
    //! @}

    //! \name Consumer Operations
    //! @{

    /*!
      Removes and destroys the front element (consumer only).

      \return `true` on success, `false` if the queue is empty.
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

    /*!
      Moves or copies the front element into \p out and removes it (consumer only).

      \return `true` on success, `false` if the queue is empty (\p out is left unchanged).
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

    //! Returns a pointer to the front element, or `nullptr` if empty (consumer only).
    [[nodiscard]] value_type* front() noexcept
    {
      const auto r = read_idx_.load(std::memory_order_relaxed);

      if (is_empty_consumer(r))
        return nullptr;

      return data_[storage_idx(r)].get();
    }

    //! \overload
    [[nodiscard]] const value_type* front() const noexcept
    {
      const auto r = read_idx_.load(std::memory_order_relaxed);

      if (is_empty_consumer(r))
        return nullptr;

      return data_[storage_idx(r)].get();
    }

    //! Discards all currently queued elements (consumer only).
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
    //! @}

    //! \name Capacity (Approximate Snapshots)
    //! @{

    //! Checks whether the queue is full (producer or consumer only).
    [[nodiscard]] bool full() const noexcept
    {
      return size() == Capacity;
    }

    //! Checks whether the queue is empty (producer or consumer only).
    [[nodiscard]] bool empty() const noexcept
    {
      return size() == 0;
    }

    //! Returns the approximate number of queued elements (producer or consumer only).
    [[nodiscard]] size_type size() const noexcept
    {
      return write_idx_.load(std::memory_order_relaxed) - read_idx_.load(std::memory_order_relaxed);
    }

    //! Returns the fixed capacity of the queue.
    [[nodiscard]] static constexpr size_type capacity() noexcept
    {
      return Capacity;
    }
    //! @}
  };
}
