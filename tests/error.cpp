#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <elib/error.hpp>
#include <elib/expected.hpp>
#include <limits>
#include <string_view>
#include <type_traits>

namespace
{
  enum class subsystem : std::uint32_t
  {
    none = 0,
    i2c  = 1,
    spi  = 2,
    uart = 3,
  };

  enum class plain_err : std::uint8_t
  {
    ok      = 0,
    timeout = 1,
    busy    = 2,
  };

  enum class i2c_err : std::uint8_t
  {
    ok      = 0,
    nack    = 1,
    timeout = 2,
    bus     = 3,
  };

  enum class custom_ok_err : std::int32_t
  {
    fail = 0,
    ok   = 1,
    busy = 2,
  };

  enum class multi_ok_err : std::int32_t
  {
    io_fail = -2,
    timeout = -1,
    ok      = 0,
    partial = 1,
  };

  enum class cstr_msg_err : std::uint8_t
  {
    ok      = 0,
    known   = 1,
    unknown = 2,
  };

  enum class named_err : std::uint8_t
  {
    ok      = 0,
    timeout = 1,
    fault   = 2,
  };

  struct custom_domain
  {
    const char* name;
    std::uint16_t id;
  };

  constexpr custom_domain k_spi_domain{"spi", 1};
  constexpr custom_domain k_can_domain{"can", 2};

  enum class ptr_ctx_err : std::uint8_t
  {
    ok   = 0,
    fail = 1,
  };

  struct compact_config
  {
    using value_type   = std::int16_t;
    using context_type = std::uint8_t;

    static constexpr value_type ok_value          = 1;
    static constexpr context_type default_context = 0xFFu;
  };

  struct posix_like_config
  {
    using value_type = std::int32_t;

    [[nodiscard]] static constexpr bool is_ok(value_type value) noexcept { return value >= 0; }
  };

  struct enum_context_config
  {
    using value_type   = std::int16_t;
    using context_type = subsystem;

    static constexpr context_type default_context = subsystem::none;
  };

  struct sv_context_config
  {
    using value_type   = std::int32_t;
    using context_type = std::string_view;

    static constexpr context_type default_context = "unknown";
  };

  struct cstr_content_config
  {
    using value_type   = std::int32_t;
    using context_type = const char*;

    [[nodiscard]] static constexpr std::string_view to_sv(const char* ptr) noexcept
    {
      return ptr != nullptr ? std::string_view{ptr} : std::string_view{};
    }

    [[nodiscard]] static constexpr bool context_equal(const char* lhs, const char* rhs) noexcept
    {
      return to_sv(lhs) == to_sv(rhs);
    }

    [[nodiscard]] static constexpr bool context_less(const char* lhs, const char* rhs) noexcept
    {
      return to_sv(lhs) < to_sv(rhs);
    }
  };

  struct domain_ptr_config
  {
    using value_type   = std::int16_t;
    using context_type = const custom_domain*;
  };
}

template<>
struct elib::error_traits<i2c_err>
{
  static constexpr auto ok_value = i2c_err::ok;
  static constexpr auto context  = subsystem::i2c;

  [[nodiscard]] static constexpr std::string_view message(i2c_err value) noexcept
  {
    switch (value)
    {
      case i2c_err::ok:
        return "ok";
      case i2c_err::nack:
        return "nack";
      case i2c_err::timeout:
        return "timeout";
      case i2c_err::bus:
        return "bus error";
    }
    return "unknown";
  }
};

// Partial specialization: only ok_value
template<>
struct elib::error_traits<custom_ok_err>
{
  static constexpr auto ok_value = custom_ok_err::ok;
};

// Partial specialization: only is_ok
template<>
struct elib::error_traits<multi_ok_err>
{
  [[nodiscard]] static constexpr bool is_ok(multi_ok_err value) noexcept
  {
    return static_cast<std::int32_t>(value) >= 0;
  }
};

// Partial specialization: message returning const char* (including nullptr)
template<>
struct elib::error_traits<cstr_msg_err>
{
  [[nodiscard]] static constexpr const char* message(cstr_msg_err value) noexcept
  {
    switch (value)
    {
      case cstr_msg_err::known:
        return "known error";
      default:
        return nullptr;
    }
  }
};

template<>
struct elib::error_traits<named_err>
{
  static constexpr std::string_view context = "uart";

