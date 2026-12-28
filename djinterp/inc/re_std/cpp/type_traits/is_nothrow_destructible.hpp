/*******************************************************************************
* djinterp [re_std]                                  is_nothrow_destructible.hpp
*
* is_nothrow_destructible trait header:
*   Yields true_type if Type is destructible AND the destructor is
* `noexcept`, false_type otherwise. Intrinsic-backed via
* `__is_nothrow_destructible`; falls back to `is_destructible` plus a
* `noexcept` probe on the destructor expression.
*
*   DETECTION MACRO:
*   RE_STD_HAS_IS_NOTHROW_DESTRUCTIBLE.
*
* HOW TO USE
* ----------
*   Include this header for re_std::is_nothrow_destructible and
* re_std::is_nothrow_destructible_v, part of re_std's <type_traits>; it needs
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
* path:      /inc/re_std/cpp/type_traits/is_nothrow_destructible.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IS_NOTHROW_DESTRUCTIBLE
    -----------------------
2.  IS_NOTHROW_DESTRUCTIBLE_V
    -------------------------
*/

#ifndef RE_STD_TYPE_TRAITS_IS_NOTHROW_DESTRUCTIBLE_HPP
#define RE_STD_TYPE_TRAITS_IS_NOTHROW_DESTRUCTIBLE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./integral_constant.hpp"   // integral_constant
#include "./is_destructible.hpp"     // is_destructible
#include "./remove_all_extents.hpp"  // remove_all_extents

#ifndef RE_STD_HAS_IS_NOTHROW_DESTRUCTIBLE
    #if defined(__has_builtin)
        #if __has_builtin(__is_nothrow_destructible)
            #define RE_STD_HAS_IS_NOTHROW_DESTRUCTIBLE     1
        #else
            #define RE_STD_HAS_IS_NOTHROW_DESTRUCTIBLE     0
        #endif
    #elif defined(RE_STD_COMPILER_MSVC)
        #define RE_STD_HAS_IS_NOTHROW_DESTRUCTIBLE         1
    #else
        #define RE_STD_HAS_IS_NOTHROW_DESTRUCTIBLE         0
    #endif
#endif

namespace re_std
{


//==============================================================================
// 1.  IS_NOTHROW_DESTRUCTIBLE
//==============================================================================

#if RE_STD_HAS_IS_NOTHROW_DESTRUCTIBLE

    // is_nothrow_destructible
    //   trait: whether destroying a Type is known not to throw; the compiler's
    // builtin answers.
    template<typename Type>
    struct is_nothrow_destructible
        : integral_constant<bool, __is_nothrow_destructible(Type)>
    {};

#else

    namespace internal
    {

        /**
         * @brief Names an lvalue of type T, for is_nothrow_destructible's
         *        noexcept test.
         *
         * @note    Declared, never defined: it appears only in unevaluated
         *          operands.
         *
         * @return an lvalue reference to T, by type only.
         */
        template<typename T>
        T&
        is_nothrow_destruct_lref() RE_STD_NOEXCEPT;

        // is_nothrow_destruct_probe
        //   trait: gated on is_destructible. Then probes whether the
        // destructor expression itself is noexcept.
        template<typename Type,
                 bool IsDestructible>
        struct is_nothrow_destruct_probe
        {
            RE_STD_STATIC_CONSTEXPR bool value = false;
        };

        // is_nothrow_destruct_probe<Type, true>
        //   trait: for a destructible Type, whether its destructor, or that of
        // its innermost element, is known not to throw.
        template<typename Type>
        struct is_nothrow_destruct_probe<Type, true>
        {
        private:
            // element_type
            //   type: Type with its array extents peeled, whose destructor the
            // probe asks about.
            typedef typename remove_all_extents<Type>::type element_type;

        public:
            RE_STD_STATIC_CONSTEXPR bool value = noexcept(
                is_nothrow_destruct_lref<element_type>().~element_type());
        };

        // is_nothrow_destruct_probe<Type&, true>
        //   trait: true: a reference goes without a call.
        template<typename Type>
        struct is_nothrow_destruct_probe<Type&, true>
        {
            RE_STD_STATIC_CONSTEXPR bool value = true;
        };

        // is_nothrow_destruct_probe<Type&&, true>
        //   trait: true: a reference goes without a call.
        template<typename Type>
        struct is_nothrow_destruct_probe<Type&&, true>
        {
            RE_STD_STATIC_CONSTEXPR bool value = true;
        };

    }  // internal

    // is_nothrow_destructible
    //   trait: whether destroying a Type is known not to throw; the probe
    // answers where there is no builtin.
    template<typename Type>
    struct is_nothrow_destructible
        : integral_constant<bool,
              internal::is_nothrow_destruct_probe<
                  Type,
                  is_destructible<Type>::value
              >::value>
    {};

#endif  // RE_STD_HAS_IS_NOTHROW_DESTRUCTIBLE


//==============================================================================
// 2.  IS_NOTHROW_DESTRUCTIBLE_V
//==============================================================================

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

    template<typename Type>
    RE_STD_CONSTEXPR bool is_nothrow_destructible_v =
        is_nothrow_destructible<Type>::value;

#endif

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_TYPE_TRAITS_IS_NOTHROW_DESTRUCTIBLE_HPP
