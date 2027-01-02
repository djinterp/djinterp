/*******************************************************************************
* re_std [algorithm]                                               is_sorted.hpp
*
* is_sorted algorithm header:
*   Returns true if [_first, _last) is sorted in non-descending order
* per operator< (or _comp). Vacuously true for empty / one-element
* ranges. Built on is_sorted_until (the position of the first
* out-of-order element is _last iff the range is sorted).
*
*   PORTABILITY:
*   - std::is_sorted is C++11; re_std back-ports to C++98.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*   - Two overloads: default operator< and custom comparator.
*
* HOW TO USE
* ----------
*   Include this header for re_std::is_sorted, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/is_sorted.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
0.  COMPATIBILITY MACROS
    --------------------
1.  IS_SORTED (DEFAULT operator<)
    -----------------------------
2.  IS_SORTED (COMPARATOR)
    ----------------------
*/

#ifndef RE_STD_ALGORITHM_IS_SORTED_HPP
#define RE_STD_ALGORITHM_IS_SORTED_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "./is_sorted_until.hpp"  // is_sorted_until


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  IS_SORTED (DEFAULT operator<)
//==============================================================================

/**
 * @brief Tests whether the range is sorted by operator<: no element is less
 *        than the one before it.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @return true when it is.
 */
template<typename ForwardIt>
RE_STD_CONSTEXPR_CPP14
bool
is_sorted(
    ForwardIt _first,
    ForwardIt _last
)
{
    return re_std::is_sorted_until(_first,
                                   _last) == _last;
}


//==============================================================================
// 2.  IS_SORTED (COMPARATOR)
//==============================================================================

/**
 * @brief Tests whether the range is sorted by _comp.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _comp   the ordering, a strict weak order.
 * @return true when it is.
 */
template<typename ForwardIt,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
bool
is_sorted(
    ForwardIt _first,
    ForwardIt _last,
    Compare   _comp
)
{
    return re_std::is_sorted_until(_first,
                                   _last,
                                   _comp) == _last;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_IS_SORTED_HPP
