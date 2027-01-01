// Copyright (c) 2024-2026 Vadym Senkiv
// SPDX-License-Identifier: BSL-1.0

/*!
  \file error.hpp
  \ingroup elib_core
  Zero-overhead typed error wrapper (`elib::error`) and customizable compact type-erased error codes (`elib::basic_error_code`, `elib::error_code`, `elib::basic_error_code_ext`, `elib::error_code_ext`).

  \see \ref error_handling for usage patterns, boundary conversions, and custom `basic_error_code` policies.
*/

#pragma once

#include <cstdint>
#include <functional>
#include <string_view>
#include <type_traits>

namespace elib
{
  /*!
    Customization point describing properties of an error enum type.

    Specialize for a user enum to override any subset of:
    - `ok_value` — enum value representing success (defaults to `static_cast<Enum>(0)`).
    - `is_ok(Enum)` — predicate returning `true` for success (defaults to `value == ok_value`).
    - `message(Enum)` — returns a `std::string_view` or `const char*` description (defaults to empty).
    - `context` — optional static context value (integral, enum, `std::string_view`, or pointer matching `basic_error_code::context_type`) used when converting to `elib::basic_error_code` / `elib::basic_error_code_ext`.

    \code{.cpp}
    template<>
    struct elib::error_traits<i2c_err>
    {
      static constexpr auto ok_value = i2c_err::ok;
      static constexpr auto context  = subsystem::i2c;
      static constexpr std::string_view message(i2c_err v) noexcept { ... }
    };
    \endcode

    \tparam Enum Scoped or unscoped enum type.
  */
  template<typename Enum>
  struct error_traits
  {
    static_assert(std::is_enum_v<Enum>, "elib::error_traits requires an enum type");

    //! Enum value representing success.
    static constexpr Enum ok_value = static_cast<Enum>(0);

    //! Returns `true` if \p value represents success.
    [[nodiscard]] static constexpr bool is_ok(Enum value) noexcept { return value == ok_value; }

    //! Returns an optional static description for \p value.
    [[nodiscard]] static constexpr std::string_view message(Enum) noexcept { return {}; }
  };

  /*!
    Default configuration policy for `elib::basic_error_code` and `elib::basic_error_code_ext`.

    Custom configuration structs may define any subset of:
    - `value_type` — integral (non-`bool`) error code type (defaults to `std::int32_t`).
    - `context_type` — integral (non-`bool`), enum, `std::string_view`, or non-function pointer context type (defaults to `std::uint32_t`).
    - `ok_value` — value representing success (defaults to `value_type{}`).
    - `default_context` — default context when none is specified (defaults to `context_type{}`).
    - `is_ok(value_type)` — optional predicate returning `true` for success (defaults to `value == ok_value`).
    - `context_equal(context_type, context_type)` — optional equality predicate for context values (defaults to `lhs == rhs`).
    - `context_less(context_type, context_type)` — optional strict weak ordering predicate for context values (defaults to `std::less<context_type>{}` for pointers, `lhs < rhs` otherwise).

    \code{.cpp}
    struct compact_config
    {
      using value_type   = std::int16_t;
      using context_type = std::uint8_t;
    };
    using compact_error_code = elib::basic_error_code<compact_config>;
    \endcode
  */
  struct default_error_code_config
  {
    //! Signed 32-bit numeric error code type.
    using value_type   = std::int32_t;
    //! Unsigned 32-bit subsystem / domain context identifier type.
    using context_type = std::uint32_t;

    //! Sentinel value representing success (`0`).
    static constexpr value_type ok_value          = 0;
    //! Default context identifier when none is specified (`0`).
    static constexpr context_type default_context = 0;
  };

  namespace detail
  {
    template<typename T>
    inline constexpr bool is_valid_value_type_v =
      !std::is_const_v<T>
      && !std::is_volatile_v<T>
      && !std::is_reference_v<T>
      && std::is_integral_v<T>
      && !std::is_same_v<T, bool>;

    template<typename T>
    inline constexpr bool is_valid_context_type_v =
      !std::is_const_v<T>
      && !std::is_volatile_v<T>
      && !std::is_reference_v<T>
      && ((std::is_integral_v<T> && !std::is_same_v<T, bool>)
          || std::is_enum_v<T>
          || std::is_same_v<T, std::string_view>
          || (std::is_pointer_v<T> && !std::is_function_v<std::remove_pointer_t<T>>));

    template<typename T>
    inline constexpr bool is_string_like_context_v =
      std::is_same_v<T, std::string_view>
      || std::is_same_v<T, const char*>
      || std::is_same_v<T, char*>;

