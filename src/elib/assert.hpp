// Copyright (c) 2024-2026 Vadym Senkiv
// SPDX-License-Identifier: BSL-1.0

/*!
  \file assert.hpp
  \ingroup elib_core
  Runtime assertion and panic handling macros.

  Failed checks invoke `elib::on_error()`, which calls `std::abort()` by default
  (terminating host processes or linking to the system exit handler on embedded targets).

  Configuration macros (define in `elib.tweaks.hpp` or build flags):
  - `ELIB_CONFIG_NO_ASSERTS`: Compiles out all assertions, including critical checks.
  - `ELIB_USER_ERROR_HANDLER`: Requires the application to define `elib::on_error()`.
  - `NDEBUG`: Standard macro disabling `ELIB_ASSERT_DEBUG`.
*/

#pragma once

#include <elib/config.hpp>
#include <cstdlib> // for std::abort

namespace elib
{
#if defined(ELIB_USER_ERROR_HANDLER)
  /*!
    User-defined error handler invoked by `ELIB_ASSERT` and `ELIB_PANIC`.

    \note Must be implemented by the application when `ELIB_USER_ERROR_HANDLER` is defined.
  */
  extern void on_error(const char* file, int line, const char* message);

#else
  /*!
    Default portable error handler invoking `std::abort()`.

    Terminates the process on host builds and delegates to the system exit handler
    (e.g., `_exit`) on embedded targets.
  */
  inline void on_error(const char* /*file*/, int /*line*/, const char* /*message*/)
  {
    std::abort();
  }
#endif
}

// --------------------------------------------------------------------------
// 1. Critical Assert Macros (Always Active unless ELIB_CONFIG_NO_ASSERTS)
// --------------------------------------------------------------------------

#if defined(ELIB_CONFIG_NO_ASSERTS)

  //! Evaluates \p condition and calls `elib::on_error()` with \p message on failure (no-op when `ELIB_CONFIG_NO_ASSERTS` is defined).
  #define ELIB_ASSERT(condition, message) ((void)0)
  //! Unconditionally calls `elib::on_error()` with \p message (no-op when `ELIB_CONFIG_NO_ASSERTS` is defined).
  #define ELIB_PANIC(message)             ((void)0)

#else

  //! Evaluates \p condition and calls `elib::on_error()` with \p message on failure (no-op when `ELIB_CONFIG_NO_ASSERTS` is defined).
  #define ELIB_ASSERT(condition, message) \
    do { \
      if (!(condition)) { \
        ::elib::on_error(__FILE__, __LINE__, message); \
      } \
    } while (0)

  //! Unconditionally calls `elib::on_error()` with \p message (no-op when `ELIB_CONFIG_NO_ASSERTS` is defined).
  #define ELIB_PANIC(message) \
    ::elib::on_error(__FILE__, __LINE__, message)

#endif

// --------------------------------------------------------------------------
// 2. Debug Assert Macros (Active only in Debug Builds)
// --------------------------------------------------------------------------
// Enabled only if:
// 1. ELIB_CONFIG_NO_ASSERTS is NOT defined (Master Kill-Switch)
// 2. NDEBUG is NOT defined (Standard Release Switch)

#if !defined(ELIB_CONFIG_NO_ASSERTS) && !defined(NDEBUG)
  //! Debug-only assertion active when neither `ELIB_CONFIG_NO_ASSERTS` nor `NDEBUG` is defined.
  #define ELIB_ASSERT_DEBUG(condition, message) ELIB_ASSERT(condition, message)
#else
  //! Debug-only assertion active when neither `ELIB_CONFIG_NO_ASSERTS` nor `NDEBUG` is defined.
  #define ELIB_ASSERT_DEBUG(condition, message) ((void)0)
#endif