/*******************************************************************************
* re_std [functional]                                                   hash.hpp
*
* class: customisation point for hashing values.
*   Provides the primary `re_std::hash<Type>` template plus
* specialisations for every scalar-like type the standard requires:
* every arithmetic type, every pointer type, and `nullptr_t`.
*
*   Specialisations whose key types live in other modules
* (`hash<basic_string<...>>`, `hash<unique_ptr<...>>`,
* `hash<optional<T>>`, etc.) ship alongside those modules.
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
* path:      /include/re_std/cpp/functional/hash.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.07
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef RE_STD_FUNCTIONAL_HASH_HPP
#define RE_STD_FUNCTIONAL_HASH_HPP 1

// std
#include <cstddef>   // size_t, nullptr_t (gated below)
#include <cstring>   // memcpy for fp hashing
// re_std
#include "../../config.hpp"  // RE_STD_* configuration


// a compiler that says the number itself is asked: with some of macOS's headers
// <cfloat> has none once <cmath> was read
#ifndef __LDBL_MANT_DIG__
    // std
    #include <cfloat>  // LDBL_MANT_DIG
#endif

namespace re_std
{

// hash
//   class: primary template - left empty (no operator()), so attempts
// to hash an unsupported key type are ill-formed at instantiation.
template<typename Type>
struct hash
{};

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
        RE_STD_CONSTEXPR std::size_t                                               \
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
