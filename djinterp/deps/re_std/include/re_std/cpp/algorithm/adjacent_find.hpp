/*******************************************************************************
* re_std [algorithm]                                           adjacent_find.hpp
*
* adjacent_find algorithm header:
*   Returns the first iterator it in [_first, _last) such that *it ==
* *(it + 1) (or _pred(*it, *(it + 1)) holds, in the predicate overload).
* Returns _last on no-match, including the empty-range case.
*
*   PORTABILITY:
*   - std::adjacent_find is C++98.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::adjacent_find, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/adjacent_find.hpp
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
1.  ADJACENT_FIND (DEFAULT ==)
    --------------------------
2.  ADJACENT_FIND (CUSTOM PRED)
    ---------------------------
*/

#ifndef RE_STD_ALGORITHM_ADJACENT_FIND_HPP
#define RE_STD_ALGORITHM_ADJACENT_FIND_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  ADJACENT_FIND (DEFAULT ==)
//==============================================================================

/**
 * @brief Finds the first two adjacent elements that compare equal.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @return the first of them; _last when there are none.
 */
template<typename ForwardIt>
RE_STD_CONSTEXPR_CPP14
ForwardIt
adjacent_find(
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
        if (*_first == *next)
        {
            return _first;
        }
    }

    return _last;
}


//==============================================================================
// 2.  ADJACENT_FIND (CUSTOM PRED)
//==============================================================================

/**
 * @brief Finds the first two adjacent elements for which _pred holds.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _pred   the equality predicate.
 * @return the first of them; _last when there are none.
 */
template<typename ForwardIt,
         typename BinaryPred>
RE_STD_CONSTEXPR_CPP14
ForwardIt
adjacent_find(
    ForwardIt  _first,
    ForwardIt  _last,
    BinaryPred _pred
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
        if (_pred(*_first, *next))
        {
            return _first;
        }
    }

    return _last;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_ADJACENT_FIND_HPP
