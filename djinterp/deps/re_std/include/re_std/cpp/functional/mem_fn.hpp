/*******************************************************************************
* re_std [functional]                                                 mem_fn.hpp
*
* mem_fn class header:
* function: wraps a pointer-to-member into a uniform callable object.
*   The returned callable accepts the object (or pointer/reference_-
* wrapper to one) plus any further call args and forwards to
* `re_std::invoke`. Works for both pointer-to-member-function and
* pointer-to-member-data; the dispatching is handed off to invoke.
*
*   Min standard: C++11. Constexpr from C++20 in std (P1065); re_std
* makes both the factory and the wrapper's call operator constexpr from
* C++11 onward (single-return bodies).
*
* HOW TO USE
* ----------
*   Include this header for re_std::mem_fn, part of re_std's <functional>; it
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
* path:      /include/re_std/cpp/functional/mem_fn.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.07
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_FUNCTIONAL_MEM_FN_HPP
#define RE_STD_FUNCTIONAL_MEM_FN_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if (RE_STD_LANG_HAS_VARIADIC_TEMPLATES &&  \
     RE_STD_LANG_HAS_RVALUE_REFERENCES)

#include "../utility/forward.hpp"  // forward
#include "./invoke.hpp"            // invoke


namespace re_std
{

namespace internal
{

    // mem_fn_wrapper
    //   class: callable returned by mem_fn. Holds the member pointer
    // and delegates its operator() to re_std::invoke.
    template<typename MemberPtr>
    class mem_fn_wrapper
    {
    private:
        // declared BEFORE operator(): a trailing return type is not a
        // complete-class context, so a member declared after it is not
        // yet visible there.
        MemberPtr m_pm;

    public:
        /**
         * @brief Makes the wrapper around a pointer to member.
         *
         * @param[in] _pm  the pointer to member.
         */
        RE_STD_CONSTEXPR
        mem_fn_wrapper(
            MemberPtr _pm
        ) noexcept
            : m_pm(_pm)
        {}

        /**
         * @brief Calls the member through invoke, the object first in _args.
         *
         * @param[in] _args  the call's arguments, forwarded.
         * @return what invoke returns.
         */
        template<typename... Args>
        RE_STD_CONSTEXPR
        auto operator()(
            Args&&... _args
        ) const -> decltype(re_std::invoke(m_pm,
                                          re_std::forward<Args>(_args)...))
        {
            return re_std::invoke(m_pm,
                                  re_std::forward<Args>(_args)...);
        }

    };

}  // internal

/**
 * @brief Wraps a pointer to member as a callable: mem_fn(&T::f)(obj, args...).
 *
 * @param[in] _pm  the pointer to member.
 * @return the wrapper.
 */
template<typename M,
         typename T>
RE_STD_CONSTEXPR
internal::mem_fn_wrapper<M T::*>
mem_fn(
    M T::* _pm
) noexcept
{
    return internal::mem_fn_wrapper<M T::*>(_pm);
}

}  // re_std
#endif // variadic templates + rvalue references


#endif  // RE_STD_FUNCTIONAL_MEM_FN_HPP
