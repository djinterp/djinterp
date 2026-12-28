/*******************************************************************************
* djinterp [re_std]                                             partial_sort.hpp
*
* partial_sort algorithm header:
*   Rearranges [_first, _last) so that the smallest (_middle - _first)
* elements end up at the front of the range in sorted order; the
* remaining [_middle, _last) is left in unspecified order. Per
* operator< or _comp.
*
*   ALGORITHM:
*   Heap-based, O(N log k) where k = _middle - _first:
*     1. Make a max-heap of [_first, _middle).
*     2. For each it in [_middle, _last): if *it < heap_top, exchange the
*        two and sift down.
*     3. sort_heap on [_first, _middle): O(k log k).
*   The heap's max stays at *_first throughout; the invariant after the
*   scan is "the heap contains the k smallest elements seen, with the
*   k-th smallest at the root".
*
*   PORTABILITY:
*   - std::partial_sort is C++98.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*   - Requires RandomAccessIterator.
*   - Two overloads: default operator< and custom comparator.
*
*   INTERNAL HELPERS:
*   make_heap and sort_heap, and _heap_sift_down_ of heap_sift.hpp for an
*   element that takes the place of the greatest.
*
* HOW TO USE
* ----------
*   Include this header for re_std::partial_sort, part of re_std's <algorithm>.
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
* path:      /inc/re_std/cpp/algorithm/partial_sort.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PARTIAL_SORT (COMPARATOR FORM)
    ------------------------------
2.  PARTIAL_SORT (DEFAULT FORM)
    ---------------------------
*/

#ifndef RE_STD_ALGORITHM_PARTIAL_SORT_HPP
#define RE_STD_ALGORITHM_PARTIAL_SORT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "./heap_sift.hpp"                  // _heap_sift_down_, _heap_sift_up_
#include "./make_heap.hpp"                  // make_heap
#include "./sort_heap.hpp"                  // sort_heap
#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "../functional/less.hpp"           // less
#include "../utility/moved.hpp"             // moved


namespace re_std
{


//==============================================================================
// 1.  PARTIAL_SORT (COMPARATOR FORM)
//==============================================================================

/**
 * @brief Puts the first _middle - _first elements that a sort by _comp would
 *        give in their places, and the others after them in no order that is
 *        said; O(N log K).
 *
 * @param[in] _first   the first element.
 * @param[in] _middle  one past the place of the last that is wanted.
 * @param[in] _last    one past the last element.
 * @param[in] _comp    whether one comes before another.
 */
template<typename RandomIt,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
void
partial_sort(
    RandomIt _first,
    RandomIt _middle,
    RandomIt _last,
    Compare  _comp
)
{
    typedef typename iterator_traits<RandomIt>::difference_type difference_type;
    typedef typename iterator_traits<RandomIt>::value_type      value_type;

    const difference_type length = _middle - _first;
    if (length == 0)
    {
        return;
    }

    // a heap of the least that were seen, the greatest of them on top
    re_std::make_heap(_first, _middle, _comp);
    for (RandomIt at = _middle; at != _last; ++at)
    {
        if (_comp(*at, *_first))
        {
            value_type value = internal::moved(*at);

            *at = internal::moved(*_first);
            _heap_sift_down_(_first,
                             static_cast<difference_type>(0),
                             length,
                             value,
                             _comp);
        }
    }
    re_std::sort_heap(_first, _middle, _comp);

    return;
}


//==============================================================================
// 2.  PARTIAL_SORT (DEFAULT FORM)
//==============================================================================

/**
 * @brief Puts the first _middle - _first elements that a sort by operator<
 *        would give in their places.
 *
 * @param[in] _first   the first element.
 * @param[in] _middle  one past the place of the last that is wanted.
 * @param[in] _last    one past the last element.
 */
template<typename RandomIt>
RE_STD_CONSTEXPR_CPP14
void
partial_sort(
    RandomIt _first,
    RandomIt _middle,
    RandomIt _last
)
{
    typedef typename iterator_traits<RandomIt>::value_type value_type;

    re_std::partial_sort(_first,
                         _middle,
                         _last,
                         re_std::less<value_type>());

    return;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_PARTIAL_SORT_HPP