    template<typename Config, typename = void>
    struct config_value_type
    {
      using type = default_error_code_config::value_type;
    };

    template<typename Config>
    struct config_value_type<Config, std::void_t<typename Config::value_type>>
    {
      using type = typename Config::value_type;
    };

    template<typename Config>
    using config_value_type_t = typename config_value_type<Config>::type;

    template<typename Config, typename = void>
    struct config_context_type
    {
      using type = default_error_code_config::context_type;
    };

    template<typename Config>
    struct config_context_type<Config, std::void_t<typename Config::context_type>>
    {
      using type = typename Config::context_type;
    };

    template<typename Config>
    using config_context_type_t = typename config_context_type<Config>::type;

    template<typename Config, typename = void>
    struct has_config_ok_value : std::false_type
    {
    };

    template<typename Config>
    struct has_config_ok_value<Config, std::void_t<decltype(Config::ok_value)>> : std::true_type
    {
    };

    template<typename Config, typename = void>
    struct has_config_default_context : std::false_type
    {
    };

    template<typename Config>
    struct has_config_default_context<Config, std::void_t<decltype(Config::default_context)>> : std::true_type
    {
    };

    template<typename Config, typename ValueType, typename = void>
    struct has_config_is_ok : std::false_type
    {
    };

    template<typename Config, typename ValueType>
    struct has_config_is_ok<Config, ValueType, std::void_t<decltype(Config::is_ok(std::declval<ValueType>()))>> : std::true_type
    {
    };

    template<typename Config, typename ContextType, typename = void>
    struct has_config_context_equal : std::false_type
    {
    };

    template<typename Config, typename ContextType>
    struct has_config_context_equal<
      Config,
      ContextType,
      std::void_t<decltype(Config::context_equal(std::declval<ContextType>(), std::declval<ContextType>()))>> : std::true_type
    {
    };

    template<typename Config, typename ContextType, typename = void>
    struct has_config_context_less : std::false_type
    {
    };

    template<typename Config, typename ContextType>
    struct has_config_context_less<
      Config,
      ContextType,
      std::void_t<decltype(Config::context_less(std::declval<ContextType>(), std::declval<ContextType>()))>> : std::true_type
    {
    };

    template<typename Config>
    [[nodiscard]] constexpr config_value_type_t<Config> config_ok_value() noexcept
    {
      using value_type = config_value_type_t<Config>;
      if constexpr (has_config_ok_value<Config>::value)
      {
        static_assert(std::is_convertible_v<decltype(Config::ok_value), value_type>,
                      "Config::ok_value must be convertible to Config::value_type");
        return static_cast<value_type>(Config::ok_value);
      }
      else
      {
        return value_type{};
      }
    }

    template<typename Config>
    [[nodiscard]] constexpr config_context_type_t<Config> config_default_context() noexcept
    {
      using context_type = config_context_type_t<Config>;
      if constexpr (has_config_default_context<Config>::value)
      {
        static_assert(std::is_convertible_v<decltype(Config::default_context), context_type>,
                      "Config::default_context must be convertible to Config::context_type");
        return static_cast<context_type>(Config::default_context);
      }
      else
      {
        return context_type{};
      }
    }

    template<typename Config>
    [[nodiscard]] constexpr bool config_is_ok(config_value_type_t<Config> value) noexcept
    {
      using value_type = config_value_type_t<Config>;
      if constexpr (has_config_is_ok<Config, value_type>::value)
      {
        return Config::is_ok(value);
      }
      else
      {
        return value == config_ok_value<Config>();
      }
    }

    template<typename Config>
    [[nodiscard]] constexpr bool config_context_equal(config_context_type_t<Config> lhs,
                                                      config_context_type_t<Config> rhs) noexcept
    {
      using context_type = config_context_type_t<Config>;
      if constexpr (has_config_context_equal<Config, context_type>::value)
      {
        return Config::context_equal(lhs, rhs);
      }
      else
      {
        return lhs == rhs;
      }
    }

    template<typename Config>
    [[nodiscard]] constexpr bool config_context_less(config_context_type_t<Config> lhs,
                                                     config_context_type_t<Config> rhs) noexcept
    {
      using context_type = config_context_type_t<Config>;
      if constexpr (has_config_context_less<Config, context_type>::value)
      {
        return Config::context_less(lhs, rhs);
      }
      else if constexpr (std::is_pointer_v<context_type>)
      {
        return std::less<context_type>{}(lhs, rhs);
      }
      else
      {
        return lhs < rhs;
      }
    }
    template<typename From, typename To>
    inline constexpr bool fits_in_v =
      (std::is_signed_v<From> == std::is_signed_v<To>)
        ? (sizeof(From) <= sizeof(To))
        : (std::is_unsigned_v<From> && std::is_signed_v<To> && (sizeof(From) < sizeof(To)));

