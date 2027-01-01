// Copyright (c) 2024-2026 Vadym Senkiv
// SPDX-License-Identifier: BSL-1.0

/*!
  \file task.hpp
  \ingroup elib_scheduler
  Static, zero-overhead task pool for cooperative bare-metal scheduling.
*/

#pragma once

#include <cstddef>
#include <tuple>
#include <utility>

namespace elib
{
  /*!
    Fixed-set heterogeneous task pool backed by a `std::tuple`.

    Supports both round-robin (`process_next()`) and full-pass (`process_all()`)
    execution without virtual dispatch, heap allocation, or global state.

    Using the C++17 deduction guide:
    - Lvalue callables are stored as non-owning references (`T&` / `const T&`).
      Referenced objects must outlive the pool.
    - Rvalue callables (e.g., inline lambdas) are moved into the tuple by value.

    Copy and move assignment are deleted so reference elements are never
    accidentally assigned through.

    \tparam Task Callable types stored in the pool (at least one required).
  */
  template<typename... Task>
  class static_task_pool
  {
    using Tasks = std::tuple<Task...>;
    static_assert(sizeof...(Task) > 0, "elib::static_task_pool: must contain at least one task!");

    template<std::size_t... Is>
    void invoke_at(std::size_t i, std::index_sequence<Is...>)
    {
      ((i == Is ? (static_cast<void>(std::get<Is>(tasks_)()), true) : false) || ...);
    }

  public:
    //! Constructs the pool from lvalue references and/or rvalue callables.
    explicit static_task_pool(Task&&... tasks)
      : tasks_{std::forward<Task>(tasks)...}
    {
    }

    static_task_pool& operator=(const static_task_pool&) = delete;
    static_task_pool& operator=(static_task_pool&&)      = delete;

    //! Returns the fixed number of tasks in the pool.
    [[nodiscard]] static constexpr std::size_t capacity() noexcept
    {
      return std::tuple_size_v<Tasks>;
    }

    //! Invokes the next task in round-robin order and advances the cursor.
    void process_next()
    {
      invoke_at(idx_, std::index_sequence_for<Task...>{});
      if (++idx_ == sizeof...(Task))
        idx_ = 0;
    }

    //! Invokes every task once in construction order without changing the round-robin cursor.
    void process_all()
    {
      std::apply([](auto&&... tasks) { (static_cast<void>(tasks()), ...); }, tasks_);
    }

  private:
    std::size_t idx_ = 0;
    Tasks tasks_;
  };

  //! Deduces lvalues as non-owning references (`T&` / `const T&`) and rvalues by value (`T`).
  template<typename... Task>
  static_task_pool(Task&&...) -> static_task_pool<Task...>;
}