/*******************************************************************************
* re_std [functional]                                             bind_front.hpp
*
* bind_front class header:
*   bind_front(f, args...) - partial application with the bound arguments placed
* before the call arguments.
*
*   THE SIMPLER, BETTER-BEHAVED HALF OF bind.
*   No placeholders, no reordering, and - crucially - NO nested-bind
* inspection: a bind expression passed to bind_front is stored and forwarded as an
* ordinary functor rather than being invoked with the call arguments.  That is
* deliberate in std, and it is why bind_front composes predictably where bind can
* surprise.  If you want bind's substitution behaviour, use bind.
*
*   Bound arguments are still decayed and stored by value, as with bind, so
* ref() / cref() remain the way to bind by reference.
*
*   STD IS C++20; re_std IS C++11 - the machinery needs only variadic
* templates and a tuple, both available since C++11.  std was simply late to
* add it, so this is a nine-year back-port.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <functional> at once: it
* includes each header of its folder, functional/.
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
* path:      /include/re_std/cpp/functional/bind_front.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_FUNCTIONAL_BIND_FRONT_HPP
#define RE_STD_FUNCTIONAL_BIND_FRONT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../type_traits/type_traits.hpp"        // decay
#include "../utility/utility.hpp"                // index_sequence, operator
#include "../utility/make_integer_sequence.hpp"  // make_index_sequence
#include "../tuple/tuple.hpp"                    // tuple
#include "../tuple/tuple_get.hpp"                // get
#include "./invoke.hpp"                          // invoke


namespace re_std
{

namespace internal
{

    // bind_front_t
    //   class: the object returned by bind_front().
    template<typename Func,
             typename... Bound>
    class bind_front_t
    {
        // indices
        //   type: the index sequence over the bound arguments.
        typedef make_index_sequence<sizeof...(Bound)> indices;

        Func m_func;
        tuple<Bound...> m_bound;

        /**
         * @brief Invokes _f with the bound arguments, then the call's.
         *
         * @note    Static, so the const and non-const operator() share it: Tup
         *          deduces as const when the object is.
         *
         * @param[in,out] _f      the function.
         * @param[in,out] _bound  the bound arguments.
         * @param[in]     _args   the call's arguments, forwarded.
         * @return what _f returns.
         */
        template<typename F,
                 typename Tup,
                 typename... Args,
                 size_t... I>
        static RE_STD_CONSTEXPR_CPP14
        auto m_expand(
            F&        _f,
            Tup&      _bound,
            index_sequence<I...>,
            Args&&... _args
        ) -> decltype(re_std::invoke(_f,
                                     re_std::get<I>(_bound)...,
                                     static_cast<Args&&>(_args)...))
        {
            return re_std::invoke(_f,
                                  re_std::get<I>(_bound)...,
                                  static_cast<Args&&>(_args)...);
        }

    public:
        /**
         * @brief Makes the object, storing decayed copies of the function and
         *        the bound arguments.
         *
         * @param[in] _f  the function, forwarded.
         * @param[in] _b  the bound arguments, forwarded.
         */
        template<typename F2,
                 typename... B2>
        RE_STD_CONSTEXPR explicit
        bind_front_t(
            F2&&    _f,
            B2&&... _b
        )
            : m_func(static_cast<F2&&>(_f)),
              m_bound(static_cast<B2&&>(_b)...)
        {}

        /**
         * @brief Calls the function with the bound arguments, then the call's.
         *
         * @param[in] _args  the call's arguments, forwarded.
         * @return what the function returns.
         */
        template<typename... Args>
        RE_STD_CONSTEXPR_CPP14
        auto operator()(
            Args&&... _args
        ) -> decltype(m_expand(m_func, m_bound, indices(),
                               static_cast<Args&&>(_args)...))
        {
            return m_expand(m_func, m_bound, indices(),
                            static_cast<Args&&>(_args)...);
        }

        /**
         * @brief Calls the function through a const object.
         *
         * @param[in] _args  the call's arguments, forwarded.
         * @return what the function returns.
         */
        template<typename... Args>
        RE_STD_CONSTEXPR
        auto operator()(
            Args&&... _args
        ) const -> decltype(m_expand(m_func,
                                     m_bound,
                                     indices(),
                                     static_cast<Args&&>(_args)...))
        {
            return m_expand(m_func,
                            m_bound,
                            indices(),
                            static_cast<Args&&>(_args)...);
        }
    };

}  // internal

/**
 * @brief Binds the leading arguments of _func (C++20).
 *
 * @param[in] _func   the function, forwarded.
 * @param[in] _bound  the arguments to bind, forwarded.
 * @return the object.
 */
template<typename Func,
         typename... Bound>
RE_STD_CONSTEXPR
internal::bind_front_t<typename decay<Func>::type,
            typename decay<Bound>::type...>
bind_front(
    Func&&     _func,
    Bound&&... _bound
)
{
    return internal::bind_front_t<typename decay<Func>::type,
                            typename decay<Bound>::type...>(
        static_cast<Func&&>(_func), static_cast<Bound&&>(_bound)...);
}

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_FUNCTIONAL_BIND_FRONT_HPP
