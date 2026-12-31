/*******************************************************************************
* re_std [algorithm]                                           is_heap_until.hpp
*
* is_heap_until algorithm header:
*   Returns the largest prefix iterator end such that [_first, end) is
* a max-heap under operator< (or _comp). When the entire range is a
* heap, returns _last; when it isn't, returns the first iterator at
* which the heap property breaks (i.e., the first child that is
* strictly greater than its parent).
*
*   PORTABILITY:
*   - std::is_heap_until is C++11; re_std back-ports to C++98.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*   - Requires RandomAccessIterator.
*   - Two overloads: default operator< and custom comparator.
*
* HOW TO USE
* ----------
*   Include this header for re_std::is_heap_until, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/is_heap_until.hpp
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
1.  IS_HEAP_UNTIL (DEFAULT operator<)
    ---------------------------------
2.  IS_HEAP_UNTIL (COMPARATOR)
    --------------------------
*/

#ifndef RE_STD_ALGORITHM_IS_HEAP_UNTIL_HPP
#define RE_STD_ALGORITHM_IS_HEAP_UNTIL_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "../iterator/iterator_traits.hpp"  // iterator_traits


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  IS_HEAP_UNTIL (DEFAULT operator<)
//==============================================================================

/**
 * @brief Finds the first element that breaks the max-heap order by operator<:
 *        one whose parent, at (i - 1) / 2, compares less than it.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @return that element; _last when the whole range is a heap.
 */
template<typename RandomIt>
RE_STD_CONSTEXPR_CPP14
RandomIt
is_heap_until(
    RandomIt _first,
    RandomIt _last
)
{
    typedef typename iterator_traits<RandomIt>::difference_type difference_type;

    difference_type length = _last - _first;
    for (difference_type i = 1; i < length; ++i)
    {
        difference_type parent = (i - 1) / 2;
        if (*(_first + parent) < *(_first + i))
        {
            return _first + i;
        }
    }

    return _last;
}


//==============================================================================
// 2.  IS_HEAP_UNTIL (COMPARATOR)
//==============================================================================

/**
 * @brief Finds the first element whose parent compares less than it by _comp.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _comp   the ordering, a strict weak order.
 * @return that element; _last when the whole range is a heap.
 */
template<typename RandomIt,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
RandomIt
is_heap_until(
    RandomIt _first,
    RandomIt _last,
    Compare  _comp
)
{
    typedef typename iterator_traits<RandomIt>::difference_type difference_type;

    difference_type length = _last - _first;
    for (difference_type i = 1; i < length; ++i)
    {
        difference_type parent = (i - 1) / 2;
        if (_comp(*(_first + parent), *(_first + i)))
        {
            return _first + i;
        }
    }

    return _last;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_IS_HEAP_UNTIL_HPP
