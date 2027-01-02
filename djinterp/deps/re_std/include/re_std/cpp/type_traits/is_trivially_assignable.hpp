/*******************************************************************************
* re_std [type_traits]                               is_trivially_assignable.hpp
*
* is_trivially_assignable trait header:
*   Yields true_type if `To = From` is well-formed and the assignment
* is trivial. Intrinsic-backed; degrades to false_type otherwise.
*
*   DETECTION MACRO:
*   RE_STD_HAS_IS_TRIVIALLY_ASSIGNABLE.
*
* HOW TO USE
* ----------
*   Include this header for re_std::is_trivially_assignable and
* re_std::is_trivially_assignable_v, part of re_std's <type_traits>; it needs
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
* path:      /include/re_std/cpp/type_traits/is_trivially_assignable.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IS_TRIVIALLY_ASSIGNABLE
    -----------------------
2.  IS_TRIVIALLY_ASSIGNABLE_V
    -------------------------
*/

#ifndef RE_STD_TYPE_TRAITS_IS_TRIVIALLY_ASSIGNABLE_HPP
#define RE_STD_TYPE_TRAITS_IS_TRIVIALLY_ASSIGNABLE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./integral_constant.hpp"  // integral_constant
#include "./false_type.hpp"         // false_type

#ifndef RE_STD_HAS_IS_TRIVIALLY_ASSIGNABLE
    #if defined(__has_builtin)
        #if __has_builtin(__is_trivially_assignable)
            #define RE_STD_HAS_IS_TRIVIALLY_ASSIGNABLE     1
        #else
            #define RE_STD_HAS_IS_TRIVIALLY_ASSIGNABLE     0
        #endif
    #elif ( defined(RE_STD_COMPILER_GCC)    ||                                 \
            defined(RE_STD_COMPILER_CLANG)  ||                                 \
            defined(RE_STD_COMPILER_MSVC)   ||                                 \
            defined(RE_STD_COMPILER_INTEL) )
        #define RE_STD_HAS_IS_TRIVIALLY_ASSIGNABLE         1
    #else
        #define RE_STD_HAS_IS_TRIVIALLY_ASSIGNABLE         0
    #endif
#endif

namespace re_std
{


//==============================================================================
// 1.  IS_TRIVIALLY_ASSIGNABLE
//==============================================================================

#if RE_STD_HAS_IS_TRIVIALLY_ASSIGNABLE

    // is_trivially_assignable
    //   trait: whether assigning a From to a To is trivial; the compiler's
    // builtin answers.
    template<typename To,
             typename From>
    struct is_trivially_assignable
        : integral_constant<bool, __is_trivially_assignable(To, From)>
    {};

#else

    // is_trivially_assignable
    //   trait: false where there is no builtin: the conservative answer, as no
    // portable test exists.
    template<typename To,
             typename From>
    struct is_trivially_assignable : false_type
    {};

#endif


//==============================================================================
// 2.  IS_TRIVIALLY_ASSIGNABLE_V
//==============================================================================

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

    template<typename To,
             typename From>
    RE_STD_CONSTEXPR bool is_trivially_assignable_v =
        is_trivially_assignable<To, From>::value;

#endif

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_TYPE_TRAITS_IS_TRIVIALLY_ASSIGNABLE_HPP
