// Copyright (c) 2024-2026 Vadym Senkiv
// SPDX-License-Identifier: BSL-1.0

/*!
  \file scope.hpp
  \ingroup elib_core
  RAII scope-exit guard.
*/

#pragma once

#include <utility>

namespace elib
{
  /*!
    Executes a callable action when leaving scope unless dismissed via `release()`.

    Non-copyable and move-only.

    \tparam Action Callable type invocable with no arguments.
  */
  template <typename Action>
  class scope_exit
  {
  public:
    //! Arms the scope guard with \p action.
    explicit scope_exit(Action&& action) noexcept
      : active_{true}
      , action_(std::forward<Action>(action))
    {
    }

    scope_exit(const scope_exit&) = delete;
    scope_exit& operator=(const scope_exit&) = delete;

    //! Move constructor. Moves the action and disarms \p other.
    scope_exit(scope_exit&& other) noexcept
      : action_(std::move(other.action_))
    {
      other.active_ = false;
    }

    //! Move assignment operator. Replaces the action and disarms \p other.
    scope_exit& operator=(scope_exit&& other) noexcept
    {
      if (this != &other)
      {
        action_ = std::move(other.action_);
        other.active_ = false;
      }
      return *this;
    }

    //! Invokes the stored action if the guard is still active.
    ~scope_exit() noexcept
    {
      if (active_)
        action_();
    }

    //! Disarms the guard so the action will not run on destruction.
    void release() noexcept
    {
      active_ = false;
    }

  private:
    bool active_{false};
    Action action_;
  };
}