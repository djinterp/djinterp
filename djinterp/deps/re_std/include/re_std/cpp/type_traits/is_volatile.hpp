/*******************************************************************************
* re_std [type_traits]                                           is_volatile.hpp
*
* is_volatile trait header:
*   Yields true_type if Type is volatile-qualified at the top level,
* false_type otherwise. The check is for top-level volatile only;
* `volatile int*` (a pointer to volatile int) is not itself volatile.
*
*     is_volatile<volatile int>::value     -> true
*     is_volatile<int>::value              -> false
*     is_volatile<const volatile int>::value -> true
*     is_volatile<volatile int*>::value    -> false  (pointer not volatile)
*     is_volatile<int* volatile>::value    -> true   (pointer is volatile)
*     is_volatile<volatile int&>::value    -> false  (refs not cv-qual'able)
*
* HOW TO USE
* ----------
*   Include this header for re_std::is_volatile and re_std::is_volatile_v, part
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
* path:      /include/re_std/cpp/type_traits/is_volatile.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IS_VOLATILE
    -----------
2.  IS_VOLATILE_V (C++14+ variable template)
    ----------------------------------------
*/

#ifndef RE_STD_TYPE_TRAITS_IS_VOLATILE_HPP
#define RE_STD_TYPE_TRAITS_IS_VOLATILE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
#include "./true_type.hpp"   // true_type
#include "./false_type.hpp"  // false_type


namespace re_std
{


//==============================================================================
// 1.  IS_VOLATILE
//==============================================================================

// is_volatile
//   trait: false (primary template).
template<typename Type>
struct is_volatile : false_type
{};

// is_volatile<volatile Type>
//   trait: top-level volatile specialization.
template<typename Type>
struct is_volatile<volatile Type> : true_type
{};


//==============================================================================
// 2.  IS_VOLATILE_V (C++14+ variable template)
//==============================================================================

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

    // is_volatile_v
    //   variable: convenience for is_volatile<Type>::value.
    template<typename Type>
    RE_STD_CONSTEXPR bool is_volatile_v = is_volatile<Type>::value;

#endif  // RE_STD_LANG_HAS_VARIABLE_TEMPLATES

}  // re_std


#endif  // RE_STD_TYPE_TRAITS_IS_VOLATILE_HPP
