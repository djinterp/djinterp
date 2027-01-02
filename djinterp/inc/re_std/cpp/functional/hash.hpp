/*******************************************************************************
* djinterp [re_std]                                                     hash.hpp
*
* class: customisation point for hashing values.
*   Provides the primary `re_std::hash<Type>` template plus
* specialisations for every scalar-like type the standard requires:
* every arithmetic type, every pointer type, and `nullptr_t`.
*
*   Specialisations whose key types live in other modules
* (`hash<basic_string<...>>`, `hash<unique_ptr<...>>`,
* `hash<optional<T>>`, etc.) ship alongside those modules.
*   A type that has none here has std's, from C++11 on: every enumeration, what
* std hashes, as std::string, and what a program has told std of. A type that
* std has none for either has one that is disabled: it cannot be made.
*
*   The standard says the hash for an integer is "implementation
* defined". re_std uses identity casts to `size_t` for integral types -
* this is the same choice libstdc++/libc++ make for short keys - and
* a `reinterpret_cast`-based cast for pointers. For floating-point,
* the bytes are read into a `size_t` so that distinct bit patterns
* yield distinct hashes; `+0.0` and `-0.0` both normalise to a zero
* hash so equal-comparing values hash equally.
*
* HOW TO USE
* ----------
*   Include this header for re_std::hash, part of re_std's <functional>.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The language level config.hpp finds
* chooses what it declares.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/re_std/cpp/functional/hash.hpp
* link(s):   TBA
* author(s): re_std                                          created: 2026.05.07
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_FUNCTIONAL_HASH_HPP
#define RE_STD_FUNCTIONAL_HASH_HPP 1

// std
#include <cstddef>  // size_t, nullptr_t (gated below)
#include <cstring>  // memcpy for fp hashing
// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // std
    #include <typeindex>  // hash, std's: the least header that declares it
    // re_std
    #include "../type_traits/type_traits.hpp"  // enable_if, is_...
#endif


// a compiler that says the number itself is asked: with some of macOS's headers
// <cfloat> has none once <cmath> was read
#ifndef __LDBL_MANT_DIG__
    // std
    #include <cfloat>  // LDBL_MANT_DIG
#endif

namespace re_std
{

namespace internal
{

    // hash_disabled
    //   class: what the hash of a type is that has none: it can be neither made
    // nor copied, by which a program can tell.
    class hash_disabled
    {
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    public:
        hash_disabled() = delete;

        hash_disabled(
            const hash_disabled&
        ) = delete;

        hash_disabled&
        operator=(
            const hash_disabled&
        ) = delete;
#endif
    };

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // hash_told_std
    //   class: the hash of a Type that re_std has none for, nor has std.
    template<typename Type,
             typename = void>
    class hash_told_std
        : public hash_disabled
    {};

    // hash_told_std<Type, enable_if<...>>
    //   class: std's, where a program or std has told std of one.
    template<typename Type>
    class hash_told_std<
        Type,
        typename enable_if<
            ( (is_default_constructible<std::hash<Type> >::value) &&
              (is_invocable_r<std::size_t,
                              std::hash<Type>,
                              const Type&>::value) )>::type>
    {
    public:
        /**
         * @brief Hashes a value by std's hash.
         *
         * @param[in] _value  the value.
         * @return what std::hash<Type> gives.
         */
        std::size_t
        operator()(
            const Type& _value
        ) const noexcept(noexcept(std::hash<Type>()(_value)))
        {
            return std::hash<Type>()(_value);
        }
    };

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // internal

// hash
//   class: primary template: from C++11 std's hash of a Type that a program, or
// std itself, has given std one for, as std::string's; disabled for any other.
template<typename Type>
struct hash
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    : internal::hash_told_std<Type>
#endif
{};

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

namespace internal
{

    // is_hashed
    //   trait: whether hash<Type> is enabled.
    template<typename Type>
    struct is_hashed
        : integral_constant<bool,
              ( (is_default_constructible<hash<Type> >::value)  &&
                (is_copy_constructible<hash<Type> >::value)     &&
                (is_invocable<hash<Type>, const Type&>::value) )>
    {};

}  // internal

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

namespace internal
{

    /**
     * @brief Hashes an integer as itself, converted to size_t.
     *
     * @param[in] _v  the value.
     * @return size_t(_v).
     */
    template<typename Type>
    RE_STD_CONSTEXPR
    std::size_t
    hash_integer_cast(
        Type _v
    )
    {
        return static_cast<std::size_t>(_v);
    }

    /**
     * @brief Hashes a floating-point value by its bytes, with -0.0 hashed as
     *        +0.0 so equal values hash equally.
     *
     * @note    Not constexpr, as memcpy is not before C++20.
     *
     * @param[in] _v  the value.
     * @return the hash.
     */
    template<typename Type>
    inline
    std::size_t
    hash_floating(
        Type _v
    )
    {
        // normalise signed zero
        if (_v == static_cast<Type>(0))
        {
            return 0;
        }

        #ifdef __LDBL_MANT_DIG__
            const int digits = __LDBL_MANT_DIG__;
        #else
            const int digits = LDBL_MANT_DIG;
        #endif

        // the bytes that hold the value: x87's 80-bit format is stored in 12 or
        // 16, and what is in the others is not said
        const std::size_t count  = ( (digits == 64) &&
                                     (sizeof(Type) > 10) ) ? 10 : sizeof(Type);
        std::size_t       result = 0;

        if (sizeof(Type) <= sizeof(std::size_t))
        {
            std::memcpy(&result,
                        &_v,
                        (count < sizeof(std::size_t)) ? count
                                                      : sizeof(std::size_t));
        }
        else
        {
            // fold high bits into low for wide fp (e.g. long double)
            unsigned char bytes[sizeof(Type)];  // filled before it is read
            std::memcpy(bytes,
                        &_v,
                        sizeof(Type));
            for (std::size_t i = 0; i < count; ++i)
            {
                result = (result * 131u) + bytes[i];
            }
        }

        return result;
    }

}  // internal

