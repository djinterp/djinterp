/*******************************************************************************
* djinterp [re_std]                                           is_invocable_r.hpp
*
* is_invocable_r trait:
*   true_type if INVOKE<R>(F, Args...) is well-formed in unevaluated
* context, false_type otherwise. INVOKE<R> is INVOKE implicitly converted
* to R; when R is cv void, the conversion is the discarded-value
* conversion (which is always valid for any type).
*
*   IMPLEMENTATION:
*   Two-step gate: first check is_invocable (does the call form?), and
* only when invocable does the helper specialization check the result
* convertibility. This avoids instantiating invoke_result<F, Args...>
* (which is ill-formed for non-invocable F) when the call would not
* succeed in the first place.
*
*   When R is cv void, the convertibility check is short-circuited to
* true (any expression can be converted to void via discarded-value
* conversion). For any other R, what the call gives has to become an R as in
* a return statement (result_converts.hpp): from C++17 on, a type that nobody
* can move too, and from C++23 on no reference to a temporary.
*
*   PORTABILITY:
*   Available on C++11 and later. Standardized in C++17; re_std backports
* to C++11+.
*
*   DEPENDENCIES:
*   is_invocable, invoke_result, result_converts, integral_constant.
*
* HOW TO USE
* ----------
*   Include this header for re_std::is_invocable_r, part of re_std's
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
* path:      /inc/re_std/cpp/type_traits/is_invocable_r.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.29
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_TYPE_TRAITS_IS_INVOCABLE_R_HPP
#define RE_STD_TYPE_TRAITS_IS_INVOCABLE_R_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./false_type.hpp"         // false_type
#include "./integral_constant.hpp"  // integral_constant
#include "./is_invocable.hpp"       // is_invocable
#include "./invoke_result.hpp"      // invoke_result
#include "./result_converts.hpp"    // internal::result_converts


namespace re_std
{

    namespace internal
    {

        // is_invocable_r_helper
        //   trait: primary; gated by the boolean parameter Invocable.
        //          When false, short-circuits to false_type without
        //          instantiating invoke_result (which would be
        //          ill-formed for non-invocable F).
        template<bool Invocable,
                 typename R,
                 typename F,
                 typename... Args>
        struct is_invocable_r_helper
            : false_type
        {};

        // is_invocable_r_helper<true, R, F, Args...>
        //   trait: specialization; selected when the call is invocable.
        //          R = void takes any result; otherwise what the call
        //          gives has to convert to R, as in a return statement.
        template<typename R,
                 typename F,
                 typename... Args>
        struct is_invocable_r_helper<true, R, F, Args...>
            : integral_constant<
                  bool,
                  result_converts<
                      typename invoke_result<F, Args...>::type,
                      R >::value >
        {};

    }  // internal

    // is_invocable_r
    //   trait: true_type if INVOKE<R>(F, Args...) is well-formed,
    //          false_type otherwise.
    template<typename R,
             typename F,
             typename... Args>
    struct is_invocable_r
        : internal::is_invocable_r_helper<
              is_invocable<F, Args...>::value,
              R, F, Args... >
    {};

    // is_invocable_r_v (C++14+)
    #if RE_STD_LANG_HAS_VARIABLE_TEMPLATES
        template<typename R,
                 typename F,
                 typename... Args>
        RE_STD_CONSTEXPR bool is_invocable_r_v
            = is_invocable_r<R, F, Args...>::value;
    #endif

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_TYPE_TRAITS_IS_INVOCABLE_R_HPP
