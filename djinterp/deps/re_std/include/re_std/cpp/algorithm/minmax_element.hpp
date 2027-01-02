/*******************************************************************************
* re_std [algorithm]                                          minmax_element.hpp
*
* minmax_element algorithm header:
*   Returns pair(min_it, max_it) for [_first, _last) in a single pass
* costing at most 3N/2 comparisons, versus the 2N of calling
* min_element and max_element separately.
*
*   TIE-BREAKING IS ASYMMETRIC, and deliberately so:
*     min -> FIRST occurrence      (test: *cand <  *min)
*     max -> LAST  occurrence      (test: !(*cand < *max))
*   The standard mandates this precisely so that minmax_element is
* distinguishable from the pair (min_element, max_element), whose max
* is the first occurrence.
*
*   PORTABILITY:
*   - std::minmax_element is C++11; re_std back-ports it to C++98.
*   - constexpr in std from C++17 (P0202); re_std lifts to C++14.
*   - Elements are consumed in pairs: the two are compared to each
*     other first (1 comparison), then the smaller is tried against
*     the running min and the larger against the running max (2 more),
*     giving 3 comparisons per 2 elements.
*
* HOW TO USE
* ----------
*   Include this header for re_std::minmax_element, part of re_std's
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
* path:      /include/re_std/cpp/algorithm/minmax_element.hpp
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
1.  MINMAX_ELEMENT (DEFAULT operator<)
    ----------------------------------
2.  MINMAX_ELEMENT (COMPARATOR)
    ---------------------------
*/

#ifndef RE_STD_ALGORITHM_MINMAX_ELEMENT_HPP
#define RE_STD_ALGORITHM_MINMAX_ELEMENT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "../utility/pair.hpp"  // pair


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  MINMAX_ELEMENT (DEFAULT operator<)
//==============================================================================

/**
 * @brief Finds the first smallest and the last largest elements by operator<.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @return pair(smallest, largest); both _last for an empty range.
 */
template<typename ForwardIt>
RE_STD_CONSTEXPR_CPP14
pair<ForwardIt, ForwardIt>
minmax_element(
    ForwardIt _first,
    ForwardIt _last
)
{
    ForwardIt min = _first;
    ForwardIt max = _first;

    if (_first == _last)
    {
        return pair<ForwardIt, ForwardIt>(_last,
                                          _last);
    }

    ++_first;
    if (_first == _last)
    {
        return pair<ForwardIt, ForwardIt>(min,
                                          max);
    }

    // second element: equal goes to _max, keeping max at the later index
    if (*_first < *min)
    {
        min = _first;
    }
    else
    {
        max = _first;
    }

    ++_first;

    while (_first != _last)
    {
        ForwardIt lhs = _first;
        ++_first;

        if (_first == _last)
        {
            // odd tail element
            if (*lhs < *min)
            {
                min = lhs;
            }
            else if (!(*lhs < *max))
            {
                max = lhs;
            }

            break;
        }

        // compare the pair to each other first, then one against each
        // running extreme - 3 comparisons per 2 elements.
        if (*_first < *lhs)
        {
            if (*_first < *min)
            {
                min = _first;
            }

            if (!(*lhs < *max))
            {
                max = lhs;
            }
        }
        else
        {
            if (*lhs < *min)
            {
                min = lhs;
            }

            if (!(*_first < *max))
            {
                max = _first;
            }
        }

        ++_first;
    }

    return pair<ForwardIt, ForwardIt>(min,
                                      max);
}


//==============================================================================
// 2.  MINMAX_ELEMENT (COMPARATOR)
//==============================================================================

/**
 * @brief Finds the first smallest and the last largest elements by _comp.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _comp   the ordering, a strict weak order.
 * @return pair(smallest, largest); both _last for an empty range.
 */
template<typename ForwardIt,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
pair<ForwardIt, ForwardIt>
minmax_element(
    ForwardIt _first,
    ForwardIt _last,
    Compare   _comp
)
{
    ForwardIt min = _first;
    ForwardIt max = _first;

    if (_first == _last)
    {
        return pair<ForwardIt, ForwardIt>(_last,
                                          _last);
    }

    ++_first;
    if (_first == _last)
    {
        return pair<ForwardIt, ForwardIt>(min,
                                          max);
    }

    if (_comp(*_first, *min))
    {
        min = _first;
    }
    else
    {
        max = _first;
    }

    ++_first;

    while (_first != _last)
    {
        ForwardIt lhs = _first;
        ++_first;

        if (_first == _last)
        {
            if (_comp(*lhs, *min))
            {
                min = lhs;
            }
            else if (!_comp(*lhs, *max))
            {
                max = lhs;
            }

            break;
        }

        if (_comp(*_first, *lhs))
        {
            if (_comp(*_first, *min))
            {
                min = _first;
            }

            if (!_comp(*lhs, *max))
            {
                max = lhs;
            }
        }
        else
        {
            if (_comp(*lhs, *min))
            {
                min = lhs;
            }

            if (!_comp(*_first, *max))
            {
                max = _first;
            }
        }

        ++_first;
    }

    return pair<ForwardIt, ForwardIt>(min,
                                      max);
}

}  // re_std


#endif  // RE_STD_ALGORITHM_MINMAX_ELEMENT_HPP
