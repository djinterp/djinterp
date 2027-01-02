/*******************************************************************************
* re_std [functional]                                                   bind.hpp
*
* bind class header:
*   bind(f, args...) and bind<R>(f, args...) - partial application with
* argument reordering.
*
*   BOUND ARGUMENTS ARE DECAYED AND STORED BY VALUE.
*   That is std's rule and it surprises people: bind(f, x) copies x, so
* mutating x afterwards does not change what f sees.  ref(x) / cref(x) opt out
* by storing a reference_wrapper, which the resolver unwraps - see
* placeholders.hpp for the four resolution rules.
*
*   CALL ARGUMENTS ARE FORWARDED, NOT STORED.
*   They are captured into a forward_as_tuple of references and each
* placeholder pulls its own out with the original value category intact.  The
* tuple is passed to every resolver, which is why a nested bind expression can
* see all of them rather than just the one in its own position.
*
*   WHY BOTH CONST AND NON-CONST operator().
*   The stored callable may itself be non-const-invocable, and the bound
* arguments are handed to it as lvalues whose constness follows the bind
* object's.  Providing only one would silently forbid half the legitimate
* uses; providing both means `const auto b = bind(...)` works when f allows it
* and fails clearly when it does not.
*
*   bind<R> EXISTS FOR A REASON, not just convenience: when the callable's
* return type cannot be deduced - or when you want an implicit conversion
* applied at the boundary - the deduced form has no way to express it.  It is
* a separate type so that the fixed return type is part of the signature.
*
*   STD IS C++11; re_std IS C++11.  Hard ceiling: variadic templates plus the
* tuple holding the bound arguments.
*
* HOW TO USE
* ----------
*   Include this header for re_std::is_bind_expression, part of re_std's
* <functional>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/functional/bind.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_FUNCTIONAL_BIND_HPP
#define RE_STD_FUNCTIONAL_BIND_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../type_traits/type_traits.hpp"  // true_type, decay
#include "../utility/utility.hpp"          // index_sequence, operator
#include "../tuple/tuple.hpp"              // tuple
#include "../tuple/forward_as_tuple.hpp"   // forward_as_tuple
#include "./invoke.hpp"                    // invoke
#include "./placeholders.hpp"              // bind_kind
#include "./is_bind_expression.hpp"        // is_bind_expression


namespace re_std
{

namespace internal
{

    /**
     * @brief Resolves each bound argument against the call's arguments, then
     *        invokes the function with them.
     *
     * @note    Free, not a member, so the const and non-const operator() share
     *          it: BoundTuple deduces as const when the bind object is.
     *
     * @param[in,out] _func   the function.
     * @param[in,out] _bound  the bound arguments.
     * @param[in]     _call   the call's arguments, as a tuple.
     * @return what the function returns.
     */
    template<typename Func,
             typename BoundTuple,
             typename CallTuple,
             size_t... Index>
    RE_STD_CONSTEXPR_CPP14
    auto
    bind_apply(
        Func&       _func,
        BoundTuple& _bound,
        CallTuple&& _call,
        index_sequence<Index...>
    ) -> decltype(re_std::invoke(
             _func,
             bind_resolve(typename bind_kind<typename tuple_element<
                              Index, BoundTuple>::type>::type(),
                          re_std::get<Index>(_bound),
                          static_cast<CallTuple&&>(_call))...))
    {
        return re_std::invoke(
            _func,
            bind_resolve(typename bind_kind<typename tuple_element<
                             Index, BoundTuple>::type>::type(),
                         re_std::get<Index>(_bound),
                         static_cast<CallTuple&&>(_call))...);
    }

    // bind_expression
    //   class: the object returned by bind().  Deduced return type.
    template<typename Func,
             typename... Bound>
    class bind_expression
    {
        // BoundTuple
        //   type: the tuple holding the bound arguments.
        typedef tuple<Bound...>                       BoundTuple;

        // indices
        //   type: the index sequence over the bound arguments.
        typedef make_index_sequence<sizeof...(Bound)> indices;

        Func       m_func;
        BoundTuple m_bound;

    public:
        /**
         * @brief Makes the bind object, storing decayed copies of the function
         *        and the bound arguments.
         *
         * @param[in] _f  the function, forwarded.
         * @param[in] _b  the bound arguments, forwarded.
         */
        template<typename F2,
                 typename... B2>
        RE_STD_CONSTEXPR explicit
        bind_expression(
            F2&&    _f,
            B2&&... _b
        )
            : m_func(static_cast<F2&&>(_f)),
              m_bound(static_cast<B2&&>(_b)...)
        {}

        /**
         * @brief Calls the function with the bound arguments resolved against
         *        _args: placeholders replaced, nested binds called, ref()s
         *        unwrapped.
         *
         * @param[in] _args  the call's arguments, forwarded.
         * @return what the function returns.
         */
        template<typename... Args>
        RE_STD_CONSTEXPR_CPP14
        auto operator()(
            Args&&... _args
        ) -> decltype(bind_apply(
                 m_func, m_bound,
                 re_std::forward_as_tuple(static_cast<Args&&>(_args)...),
                 indices()))
        {
            return bind_apply(
                m_func, m_bound,
                re_std::forward_as_tuple(static_cast<Args&&>(_args)...),
                indices());
        }

        /**
         * @brief Calls the function through a const bind object, the stored
         *        values then const.
         *
         * @param[in] _args  the call's arguments, forwarded.
         * @return what the function returns.
         */
        template<typename... Args>
        RE_STD_CONSTEXPR
        auto operator()(
            Args&&... _args
        ) const -> decltype(bind_apply(
            m_func,
            m_bound,
            re_std::forward_as_tuple(static_cast<Args&&>(_args)...),
            indices()))
        {
            return bind_apply(
                       m_func,
                       m_bound,
                       re_std::forward_as_tuple(static_cast<Args&&>(_args)...),
                       indices());
        }
    };

    // bind_expression_r
    //   class: the object returned by bind<R>().  Return type is fixed, so
    // the result of the invocation is converted to Result at the boundary.
    template<typename Result,
             typename Func,
             typename... Bound>
    class bind_expression_r
    {
        // BoundTuple
        //   type: the tuple holding the bound arguments.
        typedef tuple<Bound...>                       BoundTuple;

        // indices
        //   type: the index sequence over the bound arguments.
        typedef make_index_sequence<sizeof...(Bound)> indices;

        Func       m_func;
        BoundTuple m_bound;

    public:
        // result_type
        //   type: the return type of the signature.
        typedef Result result_type;

        /**
         * @brief Makes the bind object, storing decayed copies of the function
         *        and the bound arguments.
         *
         * @param[in] _f  the function, forwarded.
         * @param[in] _b  the bound arguments, forwarded.
         */
        template<typename F2,
                 typename... B2>
        RE_STD_CONSTEXPR explicit
        bind_expression_r(
            F2&&    _f,
            B2&&... _b
        )
            : m_func(static_cast<F2&&>(_f)),
              m_bound(static_cast<B2&&>(_b)...)
        {}

        /**
         * @brief Calls the function with the bound arguments resolved against
         *        _args: placeholders replaced, nested binds called, ref()s
         *        unwrapped.
         *
         * @param[in] _args  the call's arguments, forwarded.
         * @return what the function returns, converted to Result.
         */
        template<typename... Args>
        RE_STD_CONSTEXPR_CPP14
        Result operator()(
            Args&&... _args
        )
        {
            return static_cast<Result>(bind_apply(
                m_func, m_bound,
                re_std::forward_as_tuple(static_cast<Args&&>(_args)...),
                indices()));
        }

        /**
         * @brief Calls the function through a const bind object, the stored
         *        values then const.
         *
         * @param[in] _args  the call's arguments, forwarded.
         * @return what the function returns, converted to Result.
         */
        template<typename... Args>
        RE_STD_CONSTEXPR
        Result operator()(
            Args&&... _args
        ) const
        {
            return static_cast<Result>(bind_apply(
                m_func, m_bound,
                re_std::forward_as_tuple(static_cast<Args&&>(_args)...),
                indices()));
        }
    };

}  // internal

