// Copyright (c) 2024-2026 Vadym Senkiv
// SPDX-License-Identifier: BSL-1.0

/*!
  \file algorithm.h
  \ingroup elib_core
  Lightweight range algorithm helpers.
*/

#pragma once

#include <utility>

namespace elib
{
  /*!
    Iterates \p range, invokes \p action on the first element matching \p pred, and stops.

    Elements are forwarded to \p action with their value category preserved.
  */
  template <typename Range, typename Predicate, typename Action>
  void find_if_and_do(Range&& range, Predicate pred, Action action)
  {
    for (auto&& element : range)
    {
      if (pred(element))
      {
        action(std::forward<decltype(element)>(element));
        return;
      }
    }
  }
}