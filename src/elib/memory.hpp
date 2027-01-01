// Copyright (c) 2024-2026 Vadym Senkiv
// SPDX-License-Identifier: BSL-1.0

/*!
  \file memory.hpp
  \ingroup elib_core
  In-place aligned storage with explicit object lifetime tracking.
*/

// NOTE: pragma once is used instead preprocessor guard
//       in order to avoid conflicts between different header versions
#pragma once

#include <cstddef>
#include <utility>
#include <new>

namespace elib::memory
{
  /*!
    Properly aligned inline storage for a single `T` with manual lifetime control.

    Non-copyable and non-movable. Destroys the contained object on destruction
    if one is currently constructed.

    \tparam T Stored object type.
  */
  template<typename T>
  class aligned_storage
  {
  public:
    //! Constructs uninitialized storage (no `T` object constructed).
    aligned_storage() = default;

    aligned_storage(const aligned_storage&)            = delete;
    aligned_storage& operator=(const aligned_storage&) = delete;

    aligned_storage(aligned_storage&&)            = delete;
    aligned_storage& operator=(aligned_storage&&) = delete;

    //! Destroys the contained object if `is_constructed()` is `true`.
    ~aligned_storage()
    {
      destroy();
    }

    /*!
      Constructs `T` in-place from \p args and returns a reference to it.

      If an object is already constructed, it is destroyed first.
    */
    template<typename... Args>
    T& construct(Args&&... args)
    {
      if (constructed_)
        destroy();

      constructed_ = true;
      new (&storage_) T{std::forward<Args>(args)...};

      return get();
    }

    //! Destroys the contained object if constructed; otherwise a no-op.
    void destroy()
    {
      if (constructed_)
      {
        constructed_ = false;
        get().~T();
      }
    }

    //! Returns `true` if a `T` object is currently alive in this storage.
    bool is_constructed() const noexcept
    {
      return constructed_;
    }

    /*!
      Returns a reference to the contained object.

      \pre `is_constructed()` must be `true`.
    */
    T& get() noexcept
    {
      return *std::launder(reinterpret_cast<T*>(&storage_));
    }

    //! \overload
    const T& get() const noexcept
    {
      return *std::launder(reinterpret_cast<const T*>(&storage_));
    }

  private:
    bool constructed_{false};
    alignas(T) std::byte storage_[sizeof(T)]{};
  };
}