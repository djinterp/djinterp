/*******************************************************************************
* re_std [type_traits]                                 is_nothrow_assignable.hpp
*
* is_nothrow_assignable trait header:
*   Yields true_type if `To = From` is well-formed AND the assignment
* expression is `noexcept`. Intrinsic-backed; falls back to
* `is_assignable && noexcept(...)` probe.
*
*   DETECTION MACRO:
*   RE_STD_HAS_IS_NOTHROW_ASSIGNABLE.
*
* HOW TO USE
* ----------
*   Include this header for re_std::is_nothrow_assignable and
* re_std::is_nothrow_assignable_v, part of re_std's <type_traits>; it needs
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
* path:      /include/re_std/cpp/type_traits/is_nothrow_assignable.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IS_NOTHROW_ASSIGNABLE
    ---------------------
2.  IS_NOTHROW_ASSIGNABLE_V
    -----------------------
*/

#ifndef RE_STD_TYPE_TRAITS_IS_NOTHROW_ASSIGNABLE_HPP
#define RE_STD_TYPE_TRAITS_IS_NOTHROW_ASSIGNABLE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./integral_constant.hpp"     // integral_constant
#include "./true_type.hpp"             // true_type
#include "./false_type.hpp"            // false_type
#include "./is_assignable.hpp"         // is_assignable
#include "./add_rvalue_reference.hpp"  // add_rvalue_reference

#ifndef RE_STD_HAS_IS_NOTHROW_ASSIGNABLE
    #if defined(__has_builtin)
        #if __has_builtin(__is_nothrow_assignable)
            #define RE_STD_HAS_IS_NOTHROW_ASSIGNABLE       1
        #else
            #define RE_STD_HAS_IS_NOTHROW_ASSIGNABLE       0
        #endif
    // GCC has it from 11 on, and __has_builtin to say so from 10
    #elif ( defined(RE_STD_COMPILER_CLANG)  ||                                 \
            defined(RE_STD_COMPILER_MSVC)   ||                                 \
            defined(RE_STD_COMPILER_INTEL) )
        #define RE_STD_HAS_IS_NOTHROW_ASSIGNABLE           1
    #else
        #define RE_STD_HAS_IS_NOTHROW_ASSIGNABLE           0
    #endif
#endif

namespace re_std
{


//==============================================================================
// 1.  IS_NOTHROW_ASSIGNABLE
//==============================================================================

#if RE_STD_HAS_IS_NOTHROW_ASSIGNABLE

    // is_nothrow_assignable
    //   trait: whether assigning a From to a To is known not to throw; the
    // compiler's builtin answers.
    template<typename To,
             typename From>
    struct is_nothrow_assignable
        : integral_constant<bool, __is_nothrow_assignable(To, From)>
    {};

#else

    namespace internal
    {

        /**
         * @brief Names a value of type T, as declval does, for
         *        is_nothrow_assignable's noexcept test.
         *
         * @note    Declared, never defined: it appears only in unevaluated
         *          operands.
         *
         * @return an rvalue reference to T, by type only.
         */
        template<typename T>
        typename add_rvalue_reference<T>::type
        is_nothrow_assign_declval() RE_STD_NOEXCEPT;

        // is_nothrow_assign_probe
        //   trait: false: an assignment that is not well-formed cannot be
        // nothrow.
        template<typename To,
                 typename From,
                 bool IsAssignable>
        struct is_nothrow_assign_probe
        {
            RE_STD_STATIC_CONSTEXPR bool value = false;
        };

        // is_nothrow_assign_probe<To, From, true>
        //   trait: for a well-formed assignment, whether the noexcept operator
        // finds it not throwing.
        template<typename To,
                 typename From>
        struct is_nothrow_assign_probe<To, From, true>
        {
            RE_STD_STATIC_CONSTEXPR bool value =
                noexcept(is_nothrow_assign_declval<To>() =
                         is_nothrow_assign_declval<From>());
        };

    }  // internal

    // is_nothrow_assignable
    //   trait: whether assigning a From to a To is known not to throw; the
    // probe answers where there is no builtin.
    template<typename To,
             typename From>
    struct is_nothrow_assignable
        : integral_constant<bool,
              internal::is_nothrow_assign_probe<
                  To,
                  From,
                  is_assignable<To, From>::value
              >::value>
    {};

#endif  // RE_STD_HAS_IS_NOTHROW_ASSIGNABLE


//==============================================================================
// 2.  IS_NOTHROW_ASSIGNABLE_V
//==============================================================================

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

    template<typename To,
             typename From>
    RE_STD_CONSTEXPR bool is_nothrow_assignable_v =
        is_nothrow_assignable<To, From>::value;

#endif

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_TYPE_TRAITS_IS_NOTHROW_ASSIGNABLE_HPP
