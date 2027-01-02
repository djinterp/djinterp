/*******************************************************************************
* re_std [tuple]                                                  tuple_swap.hpp
*
* tuple swap header:
*   ADL-friendly non-member swap overload for re_std::tuple. Delegates
* to tuple's swap member.
*
*     tuple<int, char> a(1, 'x'), b(2, 'y');
*     swap(a, b);   // ADL picks re_std::swap(tuple&, tuple&)
*
*   PORTABILITY:
*   Requires variadic templates and rvalue references (C++11+).
*
* HOW TO USE
* ----------
*   Include this header for re_std::swap, part of re_std's <tuple>.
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
* path:      /include/re_std/cpp/tuple/tuple_swap.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.30
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SWAP (TUPLE)
    ------------
*/

#ifndef RE_STD_TUPLE_SWAP_HPP
#define RE_STD_TUPLE_SWAP_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if ( RE_STD_LANG_HAS_VARIADIC_TEMPLATES &&                            \
      RE_STD_LANG_HAS_RVALUE_REFERENCES )

// re_std
#include "../type_traits/enable_if.hpp"  // enable_if
#include "./tuple.hpp"                   // tuple, swap
#include "./tuple_param.hpp"             // internal::tuple_swaps


namespace re_std
{


//==============================================================================
// 1.  SWAP (TUPLE)
//==============================================================================

/**
 * @brief Swaps two tuples element by element; found by argument-dependent
 *        lookup. Where an element cannot be swapped, one that is const for one,
 *        a tuple cannot either.
 *
 * @param[in,out] _a  the first tuple.
 * @param[in,out] _b  the second tuple.
 */
template<typename... Types>
RE_STD_CONSTEXPR_CPP20
typename enable_if<
    internal::tuple_swaps<internal::tuple_types<Types&...> >::value>::type
swap(
    tuple<Types...>& _a,
    tuple<Types...>& _b
) noexcept(noexcept(_a.swap(_b)))
{
    _a.swap(_b);

    return;
}

/**
 * @brief Swaps what two const tuples hold, where their elements can be swapped
 *        though they are const, as references can (C++23).
 *
 * @param[in] _a  the first tuple.
 * @param[in] _b  the second tuple.
 */
template<typename... Types>
RE_STD_CONSTEXPR_CPP20
typename enable_if<
    internal::tuple_swaps<
        internal::tuple_types<const Types&...> >::value>::type
swap(
    const tuple<Types...>& _a,
    const tuple<Types...>& _b
) noexcept(noexcept(_a.swap(_b)))
{
    _a.swap(_b);

    return;
}

}  // re_std

#endif  // variadic templates && rvalue references


#endif  // RE_STD_TUPLE_SWAP_HPP
