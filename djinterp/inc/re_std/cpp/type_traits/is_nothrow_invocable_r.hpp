/*******************************************************************************
* djinterp [re_std]                                   is_nothrow_invocable_r.hpp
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
*     3. When R is non-void, the implicit conversion of what the call gives
*        to R must be noexcept (result_converts.hpp, which is_invocable_r
*        asks too).
*
*   When R is cv void there is no conversion that could throw: the result is
* dropped.
*
*   PORTABILITY:
*   Available on C++11 and later. Standardized in C++17 (initially LFTS,
* merged in C++17); re_std backports to C++11+.
*
*   DEPENDENCIES:
*   is_invocable_r, invoke_result (for the dispatcher), result_converts,
* re_std::declval, integral_constant.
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
* path:      /inc/re_std/cpp/type_traits/is_nothrow_invocable_r.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.29
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_TYPE_TRAITS_IS_NOTHROW_INVOCABLE_R_HPP
#define RE_STD_TYPE_TRAITS_IS_NOTHROW_INVOCABLE_R_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../utility/declval.hpp"   // declval
#include "./false_type.hpp"         // false_type
#include "./integral_constant.hpp"  // integral_constant
#include "./invoke_result.hpp"      // internal::invoker, invoke_result
#include "./is_invocable_r.hpp"     // is_invocable_r
#include "./result_converts.hpp"    // internal::result_converts


namespace re_std
{

    namespace internal
    {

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
        //          and asks result_converts for the conversion's, which
        //          a void R does not have.
        template<typename R,
                 typename F,
                 typename... Args>
        struct is_nothrow_invocable_r_helper<true, R, F, Args...>
            : integral_constant<
                  bool,
                  (    noexcept(
                           invoker::do_invoke(re_std::declval<F>(),
                                              re_std::declval<Args>()... ) )
                    && result_converts<
                           typename invoke_result<F, Args...>::type,
                           R >::nothrow ) >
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
