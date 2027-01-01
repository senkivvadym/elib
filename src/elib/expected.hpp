// Copyright (c) 2024-2026 Vadym Senkiv
// SPDX-License-Identifier: BSL-1.0

/*!
  \file expected.hpp
  \ingroup elib_vocabulary
  Alias for `expected-lite` (switches to `std::expected` when available).
*/

#pragma once

#include <elib/external/expected-lite/expected.hpp>

namespace elib
{
  //! Expected value or error wrapper (`nonstd::expected` / `std::expected`).
  template<class T, class E>
  using expected = nonstd::expected<T, E>;

  //! Error wrapper type paired with `elib::expected`.
  template<typename E>
  using unexpected = nonstd::unexpected<E>;

  //! Factory helper imported from `nonstd::make_unexpected`.
  using nonstd::make_unexpected;
}
