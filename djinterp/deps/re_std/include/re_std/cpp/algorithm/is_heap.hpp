/*******************************************************************************
* re_std [algorithm]                                                 is_heap.hpp
*
* is_heap algorithm header:
*   Returns true if [_first, _last) is a max-heap under operator< (or
* _comp). Built on is_heap_until: the range is a heap iff the
* until-iterator equals _last.
*
*   PORTABILITY:
*   - std::is_heap is C++11; re_std back-ports to C++98.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*   - Requires RandomAccessIterator.
*   - Two overloads: default operator< and custom comparator.
*
* HOW TO USE
* ----------
*   Include this header for re_std::is_heap, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/is_heap.hpp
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
1.  IS_HEAP (DEFAULT operator<)
    ---------------------------
2.  IS_HEAP (COMPARATOR)
    --------------------
*/

#ifndef RE_STD_ALGORITHM_IS_HEAP_HPP
#define RE_STD_ALGORITHM_IS_HEAP_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "./is_heap_until.hpp"  // is_heap_until


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  IS_HEAP (DEFAULT operator<)
//==============================================================================

/**
 * @brief Tests whether the range is a max-heap by operator<.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @return true when it is.
 */
template<typename RandomIt>
RE_STD_CONSTEXPR_CPP14
bool
is_heap(
    RandomIt _first,
    RandomIt _last
)
{
    return re_std::is_heap_until(_first,
                                 _last) == _last;
}


//==============================================================================
// 2.  IS_HEAP (COMPARATOR)
//==============================================================================

/**
 * @brief Tests whether the range is a max-heap by _comp.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _comp   the ordering, a strict weak order.
 * @return true when it is.
 */
template<typename RandomIt,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
bool
is_heap(
    RandomIt _first,
    RandomIt _last,
    Compare  _comp
)
{
    return re_std::is_heap_until(_first,
                                 _last,
                                 _comp) == _last;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_IS_HEAP_HPP
