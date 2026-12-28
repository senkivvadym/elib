# Documentation Conventions

`elib` uses **Qt-style Doxygen** comments in public headers (`include/elib/`) as the single source of truth for both generated API documentation and `clangd` hover tooltips.

Implementation files (`src/*.cpp`) should not duplicate API Doxygen comments. Third-party headers under `include/elib/external/` are excluded from Doxygen.

## File Header

Every first-party header (`include/elib/`, excluding `external/`) and source file (`src/`) starts with a plain 2-line SPDX copyright notice (intentionally non-Doxygen so it does not repeat on every API page), followed by a blank line and the `\file` block in headers:

```cpp
// Copyright (c) 2024-2026 Vadym Senkiv
// SPDX-License-Identifier: BSL-1.0

/*!
  \file example.h
  \ingroup elib_core
  One-line summary of the header.
*/
```

## Comment Syntax

Doxygen is configured with `QT_AUTOBRIEF = YES`, so the first sentence (ending with a period) automatically becomes the brief description without a `\brief` tag.

- **Single-line comments** (`//!`) — default for simple functions, aliases, constants, and struct fields:
  ```cpp
  //! Returns the number of elements currently stored.
  [[nodiscard]] constexpr size_type size() const noexcept { return size_; }
  ```

- **Multi-line blocks** (clean indented `/*! ... */`, no leading `*`) — for files, classes, and functions requiring detail paragraphs, tags, or examples:
  ```cpp
  /*!
    Resizes the array to contain \p count elements.

    Truncates if \p count < `size()`; zero-initializes new elements when expanding.

    \param count New element count; must not exceed `Capacity`.
    \return `true` on success, `false` if \p count exceeds `Capacity`.
  */
  ```

- **Commands:** Use backslash commands exclusively: `\file`, `\defgroup`, `\ingroup`, `\name`, `\tparam`, `\param`, `\return`, `\pre`, `\note`, `\warning`, `\p`, `\code{.cpp}` / `\endcode`.
- **Inline code:** Use Markdown backticks for expressions, types, constants, and literals (`true`, `false`, `nullptr`, `end()`, `elib::kernel::process_all()`). Use `\p name` when referencing a parameter by name.

## Conciseness Rules

1. **Do not restate the signature.** If the summary sentence and parameter name already explain the parameter (e.g., `push_back(const T& value)`), omit `\param`. Add `\param` or `\tparam` only for constraints, units, ranges, trivial-type requirements, or ownership rules.
2. **Skip trivial special members.** Do not document `= delete` members or defaulted Rule-of-5 constructors/destructors unless they have non-obvious semantics (e.g., RAII registration, O(N) move, deferred construction).
3. **Group repetitive APIs.** Use member groups (`//! \name Iterators`, `//! @{` ... `//! @}`) with `DISTRIBUTE_GROUP_DOC = YES` for iterator families, STL type aliases, const/non-const overloads, and stream operators.
4. **Always document embedded-critical contracts** where applicable:
   - **ISR / thread safety** (SPSC, SPMC, lock-free, single-producer, not ISR-safe).
   - **Allocation behavior** (zero heap allocation, or `std::function` SBO caveat).
   - **Failure and overflow semantics** (returns `false`/`nullptr`/`end()`, clamps, latches overflow, triggers `ELIB_ASSERT`, unsigned wraparound on 32-bit counters).
   - **Preconditions and lifetime** (`\pre`, RAII registration/unregistration, non-owning views).
5. **Public API only.** Exclude internal `detail` / `impl` namespaces and private members from generated documentation.

## Module Groups

All public headers belong to one of six Doxygen groups defined in [docs/modules.dox](docs/modules.dox):

| Group | Title | Headers |
| :--- | :--- | :--- |
| `elib_containers` | Fixed-Memory Containers | `array.h`, `circular_buffer.h`, `inplace_vector.h`, `list.h`, `spsc_queue.h` |
| `elib_scheduler` | Cooperative Scheduler & Events | `kernel.h`, `task.h`, `event_loop.h` |
| `elib_time` | Time Management | `time/core_clock.h`, `time/system_clock.h`, `time/timer.h`, `time/elapsed_timer.h`, `time/deadline_timer.h` |
| `elib_data` | Binary Serialization | `stream.h`, `data/stream_ext.h` |
| `elib_core` | Configuration, Assertions & Utilities | `config.h`, `assert.h`, `algorithm.h`, `callback.h`, `error.h`, `memory.h`, `scope.h`, `utility.h` |
| `elib_vocabulary` | Vocabulary Type Aliases | `expected.h`, `optional.h`, `span.h`, `function_ref.h`, `inplace_function.h` |

## Building Documentation Locally

Requires Doxygen (Graphviz `dot` is optional). Doxygen runs with `WARN_AS_ERROR = YES`.

```bash
cmake --preset host_debug -DELIB_BUILD_DOCS=ON
cmake --build --preset host_debug --target docs
```

The generated HTML output is written to `build/<OS>/host_debug/docs/html/index.html`.
