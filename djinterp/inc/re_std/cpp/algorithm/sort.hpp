/*******************************************************************************
* djinterp [re_std]                                                     sort.hpp
*
* sort algorithm header:
*   Sorts the elements of [_first, _last) in non-descending order per
* operator< (or _comp). Unstable (equal elements may be reordered).
* Average and worst-case complexity O(N log N).
*
*   ALGORITHM:
*   Introsort, per Musser, "Introspective Sorting and Selection
* Algorithms", Software: Practice and Experience 27(8), 1997.
*   Three components:
*     1. Quicksort, with median-of-3 pivot and Lomuto partition.
*     2. When recursion depth exceeds 2 * floor(log2(N)), abandons the
*        current subrange to heapsort. Guarantees O(N log N) worst-case
*        without sacrificing the quicksort fast path on typical input.
*     3. When the active subrange falls below a small-size threshold
*        (16), defers to insertion sort. Reduces constant factor for
*        the dense bottom of the recursion tree.
*   Tail-recursion is eliminated on the larger partition half; the
* explicit recursive call is on the smaller side, bounding stack depth
* at O(log N).
*
*   PORTABILITY:
*   - std::sort is C++98.
*   - NOT constexpr — std does not lift this through C++26 either.
*   - C++11+ uses move semantics for the insertion-sort element shifts;
*     C++98 uses copy (gated on RE_STD_LANG_HAS_RVALUE_REFERENCES).
*   - Requires RandomAccessIterator.
*   - Two overloads: default operator< and custom comparator.
*
*   INTERNAL HELPERS:
*   The heapsort fallback inlines _sort_sift_down_ and _sort_heap_sort_
*   here rather than depending on the public make_heap/sort_heap (which
*   ship in a later batch). Once those land this file should call
*   re_std::sort_heap(first, last, comp) and remove the duplicates.
*
* HOW TO USE
* ----------
*   Include this header for re_std::sort, part of re_std's <algorithm>.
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
* path:      /inc/re_std/cpp/algorithm/sort.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
0.  INTERNAL HELPERS
    ----------------
1.  SORT
    ----
*/

#ifndef RE_STD_ALGORITHM_SORT_HPP
#define RE_STD_ALGORITHM_SORT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "./iter_swap.hpp"                  // iter_swap
#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "../functional/less.hpp"           // less
#if RE_STD_LANG_HAS_RVALUE_REFERENCES
    #include "../utility/move.hpp"  // move
#endif