    template<typename Enum, typename To, bool IsEnum = std::is_enum_v<Enum>>
    struct enum_fits_in : std::false_type
    {
    };

    template<typename Enum, typename To>
    struct enum_fits_in<Enum, To, true> : std::bool_constant<fits_in_v<std::underlying_type_t<Enum>, To>>
    {
    };

    template<typename Enum, typename To>
    inline constexpr bool enum_fits_in_v = enum_fits_in<Enum, To>::value;

    template<typename Enum, typename = void>
    struct has_ok_value : std::false_type
    {
    };

    template<typename Enum>
    struct has_ok_value<Enum, std::void_t<decltype(error_traits<Enum>::ok_value)>> : std::true_type
    {
    };

    template<typename Enum, typename = void>
    struct has_is_ok : std::false_type
    {
    };

    template<typename Enum>
    struct has_is_ok<Enum, std::void_t<decltype(error_traits<Enum>::is_ok(std::declval<Enum>()))>> : std::true_type
    {
    };

    template<typename Enum, typename = void>
    struct has_message : std::false_type
    {
    };

    template<typename Enum>
    struct has_message<Enum, std::void_t<decltype(error_traits<Enum>::message(std::declval<Enum>()))>> : std::true_type
    {
    };

    template<typename Enum, typename = void>
    struct has_context : std::false_type
    {
    };

    template<typename Enum>
    struct has_context<Enum, std::void_t<decltype(error_traits<Enum>::context)>> : std::true_type
    {
    };

    template<typename Enum>
    [[nodiscard]] constexpr Enum trait_ok_value() noexcept
    {
      if constexpr (has_ok_value<Enum>::value)
      {
        return error_traits<Enum>::ok_value;
      }
      else
      {
        return static_cast<Enum>(0);
      }
    }

    template<typename Enum>
    [[nodiscard]] constexpr bool trait_is_ok(Enum value) noexcept
    {
      if constexpr (has_is_ok<Enum>::value)
      {
        return error_traits<Enum>::is_ok(value);
      }
      else
      {
        return value == trait_ok_value<Enum>();
      }
    }

    template<typename Enum>
    [[nodiscard]] constexpr std::string_view trait_message(Enum value) noexcept
    {
      if constexpr (has_message<Enum>::value)
      {
        const auto msg = error_traits<Enum>::message(value);
        if constexpr (std::is_pointer_v<std::decay_t<decltype(msg)>>)
        {
          return msg != nullptr ? std::string_view{msg} : std::string_view{};
        }
        else
        {
          return msg;
        }
      }
      else
      {
        (void)value;
        return {};
      }
    }

    template<typename Enum, typename ContextType>
    [[nodiscard]] constexpr ContextType trait_context(ContextType fallback) noexcept
    {
      if constexpr (has_context<Enum>::value)
      {
        using ctx_type = std::decay_t<decltype(error_traits<Enum>::context)>;
        if constexpr (std::is_integral_v<ContextType>)
        {
          if constexpr (std::is_enum_v<ctx_type>)
          {
            static_assert(enum_fits_in_v<ctx_type, ContextType>,
                          "error_traits<Enum>::context underlying type does not fit losslessly in basic_error_code::context_type");
            return static_cast<ContextType>(error_traits<Enum>::context);
          }
          else
          {
            static_assert(std::is_integral_v<ctx_type> && fits_in_v<ctx_type, ContextType>,
                          "error_traits<Enum>::context must fit losslessly in basic_error_code::context_type");
            return static_cast<ContextType>(error_traits<Enum>::context);
          }
        }
        else if constexpr (std::is_enum_v<ContextType>)
        {
          static_assert(std::is_same_v<ctx_type, ContextType>,
                        "error_traits<Enum>::context must match basic_error_code::context_type");
          return error_traits<Enum>::context;
        }
        else if constexpr (std::is_same_v<ContextType, std::string_view>)
        {
          if constexpr (std::is_same_v<ctx_type, std::string_view>)
          {
            return error_traits<Enum>::context;
          }
          else if constexpr (std::is_same_v<ctx_type, const char*> || std::is_same_v<ctx_type, char*>)
          {
            const auto ctx = error_traits<Enum>::context;
            return ctx != nullptr ? std::string_view{ctx} : fallback;
          }
          else
          {
            static_assert(std::is_same_v<ctx_type, std::string_view>,
                          "error_traits<Enum>::context must be std::string_view or const char* for std::string_view context_type");
            return fallback;
          }
        }
        else
        {
          static_assert(std::is_convertible_v<ctx_type, ContextType>,
                        "error_traits<Enum>::context must be convertible to basic_error_code::context_type");
          return static_cast<ContextType>(error_traits<Enum>::context);
        }
      }
      else
      {
        return fallback;
      }
    }
  }

