// Copyright (c) 2024-2026 Vadym Senkiv
// SPDX-License-Identifier: BSL-1.0

/*!
  \file array.hpp
  \ingroup elib_containers
  Fixed-capacity, variable-size contiguous container for bare-metal environments.
*/

#pragma once

#include <cstddef>
#include <array>
#include <iterator>
#include <algorithm>
#include <cassert>

namespace elib
{
  /*!
    Contiguous container with fixed compile-time capacity and dynamic size.

    Avoids heap allocation while exposing a standard-library-like interface.

    \tparam Value Element type stored in the container.
    \tparam Capacity Maximum number of elements (must be > 0).
  */
  template<typename Value, std::size_t Capacity>
  class array
  {
    static_assert(Capacity > std::size_t{0}, "Capacity must be greater than zero");

    using storage = std::array<Value, Capacity>;

  public:
    //! \name Member Types
    //! @{

    //! Standard container type alias.
    using iterator               = typename storage::iterator;
    using const_iterator         = typename storage::const_iterator;
    using reverse_iterator       = typename storage::reverse_iterator;
    using const_reverse_iterator = typename storage::const_reverse_iterator;

    using reference       = typename storage::reference;
    using const_reference = typename storage::const_reference;
    using pointer         = typename storage::pointer;
    using const_pointer   = typename storage::const_pointer;
    using value_type      = typename storage::value_type;
    using difference_type = typename storage::difference_type;
    using size_type       = typename storage::size_type;
    //! @}

    //! Constructs an empty array.
    constexpr array()
      : data_{}
      , size_{0}
    {
    }

    //! Copy constructor.
    constexpr array(const array& other) noexcept
      : data_{other.data_}
      , size_{other.size_}
    {
    }

    //! Copy assignment operator.
    constexpr array& operator=(const array& other) noexcept
    {
      if (this == &other)
        return *this;

      data_ = other.data_;
      size_ = other.size_;

      return *this;
    }

    //! Move constructor (leaves \p other empty).
    constexpr array(array&& other) noexcept
      : data_{std::move(other.data_)}
      , size_{other.size_}
    {
      other.size_ = 0;
    }

    //! Move assignment operator (leaves \p other empty).
    constexpr array& operator=(array&& other) noexcept
    {
      if (this == &other)
        return *this;

      data_ = std::move(other.data_);
      size_ = other.size_;
      other.size_ = 0;

      return *this;
    }

    /*!
      Constructs an array from an initializer list.

      \note If `il.size() > Capacity`, the array is left empty.
    */
    constexpr array(const std::initializer_list<value_type> il)
      : data_{}
      , size_{0}
    {
      if (il.size() > Capacity)
        return;

      auto it = begin();
      for (auto&& value : il)
      {
        *it = std::move(value);
        ++it;
      }

      size_ = il.size();
    }

    /*!
      Constructs an array from a C-style array.

      \tparam N Source array length; must satisfy `N <= Capacity`.
    */
    template<typename T, std::size_t N>
    constexpr array(const T (&array)[N])
      : data_{}
      , size_{N}
    {
      static_assert(N <= Capacity, "Array size more than container capacity");
      std::copy(array, array + N, data_.begin());
    }

    /*!
      Constructs an array from the range `[first, last)`.

      \note Copies at most `Capacity` elements.
    */
    template<typename InputIterator>
    constexpr array(InputIterator first, InputIterator last)
      : data_{}
      , size_{0}
    {
      size_ = std::min(
        static_cast<size_type>(std::distance(first, last)),
        Capacity
      );
      std::copy_n(first, size_, data_.begin());
    }

    //! \name Iterators
    //! @{

    //! Returns an iterator to the beginning or end of the array.
    constexpr iterator begin() noexcept { return data_.begin(); }
    constexpr iterator end() noexcept { return data_.begin() + size_; }
    constexpr const_iterator begin() const noexcept { return data_.begin(); }
    constexpr const_iterator end() const noexcept { return data_.begin() + size_; }
    constexpr const_iterator cbegin() const noexcept { return data_.cbegin(); }
    constexpr const_iterator cend() const noexcept { return data_.begin() + size_; }
    constexpr reverse_iterator rbegin() noexcept { return reverse_iterator(end()); }
    constexpr reverse_iterator rend() noexcept { return data_.rend(); }
    constexpr const_reverse_iterator rbegin() const noexcept { return const_reverse_iterator(end()); }
    constexpr const_reverse_iterator rend() const noexcept { return data_.rend(); }
    constexpr const_reverse_iterator crbegin() const noexcept { return const_reverse_iterator(end()); }
    constexpr const_reverse_iterator crend() const noexcept { return data_.crend(); }
    //! @}

    //! \name Element Access
    //! @{

    //! Accesses the first/last element or underlying contiguous storage.
    constexpr reference front() noexcept { return data_.front(); }
    constexpr const_reference front() const noexcept { return data_.front(); }
    constexpr reference back() noexcept { return *(end() - 1); }
    constexpr const_reference back() const noexcept { return *(end() - 1); }
    constexpr pointer data() noexcept { return data_.data(); }
    constexpr const_pointer data() const noexcept { return data_.data(); }
    //! @}

    //! \name Capacity
    //! @{

