/*******************************************************************************
* re_std [algorithm]                                                  minmax.hpp
*
* minmax algorithm header:
*   Two families:
*
*     minmax(a, b)            -> pair<const T&, const T&>
*     minmax(init_list)       -> pair<T, T>        (C++11+ only)
*
*   each with a comparator overload. The two-argument form returns
* pair(b, a) when b compares less than a, and pair(a, b) otherwise -
* so on a TIE the arguments come back in the order given.
*
*   PORTABILITY:
*   - std::minmax is C++11; re_std back-ports the two-argument forms
*     to C++98. The initializer_list forms cannot be back-ported:
*     the language cannot form the type before C++11, so they are
*     gated on RE_STD_LANG_IS_CPP11_OR_HIGHER.
*   - constexpr in std from C++14; re_std matches at C++14.
*   - The initializer_list forms delegate to minmax_element, which is
*     what gives them the standard-mandated asymmetric tie-breaking
*     (leftmost minimum, rightmost maximum).
*
*   THE RETURN TYPE IS TIERED, AND THIS IS DELIBERATE:
*
*     C++11+ :  pair<const T&, const T&>   (matches std exactly)
*     C++98   :  pair<T, T>                (by value)
*
*   re_std::pair cannot hold reference members before C++11. Its
* constructor takes `const T1&`, and with T1 = const T& that is a
* reference to a reference - ill-formed under the C++98 text, and
* rejected in practice (GCC 13 -std=c++98: "forming reference to
* reference type"). Reference collapsing only became guaranteed in
* C++11.
*
*   The alternatives were to drop the two-argument forms below C++11
* or to return by value there. Returning by value keeps the symbol at
* the C++98 floor at the cost of one copy of each argument, and costs
* no conformance: std::minmax does not exist before C++11, so there is
* no C++98 contract to deviate from.
*
*   Code that must compile on both tiers should receive the result by
* value - `pair<T, T> p = minmax(a, b);` - which is well-formed on
* C++11+ too via the converting constructor.
*
* HOW TO USE
* ----------
*   Include this header for re_std::minmax, part of re_std's <algorithm>.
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
* requires:  C++98 <--> C++26
* path:      /include/re_std/cpp/algorithm/minmax.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.08.24
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
0.  COMPATIBILITY MACROS
    --------------------
1.  MINMAX (TWO ARGUMENTS, DEFAULT operator<)
    -----------------------------------------
2.  MINMAX (TWO ARGUMENTS, COMPARATOR)
    ----------------------------------
3.  MINMAX (INITIALIZER_LIST, DEFAULT operator<)
    --------------------------------------------
4.  MINMAX (INITIALIZER_LIST, COMPARATOR)
    -------------------------------------
*/

#ifndef RE_STD_ALGORITHM_MINMAX_HPP
#define RE_STD_ALGORITHM_MINMAX_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "./minmax_element.hpp"                      // minmax_element
#include "../utility/pair.hpp"                       // pair
#include "../initializer_list/initializer_list.hpp"  // initializer_list


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{

// RE_STD_MINMAX_RESULT
//   macro: minmax's result type, which depends on the standard: see the
// header note.

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    #define RE_STD_MINMAX_RESULT(T)  pair<const T&, const T&>
#else
    // re_std::pair cannot hold reference members on C++98: its ctor
    // parameter `const T1&` becomes a reference to a reference.
    #define RE_STD_MINMAX_RESULT(T)  pair<T, T>
#endif


//==============================================================================
// 1.  MINMAX (TWO ARGUMENTS, DEFAULT operator<)
//==============================================================================

/**
 * @brief Returns the smaller and the larger of two values by operator<; on a
 *        tie, pair(_a, _b), keeping the caller's order.
 *
 * @note    The result is pair<const Type&, const Type&> from C++11; pair<Type,
 *          Type>, by value, at C++98, where pair cannot hold references.
 *
 * @param[in] _a  the first value.
 * @param[in] _b  the second value.
 * @return pair(smaller, larger).
 */
template<typename Type>
RE_STD_CONSTEXPR_CPP14
RE_STD_MINMAX_RESULT(
    Type
) minmax(
      const Type& _a,
      const Type& _b
  )
{
    return (_b < _a)
        ? RE_STD_MINMAX_RESULT(Type)(_b, _a)
        : RE_STD_MINMAX_RESULT(Type)(_a, _b);
}


//==============================================================================
// 2.  MINMAX (TWO ARGUMENTS, COMPARATOR)
//==============================================================================

/**
 * @brief Returns the smaller and the larger of two values by _comp; on a tie,
 *        pair(_a, _b).
 *
 * @note    The result is pair<const Type&, const Type&> from C++11; pair<Type,
 *          Type>, by value, at C++98, where pair cannot hold references.
 *
 * @param[in] _a     the first value.
 * @param[in] _b     the second value.
 * @param[in] _comp  the ordering, a strict weak order.
 * @return pair(smaller, larger).
 */
template<typename Type,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
RE_STD_MINMAX_RESULT(
    Type
) minmax(
      const Type& _a,
      const Type& _b,
      Compare     _comp
  )
{
    return _comp(_b, _a)
        ? RE_STD_MINMAX_RESULT(Type)(_b, _a)
        : RE_STD_MINMAX_RESULT(Type)(_a, _b);
}

#if RE_STD_LANG_IS_CPP11_OR_HIGHER


//==============================================================================
// 3.  MINMAX (INITIALIZER_LIST, DEFAULT operator<)
//==============================================================================

/**
 * @brief Returns the smallest and the largest of a list by value, by operator<:
 *        the leftmost smallest and the rightmost largest, as minmax_element
 *        finds them.
 *
 * @param[in] _list  the values.
 * @pre    The list is not empty.
 * @return pair(smallest, largest), copied.
 */
template<typename Type>
RE_STD_CONSTEXPR_CPP14
pair<Type, Type>
minmax(
    initializer_list<Type> _list
)
{
    pair<const Type*, const Type*> p =
        re_std::minmax_element(_list.begin(), _list.end());

    return pair<Type, Type>(*p.first,
                            *p.second);
}


//==============================================================================
// 4.  MINMAX (INITIALIZER_LIST, COMPARATOR)
//==============================================================================

/**
 * @brief Returns the smallest and the largest of a list by value, by _comp.
 *
 * @param[in] _list  the values.
 * @param[in] _comp  the ordering, a strict weak order.
 * @pre    The list is not empty.
 * @return pair(smallest, largest), copied.
 */
template<typename Type,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
pair<Type, Type>
minmax(
    initializer_list<Type> _list,
    Compare                _comp
)
{
    pair<const Type*, const Type*> p =
        re_std::minmax_element(_list.begin(), _list.end(), _comp);

    return pair<Type, Type>(*p.first,
                            *p.second);
}

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // re_std


#endif  // RE_STD_ALGORITHM_MINMAX_HPP
