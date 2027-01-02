/*******************************************************************************
* re_std [algorithm]                                         is_sorted_until.hpp
*
* is_sorted_until algorithm header:
*   Returns the first iterator it in [_first, _last) such that the
* adjacent-pair (it - 1, it) is OUT OF ORDER (i.e., *(it - 1) > *it
* per operator<, or _comp(*it, *(it - 1)) holds). Returns _last if the
* whole range is sorted.
*
*   PORTABILITY:
*   - std::is_sorted_until is C++11; re_std back-ports to C++98.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*   - Two overloads: default operator< and custom comparator.
*
* HOW TO USE
* ----------
*   Include this header for re_std::is_sorted_until, part of re_std's
* <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/is_sorted_until.hpp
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
1.  IS_SORTED_UNTIL (DEFAULT operator<)
    -----------------------------------
2.  IS_SORTED_UNTIL (COMPARATOR)
    ----------------------------
*/

#ifndef RE_STD_ALGORITHM_IS_SORTED_UNTIL_HPP
#define RE_STD_ALGORITHM_IS_SORTED_UNTIL_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  IS_SORTED_UNTIL (DEFAULT operator<)
//==============================================================================

/**
 * @brief Finds the first element less than the one before it, by operator<.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @return that element; _last when the range is sorted.
 */
template<typename ForwardIt>
RE_STD_CONSTEXPR_CPP14
ForwardIt
is_sorted_until(
    ForwardIt _first,
    ForwardIt _last
)
{
    if (_first == _last)
    {
        return _last;
    }

    ForwardIt next = _first;
    ++next;

    for (; next != _last; ++_first, (void)++next)
    {
        if (*next < *_first)
        {
            return next;
        }
    }

    return _last;
}


//==============================================================================
// 2.  IS_SORTED_UNTIL (COMPARATOR)
//==============================================================================

/**
 * @brief Finds the first element less than the one before it, by _comp.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _comp   the ordering, a strict weak order.
 * @return that element; _last when the range is sorted.
 */
template<typename ForwardIt,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
ForwardIt
is_sorted_until(
    ForwardIt _first,
    ForwardIt _last,
    Compare   _comp
)
{
    if (_first == _last)
    {
        return _last;
    }

    ForwardIt next = _first;
    ++next;

    for (; next != _last; ++_first, (void)++next)
    {
        if (_comp(*next, *_first))
        {
            return next;
        }
    }

    return _last;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_IS_SORTED_UNTIL_HPP