  /*!
    Zero-overhead, `[[nodiscard]]` wrapper over an error enum type.

    Has the exact same size and trivial copyability as \p Enum, requires no virtual dispatch
    or heap allocation, and preserves compiler exhaustiveness checks on `value()`.
    String descriptions from `error_traits<Enum>::message()` are only instantiated if called.

    \tparam Enum Scoped or unscoped enum type.
  */
  template<typename Enum>
  class [[nodiscard]] error
  {
    static_assert(std::is_enum_v<Enum>, "elib::error requires an enum type");

  public:
    //! Wrapped enum type.
    using enum_type       = Enum;
    //! Underlying integral type of \p Enum.
    using underlying_type = std::underlying_type_t<Enum>;

    //! Constructs a successful error initialized to `error_traits<Enum>::ok_value`.
    constexpr error() noexcept = default;

    //! Constructs from an enum \p value.
    constexpr error(Enum value) noexcept
      : value_{value}
    {
    }

    //! Returns the stored enum value.
    [[nodiscard]] constexpr Enum value() const noexcept { return value_; }

    //! Returns the stored value cast to its underlying integral type.
    [[nodiscard]] constexpr underlying_type raw() const noexcept { return static_cast<underlying_type>(value_); }

    //! Returns `true` if the stored value represents success according to `error_traits<Enum>`.
    [[nodiscard]] constexpr bool success() const noexcept { return detail::trait_is_ok(value_); }

    //! Returns `true` if the stored value represents an error.
    [[nodiscard]] constexpr bool failure() const noexcept { return !success(); }

    //! Returns the static description from `error_traits<Enum>::message()`, or an empty view.
    [[nodiscard]] constexpr std::string_view message() const noexcept { return detail::trait_message(value_); }

    //! Resets the error to `error_traits<Enum>::ok_value`.
    constexpr void clear() noexcept { value_ = detail::trait_ok_value<Enum>(); }

    //! Replaces the stored enum value with \p value.
    constexpr void assign(Enum value) noexcept { value_ = value; }

  private:
    Enum value_{detail::trait_ok_value<Enum>()};
  };

  //! \name Comparison operators for elib::error
  //! @{

  //! Compares two `elib::error` values or an `elib::error` with its enum value.
  template<typename Enum>
  [[nodiscard]] constexpr bool operator==(error<Enum> lhs, error<Enum> rhs) noexcept
  {
    return lhs.value() == rhs.value();
  }

  template<typename Enum>
  [[nodiscard]] constexpr bool operator!=(error<Enum> lhs, error<Enum> rhs) noexcept
  {
    return !(lhs == rhs);
  }

  template<typename Enum>
  [[nodiscard]] constexpr bool operator<(error<Enum> lhs, error<Enum> rhs) noexcept
  {
    return lhs.raw() < rhs.raw();
  }

  template<typename Enum>
  [[nodiscard]] constexpr bool operator==(error<Enum> lhs, Enum rhs) noexcept
  {
    return lhs.value() == rhs;
  }

  template<typename Enum>
  [[nodiscard]] constexpr bool operator==(Enum lhs, error<Enum> rhs) noexcept
  {
    return lhs == rhs.value();
  }

  template<typename Enum>
  [[nodiscard]] constexpr bool operator!=(error<Enum> lhs, Enum rhs) noexcept
  {
    return !(lhs == rhs);
  }

  template<typename Enum>
  [[nodiscard]] constexpr bool operator!=(Enum lhs, error<Enum> rhs) noexcept
  {
    return !(lhs == rhs);
  }
  //! @}

  /*!
    Compact, trivially copyable, customizable type-erased error consisting of a numeric error value and context.

    Designed for low-level / virtual driver boundaries and wire-serializable fault reporting
    without virtual dispatch, RTTI, or heap allocation.

    \tparam Config Configuration policy type (see `elib::default_error_code_config`).
  */
  template<typename Config = default_error_code_config>
  class [[nodiscard]] basic_error_code
  {
  public:
    //! Configuration policy type.
    using config_type  = Config;
    //! Numeric error code type.
    using value_type   = detail::config_value_type_t<Config>;
    //! Subsystem / domain context type.
    using context_type = detail::config_context_type_t<Config>;

    static_assert(detail::is_valid_value_type_v<value_type>,
                  "elib::basic_error_code value_type must be a non-bool, cv/ref-unqualified integral type");
    static_assert(detail::is_valid_context_type_v<context_type>,
                  "elib::basic_error_code context_type must be a non-bool integral, enum, std::string_view, or non-function pointer type");

