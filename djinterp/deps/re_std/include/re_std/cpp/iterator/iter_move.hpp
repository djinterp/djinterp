/*******************************************************************************
* re_std [iterator]                                                iter_move.hpp
*
* iter_move header:
*   Provides the C++20 re_std::iter_move customisation point object
* (niebloid) and the iter_rvalue_reference_t<I> alias. In standard
* C++ these live in std::ranges:: and <iterator>; re_std keeps them
* in the flat re_std:: namespace to match the rest of the codebase.
*
*   The iter_move CPO is a function-object-based niebloid that
* goes one of two ways:
*   1. If iter_move(it) is callable via ADL on the iterator's type, a
*      class or an enumeration (user customisation), use that.
*   2. Otherwise return static_cast<iter_rvalue_reference_t<I>>(*it)
*      — i.e. a cast of the deref to its corresponding rvalue ref.
*
*   The "poison pill" declaration void iter_move(); in the dispatcher
* namespace ensures ADL is the chosen mechanism rather than ordinary
* unqualified lookup finding some unrelated function. It is declared and
* never defined, as [iterator.cust.move] declares it, not deleted.
*
*   PORTABILITY:
*   - C++11+ for the CPO and the alias.
*   - C++17+ uses an inline-constexpr instance; C++11/14 uses a
*     static-constexpr instance (the standard niebloid pattern).
*   - The way is chosen by class templates that detect each form with
*     declval in a partial specialization; no concepts, and no overloaded
*     function templates whose trailing return types name their
*     parameter.
*   - The poison pill is not deleted. MSVC, built without /permissive-,
*     took the cast where a user's iter_move should win while the pill
*     was deleted, under both ways of choosing tried. range-v3 records a
*     fault of MSVC's that fits (895622): a call whose unqualified lookup
*     finds only a deleted function is rejected, though argument-dependent
*     lookup finds a better one. A pill declared and not deleted gives that
*     fault nothing to reject.
*
* HOW TO USE
* ----------
*   Include this header for re_std::iter_move, re_std::iter_rvalue_reference and
* re_std::iter_rvalue_reference_t, part of re_std's <iterator>; it needs C++11
* or later.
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
* path:      /include/re_std/cpp/iterator/iter_move.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ITER_MOVE NIEBLOID
    ------------------
2.  ITER_RVALUE_REFERENCE_T
    -----------------------
*/

#ifndef RE_STD_ITERATOR_ITER_MOVE_HPP
#define RE_STD_ITERATOR_ITER_MOVE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../type_traits/type_traits.hpp"  // conditional, enable_if,
                                           // integral_constant, is_class,
                                           // is_enum, is_lvalue_reference,
                                           // add_rvalue_reference,
                                           // remove_cvref, remove_reference,
                                           // void_t
#include "../utility/declval.hpp"          // declval
#include "./iterator_traits.hpp"           // iterator_traits


namespace re_std
{


//==============================================================================
// 1.  ITER_MOVE NIEBLOID
//==============================================================================

namespace internal
{

namespace _iter_move_fn
{
    /**
     * @brief Declared and never defined: a poison pill, so the unqualified
     *        iter_move(it) below finds only what argument-dependent lookup
     *        finds on I, not an unrelated function. It takes no argument, so
     *        no call here can choose it, and nothing calls it.
     *
     * @note Not deleted, as [iterator.cust.move] declares it: while it was
     *       deleted, MSVC without /permissive- let a user's iter_move fall
     *       to the cast.
     */
    void
    iter_move();

    // class_or_enum<I, Bare>
    //   trait: whether I, without its reference and cv-qualifiers, is a class
    // or an enumeration: the types C++20 lets customize iter_move.
    template<typename I,
             typename Bare = typename remove_cvref<I>::type>
    struct class_or_enum
        : integral_constant<bool,
                            (is_class<Bare>::value || is_enum<Bare>::value)>
    {};

    // adl_customizes<I, Enable>
    //   trait: whether a user's iter_move takes an I: false where none is
    // found, or I is neither a class nor an enumeration (C++20's rule).
    template<typename I,
             typename Enable = void>
    struct adl_customizes : false_type
    {};

    // adl_customizes<I, void_t<...>>
    //   trait: true where iter_move(declval<I>()) is well-formed by
    // argument-dependent lookup on a class or enumeration type.
    template<typename I>
    struct adl_customizes<I,
                          void_t<decltype(iter_move(declval<I>())),
                                 typename enable_if<
                                     class_or_enum<I>::value
                                 >::type> > : true_type
    {};

