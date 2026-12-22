/*******************************************************************************
* djinterp [re_std]                                               tuple_swap.hpp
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
* path:      /inc/re_std/cpp/tuple/tuple_swap.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.30
*                                                            revised: 2026.12.21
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
#include "./tuple.hpp"  // tuple, swap


namespace re_std
{


//==============================================================================
// 1.  SWAP (TUPLE)
//==============================================================================

/**
 * @brief Exchanges two tuples, by the member swap; found by argument-dependent
 *        lookup.
 *
 * @param[in,out] _a  the first tuple.
 * @param[in,out] _b  the second tuple.
 */
template<typename... Types>
void
swap(
    tuple<Types...>& _a,
    tuple<Types...>& _b
) RE_STD_NOEXCEPT_IF(RE_STD_NOEXCEPT(_a.swap(_b)))
{
    _a.swap(_b);

    return;
}

}  // re_std

#endif  // variadic templates && rvalue references


#endif  // RE_STD_TUPLE_SWAP_HPP