  [[nodiscard]] static constexpr std::string_view message(named_err value) noexcept
  {
    switch (value)
    {
      case named_err::ok:
        return "ok";
      case named_err::timeout:
        return "uart timeout";
      case named_err::fault:
        return "uart fault";
    }
    return {};
  }
};

template<>
struct elib::error_traits<ptr_ctx_err>
{
  static constexpr const custom_domain* context = &k_spi_domain;
};

// Config type validation checks
static_assert(elib::detail::is_valid_value_type_v<std::int8_t>);
static_assert(elib::detail::is_valid_value_type_v<std::uint32_t>);
static_assert(!elib::detail::is_valid_value_type_v<bool>);
static_assert(!elib::detail::is_valid_value_type_v<float>);
static_assert(!elib::detail::is_valid_value_type_v<subsystem>);
static_assert(!elib::detail::is_valid_value_type_v<const std::int32_t>);
static_assert(!elib::detail::is_valid_value_type_v<std::int32_t&>);

static_assert(elib::detail::is_valid_context_type_v<std::uint8_t>);
static_assert(elib::detail::is_valid_context_type_v<std::int32_t>);
static_assert(elib::detail::is_valid_context_type_v<subsystem>);
static_assert(elib::detail::is_valid_context_type_v<std::string_view>);
static_assert(elib::detail::is_valid_context_type_v<const char*>);
static_assert(elib::detail::is_valid_context_type_v<const custom_domain*>);
static_assert(elib::detail::is_valid_context_type_v<const void*>);
static_assert(!elib::detail::is_valid_context_type_v<bool>);
static_assert(!elib::detail::is_valid_context_type_v<double>);
static_assert(!elib::detail::is_valid_context_type_v<custom_domain>);
static_assert(!elib::detail::is_valid_context_type_v<const std::uint32_t>);
static_assert(!elib::detail::is_valid_context_type_v<std::uint32_t&>);
static_assert(!elib::detail::is_valid_context_type_v<void (*)()>);

// Compile-time layout, triviality, and conversion checks
static_assert(sizeof(elib::error<plain_err>) == sizeof(plain_err));
static_assert(std::is_trivially_copyable_v<elib::error<plain_err>>);
static_assert(sizeof(elib::error_code) == sizeof(std::int32_t) + sizeof(std::uint32_t));
static_assert(std::is_trivially_copyable_v<elib::error_code>);
static_assert(std::is_trivially_copyable_v<elib::error_code_ext>);
static_assert(!std::is_convertible_v<std::int32_t, elib::error_code>);
static_assert(!std::is_convertible_v<std::int32_t, elib::error_code_ext>);

static_assert(elib::detail::fits_in_v<std::int8_t, elib::error_code::value_type>);
static_assert(elib::detail::fits_in_v<std::uint8_t, elib::error_code::value_type>);
static_assert(elib::detail::fits_in_v<std::int16_t, elib::error_code::value_type>);
static_assert(elib::detail::fits_in_v<std::uint16_t, elib::error_code::value_type>);
static_assert(elib::detail::fits_in_v<std::int32_t, elib::error_code::value_type>);
static_assert(!elib::detail::fits_in_v<std::uint32_t, elib::error_code::value_type>);
static_assert(!elib::detail::fits_in_v<std::int64_t, elib::error_code::value_type>);
static_assert(!elib::detail::fits_in_v<std::uint64_t, elib::error_code::value_type>);

static_assert(elib::detail::fits_in_v<std::uint8_t, elib::error_code::context_type>);
static_assert(elib::detail::fits_in_v<std::uint16_t, elib::error_code::context_type>);
static_assert(elib::detail::fits_in_v<std::uint32_t, elib::error_code::context_type>);
static_assert(!elib::detail::fits_in_v<std::int32_t, elib::error_code::context_type>);
static_assert(!elib::detail::fits_in_v<std::uint64_t, elib::error_code::context_type>);