    //! Sentinel value representing success.
    static constexpr value_type ok_value          = detail::config_ok_value<Config>();
    //! Default context value when none is specified.
    static constexpr context_type default_context = detail::config_default_context<Config>();

    //! Constructs a default successful error code (`{ok_value, default_context}`).
    constexpr basic_error_code() noexcept = default;

    //! Constructs from a raw numeric error \p value with `default_context`.
    constexpr explicit basic_error_code(value_type value) noexcept
      : value_{value}
    {
    }

    //! Constructs from a raw numeric error \p value and \p context.
    constexpr basic_error_code(value_type value, context_type context) noexcept
      : value_{value}
      , context_{context}
    {
    }

    //! Constructs from a raw numeric error \p value and a typed context enum \p context (when `context_type` is integral).
    template<typename ContextEnum,
             typename = std::enable_if_t<std::is_enum_v<ContextEnum> && std::is_integral_v<context_type>>>
    constexpr basic_error_code(value_type value, ContextEnum context) noexcept
      : value_{value}
      , context_{static_cast<context_type>(context)}
    {
      static_assert(detail::enum_fits_in_v<ContextEnum, context_type>,
                    "Context enum underlying type does not fit losslessly in elib::basic_error_code::context_type");
    }

    //! Constructs from an error enum \p value, taking context from `error_traits<ValueEnum>::context` (or `default_context`).
    template<typename ValueEnum,
             typename = std::enable_if_t<std::is_enum_v<ValueEnum>>>
    constexpr basic_error_code(ValueEnum value) noexcept
      : value_{static_cast<value_type>(value)}
      , context_{detail::trait_context<ValueEnum, context_type>(default_context)}
    {
      static_assert(detail::enum_fits_in_v<ValueEnum, value_type>,
                    "Error enum underlying type does not fit losslessly in elib::basic_error_code::value_type");
    }

    //! Constructs from an error enum \p value and an explicit \p context.
    template<typename ValueEnum,
             typename = std::enable_if_t<std::is_enum_v<ValueEnum>>>
    constexpr basic_error_code(ValueEnum value, context_type context) noexcept
      : value_{static_cast<value_type>(value)}
      , context_{context}
    {
      static_assert(detail::enum_fits_in_v<ValueEnum, value_type>,
                    "Error enum underlying type does not fit losslessly in elib::basic_error_code::value_type");
    }

    //! Constructs from an error enum \p value and a typed context enum \p context (when `context_type` is integral).
    template<typename ValueEnum,
             typename ContextEnum,
             typename = std::enable_if_t<std::is_enum_v<ValueEnum> && std::is_enum_v<ContextEnum> && std::is_integral_v<context_type>>>
    constexpr basic_error_code(ValueEnum value, ContextEnum context) noexcept
      : value_{static_cast<value_type>(value)}
      , context_{static_cast<context_type>(context)}
    {
      static_assert(detail::enum_fits_in_v<ValueEnum, value_type>,
                    "Error enum underlying type does not fit losslessly in elib::basic_error_code::value_type");
      static_assert(detail::enum_fits_in_v<ContextEnum, context_type>,
                    "Context enum underlying type does not fit losslessly in elib::basic_error_code::context_type");
    }

    //! Converts a typed `elib::error<Enum>` using `error_traits<Enum>::context` (or `default_context`).
    template<typename Enum>
    constexpr basic_error_code(error<Enum> err) noexcept
      : basic_error_code{err.value()}
    {
    }

    //! Converts a typed `elib::error<Enum>` with an explicit \p context.
    template<typename Enum>
    constexpr basic_error_code(error<Enum> err, context_type context) noexcept
      : basic_error_code{err.value(), context}
    {
    }

    //! Converts a typed `elib::error<Enum>` with an explicit context enum \p context (when `context_type` is integral).
    template<typename Enum,
             typename ContextEnum,
             typename = std::enable_if_t<std::is_enum_v<ContextEnum> && std::is_integral_v<context_type>>>
    constexpr basic_error_code(error<Enum> err, ContextEnum context) noexcept
      : basic_error_code{err.value(), context}
    {
    }

    //! Returns the numeric error value.
    [[nodiscard]] constexpr value_type value() const noexcept { return value_; }

    //! Returns the context / domain identifier.
    [[nodiscard]] constexpr context_type context() const noexcept { return context_; }

    //! Returns `true` if `value()` represents success according to `Config`.
    [[nodiscard]] constexpr bool success() const noexcept { return detail::config_is_ok<Config>(value_); }

