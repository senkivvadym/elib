// Copyright (c) 2024-2026 Vadym Senkiv
// SPDX-License-Identifier: BSL-1.0

/*!
  \file list.hpp
  \ingroup elib_containers
  Fixed-capacity, doubly-linked list backed by an internal node pool.
*/
#pragma once

#include <cstddef>
#include <array>
#include <iterator>
#include <algorithm>
#include <type_traits>
#include <utility>
#include <elib/assert.hpp>

namespace elib
{
  /*!
    Fixed-capacity, doubly-linked list without heap allocation.

    All nodes live in an internal `std::array` pool. Non-trivial and
    non-default-constructible element types are supported via manual lifetime
    management.

    \tparam T Element type stored in the list.
    \tparam Capacity Maximum number of elements (must be > 0).
  */
  template<typename T, std::size_t Capacity>
  class list
  {
    static_assert(Capacity > 0, "elib::list: Capacity must be greater than zero");

    // --- Storage Strategy ---
    // If T is trivial (like int), we use direct storage (simple assignment).
    // If T is complex (std::string) or not default-constructible, we use a union (manual lifetime).
    static constexpr bool is_simple_value = std::is_trivially_destructible_v<T> &&
                                            std::is_default_constructible_v<T> &&
                                            std::is_copy_assignable_v<T>;

    // Direct storage for trivially constructible/destructible types.
    struct direct_storage
    {
      T value;

      template<typename... Args>
      void construct(Args&&... args)
      {
        new (&value) T(std::forward<Args>(args)...);
      }

      void destroy() {} // No-op for trivial types
    };

    // Manual lifetime management for complex or non-default-constructible types.
    struct manual_storage
    {
      union { T value; }; // Anonymous union prevents default construction

      manual_storage() {}  // Do nothing ctor
      ~manual_storage() {} // Do nothing dtor

      template<typename... Args>
      void construct(Args&&... args)
      {
        new (&value) T(std::forward<Args>(args)...);
      }

      void destroy()
      {
        value.~T();
      }
    };

    using storage_type = std::conditional_t<is_simple_value, direct_storage, manual_storage>;

    // Internal node structure for the linked list.
    struct node_type
    {
      node_type* prev{nullptr};
      node_type* next{nullptr};
      storage_type storage;

      void link_next(node_type* next)
      {
        this->next = next;

        if (next) {
          next->prev = this;
        }
      }

      void link_previous(node_type* prev)
      {
        this->prev = prev;

        if (prev) {
          prev->next = this;
        }
      }

      void link(node_type* previous, node_type* next)
      {
        link_previous(previous);
        link_next(next);
      }

      void unlink()
      {
        if (next) {
          next->prev = prev;
        }

        if (prev) {
          prev->next = next;
        }

        next = nullptr;
        prev = nullptr;
      }
    };

    // Fixed-size pool allocator for list nodes.
    struct node_pool
    {
      node_pool()
      {
        reset();
      }

      node_type* allocate()
      {
        if (!free_head)
          return nullptr;

        node_type* node = free_head;
        free_head = free_head->next;

        return node;
      }

      void deallocate(node_type* node)
      {
        if (node < pool.data() || node >= pool.data() + Capacity)
          return;

        node->next = free_head;
        free_head = node;
      }

      void reset()
      {
        for (std::size_t i = 0; i < pool.size() - 1; i++)
        {
          pool[i].next = &pool[i + 1];
        }
        pool[pool.size() - 1].next = nullptr;
        free_head = &pool.front();
      }

      bool is_belong_to_this(node_type* node) const
      {
        return node >= pool.data() && node < pool.data() + Capacity;
      }

      node_type* free_head{nullptr};
      std::array<node_type, Capacity> pool{};
    };

    // Base template for the list's bidirectional iterators.
    template<typename ValueType>
    struct iterator_base
    {
      using iterator_category = std::bidirectional_iterator_tag;
      using reference         = ValueType&;
      using pointer           = ValueType*;
      using value_type        = std::decay_t<ValueType>;
      using difference_type   = std::ptrdiff_t;

      node_type* node;
      node_type* tail;

      reference operator*() { return node->storage.value; }
      pointer operator->() { return &(node->storage.value); }

      iterator_base& operator++()
      {
        if (node) node = node->next;
        return *this;
      }

      iterator_base operator++(int)
      {
        iterator_base tmp = *this;
        ++(*this);
        return tmp;
      }

      iterator_base& operator--()
      {
        if (node) node = node->prev;
        else      node = tail; // Decrementing end() goes to tail
        return *this;
      }

