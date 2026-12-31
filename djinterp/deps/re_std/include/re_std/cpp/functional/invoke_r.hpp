/*******************************************************************************
* re_std [functional]                                               invoke_r.hpp
*
* invoke_r function header:
* function: invoke with an explicit return type.
*   `invoke_r<R>(f, args...)` is `invoke(f, args...)` with the result
* implicitly converted to `R` (or discarded if `R` is `void`). Standard
* surface is C++23; re_std back-ports it on top of `re_std::invoke`.
*
*   The void overload is not `constexpr` on C++11 because C++11 forbids
* constexpr void functions; from C++14 it is `RE_STD_CONSTEXPR`-qualified.
*
* HOW TO USE
* ----------
*   Include this header for re_std::invoke_r, part of re_std's <functional>.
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
* path:      /include/re_std/cpp/functional/invoke_r.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.07
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_FUNCTIONAL_INVOKE_R_HPP
#define RE_STD_FUNCTIONAL_INVOKE_R_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if (RE_STD_LANG_HAS_VARIADIC_TEMPLATES &&  \
     RE_STD_LANG_HAS_RVALUE_REFERENCES)

#include "../type_traits/type_traits.hpp"  // enable_if, is_same
#include "../utility/forward.hpp"          // forward
#include "./invoke.hpp"                    // invoke


namespace re_std
{

/**
 * @brief Calls _f with _args by the INVOKE rules, the result converted to R
 *        (C++23).
 *
 * @param[in] _f     the callable, forwarded.
 * @param[in] _args  the arguments, forwarded.
 * @return the result, as R.
 */
template<typename R,
         typename F,
         typename... Args>
RE_STD_CONSTEXPR
typename enable_if<(!is_same<R, void>::value), R>::type
invoke_r(
    F&&       _f,
    Args&&... _args
) noexcept(is_nothrow_invocable_r<R, F, Args...>::value)
{
    return re_std::invoke(re_std::forward<F>(_f),
                         re_std::forward<Args>(_args)...);
}

/**
 * @brief Calls _f with _args by the INVOKE rules and discards the result:
 *        invoke_r<void>.
 *
 * @param[in] _f     the callable, forwarded.
 * @param[in] _args  the arguments, forwarded.
 */
template<typename R,
         typename F,
         typename... Args>
#if RE_STD_LANG_IS_CPP14_OR_HIGHER
RE_STD_CONSTEXPR
#endif
typename enable_if<is_same<R, void>::value, void>::type
invoke_r(
    F&&       _f,
    Args&&... _args
) noexcept(is_nothrow_invocable<F, Args...>::value)
{
    static_cast<void>(re_std::invoke(re_std::forward<F>(_f),
                                    re_std::forward<Args>(_args)...));

    return;
}

}  // re_std
#endif // variadic templates + rvalue references


#endif  // RE_STD_FUNCTIONAL_INVOKE_R_HPP
