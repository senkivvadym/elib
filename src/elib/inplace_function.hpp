// Copyright (c) 2024-2026 Vadym Senkiv
// SPDX-License-Identifier: BSL-1.0

/*!
  \file inplace_function.hpp
  \ingroup elib_vocabulary
  Alias for SG14 `sg14::inplace_function`.
*/

#pragma once

#if !defined(SG14_INPLACE_FUNCTION_THROW)
#include <cstdlib>
#include <elib/assert.hpp>
//! Error hook invoked when calling an empty `elib::inplace_function` (defaults to `ELIB_PANIC` + `std::abort()`).
#define SG14_INPLACE_FUNCTION_THROW(x) \
  do                                   \
  {                                    \
    ELIB_PANIC(#x);                    \
    std::abort();                      \
  } while (0)
#endif

#include <elib/external/SG14/inplace_function.h>

namespace elib
{
  /*!
    Fixed-storage, non-allocating owning callable wrapper (`sg14::inplace_function`).

    Defaults to no-exceptions: invoking an empty wrapper triggers `ELIB_PANIC()`
    and calls `std::abort()` unless `SG14_INPLACE_FUNCTION_THROW` is defined
    prior to including this header.
  */
  using sg14::inplace_function;
}