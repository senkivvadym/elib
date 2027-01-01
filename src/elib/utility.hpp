// Copyright (c) 2024-2026 Vadym Senkiv
// SPDX-License-Identifier: BSL-1.0

/*!
  \file utility.hpp
  \ingroup elib_core
  Small C++17 utility helpers.
*/

#pragma once

namespace elib
{
  /*!
    Aggregates multiple callables into a single overload set for `std::visit`.

    \tparam Ts Callable types whose `operator()` overloads are inherited.
  */
  template<class... Ts>
  struct overloaded : Ts... {
    using Ts::operator()...;
  };

  //! CTAD deduction guide for `overloaded`.
  template<class... Ts>
  overloaded(Ts...) -> overloaded<Ts...>;
}