TEST_CASE("elib::error: default traits", "[error]")
{
  constexpr elib::error<plain_err> ok_err;
  static_assert(ok_err.success());
  static_assert(!ok_err.failure());
  static_assert(ok_err.value() == plain_err::ok);
  static_assert(ok_err.raw() == 0);
  static_assert(ok_err.message().empty());

  REQUIRE(ok_err.success());
  REQUIRE_FALSE(ok_err.failure());
  REQUIRE(ok_err == plain_err::ok);
  REQUIRE(plain_err::ok == ok_err);
  REQUIRE(ok_err.message().empty());

  elib::error<plain_err> err = plain_err::timeout;
  REQUIRE(err.failure());
  REQUIRE_FALSE(err.success());
  REQUIRE(err.value() == plain_err::timeout);
  REQUIRE(err.raw() == 1);
  REQUIRE(err == plain_err::timeout);
  REQUIRE(err != ok_err);
  REQUIRE(ok_err < err);

  err.assign(plain_err::busy);
  REQUIRE(err == plain_err::busy);

  err.clear();
  REQUIRE(err.success());
  REQUIRE(err == plain_err::ok);
}

TEST_CASE("elib::error: custom error_traits", "[error]")
{
  SECTION("full specialization with context and message")
  {
    constexpr elib::error<i2c_err> err = i2c_err::timeout;
    static_assert(err.failure());
    static_assert(err.message() == "timeout");

    REQUIRE(err.value() == i2c_err::timeout);
    REQUIRE(err.message() == "timeout");
  }

  SECTION("partial specialization with custom ok_value")
  {
    constexpr elib::error<custom_ok_err> def;
    static_assert(def.value() == custom_ok_err::ok);
    static_assert(def.success());
    static_assert(def.message().empty());

    elib::error<custom_ok_err> err = custom_ok_err::fail;
    REQUIRE(err.failure());
    REQUIRE_FALSE(err.success());

    err.clear();
    REQUIRE(err.value() == custom_ok_err::ok);
    REQUIRE(err.success());
  }

  SECTION("partial specialization with custom is_ok predicate")
  {
    const elib::error<multi_ok_err> ok0{multi_ok_err::ok};
    const elib::error<multi_ok_err> ok1{multi_ok_err::partial};
    const elib::error<multi_ok_err> err{multi_ok_err::timeout};

    REQUIRE(ok0.success());
    REQUIRE(ok1.success());
    REQUIRE(err.failure());
  }

  SECTION("partial specialization with const char* message including nullptr")
  {
    const elib::error<cstr_msg_err> known{cstr_msg_err::known};
    const elib::error<cstr_msg_err> unknown{cstr_msg_err::unknown};

    REQUIRE(known.message() == "known error");
    REQUIRE(unknown.message().empty());
  }

  SECTION("works with elib::expected")
  {
    auto op = [](bool ok) -> elib::expected<int, elib::error<i2c_err>>
    {
      if (ok)
      {
        return 42;
      }
      return elib::make_unexpected(elib::error<i2c_err>{i2c_err::nack});
    };

    const auto good = op(true);
    REQUIRE(good.has_value());
    REQUIRE(*good == 42);

    const auto bad = op(false);
    REQUIRE_FALSE(bad.has_value());
    REQUIRE(bad.error() == i2c_err::nack);
    REQUIRE(bad.error().message() == "nack");
  }
}

TEST_CASE("elib::error_code: default state & construction", "[error]")
{
  SECTION("default state")
  {
    constexpr elib::error_code error;
    static_assert(error.value() == 0);
    static_assert(error.context() == 0);
    static_assert(error.success());
    static_assert(!error.failure());

    REQUIRE(error.value() == 0);
    REQUIRE(error.context() == 0);
    REQUIRE(error.success());
    REQUIRE_FALSE(error.failure());
  }

  SECTION("raw value and context")
  {
    const elib::error_code e1{1};
    REQUIRE(e1.value() == 1);
    REQUIRE(e1.context() == elib::error_code::default_context);
    REQUIRE(e1.failure());
    REQUIRE_FALSE(e1.success());

    const elib::error_code e2{-1, 42u};
    REQUIRE(e2.value() == -1);
    REQUIRE(e2.context() == 42u);
    REQUIRE(e2.failure());

    const elib::error_code e3{-5, subsystem::spi};
    REQUIRE(e3.value() == -5);
    REQUIRE(e3.context() == static_cast<elib::error_code::context_type>(subsystem::spi));
  }

  SECTION("enum construction with and without context trait")
  {
    enum custom_error : std::int32_t
    {
      success = 0,
      min     = std::numeric_limits<std::int32_t>::min(),
      max     = std::numeric_limits<std::int32_t>::max(),
    };

    REQUIRE(elib::error_code{custom_error::min}.value() == custom_error::min);
    REQUIRE(elib::error_code{custom_error::max}.value() == custom_error::max);
    REQUIRE(elib::error_code{custom_error::success}.value() == custom_error::success);
    REQUIRE(elib::error_code{custom_error::min}.context() == elib::error_code::default_context);

    // Uses error_traits<i2c_err>::context automatically
    const elib::error_code from_trait{i2c_err::timeout};
    REQUIRE(from_trait.value() == static_cast<std::int32_t>(i2c_err::timeout));
    REQUIRE(from_trait.context() == static_cast<std::uint32_t>(subsystem::i2c));

    // Explicit context overrides trait context
    const elib::error_code overridden_enum{i2c_err::timeout, subsystem::uart};
    REQUIRE(overridden_enum.context() == static_cast<std::uint32_t>(subsystem::uart));

    const elib::error_code overridden_raw{i2c_err::timeout, 99u};
    REQUIRE(overridden_raw.context() == 99u);
  }

  SECTION("conversion from elib::error<Enum>")
  {
    const elib::error<i2c_err> typed{i2c_err::nack};

    const elib::error_code e1 = typed;
    REQUIRE(e1.value() == static_cast<std::int32_t>(i2c_err::nack));
    REQUIRE(e1.context() == static_cast<std::uint32_t>(subsystem::i2c));

    const elib::error_code e2{typed, subsystem::spi};
    REQUIRE(e2.context() == static_cast<std::uint32_t>(subsystem::spi));

    const elib::error_code e3{typed, 7u};
    REQUIRE(e3.context() == 7u);
  }
}

