// Copyright (c) 2024-2026 Vadym Senkiv
// SPDX-License-Identifier: BSL-1.0

/*!
  \file inplace_function.h
  \ingroup elib_vocabulary
  Alias for SG14 `stdext::inplace_function`.
*/

#pragma once

#include <elib/external/SG14/inplace_function.h>

namespace elib
{
  //! Fixed-storage, non-allocating owning callable wrapper (`stdext::inplace_function`).
  using stdext::inplace_function;
}