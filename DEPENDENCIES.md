# Third-Party Dependencies

`elib` vendors small, freestanding, header-only libraries under `include/elib/external/` and exposes them through thin first-party wrapper headers in `include/elib/`.

## Vendored Libraries

| Library | Wrapper Header | Upstream Path | Version / Commit | License |
| --- | --- | --- | --- | --- |
| [expected-lite](https://github.com/martinmoene/expected-lite) | `include/elib/expected.h` | `include/elib/external/expected-lite/expected.hpp` | `0.9.0` | BSL-1.0 |
| [optional-lite](https://github.com/martinmoene/optional-lite) | `include/elib/optional.h` | `include/elib/external/optional-lite/optional.hpp` | `3.6.0` | BSL-1.0 |
| [span-lite](https://github.com/martinmoene/span-lite) | `include/elib/span.h` | `include/elib/external/span-lite/span.hpp` | `0.11.0` | BSL-1.0 / MIT |
| [SG14](https://github.com/Quuxplusone/SG14) (`inplace_function`, `inplace_vector`, `algorithm_ext`) | `include/elib/inplace_function.h`, `include/elib/inplace_vector.h`, `include/elib/algorithm.h` | `include/elib/external/SG14/` | unpinned snapshot | BSL-1.0 |
| [tl::function_ref](https://github.com/TartanLlama/function_ref) | `include/elib/function_ref.h` | `include/elib/external/tl/function_ref.hpp` | `1.0.0` | CC0-1.0 |

## Dependency Handling Policy

- **Public header-only dependencies** are vendored under `include/elib/external/` and installed alongside `elib`'s public headers so offline/air-gapped embedded builds, `add_subdirectory`, `find_package(elib)`, and CPack source archives stay completely self-contained.
- **Test-only dependencies** (`Catch2`, `trompeloeil`) are fetched via CMake `FetchContent` in `tests/CMakeLists.txt`.
- **Namespace handling**: wrapper headers re-export symbols into `namespace elib` via `using` declarations without redefining upstream namespace macros, avoiding ODR/macro conflicts when consumers also include the upstream headers directly.
- When `std::span`, `std::optional`, or `std::expected` are available (C++20 / C++23), the corresponding `*-lite` headers automatically select the standard library type.

## Updating a Vendored Header

1. Replace the header under `include/elib/external/<name>/` (and its license file, if bundled) from a specific release tag or commit SHA.
2. Update the version/commit column in this file.
3. Verify host and ARM builds, `all_verify_interface_header_sets`, unit tests, and install/`find_package(elib)` consumption.
