// Copyright (c) 2024-2026 Vadym Senkiv
// SPDX-License-Identifier: BSL-1.0

/*!
  \file function_ref.hpp
  \ingroup elib_vocabulary
  Alias for `tl::function_ref`.
*/

#pragma once

#include <elib/external/tl/function_ref.hpp>

namespace elib
{
  //! Non-owning, zero-allocation callable reference (`tl::function_ref`).
  using tl::function_ref;
}