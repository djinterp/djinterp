/*******************************************************************************
* re_std [bit]                                                      bit_cast.hpp
*
* bit_cast header:
*   Reinterprets the object representation of From as a To of the
* same size. The defined way to do what a reinterpret_cast or a union
* punning trick only appears to do:
*
*     float  f = 1.0f;
*     unsigned u = bit_cast<unsigned>(f);   // 0x3F800000
*
*   WHY NOT reinterpret_cast:
*   Reading an object through a pointer to an unrelated type violates
* the strict-aliasing rule; the compiler is entitled to assume it never
* happens and to optimise on that basis. Union punning is UB in C++ as
* well (it is legal in C). bit_cast is the only spelling with defined
* behaviour, and on a compiler with the builtin it is also the only one
* usable in a constant expression.
*
*   CONSTEXPR IS NOT ACHIEVABLE WITHOUT THE COMPILER:
*   The fallback is std::memcpy, which is not constexpr before C++20
* and cannot be made so from library code - reading one object's bytes
* as another's is precisely what the constant evaluator forbids. So
* bit_cast is constexpr exactly when __builtin_bit_cast exists, and
* RE_STD_HAS_BUILTIN_BIT_CAST reports which. This is unusual for
* re_std, which normally reaches the same constexpr-ness on every
* platform; it is not achievable here.
*
*   THE TRIVIALLY-COPYABLE CONSTRAINT IS A STOPGAP:
*   [bit.cast] requires both types to be trivially copyable.
* re_std::is_trivially_copyable is catalogued but NOT IMPLEMENTED - it
* is one of the eight type_traits whose includes are commented out in
* type_traits.hpp - so this header calls __is_trivially_copyable
* directly, behind its own detection macro. When that trait ships, this
* should switch to it and the local detection should be deleted. Where
* the intrinsic is unavailable the constraint is not enforced at all
* and only the size check remains; that is a known hole, not an
* oversight.
*
*   PORTABILITY:
*   std added bit_cast in C++20; re_std back-ports it to C++11.
*
* HOW TO USE
* ----------
*   Include this header for re_std::bit_cast, part of re_std's <bit>; it needs
* C++11 or later.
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
* requires:  C++11 <--> C++26
* path:      /include/re_std/cpp/bit/bit_cast.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
0.  DETECTION
    ---------
1.  BIT_CAST
    --------
*/

#ifndef RE_STD_BIT_CAST_HPP
#define RE_STD_BIT_CAST_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstring>  // memcpy

// re_std
#include "../type_traits/enable_if.hpp"  // enable_if
#include "../type_traits/remove_cv.hpp"  // remove_cv


namespace re_std
{


//==============================================================================
// 0.  DETECTION
//==============================================================================

#ifndef RE_STD_HAS_BUILTIN_BIT_CAST
    #if defined(__has_builtin)
        #if __has_builtin(__builtin_bit_cast)
            #define RE_STD_HAS_BUILTIN_BIT_CAST   1
        #else
            #define RE_STD_HAS_BUILTIN_BIT_CAST   0
        #endif
    #else
        #define RE_STD_HAS_BUILTIN_BIT_CAST       0
    #endif
#endif

// local stand-in for re_std::is_trivially_copyable, which is catalogued
// but not implemented. Delete this block when that trait ships.
#ifndef RE_STD_HAS_IS_TRIVIALLY_COPYABLE_INTRINSIC
    #if defined(__has_builtin)
        #if __has_builtin(__is_trivially_copyable)
            #define RE_STD_HAS_IS_TRIVIALLY_COPYABLE_INTRINSIC 1
        #else
            #define RE_STD_HAS_IS_TRIVIALLY_COPYABLE_INTRINSIC 0
        #endif
    #elif ( defined(RE_STD_COMPILER_GCC) || defined(RE_STD_COMPILER_MSVC) )
        #define RE_STD_HAS_IS_TRIVIALLY_COPYABLE_INTRINSIC     1
    #else
        #define RE_STD_HAS_IS_TRIVIALLY_COPYABLE_INTRINSIC     0
    #endif
#endif


//==============================================================================
// 1.  BIT_CAST
//==============================================================================

#if RE_STD_HAS_BUILTIN_BIT_CAST

/**
 * @brief Reinterprets the object representation of _from as a To, in a constant
 *        expression.
 *
 * @note    This overload needs the compiler's bit-cast builtin; without it the
 *          memcpy overload below is used.
 *
 * @param[in] _from  the object whose bytes are read.
 * @pre    To and From are the same size and both trivially copyable.
 * @return a To holding the same bytes as _from.
 */
template<typename To,
         typename From>
RE_STD_CONSTEXPR
To
bit_cast(
    const From& _from
) RE_STD_NOEXCEPT
{
    static_assert(sizeof(To) == sizeof(From),
        "re_std::bit_cast: source and destination must be the same size");
#if RE_STD_HAS_IS_TRIVIALLY_COPYABLE_INTRINSIC
    static_assert(__is_trivially_copyable(To) &&
                  __is_trivially_copyable(From),
        "re_std::bit_cast: both types must be trivially copyable");
#endif
    return __builtin_bit_cast(To,
                              _from);
}

#else

/**
 * @brief Reinterprets the object representation of _from as a To by copying its
 *        bytes.
 *
 * @note    Correct, but not constexpr - see the header note; this is not a
 *          limitation library code can lift.
 *
 * @param[in] _from  the object whose bytes are read.
 * @pre    To and From are the same size and both trivially copyable.
 * @return a To holding the same bytes as _from.
 */
template<typename To,
         typename From>
inline
To
bit_cast(
    const From& _from
) RE_STD_NOEXCEPT
{
    static_assert(sizeof(To) == sizeof(From),
        "re_std::bit_cast: source and destination must be the same size");
#if RE_STD_HAS_IS_TRIVIALLY_COPYABLE_INTRINSIC
    static_assert(__is_trivially_copyable(To) &&
                  __is_trivially_copyable(From),
        "re_std::bit_cast: both types must be trivially copyable");
#endif
    To to;
    std::memcpy(&to,
                &_from,
                sizeof(To));

    return to;
}

#endif  // RE_STD_HAS_BUILTIN_BIT_CAST

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_BIT_CAST_HPP
