/*******************************************************************************
* djinterp [re_std]                                                   is_pod.hpp
*
* is_pod trait header:
*   is_pod<T>::value is true iff T is plain old data: trivial and of standard
* layout. The standard deprecated the word in C++20, as nearly every caller
* wants one of the two; prefer is_trivially_copyable, or is_standard_layout,
* for what is meant. re_std keeps it, as it does the other traits that
* the standard has put away.
*
*   PORTABILITY:
*   C++11 is where the two traits begin that it stands on; below, __is_pod
* answers, which every compiler here has.
*
* HOW TO USE
* ----------
*   Include this header for re_std::is_pod and re_std::is_pod_v, part of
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
* path:      /inc/re_std/cpp/type_traits/is_pod.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IS_POD
    ------
2.  IS_POD_V (C++14+ variable)
    --------------------------
*/

#ifndef RE_STD_TYPE_TRAITS_IS_POD_HPP
#define RE_STD_TYPE_TRAITS_IS_POD_HPP 1

// re_std
#include "../../config.hpp"          // RE_STD_* configuration
#include "./integral_constant.hpp"   // integral_constant
#include "./is_standard_layout.hpp"  // is_standard_layout
#include "./is_trivial.hpp"          // is_trivial
#include "./remove_all_extents.hpp"  // remove_all_extents


namespace re_std
{


//==============================================================================
// 1.  IS_POD
//==============================================================================

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // is_pod
    //   trait: whether Type is trivial and of standard layout.
    template<typename Type>
    struct is_pod
        : integral_constant<bool,
              ( (is_trivial<Type>::value) &&
                (is_standard_layout<Type>::value) )>
    {};

#else

    // is_pod
    //   trait: whether Type is plain old data, as C++98 had it; the compiler's
    // builtin answers.
    template<typename Type>
    struct is_pod
        : integral_constant<bool,
              __is_pod(typename remove_all_extents<Type>::type)>
    {};

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


//==============================================================================
// 2.  IS_POD_V (C++14+ variable)
//==============================================================================

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

    // is_pod_v
    //   variable: convenience for is_pod<Type>::value.
    template<typename Type>
    RE_STD_CONSTEXPR bool is_pod_v = is_pod<Type>::value;

#endif  // RE_STD_LANG_HAS_VARIABLE_TEMPLATES

}  // re_std


#endif  // RE_STD_TYPE_TRAITS_IS_POD_HPP
