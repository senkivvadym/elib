[![CMake CI](https://github.com/senkivvadym/elib/actions/workflows/cmake_multiplatform.yml/badge.svg)](https://github.com/senkivvadym/elib/actions/workflows/cmake_multiplatform.yml)
[![Docs](https://github.com/senkivvadym/elib/actions/workflows/docs.yml/badge.svg)](https://github.com/senkivvadym/elib/actions/workflows/docs.yml)

# elib — C++17 Library for Bare-Metal Embedded Systems

`elib` is a lightweight, deterministic C++17 utility, container, timing, and cooperative scheduling library designed for bare-metal microcontrollers without heap allocation, exceptions, or RTTI. It builds identically on host compilers for unit testing and with the Arm GNU toolchain for firmware targets.

## Modules & Features

- **Fixed-memory containers**: `elib::array`, `elib::circular_buffer`, `elib::inplace_vector`, `elib::list`, `elib::spsc_queue` (lock-free ISR/thread-safe SPSC queue)
- **Cooperative scheduler & events**: `elib::kernel`, `elib::task`, `elib::generic_task`, `elib::event_loop`
- **Time management (`elib::time`)**: `core_clock`, `system_clock`, `timer`, `elapsed_timer`, `deadline_timer`
- **Binary serialization (`elib::data`)**: `output_stream`, `input_stream`, `stream_ext`
- **Utilities & vocabulary types**: `elib::aligned_storage`, `elib::scope_exit`, `elib::callback`, `elib::error`, `elib::error_code`, `elib::error_code_ext`, `elib::expected`, `elib::optional`, `elib::span`, `elib::function_ref`, `elib::inplace_function`, `ELIB_ASSERT` / `ELIB_PANIC`

## Repository Layout

- `include/elib/` — public headers (plus vendored header-only dependencies in `include/elib/external/`)
- `src/` — compiled core implementation (`kernel`, `task`, `time/system_clock`, `time/timer`)
- `tests/` — Catch2 + Trompeloeil host unit tests and mock configuration (`tests/host/`)
- `cmake/` — ARM toolchain file (`gcc_arm_none_eabi.cmake`) and CMake package config template (`elibConfig.cmake.in`)
- `.vscode/` — VS Code + `clangd` settings and recommended extensions
- `.devcontainer/` — Docker-based ARM + host development container

## Requirements

For host builds and unit tests:

- CMake 3.25 or newer
- Ninja (used by the `host_*` and `arm_gcc_*` presets)
- A C++17 compiler (GCC, Clang, or MSVC)

For ARM cross-compilation:

- Arm GNU Toolchain (`arm-none-eabi-g++` on `PATH`, or pass `ARM_TOOLCHAIN_DIR`)

Optional development tools:

- `clangd`, `clang-format`, `clang-tidy`, `ccache`, Docker (for DevContainer)

## Using `elib` in Your Project

### As a CMake Subdirectory / Git Submodule

```cmake
add_subdirectory(external/elib)
target_link_libraries(your_target PRIVATE elib::elib)
```

### As an Installed CMake Package

```bash
cmake --preset host_release
cmake --build --preset host_release
cmake --install build/Windows/host_release --prefix /path/to/install
```

```cmake
find_package(elib REQUIRED)
target_link_libraries(your_target PRIVATE elib::elib)
```

## Configuration (`elib.tweaks.h` & Assertions)

`elib` uses the `__has_include("elib.tweaks.h")` pattern in `include/elib/config.h` so applications can override compile-time limits and clock types without modifying the library.

Place `elib.tweaks.h` in an include directory visible to your target:

```cpp
// elib.tweaks.h
#pragma once

// Override assertion/error handler behavior (optional)
#define ELIB_USER_ERROR_HANDLER
// #define ELIB_CONFIG_NO_ASSERTS

namespace elib
{
  namespace time::config
  {
    using system_clock_rep    = std::uint32_t;
    using system_clock_period = std::milli;
    inline constexpr std::size_t max_timer_num = 16;
  }

  namespace event::config
  {
    inline constexpr std::size_t max_event_loop_num     = 10;
    inline constexpr std::size_t max_event_per_call_num = 25;
  }

  namespace kernel::config
  {
    inline constexpr std::size_t max_task_num = 12;
  }
}
```

Key integration hooks:

- **System tick**: Call `elib::time::system_clock::increment()` (or `set()`) from your SysTick / hardware timer interrupt when using `elib::time::system_clock`, `elib::time::timer`, or `elib::kernel`.
- **Error handling (`include/elib/assert.h`)**:
  - By default, failed `ELIB_ASSERT` / `ELIB_PANIC` checks call `std::abort()`.
  - Define `ELIB_USER_ERROR_HANDLER` to supply your own `void elib::on_error(const char* file, int line, const char* message)` implementation.
  - Define `ELIB_CONFIG_NO_ASSERTS` to compile out assertions (`NDEBUG` disables `ELIB_ASSERT_DEBUG`).

## Building & Testing

`CMakePresets.json` provides single-config Ninja presets (outputs under `build/<OS>/<preset>/`) alongside the multi-config `default` preset:

| Preset | Purpose | Tests (`BUILD_TESTING`) |
| --- | --- | --- |
| `host_debug` | Host C++17 Debug (Ninja) | `ON` |
| `host_release` | Host C++17 Release (Ninja) | `ON` |
| `arm_gcc_debug` | ARM Cortex-M Debug (`cmake/gcc_arm_none_eabi.cmake`) | `OFF` |
| `arm_gcc_release` | ARM Cortex-M Release (`cmake/gcc_arm_none_eabi.cmake`) | `OFF` |
| `docs` | Doxygen API documentation (Ninja) | `OFF` |
| `default` | Host auto-detect preset (multi-config, used by CI) | default (`ON`) |

Workflow presets:

```bash
# Host configure, build, and run Catch2 unit tests
cmake --workflow --preset host-ci

# ARM cross-compile configure and build (no exceptions/RTTI)
cmake --workflow --preset arm-ci

# Build Doxygen API documentation (WARN_AS_ERROR = YES)
cmake --workflow --preset docs

# Host default release build + CPack source archive
cmake --workflow --preset default-release-package
```

Additional useful commands:

```bash
# Run with AddressSanitizer + UndefinedBehaviorSanitizer (GCC/Clang Debug) or ASan (MSVC Debug)
cmake --preset host_debug -DBUILDSYS_SANITIZER=MaxSan
cmake --build --preset host_debug
ctest --preset host_debug

# Verify every public header in FILE_SET HEADERS is self-contained
cmake --preset host_debug -DCMAKE_VERIFY_INTERFACE_HEADER_SETS=ON
cmake --build --preset host_debug --target all_verify_interface_header_sets
```

### Documentation

Published API documentation is available at [senkivvadym.github.io/elib](https://senkivvadym.github.io/elib/) and deployed automatically from `master` via GitHub Pages.

API documentation uses Qt-style Doxygen comments (see [DOCUMENTATION.md](DOCUMENTATION.md)) and is built with `WARN_AS_ERROR = YES`:

```bash
cmake --workflow --preset docs
```

Output HTML is written to `build/<OS>/docs/docs/html/index.html`.

## Development Environment

- **VS Code + `clangd`**: `.vscode/settings.json` disables the Microsoft IntelliSense engine, exports `compile_commands.json` to `.build-meta/compile_commands.json`, enables format-on-save with `clangd`, and passes `--query-driver` for both Arm GNU (`arm-none-eabi-g*`) and host (`gcc*` / `g++*`) toolchains. `.vscode/extensions.json` lists the recommended extensions.
- **Standalone header support**: `.clangd` strips GCC-only flags (`-fstack-usage`, `--specs=*`, `-Wduplicated-branches`, `-Wduplicated-cond`, `-Wlogical-op`) and adds `-x c++ -I../../../include` for first-party headers.
- **Formatting & linting**: `.clang-format` and `.clang-tidy` enforce the project's formatting rules and STL-style naming conventions documented in [NAMING.md](NAMING.md), while excluding `include/elib/external/`, `build/`, and `_deps/`.
- **DevContainer**: `.devcontainer/devcontainer.json` uses `ghcr.io/senkivvadym/arm-embedded-devcontainer:v2.2` with persistent volumes for Linux build artifacts, `.build-meta`, `.cache`, `clangd` index, and `ccache` (default preset: `host_debug`).
- **Local overrides**: Place machine-specific presets in `CMakeUserPresets.json` (already listed in `.gitignore`).

## Continuous Integration

[`.github/workflows/cmake_multiplatform.yml`](.github/workflows/cmake_multiplatform.yml) runs on pushes/PRs to `master` and manual `workflow_dispatch`:

- **Host matrix**: Ubuntu GCC Debug (with `BUILDSYS_SANITIZER=MaxSan`), Ubuntu GCC Release (also packages the source archive via CPack), Windows MSVC Debug, and Windows MSVC Release. Each leg builds, runs `all_verify_interface_header_sets`, and executes all Catch2 tests via `ctest`; non-sanitized legs also install the library and build/run a downstream `find_package(elib REQUIRED)` smoke test.
- **ARM matrix**: Cross-compiles `arm_gcc_debug` and `arm_gcc_release` inside the ARM devcontainer image and runs `all_verify_interface_header_sets`.

[`.github/workflows/docs.yml`](.github/workflows/docs.yml) runs separately on doc-relevant changes (`include/elib/**`, `docs/**`, `*.md`, `CMakeLists.txt`, `CMakePresets.json`) and manual `workflow_dispatch`, so documentation issues do not fail main CI:

- **Build Doxygen Docs**: Generates HTML documentation inside the ARM devcontainer image with `WARN_AS_ERROR = YES`.
- **Deploy to GitHub Pages**: Publishes the generated site to GitHub Pages on pushes (and manual runs) to `master`.

## License & Third-Party Dependencies

`elib` is distributed under the Boost Software License 1.0 (see [LICENSE](LICENSE)).

Vendored header-only dependencies under `include/elib/external/` (see also [DEPENDENCIES.md](DEPENDENCIES.md)):

- **expected-lite** — Martin Moene (Boost Software License 1.0)
- **optional-lite** — Martin Moene (Boost Software License 1.0)
- **span-lite** — Martin Moene (Boost Software License 1.0 / MIT)
- **SG14 (`inplace_function`, `inplace_vector`, `algorithm_ext`)** — ISO C++ SG14 (Boost Software License 1.0)
- **tl::function_ref** — Sy Brand (CC0 1.0 Universal)