    //! Returns the number of elements currently stored.
    constexpr size_type size() const noexcept { return size_; }
    //! Returns the maximum number of elements the array can hold.
    constexpr size_type capacity() const noexcept { return Capacity; }
    //! Returns `true` if the array contains no elements.
    constexpr bool empty() const noexcept { return size_ == 0; }
    //! Returns `true` if `size() == Capacity`.
    constexpr bool full() const noexcept { return size_ == Capacity; }
    //! @}

    //! \name Modifiers
    //! @{

    /*!
      Resizes the array to contain \p count elements.

      Truncates if \p count < `size()`; zero-initializes new elements when expanding.

      \param count New element count; must not exceed `Capacity`.
      \return `true` on success, `false` if \p count exceeds `Capacity`.
    */
    constexpr bool resize(size_type count) noexcept
    {
      if (count > Capacity)
        return false;

      // Zero-fill new slots if expanding
      if (count > size_)
      {
        std::fill(data_.begin() + size_, data_.begin() + count, value_type{});
      }

      size_ = count;
      return true;
    }

    /*!
      Inserts an element at \p position.

      \return Iterator to the inserted element, or `end()` if full or \p position is invalid.
    */
    constexpr iterator insert(iterator position, Value&& value) { return insert_item(position, std::move(value)); }
    //! \overload
    constexpr iterator insert(iterator position, const Value& value) { return insert_item(position, value); }

    /*!
      Inserts elements from `[first, last)` at \p pos.

      \return Iterator to the first inserted element, or `end()` on invalid range/position or insufficient capacity.
    */
    template<class Iterator>
    constexpr iterator insert(iterator pos, Iterator first, Iterator last)
    {
      if (!is_from_this(pos))
        return end();

      if (size_ >= Capacity)
        return end();

      const auto count = std::distance(first, last);
      if (count < 0)
        return end();

      const auto availableCapacity = static_cast<decltype(count)>(Capacity - size_);
      if (count > availableCapacity)
        return end();

      if (std::distance(pos, end()) > 0)
      {
        auto src  = end() - 1;
        auto dest = src + count;

        while (src >= pos)
        {
          *dest = std::move(*src);
          if (src == pos) break;
          --src;
          --dest;
        }
      }

      auto src = pos;
      while (first != last)
      {
        *src = *first;
        ++src;
        ++first;
      }

      size_ += count;
      return pos;
    }

    //! \overload
    template<typename InitValue>
    constexpr iterator insert(iterator pos, std::initializer_list<InitValue> ilist)
    {
      return insert(pos, ilist.begin(), ilist.end());
    }

    /*!
      Erases the element at \p position.

      \return Iterator following the removed element, or `end()` if empty or \p position is invalid.
    */
    constexpr iterator erase(const_iterator position)
    {
      if (!is_from_this(position) || empty())
        return end();

      if (position == cend())
        return end();

      iterator mutable_pos = begin() + (position - cbegin());
      iterator src         = mutable_pos + 1;
      iterator dest        = mutable_pos;
      iterator end_it      = end();

      while (src != end_it)
      {
        *dest = std::move(*src);
        ++src;
        ++dest;
      }

      --size_;
      return mutable_pos;
    }

    /*!
      Appends \p value to the end of the array.

      \return `true` if inserted, `false` if the array is full.
    */
    template<typename T>
    constexpr bool push_back(T&& value)
    {
      if (full())
        return false;

      data_[size_] = std::forward<T>(value);
      ++size_;

      return true;
    }

    /*!
      Removes the last element from the array.

      \return `true` if removed, `false` if empty.
    */
    constexpr bool pop_back() noexcept
    {
      if (empty())
        return false;

      --size_;
      return true;
    }

    //! Removes all elements by resetting size to zero.
    constexpr void clear() noexcept { size_ = 0; }
    //! @}

    //! \name Indexed Access
    //! @{

    //! Returns a reference to the element at \p pos without bounds checking.
    constexpr reference operator[](size_type pos) noexcept { return data_[pos]; }
    constexpr const_reference operator[](size_type pos) const noexcept { return data_[pos]; }

    /*!
      Returns a reference to the element at \p pos.

      \pre `pos < size()` (checked via `assert`).
    */
    constexpr reference at(size_type pos)
    {
      assert(pos < size());
      return data_.at(pos);
    }

    //! \overload
    constexpr const_reference at(size_type pos) const
    {
      assert(pos < size());
      return data_.at(pos);
    }
    //! @}

  private:
    storage data_;
    size_type size_{0};

    template<typename Iterator>
    constexpr bool is_from_this(const Iterator& it) const
    {
      return it >= begin() && it <= end();
    }

    template<typename ValueType>
    constexpr iterator insert_item(iterator position, ValueType&& value)
    {
      if (!is_from_this(position) || full())
        return end();

      iterator end_it = end();
      if (position == end_it)
      {
        *end_it = std::forward<ValueType>(value);
        ++size_;
        return position;
      }

      auto src  = end_it;
      auto dest = end_it;

      while (src != position)
      {
        --src;
        *dest = std::move(*src);
        --dest;
      }

      *position = std::forward<ValueType>(value);
      ++size_;

      return position;
    }
  };
}