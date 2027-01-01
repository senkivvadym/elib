# Error Handling Guide {#error_handling}

`<elib/error.hpp>` provides zero-overhead, exception-free, RTTI-free error handling primitives designed for bare-metal embedded systems. They compose naturally with `<elib/expected.hpp>` (`elib::expected<T, E>`).

## Choosing an Error Type

| Type | Size / Cost | When to Use |
| :--- | :--- | :--- |
| `elib::error<Enum>` | `sizeof(Enum)`, trivially copyable | Concrete drivers and modules where callers know the exact error enum and want compiler exhaustiveness checks (`switch (err.value())`). |
| `elib::error_code` / `elib::basic_error_code<Config>` | `sizeof(value_type) + sizeof(context_type)`, trivially copyable | Virtual/polymorphic interfaces, HAL boundaries, event queues, and wire-serializable fault reporting where the concrete enum is type-erased. |
| `elib::error_code_ext` / `elib::basic_error_code_ext<Config>` | `basic_error_code<Config>` + `std::string_view`, trivially copyable | Diagnostic, CLI, or logging boundaries that benefit from an optional non-owning human-readable description alongside `{value, context}`. |

---

## 1. Typed Errors with `elib::error<Enum>` and `elib::error_traits<Enum>`

Any scoped or unscoped enum works with `elib::error<Enum>` out of the box (treating `static_cast<Enum>(0)` as success):

```cpp
#include <elib/error.hpp>
#include <elib/expected.hpp>

enum class i2c_err : std::uint8_t
{
  ok      = 0,
  nack    = 1,
  timeout = 2,
  bus     = 3,
};

elib::expected<std::uint8_t, elib::error<i2c_err>> read_register(std::uint8_t reg)
{
  if (reg == 0xFF)
  {
    return elib::make_unexpected(elib::error<i2c_err>{i2c_err::nack});
  }
  return std::uint8_t{0x42};
}
```

Specialize `elib::error_traits<Enum>` to customize any subset of `ok_value`, `is_ok(Enum)`, `context`, and `message(Enum)`. Unused members are optional and `message()` is only instantiated if called:

```cpp
enum class subsystem : std::uint32_t
{
  none = 0,
  i2c  = 1,
  spi  = 2,
};

template<>
struct elib::error_traits<i2c_err>
{
  static constexpr auto ok_value = i2c_err::ok;
  static constexpr auto context  = subsystem::i2c;

  [[nodiscard]] static constexpr std::string_view message(i2c_err value) noexcept
  {
    switch (value)
    {
      case i2c_err::ok:      return "ok";
      case i2c_err::nack:    return "nack";
      case i2c_err::timeout: return "timeout";
      case i2c_err::bus:     return "bus error";
    }
    return "unknown";
  }
};
```

For enums with multiple success codes (e.g. non-negative values), override only `is_ok`:

```cpp
enum class transfer_status : std::int32_t
{
  io_fail = -2,
  timeout = -1,
  ok      = 0,
  partial = 1,
};

template<>
struct elib::error_traits<transfer_status>
{
  [[nodiscard]] static constexpr bool is_ok(transfer_status value) noexcept
  {
    return static_cast<std::int32_t>(value) >= 0;
  }
};
```

---

## 2. Type-Erasing Across Boundaries (`elib::error_code` & `elib::error_code_ext`)

When a driver implements a virtual interface or reports faults across layers, `elib::error<Enum>` (or the enum directly) converts implicitly into `elib::error_code` and `elib::error_code_ext`, automatically propagating `error_traits<Enum>::context` and `error_traits<Enum>::message()`:

```cpp
class sensor_interface
{
public:
  virtual ~sensor_interface() = default;
  virtual elib::error_code sample() noexcept = 0;
};

elib::error<i2c_err> i2c_read() noexcept;

class imu_sensor final : public sensor_interface
{
public:
  elib::error_code sample() noexcept override
  {
    const auto err = i2c_read();
    if (err.failure())
    {
      return err; // context = subsystem::i2c, value = static_cast<int32_t>(err.value())
    }
    return {}; // {ok_value, default_context}
  }
};
```

At diagnostic or logging boundaries, `elib::error_code_ext` carries a non-owning `std::string_view` description while comparing equal to its underlying `elib::error_code`:

```cpp
const elib::error_code_ext diag{i2c_err::timeout, "imu whoami probe"};
// diag.context() == static_cast<std::uint32_t>(subsystem::i2c)
// diag.description() == "imu whoami probe"
// diag == elib::error_code{i2c_err::timeout} -> true (description ignored in comparisons)
```

> **Lifetime note:** `description()` is a non-owning `std::string_view`. Pass only string literals or buffers whose lifetime outlives the `error_code_ext` instance.

---

## 3. Customizing `elib::basic_error_code<Config>`

`elib::error_code` and `elib::error_code_ext` are aliases for `elib::basic_error_code<elib::default_error_code_config>` and `elib::basic_error_code_ext<elib::default_error_code_config>`.

Define your own config policy to customize any subset of:
- `value_type` — non-`bool` integral type (default: `std::int32_t`)
- `context_type` — non-`bool` integral, enum, `std::string_view`, or non-function pointer (default: `std::uint32_t`)
- `ok_value` — sentinel value for success (default: `value_type{}`)
- `default_context` — default context value (default: `context_type{}`)
- `is_ok(value_type)` — optional success predicate (default: `value == ok_value`)
- `context_equal(context_type, context_type)` / `context_less(context_type, context_type)` — optional context comparators

### Compact MCU Fault Code (4 bytes)

```cpp
struct compact_config
{
  using value_type   = std::int16_t;
  using context_type = std::uint8_t;
};

using compact_error_code = elib::basic_error_code<compact_config>;
```

### POSIX / Zephyr-Style Non-Negative Success

```cpp
struct posix_config
{
  using value_type = std::int32_t;

  [[nodiscard]] static constexpr bool is_ok(value_type value) noexcept { return value >= 0; }
};

using posix_error_code = elib::basic_error_code<posix_config>;
```

### Named Context (`std::string_view`)

```cpp
struct named_context_config
{
  using value_type   = std::int32_t;
  using context_type = std::string_view;

  static constexpr context_type default_context = "unknown";
};

using named_error_code     = elib::basic_error_code<named_context_config>;
using named_error_code_ext = elib::basic_error_code_ext<named_context_config>;

// Note: for string-like context_type, 2-arg (value, str) sets context;
// use 3-arg (value, context, description) or (named_error_code{value}, description) to set description.
constexpr named_error_code_ext err{i2c_err::timeout, "i2c1", "clock stretch timeout"};
```

### Static Descriptor Pointer Context (`const domain*`)

```cpp
struct error_domain
{
  const char* name;
  std::uint16_t id;
};

constexpr error_domain k_spi_domain{"spi", 1};

struct domain_ptr_config
{
  using value_type   = std::int16_t;
  using context_type = const error_domain*; // defaults to nullptr
};

using domain_error_code = elib::basic_error_code<domain_ptr_config>;
constexpr domain_error_code err{-1, &k_spi_domain};
```

> **Pointer comparison note:** By default, pointer contexts compare by address (`==` and `std::less`). For `const char*` contexts where content comparison is desired, prefer `std::string_view` or provide `context_equal` / `context_less` in your config struct.