TEST_CASE("elib::error_code: clear, assign & comparisons", "[error]")
{
  SECTION("assign & clear")
  {
    elib::error_code error;

    error.assign(-1, 10u);
    REQUIRE(error.value() == -1);
    REQUIRE(error.context() == 10u);

    error.assign(-2, subsystem::spi);
    REQUIRE(error.value() == -2);
    REQUIRE(error.context() == static_cast<std::uint32_t>(subsystem::spi));

    error.assign(i2c_err::bus);
    REQUIRE(error.value() == static_cast<std::int32_t>(i2c_err::bus));
    REQUIRE(error.context() == static_cast<std::uint32_t>(subsystem::i2c));

    error.assign(plain_err::busy, subsystem::uart);
    REQUIRE(error.value() == static_cast<std::int32_t>(plain_err::busy));
    REQUIRE(error.context() == static_cast<std::uint32_t>(subsystem::uart));

    error.clear();
    REQUIRE(error.value() == 0);
    REQUIRE(error.context() == 0);
    REQUIRE(error.success());
    REQUIRE_FALSE(error.failure());
  }

  SECTION("equality and ordering")
  {
    const elib::error_code a{1, subsystem::i2c};
    const elib::error_code b{1, subsystem::i2c};
    const elib::error_code c{2, subsystem::i2c};
    const elib::error_code d{1, subsystem::spi};

    REQUIRE(a == b);
    REQUIRE_FALSE(a != b);
    REQUIRE(a != c);
    REQUIRE(a != d);

    REQUIRE(a < c);
    REQUIRE_FALSE(c < a);
    REQUIRE(c < d); // ordered by context first, then value
    REQUIRE_FALSE(d < c);
    REQUIRE_FALSE(a < b);
  }
}