    //! Returns `true` if `value()` represents failure according to `Config`.
    [[nodiscard]] constexpr bool failure() const noexcept { return !success(); }

    //! Resets to `{ok_value, default_context}`.
    constexpr void clear() noexcept
    {
      value_   = ok_value;
      context_ = default_context;
    }

    //! Replaces both error value and context.
    constexpr void assign(value_type value, context_type context = default_context) noexcept
    {
      value_   = value;
      context_ = context;
    }

    //! Replaces error value and context from a raw \p value and typed \p context enum (when `context_type` is integral).
    template<typename ContextEnum,
             typename = std::enable_if_t<std::is_enum_v<ContextEnum> && std::is_integral_v<context_type>>>
    constexpr void assign(value_type value, ContextEnum context) noexcept
    {
      *this = basic_error_code{value, context};
    }

    //! Replaces error value and context from an error enum \p value (using `error_traits<ValueEnum>::context` if defined).
    template<typename ValueEnum,
             typename = std::enable_if_t<std::is_enum_v<ValueEnum>>>
    constexpr void assign(ValueEnum value) noexcept
    {
      *this = basic_error_code{value};
    }

    //! Replaces error value and context from an error enum \p value and explicit \p context.
    template<typename ValueEnum,
             typename = std::enable_if_t<std::is_enum_v<ValueEnum>>>
    constexpr void assign(ValueEnum value, context_type context) noexcept
    {
      *this = basic_error_code{value, context};
    }

    //! Replaces error value and context from an error enum \p value and typed \p context enum (when `context_type` is integral).
    template<typename ValueEnum,
             typename ContextEnum,
             typename = std::enable_if_t<std::is_enum_v<ValueEnum> && std::is_enum_v<ContextEnum> && std::is_integral_v<context_type>>>
    constexpr void assign(ValueEnum value, ContextEnum context) noexcept
    {
      *this = basic_error_code{value, context};
    }

    //! \name Comparison operators
    //! @{

    //! Compares two `basic_error_code` values by context, then value.
    [[nodiscard]] friend constexpr bool operator==(basic_error_code lhs, basic_error_code rhs) noexcept
    {
      return detail::config_context_equal<Config>(lhs.context(), rhs.context())
             && lhs.value() == rhs.value();
    }

    [[nodiscard]] friend constexpr bool operator!=(basic_error_code lhs, basic_error_code rhs) noexcept
    {
      return !(lhs == rhs);
    }

    [[nodiscard]] friend constexpr bool operator<(basic_error_code lhs, basic_error_code rhs) noexcept
    {
      return detail::config_context_less<Config>(lhs.context(), rhs.context())
             || (detail::config_context_equal<Config>(lhs.context(), rhs.context()) && lhs.value() < rhs.value());
    }
    //! @}

  private:
    value_type value_{ok_value};
    context_type context_{default_context};
  };

  //! Default compact error code (`std::int32_t` value, `std::uint32_t` context).
  using error_code = basic_error_code<default_error_code_config>;

  /*!
    Extended error code pairing `elib::basic_error_code<Config>` with an optional non-owning `std::string_view` description.

    Implicitly convertible to `elib::basic_error_code<Config>`. Equality and ordering compare the underlying
    `{value, context}` pair and ignore `description()`, which is treated as diagnostic metadata.

    \note When `context_type` is string-like (`std::string_view`, `const char*`, or `char*`),
          2-argument `(value, description)` constructors are disabled to avoid ambiguity with
          `(value, context)`. Use `(value, context, description)` or `(code_type{value}, description)` instead.

    \warning `description()` is a non-owning view (`std::string_view`). Pass only string literals
             or buffers whose lifetime outlives the returned `basic_error_code_ext`.

    \tparam Config Configuration policy type (see `elib::default_error_code_config`).
  */
  template<typename Config = default_error_code_config>
  class [[nodiscard]] basic_error_code_ext
  {
  public:
    //! Configuration policy type.
    using config_type  = Config;
    //! Underlying compact error code type.
    using code_type    = basic_error_code<Config>;
    //! Numeric error code type.
    using value_type   = typename code_type::value_type;
    //! Subsystem / domain context type.
    using context_type = typename code_type::context_type;

    //! Sentinel value representing success.
    static constexpr value_type ok_value          = code_type::ok_value;
    //! Default context value when none is specified.
    static constexpr context_type default_context = code_type::default_context;

    //! Constructs a default successful extended error code with an empty description.
    constexpr basic_error_code_ext() noexcept = default;

    //! Constructs from a `code_type` and an optional \p description.
    constexpr basic_error_code_ext(code_type code, std::string_view description = {}) noexcept
      : code_{code}
      , description_{description}
    {
    }

