// Copyright (c) 2024-2026 Vadym Senkiv
// SPDX-License-Identifier: BSL-1.0

/*!
  \file stream.hpp
  \ingroup elib_data
  Zero-allocation binary input and output memory streams.

  Wraps raw buffers and arrays with bounds checking for arithmetic and enum types.
  An overflow flag latches whenever an operation would exceed capacity and stays
  set until `seek()` succeeds.
*/

#pragma once

#include <array>
#include <cstdint>
#include <cstring>
#include <type_traits>

namespace elib::data
{
  /*!
    Base class managing buffer pointer, cursor position, capacity, and overflow state.

    \tparam readOnly If `true`, exposes the underlying buffer through const byte pointers.
  */
  template<bool readOnly = true>
  class stream_base
  {
  public:
    //! \name Member Types
    //! @{

    //! Stream byte and byte-pointer aliases (const-qualified when \p readOnly is `true`).
    using byte         = std::conditional_t<readOnly, const std::uint8_t, std::uint8_t>;
    using byte_pointer = byte*;
    //! @}

    /*!
      Constructs a stream over [\p buffer, \p buffer + \p size).

      \param buffer Underlying memory buffer.
      \param size Buffer capacity in bytes.
    */
    constexpr stream_base(byte_pointer buffer, std::size_t size)
      : bytes_{buffer}
      , limit_{size}
    {
    }

    //! \name Accessors
    //! @{

    //! Returns a pointer to the start of the underlying byte buffer.
    constexpr byte_pointer data() { return bytes_; }
    //! \overload
    constexpr byte_pointer data() const { return bytes_; }

    //! Returns the current cursor offset in bytes.
    constexpr std::size_t pos() const { return pos_; }

    //! Returns the total buffer capacity in bytes.
    constexpr std::size_t capacity() const { return limit_; }

    //! Returns `true` if any operation attempted to exceed buffer capacity since the last successful `seek()`.
    constexpr bool overflow() const { return overflow_; }
    //! @}

    /*!
      Moves the cursor to byte offset \p pos and clears the overflow flag.

      \param pos Target offset; must be `< capacity()` (or `0` when capacity is `0`).
      \return `true` on success, `false` if \p pos is out of bounds.
    */
    constexpr bool seek(std::size_t pos)
    {
      if (!pos && !limit_)
      {
        overflow_ = false;
        return true;
      }

      if (pos >= limit_)
        return false;

      pos_ = pos;

      if (overflow_)
        overflow_ = false;

      return true;
    }

  private:
    byte_pointer bytes_{nullptr};
    bool overflow_{};
    std::size_t pos_{};
    std::size_t limit_{};

  protected:
    //! \name Helpers
    //! @{

    //! SFINAE constraint enabling overloads only for arithmetic and enum types.
    template<typename T>
    using enable_if_trivial = std::enable_if_t<std::is_arithmetic_v<T> || std::is_enum_v<T>, T>;

    //! Returns the byte size of a `std::array`.
    template<typename T, std::size_t N>
    static constexpr std::size_t size_bytes(const std::array<T, N>&) noexcept { return N * sizeof(T); }

    //! \overload
    template<typename T, std::size_t N>
    static constexpr std::size_t size_bytes(const T(&)[N]) noexcept { return N * sizeof(T); }

    /*!
      Checks whether writing/reading \p size bytes exceeds capacity and latches overflow if so.

      \return `true` if overflowed, `false` otherwise.
    */
    constexpr bool set_overflow(std::size_t size) noexcept
    {
      if ((pos_ + size) > limit_)
        overflow_ = true;

      return overflow_;
    }

    //! \overload
    template<typename T, std::size_t N>
    constexpr bool set_overflow(const std::array<T, N>&) noexcept { return set_overflow(N * sizeof(T)); }

    //! \overload
    template<typename T, std::size_t N>
    constexpr bool set_overflow(const T(&)[N]) noexcept { return set_overflow(N * sizeof(T)); }

    //! Advances the cursor by \p n bytes.
    constexpr void increment(std::size_t n) { pos_ += n; }

    //! Returns the memory address at the current cursor position.
    inline byte_pointer current_address() { return bytes_ + pos_;}
    //! @}
  };

  //! Stream for writing binary data into a mutable memory buffer.
  class output_stream : public stream_base<false>
  {
  public:
    //! \name Constructors
    //! @{

    //! Constructs an output stream over a mutable buffer or array of trivial elements.
    template<typename T, std::size_t N, typename = enable_if_trivial<T>>
    constexpr output_stream(std::array<T, N>& array)
      : stream_base{reinterpret_cast<byte_pointer>(array.data()), size_bytes(array)}
    {
    }

    template<typename T, std::size_t N, typename = enable_if_trivial<T>>
    constexpr output_stream(T (&array)[N])
      : stream_base{reinterpret_cast<byte_pointer>(array), size_bytes(array)}
    {
    }

    constexpr output_stream(byte_pointer array, std::size_t size)
      : stream_base{array, size}
    {
    }
    //! @}

    //! \name Write Operations
    //! @{

    /*!
      Writes \p size bytes from \p data into the stream.

      \return `true` on success (or if `\p size == 0`), `false` on overflow.
    */
    bool write(const void* data, std::size_t size)
    {
      if (!size) return true;

      if (set_overflow(size))
        return false;

      std::memcpy(current_address(), data, size);
      increment(size);

      return true;
    }

