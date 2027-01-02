/*******************************************************************************
* re_std [type_traits]                                is_nothrow_invocable_r.hpp
*
* is_nothrow_invocable_r trait:
*   true_type if is_invocable_r<R, F, Args...> is true_type AND the entire
* INVOKE<R> expression - the call AND, when R is non-void, the implicit
* conversion of the result to R - is noexcept; false_type otherwise.
*
*   IMPLEMENTATION:
*   Three-piece check:
*     1. is_invocable_r<R, F, Args...> must be true (gates the helper).
*     2. The underlying INVOKE call must be noexcept (probed directly
*        through the dispatcher).
*     3. When R is non-void, the implicit conversion from the invoke
*        result type to R must be noexcept (via is_nothrow_convertible).
*
*   When R is cv void, the conversion check is short-circuited to true:
* the discarded-value conversion never throws. is_nothrow_convertible is
* the right primitive for the non-void case because INVOKE<R> uses
* implicit conversion (per [func.require]/2), not static_cast.
*
*   PORTABILITY:
*   Available on C++11 and later. Standardized in C++17 (initially LFTS,
* merged in C++17); re_std backports to C++11+.
*
*   DEPENDENCIES:
*   is_invocable_r, invoke_result (for the dispatcher), is_void,
* is_nothrow_convertible (Group B), re_std::declval, integral_constant.
*
* HOW TO USE
* ----------
*   Include this header for re_std::is_nothrow_invocable_r, part of re_std's
* <type_traits>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/type_traits/is_nothrow_invocable_r.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.29
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_TYPE_TRAITS_IS_NOTHROW_INVOCABLE_R_HPP
#define RE_STD_TYPE_TRAITS_IS_NOTHROW_INVOCABLE_R_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./true_type.hpp"  // true_type
#include "./false_type.hpp"  // false_type
#include "./integral_constant.hpp"  // integral_constant
#include "./is_void.hpp"  // is_void
#include "./is_invocable_r.hpp"  // is_invocable_r
#include "./is_nothrow_convertible.hpp"  // is_nothrow_convertible
#include "./invoke_result.hpp"  // for internal::invoker and invoke_result
#include "../utility/declval.hpp"  // declval


namespace re_std
{

    namespace internal
    {

        // is_nothrow_invocable_r_conv
        //   trait: bypass shim for the convertibility check. When R is
        //          cv void, yields true_type without ever instantiating
        //          is_nothrow_convertible - avoiding the corner case
        //          where is_nothrow_convertible<X, void> would substitute
        //          void into a function-parameter position (a per-
        //          [temp.deduct]/8 substitution failure that is only
        //          reliably SFINAE-eligible in unevaluated contexts on
        //          CWG 1330-conforming compilers).
        template<bool IsRVoid,
                 typename R,
                 typename F,
                 typename... Args>
        struct is_nothrow_invocable_r_conv;

        // is_nothrow_invocable_r_conv<true, ...>
        //   trait: R is void; conversion is the discarded-value
        //          conversion, which never throws.
        template<typename R,
                 typename F,
                 typename... Args>
        struct is_nothrow_invocable_r_conv<true, R, F, Args...>
            : true_type
        {};

        // is_nothrow_invocable_r_conv<false, ...>
        //   trait: R is non-void; check noexcept of implicit conversion.
        template<typename R,
                 typename F,
                 typename... Args>
        struct is_nothrow_invocable_r_conv<false, R, F, Args...>
            : is_nothrow_convertible<
                  typename invoke_result<F, Args...>::type,
                  R >
        {};

        // is_nothrow_invocable_r_helper
        //   trait: primary; gated by the boolean parameter InvocableR.
        //          When false, short-circuits to false_type without
        //          instantiating any noexcept probes.
        template<bool InvocableR,
                 typename R,
                 typename F,
                 typename... Args>
        struct is_nothrow_invocable_r_helper
            : false_type
        {};

        // is_nothrow_invocable_r_helper<true, R, F, Args...>
        //   trait: specialization; selected when invocable and
        //          convertible. Probes the call's noexceptness directly
        //          and delegates the conversion's noexceptness to
        //          is_nothrow_invocable_r_conv (which short-circuits
        //          for R = void).
        template<typename R,
                 typename F,
                 typename... Args>
        struct is_nothrow_invocable_r_helper<true, R, F, Args...>
            : integral_constant<
                  bool,
                  (    noexcept(
                           invoker::do_invoke(re_std::declval<F>(),
                                              re_std::declval<Args>()... ) )
                    && is_nothrow_invocable_r_conv<
                           is_void<R>::value,
                           R, F, Args... >::value ) >
        {};

    }  // internal

    // is_nothrow_invocable_r
    //   trait: true_type if INVOKE<R>(F, Args...) is well-formed AND
    //          noexcept (both call and conversion); false_type otherwise.
    template<typename R,
             typename F,
             typename... Args>
    struct is_nothrow_invocable_r
        : internal::is_nothrow_invocable_r_helper<
              is_invocable_r<R, F, Args...>::value,
              R, F, Args... >
    {};

    // is_nothrow_invocable_r_v (C++14+)
    #if RE_STD_LANG_HAS_VARIABLE_TEMPLATES
        template<typename R,
                 typename F,
                 typename... Args>
        RE_STD_CONSTEXPR bool is_nothrow_invocable_r_v
            = is_nothrow_invocable_r<R, F, Args...>::value;
    #endif

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_TYPE_TRAITS_IS_NOTHROW_INVOCABLE_R_HPP