TEST_CASE("elib::error_code_ext: construction, conversion & comparisons", "[error]")
{
  SECTION("default state")
  {
    constexpr elib::error_code_ext error;
    static_assert(error.value() == 0);
    static_assert(error.context() == 0);
    static_assert(error.description().empty());
    static_assert(error.success());
    static_assert(!error.failure());

    REQUIRE(error.success());
    REQUIRE(error.description().empty());
  }

  SECTION("raw value, context and description")
  {
    const elib::error_code_ext e1{-1, "generic failure"};
    REQUIRE(e1.value() == -1);
    REQUIRE(e1.context() == 0);
    REQUIRE(e1.description() == "generic failure");
    REQUIRE(e1.failure());

    const elib::error_code_ext e2{-2, subsystem::spi, "dma timeout"};
    REQUIRE(e2.value() == -2);
    REQUIRE(e2.context() == static_cast<std::uint32_t>(subsystem::spi));
    REQUIRE(e2.description() == "dma timeout");

    const elib::error_code_ext e3{elib::error_code{-3, 5u}, "from base"};
    REQUIRE(e3.value() == -3);
    REQUIRE(e3.context() == 5u);
    REQUIRE(e3.description() == "from base");
  }

  SECTION("from enum and elib::error<Enum> with trait propagation and overrides")
  {
    const elib::error_code_ext from_enum = i2c_err::timeout;
    REQUIRE(from_enum.value() == static_cast<std::int32_t>(i2c_err::timeout));
    REQUIRE(from_enum.context() == static_cast<std::uint32_t>(subsystem::i2c));
    REQUIRE(from_enum.description() == "timeout");

    const elib::error_code_ext custom_desc{i2c_err::timeout, "imu probe"};
    REQUIRE(custom_desc.context() == static_cast<std::uint32_t>(subsystem::i2c));
    REQUIRE(custom_desc.description() == "imu probe");

    const elib::error_code_ext empty_override{i2c_err::timeout, subsystem::i2c, ""};
    REQUIRE(empty_override.description().empty());

    const elib::error<i2c_err> typed{i2c_err::bus};
    const elib::error_code_ext from_typed = typed;
    REQUIRE(from_typed.value() == static_cast<std::int32_t>(i2c_err::bus));
    REQUIRE(from_typed.context() == static_cast<std::uint32_t>(subsystem::i2c));
    REQUIRE(from_typed.description() == "bus error");

    const elib::error_code_ext from_typed_override{typed, subsystem::uart, "override"};
    REQUIRE(from_typed_override.context() == static_cast<std::uint32_t>(subsystem::uart));
    REQUIRE(from_typed_override.description() == "override");
  }

  SECTION("conversion to error_code and comparison ignoring description")
  {
    const elib::error_code_ext e1{i2c_err::nack, "sensor A"};
    const elib::error_code_ext e2{i2c_err::nack, "sensor B"};
    const elib::error_code base = e1;

    REQUIRE(base == e1.code());
    REQUIRE(e1 == e2);
    REQUIRE(e1 == base);
    REQUIRE(base == e1);
    REQUIRE_FALSE(e1 != e2);
    REQUIRE_FALSE(e1 < e2);
    REQUIRE_FALSE(e2 < e1);
  }

  SECTION("clear and assign")
  {
    elib::error_code_ext error{i2c_err::nack, "initial"};
    REQUIRE(error.failure());
    REQUIRE(error.description() == "initial");

    error.assign(-7, 3u, "reassigned");
    REQUIRE(error.value() == -7);
    REQUIRE(error.context() == 3u);
    REQUIRE(error.description() == "reassigned");

    error.assign(elib::error_code{4, 8u}, "from code");
    REQUIRE(error.value() == 4);
    REQUIRE(error.context() == 8u);
    REQUIRE(error.description() == "from code");

    error.clear();
    REQUIRE(error.success());
    REQUIRE(error.value() == 0);
    REQUIRE(error.context() == 0);
    REQUIRE(error.description().empty());
  }
}