// is_bind_expression<...>
//   trait: marks both bind result types, so a nested bind is recognised by
// the resolver rather than being stored and passed through as a functor.
template<typename Func,
         typename... Bound>
struct is_bind_expression<internal::bind_expression<Func, Bound...> >
    : true_type
{};

// is_bind_expression<internal::bind_expression_r<Result, Func, Bound...> >
//   trait: a bind expression with an explicit result type is a bind expression
// too.
template<typename Result,
         typename Func,
         typename... Bound>
struct is_bind_expression<internal::bind_expression_r<Result, Func, Bound...> >
    : true_type
{};

/**
 * @brief Binds arguments to _func, the return type deduced at each call.
 *
 * @param[in] _func   the function, forwarded.
 * @param[in] _bound  the arguments and placeholders, forwarded.
 * @return the bind object.
 */
template<typename Func,
         typename... Bound>
RE_STD_CONSTEXPR
internal::bind_expression<typename decay<Func>::type,
                     typename decay<Bound>::type...>
bind(
    Func&&     _func,
    Bound&&... _bound
)
{
    return internal::bind_expression<typename decay<Func>::type,
                                     typename decay<Bound>::type...>(
        static_cast<Func&&>(_func), static_cast<Bound&&>(_bound)...);
}

/**
 * @brief Binds arguments to _func with the return type fixed as Result.
 *
 * @param[in] _func   the function, forwarded.
 * @param[in] _bound  the arguments and placeholders, forwarded.
 * @return the bind object.
 */
template<typename Result,
         typename Func,
         typename... Bound>
RE_STD_CONSTEXPR
internal::bind_expression_r<Result,
                       typename decay<Func>::type,
                       typename decay<Bound>::type...>
bind(
    Func&&     _func,
    Bound&&... _bound
)
{
    return internal::bind_expression_r<Result,
                                       typename decay<Func>::type,
                                       typename decay<Bound>::type...>(
        static_cast<Func&&>(_func), static_cast<Bound&&>(_bound)...);
}

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_FUNCTIONAL_BIND_HPP