namespace re_std
{
//   opened here 2026-08-25. This file previously began its namespaced
// content without opening re_std, so everything above the first closing
// brace lived at GLOBAL SCOPE, and that brace closed a namespace never
// opened.


//==============================================================================
// 0.  INTERNAL HELPERS
//==============================================================================

// _sort_log2_floor_
//   function: integer floor(log2(_n)) for _n >= 1. Returns 0 for _n == 1.
template<typename Distance>
inline
Distance
_sort_log2_floor_(
    Distance _n
)
{
    Distance r = 0;
    while (_n >= 2)
    {
        ++r;
        _n /= 2;
    }

    return r;
}

// _sort_insertion_
//   function: insertion sort on [_first, _last). Used as the bottom-of-recursion
// fallback in introsort. Stable on its own (the stability is incidental
// and not contractually exposed by sort).
template<typename RandomIt,
         typename Compare>
void
_sort_insertion_(
    RandomIt _first,
    RandomIt _last,
    Compare  _comp
)
{
    typedef typename iterator_traits<RandomIt>::value_type value_type;

    if (_first == _last)
    {
        return;
    }

    RandomIt i = _first;
    ++i;
    for (; i != _last; ++i)
    {
#if RE_STD_LANG_HAS_RVALUE_REFERENCES
        value_type value = re_std::move(*i);
#else
        value_type value = *i;
#endif

        RandomIt j = i;
        while (j != _first)
        {
            RandomIt prev = j;
            --prev;
            if (!_comp(value, *prev))
            {
                break;
            }
#if RE_STD_LANG_HAS_RVALUE_REFERENCES
            *j = re_std::move(*prev);
#else
            *j = *prev;
#endif
            j = prev;
        }

#if RE_STD_LANG_HAS_RVALUE_REFERENCES
        *j = re_std::move(value);
#else
        *j = value;
#endif

    }

    return;
}

// _sort_sift_down_
//   function: max-heap sift-down on [_first, _first + _length) per _comp. Sifts
// the element at index _start downward to restore the heap property.
// Children of index i are at 2i + 1 and 2i + 2.
template<typename RandomIt,
         typename Distance,
         typename Compare>
void
_sort_sift_down_(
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

        // pick the larger child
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

// _sort_heap_sort_
//   function: heapsort on [_first, _last). Used as the recursion-depth-exceeded
// fallback in introsort. O(N log N) worst case.
template<typename RandomIt,
         typename Compare>
void
_sort_heap_sort_(
    RandomIt _first,
    RandomIt _last,
    Compare  _comp
)
{
    typedef typename iterator_traits<RandomIt>::difference_type difference_type;

    difference_type length = _last - _first;
    if (length < 2)
    {
        return;
    }

    // build the max-heap bottom-up
    for (difference_type i = length / 2 - 1; i >= 0; --i)
    {
        _sort_sift_down_(_first,
                         i,
                         length,
                         _comp);
    }

    // sort: repeatedly move max to the end and shrink the heap
    for (difference_type i = length - 1; i > 0; --i)
    {
        re_std::iter_swap(_first,
                          _first + i);
        _sort_sift_down_(_first,
                         static_cast<difference_type>(0),
                         i,
                         _comp);
    }

    return;
}

// _sort_median_of_3_
//   function: sorts {*_a, *_b, *_c} via two-element swaps so that *_a <= *_b <=
// *_c per _comp. The median ends up at *_b.
template<typename RandomIt,
         typename Compare>
void
_sort_median_of_3_(
    RandomIt _a,
    RandomIt _b,
    RandomIt _c,
    Compare  _comp
)
{
    if (_comp(*_b, *_a))
    {
        re_std::iter_swap(_a,
                          _b);
    }

    if (_comp(*_c, *_a))
    {
        re_std::iter_swap(_a,
                          _c);
    }

    if (_comp(*_c, *_b))
    {
        re_std::iter_swap(_b,
                          _c);
    }

    return;
}

// _sort_partition_
//   function: Lomuto partition with median-of-3 pivot selection. Picks the
// median of {*_first, *(_first + N/2), *(_last - 1)} as the pivot,
// moves it to the end of the range, partitions in-place, and returns
// the final iterator position of the pivot. After return, every
// element in [_first, ret) compares less than *ret, and every element
// in [ret + 1, _last) is not less.
template<typename RandomIt,
         typename Compare>
RandomIt
_sort_partition_(
    RandomIt _first,
    RandomIt _last,
    Compare  _comp
)
{
    typedef typename iterator_traits<RandomIt>::difference_type difference_type;

    difference_type len = _last - _first;
    RandomIt        mid = _first + (len / 2);
    RandomIt        hi  = _last - 1;

    // sort {first, mid, hi} so that the median lives at *_mid
    _sort_median_of_3_(_first,
                       mid,
                       hi,
                       _comp);

    // move the pivot to *_hi so Lomuto can use it as a fixed reference
    re_std::iter_swap(mid,
                      hi);

    // Lomuto: i tracks the boundary "[_first, i) contains all less-than-pivot
    // elements seen so far". For each j in [_first, _hi), if *_j < pivot,
    // place it at *_i and advance i.
    RandomIt i = _first;
    for (RandomIt j = _first; j != hi; ++j)
    {
        if (_comp(*j, *hi))
        {
            re_std::iter_swap(i,
                              j);
            ++i;
        }
    }

    // place pivot at *_i (its final sorted position)
    re_std::iter_swap(i,
                      hi);

    return i;
}

// _sort_introsort_loop_
//   the main introsort driver. Quicksorts down to the small-range
// threshold, dropping to heapsort if recursion depth is exhausted.
// Tail-recurses on the larger side to keep stack depth O(log N).
template<typename RandomIt,
         typename Compare,
         typename Distance>
void
_sort_introsort_loop_(
    RandomIt _first,
    RandomIt _last,
    Distance _depth_limit,
    Compare  _comp
)
{
    // small-range threshold below which insertion sort wins on
    // constant factor. 16 matches libstdc++/libc++.
    enum { SORT_SMALL_THRESHOLD = 16 };

    while ((_last - _first) > SORT_SMALL_THRESHOLD)
    {
        if (_depth_limit == 0)
        {
            // recursion limit hit; finish this range with heapsort
            _sort_heap_sort_(_first,
                             _last,
                             _comp);

            return;
        }

        --_depth_limit;

        RandomIt cut = _sort_partition_(_first,
                                        _last,
                                        _comp);

        // recurse on the smaller half, iterate on the larger half
        if ((cut - _first) < (_last - cut))
        {
            _sort_introsort_loop_(_first,
                                  cut,
                                  _depth_limit,
                                  _comp);
            _first = cut + 1;  // skip the pivot (already final)
        }
        else
        {
            _sort_introsort_loop_(cut + 1,
                                  _last,
                                  _depth_limit,
                                  _comp);
            _last = cut;
        }
    }

    // tail: insertion sort cleans up the remaining short range(s)
    _sort_insertion_(_first,
                     _last,
                     _comp);

    return;
}

}  // re_std


//==============================================================================
// 1.  SORT
//==============================================================================

namespace re_std
{

// sort (comparator)
//   function: sorts [_first, _last) into non-descending order per
// _comp. Unstable.
template<typename RandomIt,
         typename Compare>
void
sort(
    RandomIt _first,
    RandomIt _last,
    Compare  _comp
)
{
    typedef typename iterator_traits<RandomIt>::difference_type difference_type;

    difference_type len = _last - _first;
    if (len < 2)
    {
        return;
    }

    // depth limit = 2 * floor(log2(N)); per Musser's recommendation
    difference_type depth_limit = static_cast<difference_type>(2) *
                                  _sort_log2_floor_(len);

    _sort_introsort_loop_(_first,
                          _last,
                          depth_limit,
                          _comp);

    return;
}

// sort (default operator<)
//   function: sorts [_first, _last) per operator<. Equivalent to
// calling the comparator overload with re_std::less<value_type>().
template<typename RandomIt>
void
sort(
    RandomIt _first,
    RandomIt _last
)
{
    typedef typename iterator_traits<RandomIt>::value_type value_type;
    sort(_first,
         _last,
         re_std::less<value_type>());

    return;
}

}  // re_std   (added 2026-08-25 - was never closed)


#endif  // RE_STD_ALGORITHM_SORT_HPP