TEST_CASE("elib::basic_error_code: custom configs", "[error]")
{
  SECTION("compact integral config with custom ok_value and default_context")
  {
    using compact_code = elib::basic_error_code<compact_config>;
    static_assert(std::is_trivially_copyable_v<compact_code>);
    static_assert(sizeof(compact_code) == 4);

    constexpr compact_code def;
    static_assert(def.value() == 1);
    static_assert(def.context() == 0xFFu);
    static_assert(def.success());
    static_assert(!def.failure());

    compact_code err{0};
    REQUIRE(err.failure());
    REQUIRE(err.value() == 0);
    REQUIRE(err.context() == 0xFFu);

    err.assign(-12, 7u);
    REQUIRE(err.value() == -12);
    REQUIRE(err.context() == 7u);
    REQUIRE(err.failure());

    err.clear();
    REQUIRE(err.success());
    REQUIRE(err.value() == 1);
    REQUIRE(err.context() == 0xFFu);
  }

  SECTION("custom is_ok predicate (POSIX-like)")
  {
    using posix_code = elib::basic_error_code<posix_like_config>;
    static_assert(posix_code{0}.success());
    static_assert(posix_code{42}.success());
    static_assert(posix_code{-1}.failure());

    REQUIRE(posix_code{}.success());
    REQUIRE(posix_code{16}.success());
    REQUIRE(posix_code{-5}.failure());
  }

  SECTION("enum context_type")
  {
    using enum_ctx_code     = elib::basic_error_code<enum_context_config>;
    using enum_ctx_code_ext = elib::basic_error_code_ext<enum_context_config>;
    static_assert(std::is_trivially_copyable_v<enum_ctx_code>);
    static_assert(std::is_trivially_copyable_v<enum_ctx_code_ext>);

    constexpr enum_ctx_code def;
    static_assert(def.context() == subsystem::none);
    static_assert(def.success());

    constexpr enum_ctx_code from_trait{i2c_err::nack};
    static_assert(from_trait.value() == static_cast<std::int16_t>(i2c_err::nack));
    static_assert(from_trait.context() == subsystem::i2c);

    constexpr enum_ctx_code overridden{i2c_err::nack, subsystem::spi};
    static_assert(overridden.context() == subsystem::spi);
    static_assert(from_trait < overridden);

    constexpr enum_ctx_code_ext ext{i2c_err::timeout, "custom"};
    static_assert(ext.context() == subsystem::i2c);
    static_assert(ext.description() == "custom");
    REQUIRE(ext == enum_ctx_code{i2c_err::timeout});
  }

  SECTION("std::string_view context_type")
  {
    using sv_code     = elib::basic_error_code<sv_context_config>;
    using sv_code_ext = elib::basic_error_code_ext<sv_context_config>;
    static_assert(std::is_trivially_copyable_v<sv_code>);
    static_assert(std::is_trivially_copyable_v<sv_code_ext>);

    constexpr sv_code def;
    static_assert(def.value() == 0);
    static_assert(def.context() == "unknown");
    static_assert(def.success());

    constexpr sv_code from_trait{named_err::timeout};
    static_assert(from_trait.value() == static_cast<std::int32_t>(named_err::timeout));
    static_assert(from_trait.context() == "uart");

    const sv_code a{1, "can"};
    const sv_code b{1, "spi"};
    REQUIRE(a < b);
    REQUIRE(a != b);

    // For string-like context_type, 2-arg form sets context; 3-arg sets context + description
    const sv_code_ext ext_ctx{named_err::fault, "spi"};
    REQUIRE(ext_ctx.context() == "spi");
    REQUIRE(ext_ctx.description() == "uart fault");

    const sv_code_ext ext_both{named_err::fault, "spi", "tx overrun"};
    REQUIRE(ext_both.context() == "spi");
    REQUIRE(ext_both.description() == "tx overrun");

    const sv_code_ext ext_from_code{sv_code{named_err::fault}, "only desc"};
    REQUIRE(ext_from_code.context() == "uart");
    REQUIRE(ext_from_code.description() == "only desc");
    REQUIRE(ext_from_code == sv_code{named_err::fault});
  }

  SECTION("const char* context_type with custom content comparison")
  {
    using cstr_code = elib::basic_error_code<cstr_content_config>;
    static_assert(std::is_trivially_copyable_v<cstr_code>);

    constexpr cstr_code def;
    static_assert(def.context() == nullptr);
    static_assert(def.success());

    const char buf_a[] = "i2c";
    const char buf_b[] = "i2c";
    const char buf_c[] = "spi";

    const cstr_code a{1, buf_a};
    const cstr_code b{1, buf_b};
    const cstr_code c{1, buf_c};

    REQUIRE(a == b);
    REQUIRE(a != c);
    REQUIRE(a < c);
    REQUIRE_FALSE(c < a);
  }

  SECTION("custom struct pointer context_type")
  {
    using ptr_code     = elib::basic_error_code<domain_ptr_config>;
    using ptr_code_ext = elib::basic_error_code_ext<domain_ptr_config>;
    static_assert(std::is_trivially_copyable_v<ptr_code>);
    static_assert(std::is_trivially_copyable_v<ptr_code_ext>);

    constexpr ptr_code def;
    static_assert(def.context() == nullptr);
    static_assert(def.success());

    constexpr ptr_code from_trait{ptr_ctx_err::fail};
    static_assert(from_trait.value() == static_cast<std::int16_t>(ptr_ctx_err::fail));
    static_assert(from_trait.context() == &k_spi_domain);

    const ptr_code can_err{1, &k_can_domain};
    REQUIRE(can_err.context()->id == 2);
    REQUIRE(can_err != from_trait);
    REQUIRE((can_err < from_trait) != (from_trait < can_err));

    const ptr_code_ext ext{ptr_ctx_err::fail, "spi cs fault"};
    REQUIRE(ext.context() == &k_spi_domain);
    REQUIRE(ext.description() == "spi cs fault");
    REQUIRE(ext == from_trait);
  }
}
