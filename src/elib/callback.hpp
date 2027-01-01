// Copyright (c) 2024-2026 Vadym Senkiv
// SPDX-License-Identifier: BSL-1.0

/*!
  \file callback.hpp
  \ingroup elib_core
  Zero-allocation type-erased `void()` callback wrapper.
*/

#pragma once

#include <functional>

namespace elib
{
  /*!
    Non-allocating, type-erased callable for `void()` member or free functions.

    Stores an optional object pointer and a trampoline function pointer.
    The target instance bound via `connect<Func>(instance)` must outlive this callback.
  */
  class callback
  {
  public:
    /*!
      Binds a compile-time member function pointer \p Func to \p instance.

      \tparam Func Pointer-to-member function invocable as `std::invoke(Func, instance)`.
      \param instance Non-owning target object; invoking when `nullptr` is a no-op.
    */
    template<auto Func, typename Class>
    void connect(Class* instance)
    {
      callback_.instance = instance;
      callback_.func     = [](void* instance) {
        if (!instance)
          return;

        std::invoke(Func, static_cast<Class*>(instance));
      };
    }

    /*!
      Binds a compile-time free function pointer \p Func.

      \tparam Func Free or static function taking no arguments and returning `void`.
    */
    template<void (*Func)()>
    void connect()
    {
      callback_.instance = nullptr;
      callback_.func     = [](void*) {
        Func();
      };
    }

    //! Invokes the bound target, or does nothing if disconnected or bound to `nullptr`.
    void operator()()
    {
      if (callback_.func)
      {
        callback_.func(callback_.instance);
      }
    }

  private:
    struct erased_callback
    {
      using Func = void (*)(void*);

      void* instance{nullptr};
      Func func{nullptr};
    };

    erased_callback callback_{};
  };
}
