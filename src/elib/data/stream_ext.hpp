// Copyright (c) 2024-2026 Vadym Senkiv
// SPDX-License-Identifier: BSL-1.0

/*!
  \file stream_ext.hpp
  \ingroup elib_data
  Stream extensions for `std::string_view`, `elib::span`, and `elib::array`.

  Extends `elib::data::output_stream` and `elib::data::input_stream` with bulk
  binary serialization helpers while enforcing arithmetic/enum element constraints.
*/

#pragma once

#include <cstdint>
#include <string_view>
#include <type_traits>
#include <elib/stream.hpp>
#include <elib/array.hpp>
#include <elib/span.hpp>

namespace elib::data
{
  namespace detail
  {
    // Total byte size of a contiguous container's currently populated elements.
    template <typename ContiguousContainer>
    constexpr std::size_t size_bytes(const ContiguousContainer& container) noexcept
    {
      using value_type = typename ContiguousContainer::value_type;
      return container.size() * sizeof(value_type);
    }
  }

  //! Writes \p sv bytes to \p os.
  inline output_stream& operator<<(output_stream& os, std::string_view sv)
  {
    os.write(sv.data(), sv.size());
    return os;
  }

  /*!
    Writes a span of trivial elements to \p os.

    \pre `T` must be an arithmetic or enum type.
  */
  template<typename T, auto Extent>
  inline data::output_stream& operator<<(data::output_stream& os, span<T, Extent> sp)
  {
    static_assert(std::is_arithmetic_v<T> || std::is_enum_v<T>, "Stream operations require trivial types");
    os.write(sp.data(), detail::size_bytes(sp));
    return os;
  }

  /*!
    Reads into a span of trivial elements from \p is.

    \pre `T` must be an arithmetic or enum type.
  */
  template<typename T, auto Extent>
  inline data::input_stream& operator>>(data::input_stream& is, span<T, Extent> sp)
  {
    static_assert(std::is_arithmetic_v<T> || std::is_enum_v<T>, "Stream operations require trivial types");
    is.read(sp.data(), detail::size_bytes(sp));
    return is;
  }

  /*!
    Writes the populated elements of \p arr to \p os.

    \pre `Value` must be an arithmetic or enum type.
    \note Writes `arr.size()` elements, not `Capacity`.
  */
  template<typename Value, std::size_t Capacity>
  inline data::output_stream& operator<<(data::output_stream& os, const array<Value, Capacity>& arr)
  {
    static_assert(std::is_arithmetic_v<Value> || std::is_enum_v<Value>, "Stream operations require trivial types");
    os.write(arr.data(), detail::size_bytes(arr));
    return os;
  }

  /*!
    Reads from \p is into the populated elements of \p arr.

    \pre `Value` must be an arithmetic or enum type.
    \note Reads `arr.size()` elements, not `Capacity`; resize or populate \p arr first.
  */
  template<typename Value, std::size_t Capacity>
  inline data::input_stream& operator>>(data::input_stream& is, array<Value, Capacity>& arr)
  {
    static_assert(std::is_arithmetic_v<Value> || std::is_enum_v<Value>, "Stream operations require trivial types");
    is.read(arr.data(), detail::size_bytes(arr));
    return is;
  }

  //! Returns a span over the bytes written to \p stream so far.
  inline span<output_stream::byte> serialized(output_stream& stream)
  {
    return {stream.data(), stream.pos()};
  }

  //! Returns a span over the remaining writable bytes in \p stream.
  inline span<output_stream::byte> remaining(output_stream& stream)
  {
    return {stream.data() + stream.pos(), stream.capacity() - stream.pos()};
  }

  //! Returns a span over the bytes read from \p stream so far.
  inline span<input_stream::byte> serialized(input_stream& stream)
  {
    return {stream.data(), stream.pos()};
  }

  //! Returns a span over the remaining unread bytes in \p stream.
  inline span<input_stream::byte> remaining(input_stream& stream)
  {
    return {stream.data() + stream.pos(), stream.capacity() - stream.pos()};
  }

  /*!
    Creates an `output_stream` wrapping \p sp.

    \pre `T` must be an arithmetic or enum type.
  */
  template<typename T, auto Extent>
  inline output_stream make_output_stream(span<T, Extent> sp)
  {
    static_assert(std::is_arithmetic_v<T> || std::is_enum_v<T>, "Stream operations require trivial types");
    return output_stream(reinterpret_cast<std::uint8_t*>(sp.data()), detail::size_bytes(sp));
  }

  /*!
    Creates an `input_stream` wrapping read-only \p sp.

    \pre `T` must be an arithmetic or enum type.
  */
  template<typename T, auto Extent>
  inline input_stream make_input_stream(span<const T, Extent> sp)
  {
    static_assert(std::is_arithmetic_v<T> || std::is_enum_v<T>, "Stream operations require trivial types");
    return input_stream(reinterpret_cast<const std::uint8_t*>(sp.data()), detail::size_bytes(sp));
  }
}