// =============================================================================
// integer specialisations
// =============================================================================

#define RE_STD_HASH_INTEGER_SPEC(T)                                          \
    template<>                                                                \
    struct hash< T >                                                          \
    {                                                                         \
        RE_STD_CONSTEXPR std::size_t                                          \
        operator()(                                                           \
            T _v                                                              \
        ) const                                                               \
        {                                                                     \
            return internal::hash_integer_cast(_v);                           \
        }                                                                     \
    }

/**
 * @brief Specializes hash for bool: the value itself, converted to size_t.
 */
RE_STD_HASH_INTEGER_SPEC(
    bool
);

/**
 * @brief Specializes hash for char: the value itself, converted to size_t.
 */
RE_STD_HASH_INTEGER_SPEC(
    char
);

/**
 * @brief Specializes hash for signed char: the value itself, converted to
 *        size_t.
 */
RE_STD_HASH_INTEGER_SPEC(
    signed char
);

/**
 * @brief Specializes hash for unsigned char: the value itself, converted to
 *        size_t.
 */
RE_STD_HASH_INTEGER_SPEC(
    unsigned char
);

/**
 * @brief Specializes hash for wchar_t: the value itself, converted to size_t.
 */
RE_STD_HASH_INTEGER_SPEC(
    wchar_t
);

/**
 * @brief Specializes hash for short: the value itself, converted to size_t.
 */
RE_STD_HASH_INTEGER_SPEC(
    short
);

/**
 * @brief Specializes hash for unsigned short: the value itself, converted to
 *        size_t.
 */
RE_STD_HASH_INTEGER_SPEC(
    unsigned short
);

/**
 * @brief Specializes hash for int: the value itself, converted to size_t.
 */
RE_STD_HASH_INTEGER_SPEC(
    int
);

/**
 * @brief Specializes hash for unsigned int: the value itself, converted to
 *        size_t.
 */
RE_STD_HASH_INTEGER_SPEC(
    unsigned int
);

/**
 * @brief Specializes hash for long: the value itself, converted to size_t.
 */
RE_STD_HASH_INTEGER_SPEC(
    long
);

/**
 * @brief Specializes hash for unsigned long: the value itself, converted to
 *        size_t.
 */
RE_STD_HASH_INTEGER_SPEC(
    unsigned long
);

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
/**
 * @brief Specializes hash for long long: the value itself, converted to size_t.
 */
RE_STD_HASH_INTEGER_SPEC(
    long long
);

/**
 * @brief Specializes hash for unsigned long long: the value itself, converted
 *        to size_t.
 */
RE_STD_HASH_INTEGER_SPEC(
    unsigned long long
);

/**
 * @brief Specializes hash for char16_t: the value itself, converted to size_t.
 */
RE_STD_HASH_INTEGER_SPEC(
    char16_t
);

/**
 * @brief Specializes hash for char32_t: the value itself, converted to size_t.
 */
RE_STD_HASH_INTEGER_SPEC(
    char32_t
);
#endif

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
/**
 * @brief Specializes hash for char8_t: the value itself, converted to size_t.
 */
RE_STD_HASH_INTEGER_SPEC(
    char8_t
);
#endif

#undef RE_STD_HASH_INTEGER_SPEC

// =============================================================================
// floating-point specialisations
// =============================================================================

#define RE_STD_HASH_FLOAT_SPEC(T)                                            \
    template<>                                                                \
    struct hash< T >                                                          \
    {                                                                         \
        std::size_t                                                           \
        operator()(                                                           \
            T _v                                                              \
        ) const                                                               \
        {                                                                     \
            return internal::hash_floating(_v);                               \
        }                                                                     \
    }

/**
 * @brief Specializes hash for float: by its bytes, -0.0 as +0.0.
 */
RE_STD_HASH_FLOAT_SPEC(
    float
);

/**
 * @brief Specializes hash for double: by its bytes, -0.0 as +0.0.
 */
RE_STD_HASH_FLOAT_SPEC(
    double
);

/**
 * @brief Specializes hash for long double: by its bytes, -0.0 as +0.0.
 */
RE_STD_HASH_FLOAT_SPEC(
    long double
);

#undef RE_STD_HASH_FLOAT_SPEC

// =============================================================================
// pointer specialisation
// =============================================================================

// hash<T*>
//   class: hashes any object or function pointer. Non-constexpr because
// `reinterpret_cast` is non-constexpr at every standard tier.
template<typename Type>
struct hash<Type*>
{
    /**
     * @brief Hashes a pointer by its address.
     *
     * @param[in] _p  the pointer.
     * @return the address as size_t.
     */
    std::size_t operator()(
        Type* _p
    ) const
    {
        return reinterpret_cast<std::size_t>(_p);
    }
};

// =============================================================================
// nullptr_t specialisation (C++11+)
// =============================================================================

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// hash<nullptr_t>
//   class: nullptr_t has only one value; hash is constant zero.
template<>
struct hash<std::nullptr_t>
{
    /**
     * @brief Hashes nullptr.
     *
     * @return 0.
     */
    RE_STD_CONSTEXPR std::size_t
    operator()(
        std::nullptr_t
    ) const
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
        noexcept
#endif
    {
        return 0;
    }
};

#endif // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // re_std


#endif  // RE_STD_FUNCTIONAL_HASH_HPP
