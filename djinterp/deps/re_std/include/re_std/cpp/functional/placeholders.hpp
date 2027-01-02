/*******************************************************************************
* re_std [functional]                                           placeholders.hpp
*
* placeholders support header:
*   placeholders::_1 ... _10, and the argument-resolution machinery that bind
* is built on.
*
*   WHAT A PLACEHOLDER ACTUALLY IS.
*   Not a value - a TYPE.  `_1` is an object of an empty type whose identity
* carries the index, and is_placeholder<T>::value recovers it.  Nothing about
* _1 is examined at run time; the substitution is entirely a compile-time
* selection of which call argument to forward.  That is why bind has no
* run-time dispatch cost beyond the indirect call itself.
*
*   THE FOUR ARGUMENT KINDS.
*   Every bound argument is resolved by one of four rules, selected by tag
* dispatch on its decayed type:
*
*     placeholder        substitute call argument N-1, forwarded
*     nested bind        invoke it with ALL the call arguments and substitute
*                        the result - this is what makes bind(f, bind(g, _1))
*                        mean f(g(x)) rather than f(g)
*     reference_wrapper  unwrap to the referenced object, so ref(x) defeats
*                        bind's usual decay-and-copy of bound arguments
*     anything else      pass the stored copy as an lvalue
*
*   The nested-bind rule is the one people forget exists, and it is why bind
* cannot simply store and forward: it must inspect each bound argument's type.
*
*   STD IS C++11; re_std IS C++11.  Variadic templates and the tuple that
* stores the bound arguments are both hard C++11 requirements.
*
* HOW TO USE
* ----------
*   Include this header for re_std::is_placeholder, part of re_std's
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
* path:      /include/re_std/cpp/functional/placeholders.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_FUNCTIONAL_PLACEHOLDERS_HPP
#define RE_STD_FUNCTIONAL_PLACEHOLDERS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../type_traits/type_traits.hpp"  // false_type, true_type, remove_cv,
                                           // remove_reference
#include "../utility/utility.hpp"          // utility
#include "../tuple/tuple.hpp"              // tuple
#include "../tuple/tuple_get.hpp"          // get
#include "../tuple/apply.hpp"              // apply
#include "./invoke.hpp"                    // invoke
#include "./reference_wrapper.hpp"         // reference_wrapper
#include "./is_placeholder.hpp"            // is_placeholder
#include "./is_bind_expression.hpp"        // is_bind_expression


namespace re_std
{

namespace internal
{

    // placeholder_type
    //   struct: the type of placeholders::_N.  Empty; the index lives in the
    // type, not in any object.
    template<int Index>
    struct placeholder_type
    {
        /**
         * @brief Makes the placeholder _N.
         */
        RE_STD_CONSTEXPR
        placeholder_type() RE_STD_NOEXCEPT
        {}
    };

    // ---- argument-kind tags ------------------------------------------
    // bind_arg_placeholder
    //   struct: tag: a bound argument that is a placeholder, replaced by the
    // call's argument it names.
    struct bind_arg_placeholder {};

    // bind_arg_nested
    //   struct: tag: a bound argument that is a bind expression, called with
    // the call's arguments.
    struct bind_arg_nested      {};

    // bind_arg_refwrap
    //   struct: tag: a bound argument that is a reference_wrapper, passed as
    // the reference it holds.
    struct bind_arg_refwrap     {};

    // bind_arg_plain
    //   struct: tag: any other bound argument, passed as it is stored.
    struct bind_arg_plain       {};

    // is_reference_wrapper
    //   trait: true for re_std::reference_wrapper specialisations.  Not a std
    // trait, but bind needs the distinction and std's wording states it as a
    // special case rather than exposing a name for it.
    template<typename Type>
    struct is_reference_wrapper : false_type {};

    // is_reference_wrapper<reference_wrapper<Type> >
    //   trait: a reference_wrapper is one.
    template<typename Type>
    struct is_reference_wrapper<reference_wrapper<Type> > : true_type {};

    // bind_kind
    //   trait: which of the four resolution rules applies to a bound
    // argument.  Order matters - a placeholder is checked first because a
    // placeholder type could in principle also satisfy a later test.
    template<typename Bound>
    struct bind_kind
    {
        // bare_type
        //   type: Bound without its reference and cv-qualifiers.
        typedef typename remove_cv<
            typename remove_reference<Bound>::type>::type bare_type;

        // type
        //   type: the tag saying how a bound argument of type Bound is passed.
        typedef typename conditional<
            (is_placeholder<bare_type>::value > 0),
            bind_arg_placeholder,
            typename conditional<
                is_bind_expression<bare_type>::value,
                bind_arg_nested,
                typename conditional<
                    is_reference_wrapper<bare_type>::value,
                    bind_arg_refwrap,
                    bind_arg_plain>::type>::type>::type type;
    };

    // ---- resolution --------------------------------------------------

    /**
     * @brief Resolves a placeholder _N: the call's Nth argument, forwarded with
     *        its value category; the bound object is not read.
     *
     * @param[in] _call  the call's arguments.
     * @return the argument.
     */
    template<typename Bound,
             typename CallTuple>
    RE_STD_CONSTEXPR_CPP14
    auto
    bind_resolve(
        bind_arg_placeholder,
        Bound&,
        CallTuple&& _call
    ) -> decltype(re_std::get<
             is_placeholder<typename remove_cv<
                 typename remove_reference<Bound>::type>::type>::value - 1>(
                     static_cast<CallTuple&&>(_call)))
    {
        return re_std::get<
            is_placeholder<typename remove_cv<
                typename remove_reference<Bound>::type>::type>::value - 1>(
                    static_cast<CallTuple&&>(_call));
    }

    /**
     * @brief Resolves a nested bind expression: called with all the call's
     *        arguments, its result taking the place.
     *
     * @param[in,out] _bound  the nested expression.
     * @param[in]     _call   the call's arguments.
     * @return its result.
     */
    template<typename Bound,
             typename CallTuple>
    RE_STD_CONSTEXPR_CPP14
    auto
    bind_resolve(
        bind_arg_nested,
        Bound&      _bound,
        CallTuple&& _call
    ) -> decltype(re_std::apply(_bound, static_cast<CallTuple&&>(_call)))
    {
        return re_std::apply(_bound,
                             static_cast<CallTuple&&>(_call));
    }

    /**
     * @brief Resolves a reference_wrapper: unwrapped, which is how ref(x) gets
     *        past bind's copying.
     *
     * @param[in,out] _bound  the wrapper.
     * @return the reference.
     */
    template<typename Bound,
             typename CallTuple>
    RE_STD_CONSTEXPR
    auto
    bind_resolve(
        bind_arg_refwrap,
        Bound& _bound,
        CallTuple&&
    ) -> decltype(_bound.get())
    {
        return _bound.get();
    }

    /**
     * @brief Resolves a plain bound value: the stored copy as an lvalue, const
     *        when the bind object is.
     *
     * @param[in,out] _bound  the copy.
     * @return a reference to it.
     */
    template<typename Bound,
             typename CallTuple>
    RE_STD_CONSTEXPR
    Bound&
    bind_resolve(
        bind_arg_plain,
        Bound& _bound,
        CallTuple&&
    )
    {
        return _bound;
    }

}  // internal

// is_placeholder<placeholder_type<Index>>
//   trait: recovers the index carried by a placeholder's type.
template<int Index>
struct is_placeholder<internal::placeholder_type<Index> >
    : integral_constant<int, Index>
{};

namespace placeholders
{

    //   std guarantees at least _1 through _10; re_std provides exactly that.
    // They are objects, not types, so that `bind(f, _1)` reads as a call.
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR internal::placeholder_type<1>  _1  = {};
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR internal::placeholder_type<2>  _2  = {};
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR internal::placeholder_type<3>  _3  = {};
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR internal::placeholder_type<4>  _4  = {};
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR internal::placeholder_type<5>  _5  = {};
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR internal::placeholder_type<6>  _6  = {};
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR internal::placeholder_type<7>  _7  = {};
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR internal::placeholder_type<8>  _8  = {};
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR internal::placeholder_type<9>  _9  = {};
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR internal::placeholder_type<10> _10 = {};

}  // placeholders

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_FUNCTIONAL_PLACEHOLDERS_HPP
