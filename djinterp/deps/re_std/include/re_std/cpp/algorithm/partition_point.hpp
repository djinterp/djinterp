/*******************************************************************************
* re_std [algorithm]                                         partition_point.hpp
*
* partition_point algorithm header:
*   Given a range [_first, _last) already partitioned w.r.t. _pred
* (all trues precede all falses), returns the iterator to the first
* false-element (the partition boundary). Equivalent to lower_bound
* but driven by a unary predicate rather than a value comparison.
*
*   PORTABILITY:
*   - std::partition_point is C++11; re_std back-ports to C++98 (binary
*     search with a predicate; no language blocker).
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*   - O(log N) predicate evaluations; O(log N) iterator stepping on
*     random access, O(N) on forward.
*
* HOW TO USE
* ----------
*   Include this header for re_std::partition_point, part of re_std's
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
* path:      /include/re_std/cpp/algorithm/partition_point.hpp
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
1.  PARTITION_POINT
    ---------------
*/

#ifndef RE_STD_ALGORITHM_PARTITION_POINT_HPP
#define RE_STD_ALGORITHM_PARTITION_POINT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "../iterator/advance.hpp"          // advance
#include "../iterator/distance.hpp"         // distance


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  PARTITION_POINT
//==============================================================================

/**
 * @brief Finds the first element for which _pred does not hold, by bisection.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _pred   the predicate.
 * @pre    The range is partitioned by _pred.
 * @return that element.
 */
template<typename ForwardIt,
         typename Pred>
RE_STD_CONSTEXPR_CPP14
ForwardIt
partition_point(
    ForwardIt _first,
    ForwardIt _last,
    Pred      _pred
)
{
    typedef typename iterator_traits<
        ForwardIt>::difference_type difference_type;

    difference_type len = re_std::distance(_first,
                                           _last);
    while (len > 0)
    {
        difference_type half = len / 2;
        ForwardIt       mid  = _first;
        re_std::advance(mid,
                        half);
        if (_pred(*mid))
        {
            _first = mid;
            ++_first;
            len  -= half + 1;
        }
        else
        {
            len = half;
        }
    }

    return _first;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_PARTITION_POINT_HPP
