/*******************************************************************************
* re_std [type_traits]                                            is_base_of.hpp
*
* is_base_of trait header:
*   is_base_of<Base, Derived>::value is true iff Base is a base class of
* Derived (or the two are the same class type), ignoring cv-qualification.
* Both must be complete class types for a meaningful answer; a non-class
* operand yields false.
*
*   IMPLEMENTATION:
*   Compiler intrinsic (__is_base_of) where available - it is the only way to
* see private and ambiguous bases, which the standard requires to count.  The
* portable fallback is the classic conversion probe: a host type convertible to
* both `Base*` and `Derived*` is passed to an overload pair, and only a
* derived-to-base relation makes the `Derived*` overload viable.  That
* fallback sees PUBLIC unambiguous bases only, which is the best a
* library-level implementation can do.
*
*   PORTABILITY:
*   C++11 baseline.  The _v spelling is C++14+, as elsewhere.
*
* HOW TO USE
* ----------
*   Include this header for re_std::is_base_of and re_std::is_base_of_v, part of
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
* path:      /include/re_std/cpp/type_traits/is_base_of.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.27
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
0.  RE_STD_HAS_IS_BASE_OF  (intrinsic detection)
    --------------------------------------------
1.  IS_BASE_OF
    ----------
2.  IS_BASE_OF_V (C++14+ variable)
    ------------------------------
*/

#ifndef RE_STD_TYPE_TRAITS_IS_BASE_OF_HPP
#define RE_STD_TYPE_TRAITS_IS_BASE_OF_HPP 1

// re_std
#include "../../config.hpp"         // RE_STD_* configuration
#include "./integral_constant.hpp"  // integral_constant
#include "./true_type.hpp"          // true_type
#include "./false_type.hpp"         // false_type
#include "./is_class.hpp"           // is_class
#include "./is_same.hpp"            // is_same
#include "./remove_cv.hpp"          // remove_cv


//==============================================================================
// 0.  RE_STD_HAS_IS_BASE_OF  (intrinsic detection)
//==============================================================================

#ifndef RE_STD_HAS_IS_BASE_OF
    #if defined(__has_builtin)
        #if __has_builtin(__is_base_of)
            #define RE_STD_HAS_IS_BASE_OF  1
        #else
            #define RE_STD_HAS_IS_BASE_OF  0
        #endif
    #elif ( defined(RE_STD_COMPILER_GCC)    ||                                 \
            defined(RE_STD_COMPILER_CLANG)  ||                                 \
            defined(RE_STD_COMPILER_MSVC)   ||                                 \
            defined(RE_STD_COMPILER_INTEL) )
        #define RE_STD_HAS_IS_BASE_OF      1
    #else
        #define RE_STD_HAS_IS_BASE_OF      0
    #endif
#endif  // RE_STD_HAS_IS_BASE_OF

namespace re_std
{


//==============================================================================
// 1.  IS_BASE_OF
//==============================================================================

#if RE_STD_HAS_IS_BASE_OF

// is_base_of
//   trait: true if Base is a base of Derived, or they are the same class.
template<typename Base,
         typename Derived>
struct is_base_of
    : integral_constant<bool, __is_base_of(Base, Derived)>
{};

#else

namespace internal
{

    // is_base_of_probe_
    //   trait: conversion probe.  `host_` converts to `const Base*` always
    // and to `const Derived*` only through its non-const operator; the
    // `Derived*` overload of probe_ is therefore viable exactly when a
    // derived-to-base conversion exists.
    template<typename Base,
             typename Derived>
    struct is_base_of_probe_
    {
        // yes_type_
        //   type: a one-char array, the size the probe reads as yes.
        typedef char yes_type_[1];

        // no_type_
        //   type: a two-char array, the size the probe reads as no.
        typedef char no_type_[2];

        // host_
        //   struct: converts to Base* and to Derived*, so that overload
        // resolution tells whether Derived derives from Base.
        struct host_
        {
            /**
             * @brief Converts the host to const Base*: the overload
             *        is_base_of's probe takes when Derived does not derive from
             *        Base.
             *
             * @note    Declared, never defined: it appears only in unevaluated
             *          operands.
             *
             * @return a pointer, by type only.
             */
            operator const Base*() const;

            /**
             * @brief Converts the host to const Derived*: non-const, so it wins
             *        for a non-const host when Derived derives from Base.
             *
             * @note    Declared, never defined: it appears only in unevaluated
             *          operands.
             *
             * @return a pointer, by type only.
             */
            operator const Derived*();
        };

        /**
         * @brief Chosen when the host converts to const Derived* better:
         *        Derived derives from Base, or is Base.
         *
         * @note    Declared, never defined: it appears only in unevaluated
         *          operands.
         *
         * @return yes_type_, by type only.
         */
        template<typename T>
        static
        yes_type_& probe_(
            const Derived*,
            T
        );

        /**
         * @brief Chosen when only the conversion to const Base* works.
         *
         * @note    Declared, never defined: it appears only in unevaluated
         *          operands.
         *
         * @return no_type_, by type only.
         */
        static
        no_type_& probe_(
            const Base*,
            int
        );

        static const bool value =
            ( sizeof(probe_(host_(), 0)) == sizeof(yes_type_) );
    };

}  // internal

// is_base_of
//   trait: portable fallback. The probe's two conversions give the
// builtin's answer for a public, protected, private or ambiguous base alike.
// A non-class operand is never a base; an identical class type counts as
// its own base.
template<typename Base,
         typename Derived>
struct is_base_of
    : integral_constant<bool,
        ( is_class<typename remove_cv<Base>::type>::value     &&
          is_class<typename remove_cv<Derived>::type>::value  &&
          ( is_same<typename remove_cv<Base>::type,
                    typename remove_cv<Derived>::type>::value ||
            internal::is_base_of_probe_<
                typename remove_cv<Base>::type,
                typename remove_cv<Derived>::type>::value ) )>
{};

#endif  // RE_STD_HAS_IS_BASE_OF


//==============================================================================
// 2.  IS_BASE_OF_V (C++14+ variable)
//==============================================================================

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

template<typename Base,
         typename Derived>
RE_STD_CONSTEXPR bool is_base_of_v = is_base_of<Base, Derived>::value;

#endif

}  // re_std


#endif  // RE_STD_TYPE_TRAITS_IS_BASE_OF_HPP
