// Copyright (c) 2024-2026 Vadym Senkiv
// SPDX-License-Identifier: BSL-1.0

/*!
  \file span.hpp
  \ingroup elib_vocabulary
  Alias for `span-lite` (switches to `std::span` when available).
*/

#pragma once

#include <elib/external/span-lite/span.hpp>

namespace elib
{
  //! Non-owning view over a contiguous sequence (`nonstd::span` / `std::span`).
  template<class T, size_t Extent = nonstd::dynamic_extent>
  using span = nonstd::span<T, Extent>;
}