    /*!
      Writes a trivial value or array of trivial values into the stream.

      \return `true` on success, `false` on overflow.
    */
    template<typename T, typename = enable_if_trivial<T>>
    bool write(T value)
    {
      constexpr auto vsize = sizeof(T);
      if (set_overflow(vsize))
        return false;

      if constexpr (vsize == sizeof(byte))
        *current_address() = static_cast<byte>(value);
      else
        std::memcpy(current_address(), &value, vsize);

      increment(vsize);
      return true;
    }

    template<typename T, std::size_t size, typename = enable_if_trivial<T>>
    bool write(const T(&array)[size])
    {
      if (set_overflow(array))
        return false;

      const std::size_t underlyingSize = size_bytes(array);
      std::memcpy(current_address(), array, underlyingSize);
      increment(underlyingSize);
      return true;
    }

    template<typename T, std::size_t size, typename = enable_if_trivial<T>>
    bool write(const std::array<T, size>& array)
    {
      if (set_overflow(array))
        return false;

      const std::size_t underlyingSize = size_bytes(array);
      std::memcpy(current_address(), array.data(), underlyingSize);
      increment(underlyingSize);
      return true;
    }
    //! @}

    //! \name Stream Operators
    //! @{

    //! Writes a trivial value or array into the stream; check `overflow()` for failure.
    template<typename T, typename = enable_if_trivial<T>>
    output_stream& operator<<(T value)
    {
      static_cast<void>(write(value));
      return *this;
    }

    template<typename T, std::size_t size, typename = enable_if_trivial<T>>
    output_stream& operator<<(const T(&array)[size])
    {
      static_cast<void>(write(array));
      return *this;
    }

    template<typename T, std::size_t size, typename = enable_if_trivial<T>>
    output_stream& operator<<(const std::array<T, size>& array)
    {
      static_cast<void>(write(array));
      return *this;
    }
    //! @}
  };

  //! Stream for reading binary data from a read-only memory buffer.
  class input_stream : public stream_base<true>
  {
  public:
    //! \name Constructors
    //! @{

    //! Constructs an input stream over a read-only buffer or array of trivial elements.
    template<typename T, std::size_t N, typename = enable_if_trivial<T>>
    constexpr input_stream(const std::array<T, N>& array)
      : stream_base{reinterpret_cast<byte_pointer>(array.data()), size_bytes(array)}
    {
    }

    template<typename T, std::size_t N, typename = enable_if_trivial<T>>
    constexpr input_stream(const T (&array)[N])
      : stream_base{reinterpret_cast<byte_pointer>(array), size_bytes(array)}
    {
    }

    constexpr input_stream(byte_pointer array, std::size_t size)
      : stream_base{array, size}
    {
    }
    //! @}

    //! \name Read Operations
    //! @{

    /*!
      Reads \p size bytes from the stream into \p data.

      \return `true` on success (or if `\p size == 0`), `false` on overflow.
    */
    bool read(void* data, std::size_t size)
    {
      if (!size) return true;

      if (set_overflow(size))
        return false;

      std::memcpy(data, current_address(), size);
      increment(size);

      return true;
    }

    //! Extracts and returns a trivial value (returns value-initialized `T{}` on overflow).
    template<typename T, typename = enable_if_trivial<T>>
    T read()
    {
      T value{};
      *this >> value;
      return value;
    }

    /*!
      Reads a trivial value or array of trivial values from the stream.

      \return `true` on success, `false` on overflow.
    */
    template<typename T, typename = enable_if_trivial<T>>
    bool read(T& value)
    {
      constexpr auto vsize = sizeof(T);
      if (set_overflow(vsize))
        return false;

      if constexpr (vsize == sizeof(byte))
      {
        value = static_cast<T>(*current_address());
      }
      else
      {
        std::memcpy(&value, current_address(), vsize);
      }
      increment(vsize);
      return true;
    }

    template<typename T, std::size_t size, typename = enable_if_trivial<T>>
    bool read(T(&array)[size])
    {
      if (set_overflow(array))
        return false;

      const std::size_t underlyingSize = size_bytes(array);
      std::memcpy(array, current_address(), underlyingSize);
      increment(underlyingSize);
      return true;
    }

    template<typename T, std::size_t size, typename = enable_if_trivial<T>>
    bool read(std::array<T, size>& array)
    {
      if (set_overflow(array))
        return false;

      const std::size_t underlyingSize = size_bytes(array);
      std::memcpy(array.data(), current_address(), underlyingSize);
      increment(underlyingSize);
      return true;
    }
    //! @}

    //! \name Stream Operators
    //! @{

    //! Reads a trivial value or array from the stream; check `overflow()` for failure.
    template<typename T, typename = enable_if_trivial<T>>
    input_stream& operator>>(T& value)
    {
      static_cast<void>(read(value));
      return *this;
    }

    template<typename T, std::size_t size, typename = enable_if_trivial<T>>
    input_stream& operator>>(T(&array)[size])
    {
      static_cast<void>(read(array));
      return *this;
    }

    template<typename T, std::size_t size, typename = enable_if_trivial<T>>
    input_stream& operator>>(std::array<T, size>& array)
    {
      static_cast<void>(read(array));
      return *this;
    }
    //! @}
  };
}