/*******************************************************************************
* re_std [type_traits]                              is_nothrow_constructible.hpp
*
* is_nothrow_constructible trait header:
*   Yields true_type if `Type t(declval<Args>()...);` is well-formed
* AND the construction is `noexcept`, false_type otherwise. Implemented
* via the `__is_nothrow_constructible` builtin where available; falls
* back to `is_constructible && noexcept(Type(declval<Args>()...))`.
*
*     is_nothrow_constructible<int>::value             -> true
*     is_nothrow_constructible<int, int>::value        -> true
*     struct A { A() noexcept; };
*     is_nothrow_constructible<A>::value               -> true
*
*   DETECTION MACRO:
*   RE_STD_HAS_IS_NOTHROW_CONSTRUCTIBLE.
*
* HOW TO USE
* ----------
*   Include this header for re_std::is_nothrow_constructible and
* re_std::is_nothrow_constructible_v, part of re_std's <type_traits>.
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
* path:      /include/re_std/cpp/type_traits/is_nothrow_constructible.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IS_NOTHROW_CONSTRUCTIBLE
    ------------------------
2.  IS_NOTHROW_CONSTRUCTIBLE_V (C++14+ variable template)
    -----------------------------------------------------
*/

#ifndef RE_STD_TYPE_TRAITS_IS_NOTHROW_CONSTRUCTIBLE_HPP
#define RE_STD_TYPE_TRAITS_IS_NOTHROW_CONSTRUCTIBLE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

// gate: variadic templates + noexcept (effectively C++11+)
#if RE_STD_LANG_HAS_VARIADIC_TEMPLATES

// re_std
#include "./integral_constant.hpp"     // integral_constant
#include "./true_type.hpp"             // true_type
#include "./false_type.hpp"            // false_type
#include "./is_constructible.hpp"      // is_constructible
#include "./add_rvalue_reference.hpp"  // add_rvalue_reference

#ifndef RE_STD_HAS_IS_NOTHROW_CONSTRUCTIBLE
    #if defined(__has_builtin)
        #if __has_builtin(__is_nothrow_constructible)
            #define RE_STD_HAS_IS_NOTHROW_CONSTRUCTIBLE    1
        #else
            #define RE_STD_HAS_IS_NOTHROW_CONSTRUCTIBLE    0
        #endif
    // GCC has it from 11 on, and __has_builtin to say so from 10
    #elif ( defined(RE_STD_COMPILER_CLANG)  ||                                 \
            defined(RE_STD_COMPILER_MSVC)   ||                                 \
            defined(RE_STD_COMPILER_INTEL) )
        #define RE_STD_HAS_IS_NOTHROW_CONSTRUCTIBLE        1
    #else
        #define RE_STD_HAS_IS_NOTHROW_CONSTRUCTIBLE        0
    #endif
#endif

namespace re_std
{


//==============================================================================
// 1.  IS_NOTHROW_CONSTRUCTIBLE
//==============================================================================

#if RE_STD_HAS_IS_NOTHROW_CONSTRUCTIBLE

    // is_nothrow_constructible
    //   trait: whether building a Type from Args... is known not to throw; the
    // compiler's builtin answers.
    template<typename Type,
             typename... Args>
    struct is_nothrow_constructible
        : integral_constant<bool,
              __is_nothrow_constructible(Type, Args...)>
    {};

#else

    namespace internal
    {

        /**
         * @brief Names a value of type T, as declval does, for
         *        is_nothrow_constructible's noexcept test.
         *
         * @note    Declared, never defined: it appears only in unevaluated
         *          operands.
         *
         * @return an rvalue reference to T, by type only.
         */
        template<typename T>
        typename add_rvalue_reference<T>::type
        is_nothrow_ctor_declval() RE_STD_NOEXCEPT;

        // is_nothrow_ctor_probe
        //   trait: gated on is_constructible. When constructible, tests
        // whether the construction expression is noexcept.
        template<typename Type,
                 bool IsCtor,
                 typename... Args>
        struct is_nothrow_ctor_probe
        {
            RE_STD_STATIC_CONSTEXPR bool value = false;
        };

        // is_nothrow_ctor_probe<Type, true, Args...>
        //   trait: for a well-formed construction, whether the noexcept
        // operator finds it not throwing.
        template<typename Type,
                 typename... Args>
        struct is_nothrow_ctor_probe<Type, true, Args...>
        {
            RE_STD_STATIC_CONSTEXPR bool value =
                noexcept(Type(is_nothrow_ctor_declval<Args>()...));
        };

    }  // internal

    // is_nothrow_constructible
    //   trait: whether building a Type from Args... is known not to throw; the
    // probe answers where there is no builtin.
    template<typename Type,
             typename... Args>
    struct is_nothrow_constructible
        : integral_constant<bool,
              internal::is_nothrow_ctor_probe<
                  Type,
                  is_constructible<Type, Args...>::value,
                  Args...
              >::value>
    {};

#endif  // RE_STD_HAS_IS_NOTHROW_CONSTRUCTIBLE


//==============================================================================
// 2.  IS_NOTHROW_CONSTRUCTIBLE_V (C++14+ variable template)
//==============================================================================

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

    template<typename Type,
             typename... Args>
    RE_STD_CONSTEXPR bool is_nothrow_constructible_v =
        is_nothrow_constructible<Type, Args...>::value;

#endif

}  // re_std

#endif  // RE_STD_LANG_HAS_VARIADIC_TEMPLATES


#endif  // RE_STD_TYPE_TRAITS_IS_NOTHROW_CONSTRUCTIBLE_HPP
