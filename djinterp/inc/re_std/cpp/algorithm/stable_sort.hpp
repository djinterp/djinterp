/*******************************************************************************
* djinterp [re_std]                                              stable_sort.hpp
*
* stable_sort algorithm header:
*   Sorts the elements of [_first, _last) in non-descending order per
* operator< (or _comp). STABLE: elements that compare equivalent retain
* their original relative order. O(N log^2 N) worst case.
*
*   ALGORITHM:
*   Bottom-up merge sort with in-place no-buffer merge. The bottom level
* uses insertion sort on blocks of 16 (stable). Successive passes double
* the merged block size until the entire range is one sorted block.
*   The merge step is the classical "no-buffer" merge from Knuth, TAOCP
* 5.2.4 (also documented in [Stepanov & McJones, "Elements of
* Programming"] and implemented as libstdc++'s
* __merge_without_buffer):
*     1. If either half is empty, done.
*     2. If both halves have one element each, swap if needed.
*     3. Otherwise: cut the larger half at its midpoint, binary-search
*        the mirror position in the smaller half, rotate the four
*        sub-segments to bring the pivot value into place, recurse on
*        the two halves.
*   The binary searches use lower_bound semantics (for right-side
* elements probed into the left half via upper_bound, and left-side
* elements probed into the right half via lower_bound) to preserve
* stability: equal right-side elements end up AFTER equal left-side
* elements in the merged output.
*
*   COMPLEXITY:
*   The in-place merge is O((n1 + n2) * log(min(n1, n2))) — strictly
* worse than the O(n1 + n2) buffered merge that std::stable_sort uses
* when allocation succeeds. Net: O(N log^2 N) versus the buffered
* O(N log N). re_std accepts the trade for allocator independence.
*
*   PORTABILITY:
*   - std::stable_sort is C++98.
*   - constexpr in std from C++26 (P2562); re_std lifts to C++14.
*   - C++11+ uses move semantics in the insertion-sort base; C++98
*     uses copy.
*   - Requires RandomAccessIterator.
*   - Two overloads: default operator< and custom comparator.
*
*   INTERNAL HELPERS:
*   The insertion sort is sort.hpp's, the merge is inplace_merge.
*
* HOW TO USE
* ----------
*   Include this header for re_std::stable_sort, part of re_std's <algorithm>.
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
* path:      /inc/re_std/cpp/algorithm/stable_sort.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  STABLE_SORT (COMPARATOR FORM)
    -----------------------------
2.  STABLE_SORT (DEFAULT FORM)
    --------------------------
*/

#ifndef RE_STD_ALGORITHM_STABLE_SORT_HPP
#define RE_STD_ALGORITHM_STABLE_SORT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "./inplace_merge.hpp"              // inplace_merge
#include "./sort.hpp"                       // _sort_insertion_
#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "../functional/less.hpp"           // less


namespace re_std
{


//==============================================================================
// 1.  STABLE_SORT (COMPARATOR FORM)
//==============================================================================

/**
 * @brief Sorts the range by _comp, stably and without memory: blocks of 16 by
 *        insertion, and then merges; O(N log^2 N).
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _comp   whether one comes before another.
 */
template<typename RandomIt,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
void
stable_sort(
    RandomIt _first,
    RandomIt _last,
    Compare  _comp
)
{
    typedef typename iterator_traits<RandomIt>::difference_type difference_type;

    const difference_type length = _last - _first;
    difference_type       block  = 16;
    for (difference_type at = 0; at < length;)
    {
        const difference_type end = ((length - at) > block)
                                    ? static_cast<difference_type>(at + block)
                                    : length;

        _sort_insertion_(_first + at, _first + end, _comp);
        at = end;
    }

    while (block < length)
    {
        for (difference_type at = 0; (length - at) > block;)
        {
            const difference_type middle = static_cast<difference_type>(
                at + block);
            const difference_type end    =
                ((length - middle) > block)
                ? static_cast<difference_type>(middle + block)
                : length;

            re_std::inplace_merge(_first + at,
                                  _first + middle,
                                  _first + end,
                                  _comp);
            at = end;
        }

        // twice as long, where that is still a number of the type
        block = (block < (length - block))
                ? static_cast<difference_type>(2 * block)
                : length;
    }

    return;
}


//==============================================================================
// 2.  STABLE_SORT (DEFAULT FORM)
//==============================================================================

/**
 * @brief Sorts the range by operator<, stably and without memory.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 */
template<typename RandomIt>
RE_STD_CONSTEXPR_CPP14
void
stable_sort(
    RandomIt _first,
    RandomIt _last
)
{
    typedef typename iterator_traits<RandomIt>::value_type value_type;

    re_std::stable_sort(_first,
                        _last,
                        re_std::less<value_type>());

    return;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_STABLE_SORT_HPP