      iterator_base operator--(int)
      {
        iterator_base tmp = *this;
        --(*this);
        return tmp;
      }
      bool operator==(const iterator_base& other)
      {
        return node == other.node;
      }

      bool operator!=(const iterator_base& other)
      {
        return !(*this == other);
      }

      friend bool operator==(const iterator_base& lhs, const iterator_base& rhs)
      {
        return lhs.node == rhs.node;
      }

      friend bool operator!=(const iterator_base& lhs, const iterator_base& rhs)
      {
        return lhs.node != rhs.node;
      }

      operator iterator_base<const ValueType>() const
      {
        return iterator_base<const ValueType>{node, tail};
      }
    };

    template<typename ValueType>
    bool is_belong_to_this(const iterator_base<ValueType>& it) const
    {
      return it.node == nullptr /* end */ || pool_.is_belong_to_this(it.node);
    }

    node_type* head_{nullptr};
    node_type* tail_{nullptr};
    std::size_t size_{};
    node_pool pool_;

  public:
    //! \name Member Types
    //! @{

    //! Standard container type alias.
    using value_type      = T;
    using reference       = T&;
    using const_reference = const T&;
    using iterator        = iterator_base<T>;
    using const_iterator  = iterator_base<const T>;
    using size_type       = std::size_t;
    //! @}

    //! Constructs an empty list.
    list() = default;

    //! Constructs the list from \p init (inserting at most `Capacity` elements).
    list(std::initializer_list<T> init)
    {
      for (auto&& value : init)
        emplace_back(std::move(value));
    }

    //! Constructs the list from `[first, last)` (inserting at most `Capacity` elements).
    template< class InputIt >
    list(InputIt first, InputIt last)
    {
      std::for_each(first, last, [this](const auto& value){
        emplace_back(value);
      });
    }

    //! Copy constructor. Performs a deep copy of \p other.
    list(const list& other)
    {
      *this = other;
    }

    //! Copy assignment operator. Clears this list and deep-copies \p other.
    list& operator=(const list& other)
    {
      if (this == &other)
        return *this;

      clear();

      for (const auto& value : other)
        emplace_back(value);

      return *this;
    }

    /*!
      Move constructor.

      \note O(N): moves elements into this instance's internal node pool and clears \p other.
    */
    list(list&& other)
    {
      *this = std::move(other);
      other.clear();
    }

    /*!
      Move assignment operator.

      \note O(N): clears this list, moves elements from \p other into this pool, and clears \p other.
    */
    list& operator=(list&& other)
    {
      if (this == &other)
        return *this;

      clear();

      for (auto&& value : other)
        emplace_back(std::move(value));

      other.clear();

      return *this;
    }

    //! Destroys all elements and clears the list.
    ~list()
    {
      clear();
    }

    //! \name Modifiers
    //! @{

    /*!
      Appends \p value to the end of the list.

      \return `true` if added, `false` if the list is full.
    */
    bool push_back(const T& value)
    {
      return emplace_back(value);
    }

    //! \overload
    bool push_back(T&& value)
    {
      return emplace_back(std::move(value));
    }

    /*!
      Removes the last element from the list.

      \return `true` if removed, `false` if the list is empty.
    */
    bool pop_back()
    {
      if (!tail_) // list is empty
        return false;

      node_type* old_tail = tail_;
      if (old_tail->prev) {
        tail_ = old_tail->prev;
        tail_->next = nullptr;
      } else {
        head_ = nullptr;
        tail_ = nullptr;
      }
      --size_;

      old_tail->storage.destroy();
      pool_.deallocate(old_tail);

      return true;
    }

    /*!
      Prepends \p value to the beginning of the list.

      \return `true` if added, `false` if the list is full.
    */
    bool push_front(const T& value)
    {
      return emplace_front(value);
    }

    //! \overload
    bool push_front(T&& value)
    {
      return emplace_front(std::move(value));
    }

    /*!
      Removes the first element from the list.

      \return `true` if removed, `false` if the list is empty.
    */
    bool pop_front()
    {
      if (!head_)
        return false;

      node_type* old_head = head_;
      if (old_head->next) {
        head_ = old_head->next;
        head_->prev = nullptr;
      } else {
        head_ = nullptr;
        tail_ = nullptr;
      }
      --size_;

      old_head->storage.destroy();
      pool_.deallocate(old_head);

      return true;
    }

    /*!
      Inserts \p value before \p it.

      \return Iterator to the inserted element, or `end()` if full or \p it is invalid.
    */
    iterator insert(const_iterator it, const T& value)
    {
      return emplace(it, value);
    }

