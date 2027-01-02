/*******************************************************************************
* djinterp [re_std]                                              nth_element.hpp
*
* nth_element algorithm header:
*   Partially-sorts [_first, _last) such that the element at _nth is
* the one that would be there in a fully-sorted range, every element
* in [_first, _nth) is not greater than *_nth, and every element in
* [_nth, _last) is not less. The internal order within each side is
* unspecified.
*
*   ALGORITHM:
*   Introselect, per Musser's introspective approach:
*     1. Quickselect via median-of-3 + Hoare partition; descend only
*        into the side containing _nth.
*     2. When recursion depth exceeds 2 * floor(log2(N)), sort the
*        current subrange by a heap, which finishes in O(N log N).
*     3. Below the small-range threshold, insertion-sort the remaining
*        slice. The desired element falls into place as a side effect.
*
*   COMPLEXITY:
*   Average O(N), worst-case O(N log N) (the fallback bound). Matches
*   libstdc++/libc++ and std's complexity guarantee.
*
*   PORTABILITY:
*   - std::nth_element is C++98.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*   - Requires RandomAccessIterator.
*   - Two overloads: default operator< and custom comparator.
*
*   INTERNAL HELPERS:
*   The partition and the insertion sort are sort.hpp's, the heap is
*   make_heap's and sort_heap's.
*
* HOW TO USE
* ----------
*   Include this header for re_std::nth_element, part of re_std's <algorithm>.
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
* path:      /inc/re_std/cpp/algorithm/nth_element.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  NTH_ELEMENT (COMPARATOR FORM)
    -----------------------------
2.  NTH_ELEMENT (DEFAULT FORM)
    --------------------------
*/

#ifndef RE_STD_ALGORITHM_NTH_ELEMENT_HPP
#define RE_STD_ALGORITHM_NTH_ELEMENT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "./make_heap.hpp"         // make_heap
#include "./sort_heap.hpp"         // sort_heap
#include "./sort.hpp"              // _sort_partition_, _sort_insertion_
#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "../functional/less.hpp"  // less


namespace re_std
{


//==============================================================================
// 1.  NTH_ELEMENT (COMPARATOR FORM)
//==============================================================================

/**
 * @brief Puts at _nth the element that a sort by _comp would put there, with
 *        none after it that comes before one that precedes it; O(N) on the
 *        average, O(N log N) at worst.
 *
 * @param[in] _first  the first element.
 * @param[in] _nth    the place.
 * @param[in] _last   one past the last element.
 * @param[in] _comp   whether one comes before another.
 */
template<typename RandomIt,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
void
nth_element(
    RandomIt _first,
    RandomIt _nth,
    RandomIt _last,
    Compare  _comp
)
{
    typedef typename iterator_traits<RandomIt>::difference_type difference_type;

    if (_nth == _last)
    {
        return;
    }

    difference_type depth_limit = static_cast<difference_type>(
        2 * _sort_log2_floor_(static_cast<difference_type>(_last - _first)));
    while ((_last - _first) > 16)
    {
        if (depth_limit == 0)
        {
            re_std::make_heap(_first, _last, _comp);
            re_std::sort_heap(_first, _last, _comp);

            return;
        }
        --depth_limit;

        // the side that has the place is all that is left to do
        const RandomIt cut = _sort_partition_(_first, _last, _comp);
        if (_nth < cut)
        {
            _last = cut;
        }
        else
        {
            _first = cut;
        }
    }
    _sort_insertion_(_first, _last, _comp);

    return;
}


//==============================================================================
// 2.  NTH_ELEMENT (DEFAULT FORM)
//==============================================================================

/**
 * @brief Puts at _nth the element that a sort by operator< would put there,
 *        with none after it that is less than one that precedes it.
 *
 * @param[in] _first  the first element.
 * @param[in] _nth    the place.
 * @param[in] _last   one past the last element.
 */
template<typename RandomIt>
RE_STD_CONSTEXPR_CPP14
void
nth_element(
    RandomIt _first,
    RandomIt _nth,
    RandomIt _last
)
{
    typedef typename iterator_traits<RandomIt>::value_type value_type;

    re_std::nth_element(_first,
                        _nth,
                        _last,
                        re_std::less<value_type>());

    return;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_NTH_ELEMENT_HPP