    //! Constructs from a raw numeric error \p value with `default_context` and an empty description.
    constexpr explicit basic_error_code_ext(value_type value) noexcept
      : code_{value}
    {
    }

    //! Constructs from a raw numeric error \p value and static \p description (disabled for string-like `context_type`).
    template<typename ContextType = context_type,
             typename             = std::enable_if_t<!detail::is_string_like_context_v<ContextType>>>
    constexpr basic_error_code_ext(value_type value, std::string_view description) noexcept
      : code_{value}
      , description_{description}
    {
    }

    //! Constructs from a raw numeric error \p value, \p context, and optional \p description.
    constexpr basic_error_code_ext(value_type value, context_type context, std::string_view description = {}) noexcept
      : code_{value, context}
      , description_{description}
    {
    }

    //! Constructs from a raw numeric error \p value, typed \p context enum, and optional \p description (when `context_type` is integral).
    template<typename ContextEnum,
             typename = std::enable_if_t<std::is_enum_v<ContextEnum> && std::is_integral_v<context_type>>>
    constexpr basic_error_code_ext(value_type value, ContextEnum context, std::string_view description = {}) noexcept
      : code_{value, context}
      , description_{description}
    {
    }

    //! Constructs from an error enum \p value, populating context and description from `error_traits<ValueEnum>`.
    template<typename ValueEnum,
             typename = std::enable_if_t<std::is_enum_v<ValueEnum>>>
    constexpr basic_error_code_ext(ValueEnum value) noexcept
      : code_{value}
      , description_{detail::trait_message(value)}
    {
    }

    //! Constructs from an error enum \p value with an explicit \p description (disabled for string-like `context_type`).
    template<typename ValueEnum,
             typename ContextType = context_type,
             typename             = std::enable_if_t<std::is_enum_v<ValueEnum> && !detail::is_string_like_context_v<ContextType>>>
    constexpr basic_error_code_ext(ValueEnum value, std::string_view description) noexcept
      : code_{value}
      , description_{description}
    {
    }

    //! Constructs from an error enum \p value and explicit \p context (description from `error_traits<ValueEnum>`).
    template<typename ValueEnum,
             typename = std::enable_if_t<std::is_enum_v<ValueEnum>>>
    constexpr basic_error_code_ext(ValueEnum value, context_type context) noexcept
      : code_{value, context}
      , description_{detail::trait_message(value)}
    {
    }

    //! Constructs from an error enum \p value, explicit \p context, and explicit \p description.
    template<typename ValueEnum,
             typename = std::enable_if_t<std::is_enum_v<ValueEnum>>>
    constexpr basic_error_code_ext(ValueEnum value, context_type context, std::string_view description) noexcept
      : code_{value, context}
      , description_{description}
    {
    }

    //! Constructs from an error enum \p value and typed \p context enum (description from `error_traits<ValueEnum>`, integral `context_type` only).
    template<typename ValueEnum,
             typename ContextEnum,
             typename = std::enable_if_t<std::is_enum_v<ValueEnum> && std::is_enum_v<ContextEnum> && std::is_integral_v<context_type>>>
    constexpr basic_error_code_ext(ValueEnum value, ContextEnum context) noexcept
      : code_{value, context}
      , description_{detail::trait_message(value)}
    {
    }

    //! Constructs from an error enum \p value, typed \p context enum, and explicit \p description (integral `context_type` only).
    template<typename ValueEnum,
             typename ContextEnum,
             typename = std::enable_if_t<std::is_enum_v<ValueEnum> && std::is_enum_v<ContextEnum> && std::is_integral_v<context_type>>>
    constexpr basic_error_code_ext(ValueEnum value, ContextEnum context, std::string_view description) noexcept
      : code_{value, context}
      , description_{description}
    {
    }

    //! Converts a typed `elib::error<Enum>`, populating context and description from `error_traits<Enum>`.
    template<typename Enum>
    constexpr basic_error_code_ext(error<Enum> err) noexcept
      : code_{err}
      , description_{err.message()}
    {
    }

    //! Converts a typed `elib::error<Enum>` with an explicit \p description (disabled for string-like `context_type`).
    template<typename Enum,
             typename ContextType = context_type,
             typename             = std::enable_if_t<!detail::is_string_like_context_v<ContextType>>>
    constexpr basic_error_code_ext(error<Enum> err, std::string_view description) noexcept
      : code_{err}
      , description_{description}
    {
    }

    //! Converts a typed `elib::error<Enum>` with an explicit \p context.
    template<typename Enum>
    constexpr basic_error_code_ext(error<Enum> err, context_type context) noexcept
      : code_{err, context}
      , description_{err.message()}
    {
    }

