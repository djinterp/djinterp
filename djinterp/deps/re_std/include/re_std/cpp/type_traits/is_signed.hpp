/*******************************************************************************
* re_std [type_traits]                                             is_signed.hpp
*
* is_signed trait header:
*   Detects whether a type, ignoring cv-qualifiers, is a signed
* arithmetic type. Floating-point types are always signed. Integral
* signedness is determined via the constant-expression test
* `static_cast<T>(-1) < static_cast<T>(0)`.
*
*     is_signed<int>::value            -> true
*     is_signed<unsigned int>::value   -> false
*     is_signed<float>::value          -> true   (floats are signed)
*     is_signed<bool>::value           -> false  (-1 wraps to true=1, not <0)
*     is_signed<char>::value           -> implementation-defined
*     is_signed<MyEnum>::value         -> false  (enums are not arithmetic;
*                                                use is_signed on
*                                                underlying_type<MyEnum>::type)
*     is_signed<int*>::value           -> false
*
* HOW TO USE
* ----------
*   Include this header for re_std::is_signed and re_std::is_signed_v, part of
* re_std's <type_traits>.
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
* path:      /include/re_std/cpp/type_traits/is_signed.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IS_SIGNED
    ---------
2.  IS_SIGNED_V (C++14+ variable)
    -----------------------------
*/

#ifndef RE_STD_TYPE_TRAITS_IS_SIGNED_HPP
#define RE_STD_TYPE_TRAITS_IS_SIGNED_HPP 1

// re_std
#include "../../config.hpp"         // RE_STD_* configuration
#include "./integral_constant.hpp"  // integral_constant
#include "./true_type.hpp"          // true_type
#include "./false_type.hpp"         // false_type
#include "./is_integral.hpp"        // is_integral
#include "./is_floating_point.hpp"  // is_floating_point
#include "./remove_cv.hpp"          // remove_cv


namespace re_std
{


//==============================================================================
// 1.  IS_SIGNED
//==============================================================================

namespace internal
{

    // is_signed_helper
    //   trait: false for non-arithmetic types (primary template).
    template<typename Type,
             bool IsArithmetic>
    struct is_signed_helper : false_type
    {};

    // is_signed_helper<Type, true>
    //   trait: arithmetic types - test via comparison.
    // Floating-point: comparison is true (e.g. -1.0 < 0.0).
    // Signed integral: comparison is true.
    // Unsigned integral: -1 wraps to max value, comparison is false.
    // bool: -1 -> true (1), 0 -> false (0); 1 < 0 is false.
    template<typename Type>
    struct is_signed_helper<Type, true>
        : integral_constant<bool,
            ( static_cast<Type>(-1) < static_cast<Type>(0) )>
    {};

}  // internal

// is_signed
//   trait: true if Type (cv-stripped) is a signed arithmetic type.
template<typename Type>
struct is_signed
    : internal::is_signed_helper<
          typename remove_cv<Type>::type,
          ( is_integral<Type>::value ||
            is_floating_point<Type>::value )>
{};


//==============================================================================
// 2.  IS_SIGNED_V (C++14+ variable)
//==============================================================================

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

    // is_signed_v
    //   variable: convenience for is_signed<Type>::value.
    template<typename Type>
    RE_STD_CONSTEXPR bool is_signed_v = is_signed<Type>::value;

#endif  // RE_STD_LANG_HAS_VARIABLE_TEMPLATES

}  // re_std


#endif  // RE_STD_TYPE_TRAITS_IS_SIGNED_HPP
