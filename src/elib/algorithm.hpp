// Copyright (c) 2024-2026 Vadym Senkiv
// SPDX-License-Identifier: BSL-1.0

/*!
  \file algorithm.hpp
  \ingroup elib_core
  Lightweight range algorithm helpers.
*/

#pragma once

#include <utility>
#include <elib/external/SG14/algorithm_ext.h>

namespace elib
{
  /*!
    \name SG14 Algorithm Extensions
    Re-exported exception-free algorithms from `sg14` (`elib/external/SG14/algorithm_ext.h`).
    @{
  */
  //! Destroys objects in `[begin, end)` in-place (`sg14::destroy`).
  using sg14::destroy;
  //! Removes elements matching a predicate without preserving relative order (`sg14::unstable_remove_if`).
  using sg14::unstable_remove_if;
  //! Removes elements equal to a value without preserving relative order (`sg14::unstable_remove`).
  using sg14::unstable_remove;
  //! @}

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