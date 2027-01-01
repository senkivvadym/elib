// Copyright (c) 2024-2026 Vadym Senkiv
// SPDX-License-Identifier: BSL-1.0

/*!
  \file error.hpp
  \ingroup elib_core
  Zero-overhead typed error wrapper (`elib::error`) and compact type-erased error codes (`elib::error_code`, `elib::error_code_ext`).
*/

#pragma once

#include <cstdint>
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
    - `context` — optional static context ID (integral or enum fitting in `error_code::context_type`) used when converting to `elib::error_code` / `elib::error_code_ext`.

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

  namespace detail
  {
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
    [[nodiscard]] constexpr ContextType trait_context() noexcept
    {
      if constexpr (has_context<Enum>::value)
      {
        using ctx_type = std::decay_t<decltype(error_traits<Enum>::context)>;
        if constexpr (std::is_enum_v<ctx_type>)
        {
          static_assert(enum_fits_in_v<ctx_type, ContextType>,
                        "error_traits<Enum>::context underlying type does not fit losslessly in error_code::context_type");
          return static_cast<ContextType>(error_traits<Enum>::context);
        }
        else
        {
          static_assert(std::is_integral_v<ctx_type> && fits_in_v<ctx_type, ContextType>,
                        "error_traits<Enum>::context must fit losslessly in error_code::context_type");
          return static_cast<ContextType>(error_traits<Enum>::context);
        }
      }
      else
      {
        return ContextType{0};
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
    Compact, trivially copyable type-erased error consisting of a numeric error value and context ID.

    Designed for low-level / virtual driver boundaries and wire-serializable fault reporting
    without virtual dispatch, RTTI, heap allocation, or string storage.

    \note By convention, `value() == 0` (`ok_value`) represents success and any non-zero value represents failure.
  */
  class [[nodiscard]] error_code
  {
  public:
    //! Signed 32-bit numeric error code type.
    using value_type   = std::int32_t;
    //! Unsigned 32-bit subsystem / domain context identifier type.
    using context_type = std::uint32_t;

    //! Sentinel value representing success (`0`).
    static constexpr value_type ok_value          = 0;
    //! Default context identifier when none is specified (`0`).
    static constexpr context_type default_context = 0;

    //! Constructs a default successful error code (`{0, 0}`).
    constexpr error_code() noexcept = default;

    //! Constructs from a raw numeric error \p value with `default_context`.
    constexpr explicit error_code(value_type value) noexcept
      : value_{value}
    {
    }

    //! Constructs from a raw numeric error \p value and \p context ID.
    constexpr error_code(value_type value, context_type context) noexcept
      : value_{value}
      , context_{context}
    {
    }

    //! Constructs from a raw numeric error \p value and a typed context enum \p context.
    template<typename ContextEnum,
             typename = std::enable_if_t<std::is_enum_v<ContextEnum>>>
    constexpr error_code(value_type value, ContextEnum context) noexcept
      : value_{value}
      , context_{static_cast<context_type>(context)}
    {
      static_assert(detail::enum_fits_in_v<ContextEnum, context_type>,
                    "Context enum underlying type does not fit losslessly in elib::error_code::context_type");
    }

    //! Constructs from an error enum \p value, taking context from `error_traits<ValueEnum>::context` (or `default_context`).
    template<typename ValueEnum,
             typename = std::enable_if_t<std::is_enum_v<ValueEnum>>>
    constexpr error_code(ValueEnum value) noexcept
      : value_{static_cast<value_type>(value)}
      , context_{detail::trait_context<ValueEnum, context_type>()}
    {
      static_assert(detail::enum_fits_in_v<ValueEnum, value_type>,
                    "Error enum underlying type does not fit losslessly in elib::error_code::value_type");
    }

    //! Constructs from an error enum \p value and an explicit numeric \p context ID.
    template<typename ValueEnum,
             typename = std::enable_if_t<std::is_enum_v<ValueEnum>>>
    constexpr error_code(ValueEnum value, context_type context) noexcept
      : value_{static_cast<value_type>(value)}
      , context_{context}
    {
      static_assert(detail::enum_fits_in_v<ValueEnum, value_type>,
                    "Error enum underlying type does not fit losslessly in elib::error_code::value_type");
    }

    //! Constructs from an error enum \p value and a typed context enum \p context.
    template<typename ValueEnum,
             typename ContextEnum,
             typename = std::enable_if_t<std::is_enum_v<ValueEnum> && std::is_enum_v<ContextEnum>>>
    constexpr error_code(ValueEnum value, ContextEnum context) noexcept
      : value_{static_cast<value_type>(value)}
      , context_{static_cast<context_type>(context)}
    {
      static_assert(detail::enum_fits_in_v<ValueEnum, value_type>,
                    "Error enum underlying type does not fit losslessly in elib::error_code::value_type");
      static_assert(detail::enum_fits_in_v<ContextEnum, context_type>,
                    "Context enum underlying type does not fit losslessly in elib::error_code::context_type");
    }

    //! Converts a typed `elib::error<Enum>` using `error_traits<Enum>::context` (or `default_context`).
    template<typename Enum>
    constexpr error_code(error<Enum> err) noexcept
      : error_code{err.value()}
    {
    }

    //! Converts a typed `elib::error<Enum>` with an explicit numeric \p context ID.
    template<typename Enum>
    constexpr error_code(error<Enum> err, context_type context) noexcept
      : error_code{err.value(), context}
    {
    }

    //! Converts a typed `elib::error<Enum>` with an explicit context enum \p context.
    template<typename Enum,
             typename ContextEnum,
             typename = std::enable_if_t<std::is_enum_v<ContextEnum>>>
    constexpr error_code(error<Enum> err, ContextEnum context) noexcept
      : error_code{err.value(), context}
    {
    }

    //! Returns the numeric error value.
    [[nodiscard]] constexpr value_type value() const noexcept { return value_; }

    //! Returns the context / domain identifier.
    [[nodiscard]] constexpr context_type context() const noexcept { return context_; }

    //! Returns `true` if `value() == ok_value`.
    [[nodiscard]] constexpr bool success() const noexcept { return value_ == ok_value; }

    //! Returns `true` if `value() != ok_value`.
    [[nodiscard]] constexpr bool failure() const noexcept { return value_ != ok_value; }

    //! Resets to `{ok_value, default_context}`.
    constexpr void clear() noexcept
    {
      value_   = ok_value;
      context_ = default_context;
    }

    //! Replaces both error value and context ID.
    constexpr void assign(value_type value, context_type context = default_context) noexcept
    {
      value_   = value;
      context_ = context;
    }

    //! Replaces error value and context from a raw \p value and typed \p context enum.
    template<typename ContextEnum,
             typename = std::enable_if_t<std::is_enum_v<ContextEnum>>>
    constexpr void assign(value_type value, ContextEnum context) noexcept
    {
      *this = error_code{value, context};
    }

    //! Replaces error value and context from an error enum \p value (using `error_traits<ValueEnum>::context` if defined).
    template<typename ValueEnum,
             typename = std::enable_if_t<std::is_enum_v<ValueEnum>>>
    constexpr void assign(ValueEnum value) noexcept
    {
      *this = error_code{value};
    }

    //! Replaces error value and context from an error enum \p value and numeric \p context ID.
    template<typename ValueEnum,
             typename = std::enable_if_t<std::is_enum_v<ValueEnum>>>
    constexpr void assign(ValueEnum value, context_type context) noexcept
    {
      *this = error_code{value, context};
    }

    //! Replaces error value and context from an error enum \p value and typed \p context enum.
    template<typename ValueEnum,
             typename ContextEnum,
             typename = std::enable_if_t<std::is_enum_v<ValueEnum> && std::is_enum_v<ContextEnum>>>
    constexpr void assign(ValueEnum value, ContextEnum context) noexcept
    {
      *this = error_code{value, context};
    }

  private:
    value_type value_{ok_value};
    context_type context_{default_context};
  };

  //! \name Comparison operators for elib::error_code
  //! @{

  //! Compares two `elib::error_code` values by context, then value.
  [[nodiscard]] constexpr bool operator==(error_code lhs, error_code rhs) noexcept
  {
    return lhs.context() == rhs.context() && lhs.value() == rhs.value();
  }

  [[nodiscard]] constexpr bool operator!=(error_code lhs, error_code rhs) noexcept
  {
    return !(lhs == rhs);
  }

  [[nodiscard]] constexpr bool operator<(error_code lhs, error_code rhs) noexcept
  {
    return lhs.context() < rhs.context()
           || (lhs.context() == rhs.context() && lhs.value() < rhs.value());
  }
  //! @}

  /*!
    Extended error code pairing `elib::error_code` with an optional non-owning `std::string_view` description.

    Implicitly convertible to `elib::error_code`. Equality and ordering compare the underlying
    `{value, context}` pair and ignore `description()`, which is treated as diagnostic metadata.

    \warning `description()` is a non-owning view (`std::string_view`). Pass only string literals
             or buffers whose lifetime outlives the returned `error_code_ext`.
  */
  class [[nodiscard]] error_code_ext
  {
  public:
    //! Signed 32-bit numeric error code type.
    using value_type   = error_code::value_type;
    //! Unsigned 32-bit subsystem / domain context identifier type.
    using context_type = error_code::context_type;

    //! Constructs a default successful extended error code with an empty description.
    constexpr error_code_ext() noexcept = default;

    //! Constructs from an `elib::error_code` and an optional \p description.
    constexpr error_code_ext(error_code code, std::string_view description = {}) noexcept
      : code_{code}
      , description_{description}
    {
    }

    //! Constructs from a raw numeric error \p value with `default_context` and an empty description.
    constexpr explicit error_code_ext(value_type value) noexcept
      : code_{value}
    {
    }

    //! Constructs from a raw numeric error \p value and static \p description.
    constexpr error_code_ext(value_type value, std::string_view description) noexcept
      : code_{value}
      , description_{description}
    {
    }

    //! Constructs from a raw numeric error \p value, \p context ID, and optional \p description.
    constexpr error_code_ext(value_type value, context_type context, std::string_view description = {}) noexcept
      : code_{value, context}
      , description_{description}
    {
    }

    //! Constructs from a raw numeric error \p value, typed \p context enum, and optional \p description.
    template<typename ContextEnum,
             typename = std::enable_if_t<std::is_enum_v<ContextEnum>>>
    constexpr error_code_ext(value_type value, ContextEnum context, std::string_view description = {}) noexcept
      : code_{value, context}
      , description_{description}
    {
    }

    //! Constructs from an error enum \p value, populating context and description from `error_traits<ValueEnum>`.
    template<typename ValueEnum,
             typename = std::enable_if_t<std::is_enum_v<ValueEnum>>>
    constexpr error_code_ext(ValueEnum value) noexcept
      : code_{value}
      , description_{detail::trait_message(value)}
    {
    }

    //! Constructs from an error enum \p value with an explicit \p description (context from `error_traits<ValueEnum>`).
    template<typename ValueEnum,
             typename = std::enable_if_t<std::is_enum_v<ValueEnum>>>
    constexpr error_code_ext(ValueEnum value, std::string_view description) noexcept
      : code_{value}
      , description_{description}
    {
    }

    //! Constructs from an error enum \p value and numeric \p context ID (description from `error_traits<ValueEnum>`).
    template<typename ValueEnum,
             typename = std::enable_if_t<std::is_enum_v<ValueEnum>>>
    constexpr error_code_ext(ValueEnum value, context_type context) noexcept
      : code_{value, context}
      , description_{detail::trait_message(value)}
    {
    }

    //! Constructs from an error enum \p value, numeric \p context ID, and explicit \p description.
    template<typename ValueEnum,
             typename = std::enable_if_t<std::is_enum_v<ValueEnum>>>
    constexpr error_code_ext(ValueEnum value, context_type context, std::string_view description) noexcept
      : code_{value, context}
      , description_{description}
    {
    }

    //! Constructs from an error enum \p value and typed \p context enum (description from `error_traits<ValueEnum>`).
    template<typename ValueEnum,
             typename ContextEnum,
             typename = std::enable_if_t<std::is_enum_v<ValueEnum> && std::is_enum_v<ContextEnum>>>
    constexpr error_code_ext(ValueEnum value, ContextEnum context) noexcept
      : code_{value, context}
      , description_{detail::trait_message(value)}
    {
    }

    //! Constructs from an error enum \p value, typed \p context enum, and explicit \p description.
    template<typename ValueEnum,
             typename ContextEnum,
             typename = std::enable_if_t<std::is_enum_v<ValueEnum> && std::is_enum_v<ContextEnum>>>
    constexpr error_code_ext(ValueEnum value, ContextEnum context, std::string_view description) noexcept
      : code_{value, context}
      , description_{description}
    {
    }

    //! Converts a typed `elib::error<Enum>`, populating context and description from `error_traits<Enum>`.
    template<typename Enum>
    constexpr error_code_ext(error<Enum> err) noexcept
      : code_{err}
      , description_{err.message()}
    {
    }

    //! Converts a typed `elib::error<Enum>` with an explicit \p description.
    template<typename Enum>
    constexpr error_code_ext(error<Enum> err, std::string_view description) noexcept
      : code_{err}
      , description_{description}
    {
    }

    //! Converts a typed `elib::error<Enum>` with an explicit numeric \p context ID.
    template<typename Enum>
    constexpr error_code_ext(error<Enum> err, context_type context) noexcept
      : code_{err, context}
      , description_{err.message()}
    {
    }

    //! Converts a typed `elib::error<Enum>` with an explicit numeric \p context ID and \p description.
    template<typename Enum>
    constexpr error_code_ext(error<Enum> err, context_type context, std::string_view description) noexcept
      : code_{err, context}
      , description_{description}
    {
    }

    //! Converts a typed `elib::error<Enum>` with an explicit typed \p context enum.
    template<typename Enum,
             typename ContextEnum,
             typename = std::enable_if_t<std::is_enum_v<ContextEnum>>>
    constexpr error_code_ext(error<Enum> err, ContextEnum context) noexcept
      : code_{err, context}
      , description_{err.message()}
    {
    }

    //! Converts a typed `elib::error<Enum>` with an explicit typed \p context enum and \p description.
    template<typename Enum,
             typename ContextEnum,
             typename = std::enable_if_t<std::is_enum_v<ContextEnum>>>
    constexpr error_code_ext(error<Enum> err, ContextEnum context, std::string_view description) noexcept
      : code_{err, context}
      , description_{description}
    {
    }

    //! Returns the underlying compact `elib::error_code`.
    [[nodiscard]] constexpr error_code code() const noexcept { return code_; }

    //! Implicit conversion to the underlying compact `elib::error_code`.
    [[nodiscard]] constexpr operator error_code() const noexcept { return code_; }

    //! Returns the numeric error value.
    [[nodiscard]] constexpr value_type value() const noexcept { return code_.value(); }

    //! Returns the context / domain identifier.
    [[nodiscard]] constexpr context_type context() const noexcept { return code_.context(); }

    //! Returns the optional non-owning diagnostic description.
    [[nodiscard]] constexpr std::string_view description() const noexcept { return description_; }

    //! Returns `true` if `value() == error_code::ok_value`.
    [[nodiscard]] constexpr bool success() const noexcept { return code_.success(); }

    //! Returns `true` if `value() != error_code::ok_value`.
    [[nodiscard]] constexpr bool failure() const noexcept { return code_.failure(); }

    //! Resets the error code and clears the description.
    constexpr void clear() noexcept
    {
      code_.clear();
      description_ = {};
    }

    //! Replaces the error code and optional \p description.
    constexpr void assign(error_code code, std::string_view description = {}) noexcept
    {
      code_        = code;
      description_ = description;
    }

    //! Replaces value, context, and optional \p description.
    constexpr void assign(value_type value, context_type context = error_code::default_context, std::string_view description = {}) noexcept
    {
      code_.assign(value, context);
      description_ = description;
    }

  private:
    error_code code_{};
    std::string_view description_{};
  };
}
