/*******************************************************************************
* re_std [type_traits]                                         is_assignable.hpp
*
* is_assignable trait header:
*   Yields true_type if the expression `declval<To>() = declval<From>()`
* is well-formed when treated as an unevaluated operand, false_type
* otherwise. Implemented via the `__is_assignable` builtin where
* available; otherwise via a SFINAE probe.
*
*     is_assignable<int&, int>::value             -> true
*     is_assignable<int, int>::value              -> false (int rvalue)
*     is_assignable<const int&, int>::value       -> false
*
*     struct A { A& operator=(int); };
*     is_assignable<A&, int>::value               -> true
*
*   PORTABILITY:
*   Requires C++11+ (decltype, declval). Trait is omitted on C++98/03.
*
*   DETECTION MACRO:
*   RE_STD_HAS_IS_ASSIGNABLE.
*
* HOW TO USE
* ----------
*   Include this header for re_std::is_assignable and re_std::is_assignable_v,
* part of re_std's <type_traits>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/type_traits/is_assignable.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IS_ASSIGNABLE
    -------------
2.  IS_ASSIGNABLE_V
    ---------------
*/

#ifndef RE_STD_TYPE_TRAITS_IS_ASSIGNABLE_HPP
#define RE_STD_TYPE_TRAITS_IS_ASSIGNABLE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./integral_constant.hpp"     // integral_constant
#include "./true_type.hpp"             // true_type
#include "./false_type.hpp"            // false_type
#include "./add_rvalue_reference.hpp"  // add_rvalue_reference

#ifndef RE_STD_HAS_IS_ASSIGNABLE
    #if defined(__has_builtin)
        #if __has_builtin(__is_assignable)
            #define RE_STD_HAS_IS_ASSIGNABLE   1
        #else
            #define RE_STD_HAS_IS_ASSIGNABLE   0
        #endif
    #elif ( defined(RE_STD_COMPILER_GCC)    ||                                 \
            defined(RE_STD_COMPILER_CLANG)  ||                                 \
            defined(RE_STD_COMPILER_MSVC)   ||                                 \
            defined(RE_STD_COMPILER_INTEL) )
        #define RE_STD_HAS_IS_ASSIGNABLE       1
    #else
        #define RE_STD_HAS_IS_ASSIGNABLE       0
    #endif
#endif

namespace re_std
{


//==============================================================================
// 1.  IS_ASSIGNABLE
//==============================================================================

#if RE_STD_HAS_IS_ASSIGNABLE

    // is_assignable
    //   trait: whether an expression of type From can be assigned to one of
    // type To; the compiler's builtin answers.
    template<typename To,
             typename From>
    struct is_assignable
        : integral_constant<bool, __is_assignable(To, From)>
    {};

#else

    namespace internal
    {

        /**
         * @brief Names a value of type T, as declval does, for is_assignable's
         *        test (C++98/03 form).
         *
         * @note    Declared, never defined: it appears only in unevaluated
         *          operands.
         *
         * @return an rvalue reference to T, by type only.
         */
        template<typename T>
        typename add_rvalue_reference<T>::type
        is_assign_declval() RE_STD_NOEXCEPT;

        // is_assign_probe
        //   trait: SFINAE on `declval<To>() = declval<From>()`.
        template<typename To,
                 typename From>
        struct is_assign_probe
        {
        private:
            /**
             * @brief Chosen when declval<T>() = declval<F>() is well-formed.
             *
             * @note    Declared, never defined: it appears only in unevaluated
             *          operands.
             *
             * @return true_type, by type only.
             */
            template<typename T,
                     typename F,
                     typename = decltype(
                         is_assign_declval<T>() = is_assign_declval<F>())>
            static
            true_type test(
                int
            );

            /**
             * @brief Chosen otherwise: the ellipsis loses to any match.
             *
             * @note    Declared, never defined: it appears only in unevaluated
             *          operands.
             *
             * @return false_type, by type only.
             */
            template<typename,
                     typename>
            static
            false_type test(
                ...
            );

        public:
            // type
            //   type: true_type when the assignment is well-formed, else
            // false_type.
            typedef decltype(test<To, From>(0)) type;
            RE_STD_STATIC_CONSTEXPR bool value = type::value;
        };

    }  // internal

    // is_assignable
    //   trait: whether an expression of type From can be assigned to one of
    // type To; the probe answers where there is no builtin.
    template<typename To,
             typename From>
    struct is_assignable
        : integral_constant<bool,
              internal::is_assign_probe<To, From>::value>
    {};

#endif  // RE_STD_HAS_IS_ASSIGNABLE


//==============================================================================
// 2.  IS_ASSIGNABLE_V
//==============================================================================

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

    template<typename To,
             typename From>
    RE_STD_CONSTEXPR bool is_assignable_v = is_assignable<To, From>::value;

#endif

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_TYPE_TRAITS_IS_ASSIGNABLE_HPP
