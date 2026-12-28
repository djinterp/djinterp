/*******************************************************************************
* djinterp [re_std]                                              is_integral.hpp
*
* is_integral trait header:
*   Detects whether a type, ignoring cv-qualifiers, is one of the
* standard integral types.
*   STANDARD INTEGRAL TYPES BY TIER:
*   - C++98+:  bool, char, signed char, unsigned char, wchar_t, short,
*              unsigned short, int, unsigned int, long, unsigned long.
*   - C++11+:  adds long long, unsigned long long, char16_t, char32_t.
*   - C++20+:  adds char8_t.
*   - where the compiler has them: __int128 and unsigned __int128, in the
*              strict modes too, as libc++ and newer libstdc++ have it.
*   Implemented via explicit specializations of an internal
* is_integral_base template - no compiler magic required.
*
* HOW TO USE
* ----------
*   Include this header for re_std::is_integral and re_std::is_integral_v, part
* of re_std's <type_traits>.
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
* path:      /inc/re_std/cpp/type_traits/is_integral.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IS_INTEGRAL
    -----------
2.  IS_INTEGRAL_V (C++14+ variable)
    -------------------------------
*/

#ifndef RE_STD_TYPE_TRAITS_IS_INTEGRAL_HPP
#define RE_STD_TYPE_TRAITS_IS_INTEGRAL_HPP 1

// re_std
#include "../../config.hpp"        // RE_STD_* configuration
#include "./false_type.hpp"        // false_type
#include "./integers_by_size.hpp"  // internal::int128
#include "./remove_cv.hpp"         // remove_cv
#include "./true_type.hpp"         // true_type


namespace re_std
{


//==============================================================================
// 1.  IS_INTEGRAL
//==============================================================================

namespace internal
{
    // is_integral_base
    //   trait: false (primary template).
    template<typename Type>
    struct is_integral_base : false_type
    {};

    // ---- C++98+ standard integral types ------------------------------------

    // is_integral_base<bool>
    //   trait: bool is an integral type.
    template<>
    struct is_integral_base<bool> : true_type {};

    // is_integral_base<char>
    //   trait: char is an integral type.
    template<>
    struct is_integral_base<char> : true_type {};

    // is_integral_base<signed char>
    //   trait: signed char is an integral type.
    template<>
    struct is_integral_base<signed char> : true_type {};

    // is_integral_base<unsigned char>
    //   trait: unsigned char is an integral type.
    template<>
    struct is_integral_base<unsigned char> : true_type {};

    // is_integral_base<wchar_t>
    //   trait: wchar_t is an integral type.
    template<>
    struct is_integral_base<wchar_t> : true_type {};

    // is_integral_base<short>
    //   trait: short is an integral type.
    template<>
    struct is_integral_base<short> : true_type {};

    // is_integral_base<unsigned short>
    //   trait: unsigned short is an integral type.
    template<>
    struct is_integral_base<unsigned short> : true_type {};

    // is_integral_base<int>
    //   trait: int is an integral type.
    template<>
    struct is_integral_base<int> : true_type {};

    // is_integral_base<unsigned int>
    //   trait: unsigned int is an integral type.
    template<>
    struct is_integral_base<unsigned int> : true_type {};

    // is_integral_base<long>
    //   trait: long is an integral type.
    template<>
    struct is_integral_base<long> : true_type {};

    // is_integral_base<unsigned long>
    //   trait: unsigned long is an integral type.
    template<>
    struct is_integral_base<unsigned long> : true_type {};

    // ---- C++11+ additions --------------------------------------------------

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // is_integral_base<long long>
    //   trait: long long is an integral type.
    template<>
    struct is_integral_base<long long> : true_type {};

    // is_integral_base<unsigned long long>
    //   trait: unsigned long long is an integral type.
    template<>
    struct is_integral_base<unsigned long long> : true_type {};

    // is_integral_base<char16_t>
    //   trait: char16_t is an integral type.
    template<>
    struct is_integral_base<char16_t> : true_type {};

    // is_integral_base<char32_t>
    //   trait: char32_t is an integral type.
    template<>
    struct is_integral_base<char32_t> : true_type {};
#endif

    // ---- C++20+ additions --------------------------------------------------

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // is_integral_base<char8_t>
    //   trait: char8_t is an integral type.
    template<>
    struct is_integral_base<char8_t> : true_type {};
#endif

    // ---- the compiler's 128-bit integers -----------------------------------

    #if defined(__SIZEOF_INT128__)
        // is_integral_base<int128>
        //   trait: the signed integer of 128 bits is an integral type.
        template<>
        struct is_integral_base<int128> : true_type {};

        // is_integral_base<uint128>
        //   trait: the unsigned one is an integral type.
        template<>
        struct is_integral_base<uint128> : true_type {};
    #endif

}  // internal

// is_integral
//   trait: true if Type is a standard integral type (cv-stripped).
template<typename Type>
struct is_integral
    : internal::is_integral_base<typename remove_cv<Type>::type>
{};


//==============================================================================
// 2.  IS_INTEGRAL_V (C++14+ variable)
//==============================================================================

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES
    // is_integral_v
    //   variable: convenience for is_integral<Type>::value.
    template<typename Type>
    RE_STD_CONSTEXPR bool is_integral_v = is_integral<Type>::value;

#endif  // RE_STD_LANG_HAS_VARIABLE_TEMPLATES

}  // re_std


#endif  // RE_STD_TYPE_TRAITS_IS_INTEGRAL_HPP
