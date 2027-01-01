// Copyright (c) 2024-2026 Vadym Senkiv
// SPDX-License-Identifier: BSL-1.0

/*!
  \file optional.hpp
  \ingroup elib_vocabulary
  Alias for `optional-lite` (switches to `std::optional` when available).
*/

#pragma once

#include <elib/external/optional-lite/optional.hpp>

namespace elib
{
  //! Optional value wrapper (`nonstd::optional` / `std::optional`).
  template<typename T>
  using optional = nonstd::optional<T>;
}