    //! \overload
    iterator insert(const_iterator it, T&& value)
    {
      return emplace(it, std::move(value));
    }

    /*!
      Erases the element at \p it.

      \return Iterator following the erased element, or `end()` if empty, last element, or invalid.
    */
    iterator erase(iterator it)
    {
      if (empty() || it == end() || !is_belong_to_this(it))
        return end();

      node_type* node = it.node;
      node_type* following = it.node->next;

      if (node == head_) head_ = node->next;
      if (node == tail_) tail_ = node->prev;

      it.node->unlink();
      --size_;
      node->storage.destroy();
      pool_.deallocate(node);

      return iterator{following, tail_};
    }

    /*!
      Constructs a new element in-place before \p pos.

      \return Iterator to the emplaced element, or `end()` if full or \p pos is invalid.
    */
    template<typename... Args>
    iterator emplace(const_iterator pos, Args&&... args)
    {
      if (full() || !is_belong_to_this(pos))
        return end();

      node_type* node = pos.node;
      node_type* new_node = pool_.allocate();
      if (!new_node)
        return end();

      new_node->storage.construct(std::forward<Args>(args)...);
      if (node) {
        new_node->link_previous(node->prev);
      } else {
        new_node->link_previous(tail_);
      }

      new_node->link_next(node);
      ++size_;

      if (!new_node->prev) {
        head_ = new_node;
      }

      if (!new_node->next) {
        tail_ = new_node;
      }

      if (!head_) {
        head_ = new_node;
        tail_ = new_node;
      }

      return iterator{new_node, tail_};
    }

    /*!
      Constructs a new element in-place at the front of the list.

      \return `true` if emplaced, `false` if the list is full.
    */
    template<typename... Args>
    bool emplace_front(Args&&... args)
    {
      return emplace(cbegin(), std::forward<Args>(args)...) != end();
    }

    /*!
      Constructs a new element in-place at the back of the list.

      \return `true` if emplaced, `false` if the list is full.
    */
    template<typename... Args>
    bool emplace_back(Args&&... args)
    {
      return emplace(cend(), std::forward<Args>(args)...) != end();
    }

    //! Destroys all elements and returns all nodes to the internal pool.
    void clear()
    {
      node_type* node = head_;
      while (node)
      {
        // NOTE: save next as it's not valid after node deallocation
        node_type* next = node->next;
        node->storage.destroy();
        pool_.deallocate(node);
        node = next;
      }

      head_ = nullptr;
      tail_ = nullptr;
      size_ = {};
    }
    //! @}

    //! \name Element Access
    //! @{

    /*!
      Returns a reference to the last element.

      \pre `!empty()` (checked via `ELIB_ASSERT`).
    */
    reference back()
    {
      ELIB_ASSERT(tail_, "elib::list::back: list is empty");

      return tail_->storage.value;
    }

    //! \overload
    const_reference back() const
    {
      ELIB_ASSERT(tail_, "elib::list::back: list is empty");

      return tail_->storage.value;
    }

    /*!
      Returns a reference to the first element.

      \pre `!empty()` (checked via `ELIB_ASSERT`).
    */
    reference front()
    {
      ELIB_ASSERT(tail_, "elib::list::front: list is empty");

      return head_->storage.value;
    }

    //! \overload
    const_reference front() const
    {
      ELIB_ASSERT(tail_, "elib::list::front: list is empty");

      return head_->storage.value;
    }
    //! @}

    //! \name Iterators
    //! @{

    //! Returns an iterator to the beginning or end of the list.
    iterator begin()
    {
      return iterator{head_, tail_};
    }

    const_iterator begin() const
    {
      return const_iterator{head_, tail_};
    }

    const_iterator cbegin() const
    {
      return const_iterator{head_, tail_};
    }

    iterator end()
    {
      return iterator{nullptr, tail_};
    }

    const_iterator end() const
    {
      return const_iterator{nullptr, tail_};
    }

    const_iterator cend() const
    {
      return const_iterator{nullptr, tail_};
    }
    //! @}

    //! \name Capacity
    //! @{

    //! Returns the number of elements currently stored.
    size_type size() const
    {
      return size_;
    }

    //! Returns the maximum number of elements the list can hold.
    static size_type max_size()
    {
      return Capacity;
    }

    //! Returns `true` if the list contains no elements.
    bool empty() const
    {
      return size_ == 0;
    }

    //! Returns `true` if `size() == Capacity`.
    bool full() const
    {
      return size_ == Capacity;
    }
    //! @}
  };
}
