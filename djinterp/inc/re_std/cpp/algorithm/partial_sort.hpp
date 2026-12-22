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
*     2. For each it in [_middle, _last): if *it < heap_top, swap and
*        sift-down.
*     3. sort_heap on [_first, _middle): O(k log k).
*   The heap's max stays at *_first throughout; the invariant after the
*   scan is "the heap contains the k smallest elements seen, with the
*   k-th smallest at the root".
*
*   PORTABILITY:
*   - std::partial_sort is C++98.
*   - NOT constexpr — std does not lift this through C++26.
*   - Requires RandomAccessIterator.
*   - Two overloads: default operator< and custom comparator.
*
*   INTERNAL HELPERS:
*   Inlines _partial_sift_down_ here rather than calling the public
*   heap primitives (which ship in a later batch). Duplicates the same
*   helper that sort.hpp uses. When make_heap/sort_heap land this file
*   should refactor.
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
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
0.  INTERNAL
    --------
1.  PARTIAL_SORT
    ------------
*/

#ifndef RE_STD_ALGORITHM_PARTIAL_SORT_HPP
#define RE_STD_ALGORITHM_PARTIAL_SORT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "./iter_swap.hpp"                  // iter_swap
#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "../functional/less.hpp"           // less


namespace re_std
{


//==============================================================================
// 0.  INTERNAL
//==============================================================================

// _partial_sift_down_
//   function: max-heap sift-down. Same shape as sort.hpp's _sort_sift_down_;
// duplicated to keep the two files independent until heap primitives
// ship publicly.
template<typename RandomIt,
         typename Distance,
         typename Compare>
void
_partial_sift_down_(
    RandomIt _first,
    Distance _start,
    Distance _length,
    Compare  _comp
)
{
    Distance parent = _start;
    while (true)
    {
        Distance child = static_cast<Distance>(2 * parent + 1);
        if (child >= _length)
        {
            break;
        }

        if ( ((child + 1) < _length) &&
             _comp(*(_first + child), *(_first + child + 1)) )
        {
            ++child;
        }

        if (!_comp(*(_first + parent), *(_first + child)))
        {
            break;
        }

        re_std::iter_swap(_first + parent,
                          _first + child);
        parent = child;
    }

    return;
}


//==============================================================================
// 1.  PARTIAL_SORT
//==============================================================================

// partial_sort (comparator)
//   function: arranges the smallest k = _middle - _first elements of
// [_first, _last) at the front in sorted order; [_middle, _last)
// retains the rest in unspecified order. Per _comp.
template<typename RandomIt,
         typename Compare>
void
partial_sort(
    RandomIt _first,
    RandomIt _middle,
    RandomIt _last,
    Compare  _comp
)
{
    typedef typename iterator_traits<RandomIt>::difference_type difference_type;

    difference_type k = _middle - _first;
    if (k < 2)
    {
        // k == 0: trivial
        // k == 1: scan for the minimum and place at *_first
        if ( (k == 1) &&
             (_first != _last) )
        {
            RandomIt min = _first;
            for (RandomIt it = _first + 1; it != _last; ++it)
            {
                if (_comp(*it, *min))
                {
                    min = it;
                }
            }
            re_std::iter_swap(_first,
                              min);
        }

        return;
    }

    // 1. build a max-heap of [_first, _middle)
    for (difference_type i = k / 2 - 1; i >= 0; --i)
    {
        _partial_sift_down_(_first,
                            i,
                            k,
                            _comp);
    }

    // 2. for each element of [_middle, _last): if it is smaller than
    //    the heap's max, evict the max and sift the new value down
    for (RandomIt it = _middle; it != _last; ++it)
    {
        if (_comp(*it, *_first))
        {
            re_std::iter_swap(_first,
                              it);
            _partial_sift_down_(_first,
                                static_cast<difference_type>(0),
                                k,
                                _comp);
        }
    }

    // 3. sort_heap on [_first, _middle): repeatedly extract the max
    //    to the end of the shrinking heap
    for (difference_type i = k - 1; i > 0; --i)
    {
        re_std::iter_swap(_first,
                          _first + i);
        _partial_sift_down_(_first,
                            static_cast<difference_type>(0),
                            i,
                            _comp);
    }

    return;
}

// partial_sort (default operator<)
//   function: as above with re_std::less<value_type>().
template<typename RandomIt>
void
partial_sort(
    RandomIt _first,
    RandomIt _middle,
    RandomIt _last
)
{
    typedef typename iterator_traits<RandomIt>::value_type value_type;
    partial_sort(_first,
                 _middle,
                 _last,
                 re_std::less<value_type>());

    return;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_PARTIAL_SORT_HPP