    // dereferences<I, Enable>
    //   trait: whether *declval<I>() is well-formed: false here.
    template<typename I,
             typename Enable = void>
    struct dereferences : false_type
    {};

    // dereferences<I, void_t<...>>
    //   trait: true: *declval<I>() is well-formed.
    template<typename I>
    struct dereferences<I, void_t<decltype(*declval<I>())> > : true_type
    {};

    // way<I>
    //   trait: which way iter_move goes for an I: 2 a user's customization,
    // 1 the cast of *it, 0 neither, where the call drops out of overload
    // resolution.
    template<typename I>
    struct way : integral_constant<int,
                                   (adl_customizes<I>::value ? 2 :
                                    (dereferences<I>::value ? 1 : 0))>
    {};

    // impl<I, Way>
    //   struct: way 0: no result_type, so fn's call is not viable.
    template<typename I,
             int    Way>
    struct impl
    {};

    // impl<I, 2>
    //   struct: way 2: the user's iter_move, found by argument-dependent
    // lookup.
    template<typename I>
    struct impl<I, 2>
    {
        // result_type
        //   type: what the user's iter_move gives.
        typedef decltype(iter_move(declval<I>())) result_type;

        /**
         * @brief  Calls the user's iter_move on _it.
         * @param[in] _it  the iterator, forwarded
         * @return what the user's iter_move gives
         */
        static RE_STD_CONSTEXPR
        result_type call(
            I&& _it
        )
        {
            return iter_move(static_cast<I&&>(_it));
        }
    };

    // impl<I, 1>
    //   struct: way 1: *it cast to its rvalue reference where *it is an
    // lvalue, else *it as it is: C++20's default.
    template<typename I>
    struct impl<I, 1>
    {
        // deref_type
        //   type: the type of *it.
        typedef decltype(*declval<I>()) deref_type;

        // result_type
        //   type: deref_type's rvalue reference where deref_type is an lvalue
        // reference, else deref_type.
        typedef typename conditional<
            is_lvalue_reference<deref_type>::value,
            typename add_rvalue_reference<
                typename remove_reference<deref_type>::type
            >::type,
            deref_type
        >::type result_type;

        /**
         * @brief  Casts *_it to result_type.
         * @param[in] _it  the iterator, forwarded
         * @return *_it as result_type
         */
        static RE_STD_CONSTEXPR
        result_type call(
            I&& _it
        )
        {
            return static_cast<result_type>(*static_cast<I&&>(_it));
        }
    };

    // fn
    //   struct: the callable type: its call goes the way way<I> chooses.
    struct fn
    {
        /**
         * @brief  Moves from what _it refers to, by a user's iter_move where
         *         one takes it, else by casting *_it.
         * @param[in] _it  the iterator, forwarded
         * @return the rvalue the chosen way gives
         */
        template<typename I>
        RE_STD_CONSTEXPR_INLINE
        typename impl<I, way<I>::value>::result_type operator()(
            I&& _it
        ) const
        {
            return impl<I, way<I>::value>::call(static_cast<I&&>(_it));
        }
    };
}  // namespace _iter_move_fn

}  // internal

// iter_move
//   variable: the CPO instance. Inline-constexpr on C++17+,
// static-constexpr on C++11/14.
#if RE_STD_LANG_IS_CPP17_OR_HIGHER
inline RE_STD_CONSTEXPR internal::_iter_move_fn::fn iter_move =
    internal::_iter_move_fn::fn();
#else
static RE_STD_CONSTEXPR internal::_iter_move_fn::fn iter_move =
    internal::_iter_move_fn::fn();
#endif


//==============================================================================
// 2.  ITER_RVALUE_REFERENCE_T
//==============================================================================

// iter_rvalue_reference_t<I>
//   alias: the type yielded by re_std::iter_move on iterator type I.
template<typename I>
struct iter_rvalue_reference
{
    // type
    //   type: the type iter_move gives for an lvalue I.
    typedef decltype(re_std::iter_move(declval<I&>())) type;
};

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
template<typename I>
using iter_rvalue_reference_t = typename iter_rvalue_reference<I>::type;
#endif

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_ITER_MOVE_HPP
