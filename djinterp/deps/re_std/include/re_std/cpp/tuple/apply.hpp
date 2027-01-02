/*******************************************************************************
* re_std [tuple]                                                       apply.hpp
*
* apply function header:
*   Invokes a callable with the elements of a tuple-like object as
* arguments. C++17 standard library function, shimmed to C++11+.
*
*     auto sum = [](int a, int b, int c){ return a + b + c; };
*     apply(sum, make_tuple(1, 2, 3));   // -> 6
*
*   IMPLEMENTATION:
*   Expands the tuple with re_std::make_index_sequence and dispatches
* through re_std::invoke. A pair and an array do as a tuple does, and whatever
* else has re_std::tuple_size and a get that is found where its type is from.
*
*   INVOKE DELEGATION (completed 2026-08-25):
*   The call now goes through re_std::invoke rather than a direct
* `f(args...)`, which is what makes pointer-to-member callables work:
*
*     struct P { int x; int scaled(int k) const { return x * k; } };
*     P p{6};
*     apply(&P::scaled, make_tuple(p, 7));   // -> 42
*     apply(&P::x,      make_tuple(p));      // -> 6
*
* Both forms are ill-formed with a direct call, since a pointer to
* member cannot be invoked with (). Plain function pointers, function
* objects and lambdas are unaffected.
*
*   PORTABILITY:
*   Requires variadic templates and rvalue references (C++11+).
*
* HOW TO USE
* ----------
*   Include this header for re_std::apply, part of re_std's <tuple>.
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
* path:      /include/re_std/cpp/tuple/apply.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.30
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  APPLY
    -----
*/

#ifndef RE_STD_TUPLE_APPLY_HPP
#define RE_STD_TUPLE_APPLY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if ( RE_STD_LANG_HAS_VARIADIC_TEMPLATES &&                            \
      RE_STD_LANG_HAS_RVALUE_REFERENCES )

// std
#include <cstddef>  // size_t
// re_std
#include "../functional/invoke.hpp"              // invoke
#include "../type_traits/remove_cvref.hpp"       // remove_cvref
#include "../utility/forward.hpp"                // forward
#include "../utility/integer_sequence.hpp"       // index_sequence
#include "../utility/make_integer_sequence.hpp"  // make_index_sequence
#include "./tuple.hpp"                           // tuple
#include "./tuple_get.hpp"                       // tuple_pieces, by get
#include "./tuple_storage.hpp"                   // internal::tuple_pieces


namespace re_std
{


//==============================================================================
// 1.  APPLY
//==============================================================================

namespace internal
{

    /**
     * @brief Calls something with nothing: the tuple has no elements.
     *
     * @param[in,out] _f  the callable, forwarded.
     * @return what the callable gives.
     */
    template<typename Callable,
             typename Tuple>
    RE_STD_CONSTEXPR
    auto
    apply_impl(
        Callable&& _f,
        Tuple&&,
        index_sequence<>
    ) noexcept(noexcept(re_std::invoke(re_std::forward<Callable>(_f))))
        -> decltype(re_std::invoke(re_std::forward<Callable>(_f)))
    {
        return re_std::invoke(re_std::forward<Callable>(_f));
    }

    /**
     * @brief Calls something with the elements of a tuple.
     *
     * @param[in,out] _f  the callable, forwarded.
     * @param[in,out] _t  the tuple, forwarded.
     * @return what the callable gives.
     */
    template<typename       Callable,
             typename       Tuple,
             std::size_t... At>
    RE_STD_CONSTEXPR
    auto
    apply_impl(
        Callable&& _f,
        Tuple&&    _t,
        index_sequence<At...>
    ) noexcept(noexcept(
          re_std::invoke(
              re_std::forward<Callable>(_f),
              tuple_pieces<typename remove_cvref<Tuple>::type>::
                  template part<At>(re_std::forward<Tuple>(_t))...)))
        -> decltype(
          re_std::invoke(
              re_std::forward<Callable>(_f),
              tuple_pieces<typename remove_cvref<Tuple>::type>::
                  template part<At>(re_std::forward<Tuple>(_t))...))
    {
        return re_std::invoke(
            re_std::forward<Callable>(_f),
            tuple_pieces<typename remove_cvref<Tuple>::type>::
                template part<At>(re_std::forward<Tuple>(_t))...);
    }

}  // internal

/**
 * @brief Calls something with the elements of a tuple, or of what stands for
 *        one, as arguments (C++17).
 *
 * @note    noexcept when the call is, as std's is from C++23.
 *
 * @param[in,out] _f  the callable, forwarded.
 * @param[in,out] _t  the tuple, forwarded; its elements go as it does.
 * @return what the callable gives.
 */
template<typename Callable,
         typename Tuple>
RE_STD_CONSTEXPR
auto
apply(
    Callable&& _f,
    Tuple&&    _t
) noexcept(noexcept(
      internal::apply_impl(
          re_std::forward<Callable>(_f),
          re_std::forward<Tuple>(_t),
          make_index_sequence<
              internal::tuple_pieces<
                  typename remove_cvref<Tuple>::type>::size>())))
    -> decltype(
      internal::apply_impl(
          re_std::forward<Callable>(_f),
          re_std::forward<Tuple>(_t),
          make_index_sequence<
              internal::tuple_pieces<
                  typename remove_cvref<Tuple>::type>::size>()))
{
    return internal::apply_impl(
        re_std::forward<Callable>(_f),
        re_std::forward<Tuple>(_t),
        make_index_sequence<
            internal::tuple_pieces<
                typename remove_cvref<Tuple>::type>::size>());
}

}  // re_std

#endif  // variadic templates && rvalue references


#endif  // RE_STD_TUPLE_APPLY_HPP
