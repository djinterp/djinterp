/*******************************************************************************
* re_std [functional]                                                 invoke.hpp
*
* invoke function header:
* function: standard INVOKE pseudo-operation.
*   Generalises function-call syntax across every callable shape:
*   1.  pointer-to-member-function on an object of the owning class
*       (or a derived class)              ->  (obj.*f)(args...)
*   2.  pointer-to-member-function on a reference_wrapper
*                                         ->  (rw.get().*f)(args...)
*   3.  pointer-to-member-function on anything else (a pointer, a smart
*       pointer)                          ->  ((*ptr).*f)(args...)
*   4.  pointer-to-member-data on an object  ->  obj.*f
*   5.  pointer-to-member-data on a reference_wrapper -> rw.get().*f
*   6.  pointer-to-member-data on a pointer  ->  (*ptr).*f
*   7.  any other callable (function ptr, lambda, function object)
*                                         ->  f(args...)
*
*   Each case is a separate overload; SFINAE on the trailing return
* type plus enable_if on the type relations elects the right one.
*
*   Min standard: C++11 (variadic templates + perfect forwarding).
* `RE_STD_CONSTEXPR` lifts to `constexpr` from C++11 onward; the standard
* did not make INVOKE constexpr until C++20 (P1065), so this header
* over-qualifies relative to std on C++11 / C++14 / C++17. That is
* deliberate - re_std's "constexpr maximization" goal.
*
* HOW TO USE
* ----------
*   Include this header for re_std::invoke, part of re_std's <functional>; it
* needs C++11 or later.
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
* path:      /include/re_std/cpp/functional/invoke.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.07
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_FUNCTIONAL_INVOKE_HPP
#define RE_STD_FUNCTIONAL_INVOKE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if (RE_STD_LANG_HAS_VARIADIC_TEMPLATES &&  \
     RE_STD_LANG_HAS_RVALUE_REFERENCES)

#include "../type_traits/type_traits.hpp"  // enable_if, is_function,
                                           // is_base_of, decay
#include "../utility/forward.hpp"          // forward
// reference_wrapper.hpp includes this header at its tail. Including it
// here closes the cycle, but it is safe because of the include guards:
// whichever header the user opens first defines its types before the
// other one's body is parsed. We need the full definition of
// `is_reference_wrapper` (a forward declaration is not enough for the
// `::value` access in bullets 2 and 5).
#include "./is_reference_wrapper.hpp"  // is_reference_wrapper

namespace re_std
{

namespace internal
{

    /**
     * @brief INVOKE's bullet 1: a pointer to member function on an object of
     *        its class or a derived one, (a1.*f)(args...).
     *
     * @param[in] _f     the pointer to member function.
     * @param[in] _a1    the object, forwarded.
     * @param[in] _args  the arguments, forwarded.
     * @return what the member function returns.
     */
    template<typename F,
             typename Class,
             typename A1,
             typename... Args>
    RE_STD_CONSTEXPR
    auto
    INVOKE(
        F Class::* _f,
        A1&&       _a1,
        Args&&...  _args
    ) -> typename enable_if<
            ( is_function<F>::value &&
              is_base_of<Class, typename decay<A1>::type>::value ),
            decltype((re_std::forward<A1>(_a1).*_f)
                         (re_std::forward<Args>(_args)...))
         >::type
    {
        return (re_std::forward<A1>(_a1).*_f)
                   (re_std::forward<Args>(_args)...);
    }

    /**
     * @brief INVOKE's bullet 2: a pointer to member function through a
     *        reference_wrapper, (a1.get().*f)(args...).
     *
     * @param[in] _f     the pointer to member function.
     * @param[in] _a1    the object, forwarded.
     * @param[in] _args  the arguments, forwarded.
     * @return what the member function returns.
     */
    template<typename F,
             typename Class,
             typename A1,
             typename... Args>
    RE_STD_CONSTEXPR
    auto
    INVOKE(
        F Class::* _f,
        A1&&       _a1,
        Args&&...  _args
    ) -> typename enable_if<
            ( is_function<F>::value &&
              is_reference_wrapper<typename decay<A1>::type>::value ),
            decltype((_a1.get().*_f)
                         (re_std::forward<Args>(_args)...))
         >::type
    {
        return (_a1.get().*_f)
                   (re_std::forward<Args>(_args)...);
    }

    /**
     * @brief INVOKE's bullet 3: a pointer to member function through a pointer,
     *        ((*a1).*f)(args...).
     *
     * @param[in] _f     the pointer to member function.
     * @param[in] _a1    the object, forwarded.
     * @param[in] _args  the arguments, forwarded.
     * @return what the member function returns.
     */
    template<typename F,
             typename Class,
             typename A1,
             typename... Args>
    RE_STD_CONSTEXPR
    auto
    INVOKE(
        F Class::* _f,
        A1&&       _a1,
        Args&&...  _args
    ) -> typename enable_if<
            ( is_function<F>::value                                &&
              !is_base_of<Class, typename decay<A1>::type>::value  &&
              !is_reference_wrapper<typename decay<A1>::type>::value ),
            decltype(((*re_std::forward<A1>(_a1)).*_f)
                         (re_std::forward<Args>(_args)...))
         >::type
    {
        return ((*re_std::forward<A1>(_a1)).*_f)
                   (re_std::forward<Args>(_args)...);
    }

    /**
     * @brief INVOKE's bullet 4: a pointer to data member on an object of its
     *        class or a derived one, a1.*f.
     *
     * @param[in] _f   the pointer to data member.
     * @param[in] _a1  the object, forwarded.
     * @return the member.
     */
    template<typename F,
             typename Class,
             typename A1>
    RE_STD_CONSTEXPR
    auto
    INVOKE(
        F Class::* _f,
        A1&&       _a1
    ) -> typename enable_if<
            ( !is_function<F>::value &&
              is_base_of<Class, typename decay<A1>::type>::value ),
            decltype(re_std::forward<A1>(_a1).*_f)
         >::type
    {
        return re_std::forward<A1>(_a1).*_f;
    }

    /**
     * @brief INVOKE's bullet 5: a pointer to data member through a
     *        reference_wrapper, a1.get().*f.
     *
     * @param[in] _f   the pointer to data member.
     * @param[in] _a1  the object, forwarded.
     * @return the member.
     */
    template<typename F,
             typename Class,
             typename A1>
    RE_STD_CONSTEXPR
    auto
    INVOKE(
        F Class::* _f,
        A1&&       _a1
    ) -> typename enable_if<
            ( !is_function<F>::value &&
              is_reference_wrapper<typename decay<A1>::type>::value ),
            decltype(_a1.get().*_f)
         >::type
    {
        return _a1.get().*_f;
    }

    /**
     * @brief INVOKE's bullet 6: a pointer to data member through a pointer,
     *        (*a1).*f.
     *
     * @param[in] _f   the pointer to data member.
     * @param[in] _a1  the object, forwarded.
     * @return the member.
     */
    template<typename F,
             typename Class,
             typename A1>
    RE_STD_CONSTEXPR
    auto
    INVOKE(
        F Class::* _f,
        A1&&       _a1
    ) -> typename enable_if<
            ( !is_function<F>::value                               &&
              !is_base_of<Class, typename decay<A1>::type>::value  &&
              !is_reference_wrapper<typename decay<A1>::type>::value ),
            decltype((*re_std::forward<A1>(_a1)).*_f)
         >::type
    {
        return (*re_std::forward<A1>(_a1)).*_f;
    }

    /**
     * @brief INVOKE's bullet 7: any other callable, f(args...).
     *
     * @note    For a pointer to member, f(args...) is ill-formed, so the
     *          trailing return type drops this overload and one of bullets 1 to
     *          6 wins.
     *
     * @param[in] _f     the callable, forwarded.
     * @param[in] _args  the arguments, forwarded.
     * @return what it returns.
     */
    template<typename F,
             typename... Args>
    RE_STD_CONSTEXPR
    auto
    INVOKE(
        F&&       _f,
        Args&&... _args
    ) -> decltype(re_std::forward<F>(_f)
                      (re_std::forward<Args>(_args)...))
    {
        return re_std::forward<F>(_f)
                   (re_std::forward<Args>(_args)...);
    }

}  // internal

/**
 * @brief Calls _f with _args by the INVOKE rules: a function, a function
 *        object, or a pointer to member with its object first.
 *
 * @note    noexcept when the call is, with the conversions of its arguments.
 *
 * @param[in] _f     the callable, forwarded.
 * @param[in] _args  the arguments, forwarded.
 * @return what the call returns.
 */
template<typename F,
         typename... Args>
RE_STD_CONSTEXPR
auto
invoke(
    F&&       _f,
    Args&&... _args
) noexcept(is_nothrow_invocable<F, Args...>::value)
    -> decltype(internal::INVOKE(re_std::forward<F>(_f),
                                 re_std::forward<Args>(_args)...))
{
    return internal::INVOKE(re_std::forward<F>(_f),
                            re_std::forward<Args>(_args)...);
}

}  // re_std
#endif // variadic templates + rvalue references


#endif  // RE_STD_FUNCTIONAL_INVOKE_HPP