    //! Converts a typed `elib::error<Enum>` with an explicit \p context and \p description.
    template<typename Enum>
    constexpr basic_error_code_ext(error<Enum> err, context_type context, std::string_view description) noexcept
      : code_{err, context}
      , description_{description}
    {
    }

    //! Converts a typed `elib::error<Enum>` with an explicit typed \p context enum (integral `context_type` only).
    template<typename Enum,
             typename ContextEnum,
             typename = std::enable_if_t<std::is_enum_v<ContextEnum> && std::is_integral_v<context_type>>>
    constexpr basic_error_code_ext(error<Enum> err, ContextEnum context) noexcept
      : code_{err, context}
      , description_{err.message()}
    {
    }

    //! Converts a typed `elib::error<Enum>` with an explicit typed \p context enum and \p description (integral `context_type` only).
    template<typename Enum,
             typename ContextEnum,
             typename = std::enable_if_t<std::is_enum_v<ContextEnum> && std::is_integral_v<context_type>>>
    constexpr basic_error_code_ext(error<Enum> err, ContextEnum context, std::string_view description) noexcept
      : code_{err, context}
      , description_{description}
    {
    }

    //! Returns the underlying compact error code.
    [[nodiscard]] constexpr code_type code() const noexcept { return code_; }

    //! Implicit conversion to the underlying compact error code.
    [[nodiscard]] constexpr operator code_type() const noexcept { return code_; }

    //! Returns the numeric error value.
    [[nodiscard]] constexpr value_type value() const noexcept { return code_.value(); }

    //! Returns the context / domain identifier.
    [[nodiscard]] constexpr context_type context() const noexcept { return code_.context(); }

    //! Returns the optional non-owning diagnostic description.
    [[nodiscard]] constexpr std::string_view description() const noexcept { return description_; }

    //! Returns `true` if `value()` represents success according to `Config`.
    [[nodiscard]] constexpr bool success() const noexcept { return code_.success(); }

    //! Returns `true` if `value()` represents failure according to `Config`.
    [[nodiscard]] constexpr bool failure() const noexcept { return code_.failure(); }

    //! Resets the error code and clears the description.
    constexpr void clear() noexcept
    {
      code_.clear();
      description_ = {};
    }

    //! Replaces the error code and optional \p description.
    constexpr void assign(code_type code, std::string_view description = {}) noexcept
    {
      code_        = code;
      description_ = description;
    }

    //! Replaces value, context, and optional \p description.
    constexpr void assign(value_type value, context_type context = default_context, std::string_view description = {}) noexcept
    {
      code_.assign(value, context);
      description_ = description;
    }

    //! \name Comparison operators
    //! @{

    //! Compares `basic_error_code_ext` values (and mixed `code_type` operands) by their underlying `code()`, ignoring `description()`.
    [[nodiscard]] friend constexpr bool operator==(basic_error_code_ext lhs, basic_error_code_ext rhs) noexcept
    {
      return lhs.code() == rhs.code();
    }

    [[nodiscard]] friend constexpr bool operator!=(basic_error_code_ext lhs, basic_error_code_ext rhs) noexcept
    {
      return !(lhs == rhs);
    }

    [[nodiscard]] friend constexpr bool operator<(basic_error_code_ext lhs, basic_error_code_ext rhs) noexcept
    {
      return lhs.code() < rhs.code();
    }

    [[nodiscard]] friend constexpr bool operator==(basic_error_code_ext lhs, code_type rhs) noexcept
    {
      return lhs.code() == rhs;
    }

    [[nodiscard]] friend constexpr bool operator==(code_type lhs, basic_error_code_ext rhs) noexcept
    {
      return lhs == rhs.code();
    }

    [[nodiscard]] friend constexpr bool operator!=(basic_error_code_ext lhs, code_type rhs) noexcept
    {
      return !(lhs == rhs);
    }

    [[nodiscard]] friend constexpr bool operator!=(code_type lhs, basic_error_code_ext rhs) noexcept
    {
      return !(lhs == rhs);
    }

    [[nodiscard]] friend constexpr bool operator<(basic_error_code_ext lhs, code_type rhs) noexcept
    {
      return lhs.code() < rhs;
    }

    [[nodiscard]] friend constexpr bool operator<(code_type lhs, basic_error_code_ext rhs) noexcept
    {
      return lhs < rhs.code();
    }
    //! @}

  private:
    code_type code_{};
    std::string_view description_{};
  };

  //! Default extended error code pairing `elib::error_code` with a non-owning `std::string_view` description.
  using error_code_ext = basic_error_code_ext<default_error_code_config>;
}
