// Copyright (c) 2024-2026 Vadym Senkiv
// SPDX-License-Identifier: BSL-1.0

/*!
  \file inplace_vector.hpp
  \ingroup elib_containers
  Alias for SG14 `sg14::inplace_vector`.
*/

#pragma once

#if !defined(SG14_INPLACE_VECTOR_THROW)
#include <cstdlib>
#include <elib/assert.hpp>
//! Error hook invoked on `elib::inplace_vector` capacity/bounds errors (defaults to `ELIB_PANIC` + `std::abort()`).
#define SG14_INPLACE_VECTOR_THROW(x) \
  do                                 \
  {                                  \
    ELIB_PANIC(#x);                  \
    std::abort();                    \
  } while (0)
#endif

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wundef"
#pragma clang diagnostic ignored "-Wshadow"
#elif defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wundef"
#pragma GCC diagnostic ignored "-Wshadow"
#endif

#include <elib/external/SG14/inplace_vector.h>

#if defined(__clang__)
#pragma clang diagnostic pop
#elif defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

namespace elib
{
  /*!
    Fixed-capacity, non-allocating contiguous container (`sg14::inplace_vector`).

    Defaults to no-exceptions: capacity and bounds errors trigger `ELIB_PANIC()`
    and call `std::abort()` unless `SG14_INPLACE_VECTOR_THROW` is defined prior
    to including this header.
  */
  using sg14::inplace_vector;
}
