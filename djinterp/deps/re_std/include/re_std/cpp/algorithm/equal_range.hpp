/*******************************************************************************
* re_std [algorithm]                                             equal_range.hpp
*
* equal_range algorithm header:
*   Returns a pair (lower_bound, upper_bound) bounding the subrange of
* [_first, _last) consisting of elements equivalent to _value (per
* operator< or _comp). The returned subrange [first.lo, first.hi) is
* the half-open range of elements that compare equivalent to _value.
*
*   PORTABILITY:
*   - std::equal_range is C++98.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*   - The classical implementation drops out of the binary search on
*     the first probe whose value is neither less than nor greater than
*     _value, then runs lower_bound on the left half and upper_bound on
*     the right half — total O(log N), strictly fewer comparisons than
*     calling lower_bound + upper_bound separately.
*   - Two overloads: default operator< and custom comparator.
*
* HOW TO USE
* ----------
*   Include this header for re_std::equal_range, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/equal_range.hpp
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
1.  EQUAL_RANGE (DEFAULT operator<)
    -------------------------------
2.  EQUAL_RANGE (COMPARATOR)
    ------------------------
*/

#ifndef RE_STD_ALGORITHM_EQUAL_RANGE_HPP
#define RE_STD_ALGORITHM_EQUAL_RANGE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "./lower_bound.hpp"                // lower_bound
#include "./upper_bound.hpp"                // upper_bound
#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "../iterator/advance.hpp"          // advance
#include "../iterator/distance.hpp"         // distance
#include "../utility/pair.hpp"              // pair


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  EQUAL_RANGE (DEFAULT operator<)
//==============================================================================

/**
 * @brief Finds the run of elements equivalent to _value by operator<.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _value  the value.
 * @pre    The range is partitioned by _value.
 * @return pair(lower_bound, upper_bound) for _value.
 */
template<typename ForwardIt,
         typename Type>
RE_STD_CONSTEXPR_CPP14
pair<ForwardIt, ForwardIt>
equal_range(
    ForwardIt   _first,
    ForwardIt   _last,
    const Type& _value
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

        if (*mid < _value)
        {
            _first = mid;
            ++_first;
            len  -= half + 1;
        }
        else if (_value < *mid)
        {
            len = half;
        }
        else
        {
            // *_mid equivalent to _value; pivot to two bounded scans
            ForwardIt left_end = _first;
            re_std::advance(left_end,
                            half);
            ForwardIt lo = re_std::lower_bound(_first,
                                               left_end,
                                               _value);

            ForwardIt right_begin = mid;
            ++right_begin;
            ForwardIt right_end = _first;
            re_std::advance(right_end,
                            len);
            ForwardIt hi = re_std::upper_bound(right_begin, right_end,
                                               _value);

            return pair<ForwardIt, ForwardIt>(lo,
                                              hi);
        }
    }

    return pair<ForwardIt, ForwardIt>(_first,
                                      _first);
}


//==============================================================================
// 2.  EQUAL_RANGE (COMPARATOR)
//==============================================================================

/**
 * @brief Finds the run of elements equivalent to _value by _comp.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _value  the value.
 * @param[in] _comp   the ordering, a strict weak order.
 * @pre    The range is partitioned by _value under _comp.
 * @return pair(lower_bound, upper_bound) for _value.
 */
template<typename ForwardIt,
         typename Type,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
pair<ForwardIt, ForwardIt>
equal_range(
    ForwardIt   _first,
    ForwardIt   _last,
    const Type& _value,
    Compare     _comp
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

        if (_comp(*mid, _value))
        {
            _first = mid;
            ++_first;
            len  -= half + 1;
        }
        else if (_comp(_value, *mid))
        {
            len = half;
        }
        else
        {
            ForwardIt left_end = _first;
            re_std::advance(left_end,
                            half);
            ForwardIt lo = re_std::lower_bound(_first, left_end,
                                               _value, _comp);

            ForwardIt right_begin = mid;
            ++right_begin;
            ForwardIt right_end = _first;
            re_std::advance(right_end,
                            len);
            ForwardIt hi = re_std::upper_bound(right_begin, right_end,
                                               _value, _comp);

            return pair<ForwardIt, ForwardIt>(lo,
                                              hi);
        }
    }

    return pair<ForwardIt, ForwardIt>(_first,
                                      _first);
}

}  // re_std


#endif  // RE_STD_ALGORITHM_EQUAL_RANGE_HPP
