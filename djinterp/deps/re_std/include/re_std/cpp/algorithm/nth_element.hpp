/*******************************************************************************
* re_std [algorithm]                                             nth_element.hpp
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
*     1. Quickselect via median-of-3 + Lomuto partition; descend only
*        into the side containing _nth.
*     2. When recursion depth exceeds 2 * floor(log2(N)), fall back to
*        partial_sort-style heap selection on the current subrange,
*        which finishes in O(N log N).
*     3. Below the small-range threshold, insertion-sort the remaining
*        slice. The desired element falls into place as a side effect.
*
*   COMPLEXITY:
*   Average O(N), worst-case O(N log N) (the fallback bound). Matches
*   libstdc++/libc++ and std's complexity guarantee.
*
*   PORTABILITY:
*   - std::nth_element is C++98.
*   - NOT constexpr — std does not lift this.
*   - Requires RandomAccessIterator.
*   - Two overloads: default operator< and custom comparator.
*
*   INTERNAL HELPERS:
*   Duplicates the median-of-3, Lomuto partition, sift-down, and
*   insertion-sort helpers from sort.hpp. Cleanup: when heap primitives
*   and sort's helpers are factored out (later batch), this file should
*   share them.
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
* path:      /include/re_std/cpp/algorithm/nth_element.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
0.  INTERNAL HELPERS
    ----------------
1.  INTROSELECT DRIVER
    ------------------
2.  NTH_ELEMENT
    -----------
*/

#ifndef RE_STD_ALGORITHM_NTH_ELEMENT_HPP
#define RE_STD_ALGORITHM_NTH_ELEMENT_HPP 1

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


//==============================================================================
// 0.  INTERNAL HELPERS
//==============================================================================

/**
 * @brief Returns floor(log2(_n)): introselect's depth limit is twice it.
 *
 * @param[in] _n  the length, 1 or more.
 * @return the logarithm; 0 for 1.
 */
template<typename Distance>
inline
Distance
_nth_log2_floor_(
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

/**
 * @brief Orders *_a, *_b and *_c by _comp with swaps, so the median ends at
 *        *_b.
 *
 * @param[in] _a     the first.
 * @param[in] _b     the second.
 * @param[in] _c     the third.
 * @param[in] _comp  the ordering, a strict weak order.
 */
template<typename RandomIt,
         typename Compare>
void
_nth_median_of_3_(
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

/**
 * @brief Partitions the range around a median-of-three pivot, Lomuto's way, as
 *        sort.hpp does.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _comp   the ordering, a strict weak order.
 * @return the pivot's final place: before it every element is less, after it
 *         none is.
 */
template<typename RandomIt,
         typename Compare>
RandomIt
_nth_partition_(
    RandomIt _first,
    RandomIt _last,
    Compare  _comp
)
{
    typedef typename iterator_traits<RandomIt>::difference_type difference_type;

    difference_type len = _last - _first;
    RandomIt        mid = _first + (len / 2);
    RandomIt        hi  = _last - 1;

    _nth_median_of_3_(_first,
                      mid,
                      hi,
                      _comp);
    re_std::iter_swap(mid,
                      hi);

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
    re_std::iter_swap(i,
                      hi);

    return i;
}

/**
 * @brief Sorts a short range by insertion: introselect's base case.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _comp   the ordering, a strict weak order.
 */
template<typename RandomIt,
         typename Compare>
void
_nth_insertion_(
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

// heap-based selection fallback. Builds a max-heap of [_first, _nth+1)
// and streams the rest, replacing the heap's max whenever a smaller
// element appears. After the scan, *_nth holds the (nth - first + 1)-
// smallest element. Total O((last - first) * log(nth - first + 1)),
// strictly within O(N log N).
/**
 * @brief Sifts the element at _start down through the heap's first _length
 *        elements by _comp, until neither child is greater.
 *
 * @note    The children of index i are at 2i + 1 and 2i + 2.
 *
 * @param[in] _first   the heap's first element.
 * @param[in] _start   the index to sift.
 * @param[in] _length  the heap's length.
 * @param[in] _comp    the ordering, a strict weak order.
 */
template<typename RandomIt,
         typename Distance,
         typename Compare>
void
_nth_sift_down_(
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

/**
 * @brief Selects the nth element by a heap, introselect's fallback when it
 *        recurses too deep: a max-heap of the first nth + 1, streamed over the
 *        rest.
 *
 * @note    O((last - first) log(nth - first + 1)), within O(N log N).
 *
 * @param[in] _first  the first element.
 * @param[in] _nth    the place to settle.
 * @param[in] _last   one past the last element.
 * @param[in] _comp   the ordering, a strict weak order.
 */
template<typename RandomIt,
         typename Compare>
void
_nth_heap_select_(
    RandomIt _first,
    RandomIt _nth,
    RandomIt _last,
    Compare  _comp
)
{
    typedef typename iterator_traits<RandomIt>::difference_type difference_type;

    difference_type heap_size = (_nth - _first) + 1;
    if (heap_size <= 0)
    {
        return;
    }

    // heap covers [_first, _first + _heap_size); build max-heap
    for (difference_type i = heap_size / 2 - 1; i >= 0; --i)
    {
        _nth_sift_down_(_first,
                        i,
                        heap_size,
                        _comp);
    }

    // stream the rest: anything smaller than the heap's max evicts it
    for (RandomIt it = _first + heap_size; it != _last; ++it)
    {
        if (_comp(*it, *_first))
        {
            re_std::iter_swap(_first,
                              it);
            _nth_sift_down_(_first,
                            static_cast<difference_type>(0),
                            heap_size,
                            _comp);
        }
    }

    // the heap now contains the (_heap_size) smallest elements. The
    // root is the largest of them — exactly the element that belongs
    // at *_nth.
    re_std::iter_swap(_first,
                      _nth);

    return;
}


//==============================================================================
// 1.  INTROSELECT DRIVER
//==============================================================================

/**
 * @brief Selects the nth element by quickselect, narrowing to the side holding
 *        _nth, down to a short range sorted by insertion; past the depth limit,
 *        by a heap.
 *
 * @param[in] _first        the first element.
 * @param[in] _nth          the place to settle.
 * @param[in] _last         one past the last element.
 * @param[in] _depth_limit  the partitions left before the heap takes over.
 * @param[in] _comp         the ordering, a strict weak order.
 */
template<typename RandomIt,
         typename Compare,
         typename Distance>
void
_nth_introselect_(
    RandomIt _first,
    RandomIt _nth,
    RandomIt _last,
    Distance _depth_limit,
    Compare  _comp
)
{
    enum { NTH_SMALL_THRESHOLD = 16 };

    while ((_last - _first) > NTH_SMALL_THRESHOLD)
    {
        if (_depth_limit == 0)
        {
            _nth_heap_select_(_first,
                              _nth,
                              _last,
                              _comp);

            return;
        }

        --_depth_limit;

        RandomIt cut = _nth_partition_(_first,
                                       _last,
                                       _comp);

        if (cut == _nth)
        {
            return;
        }

        if (cut < _nth)
        {
            _first = cut + 1;
        }
        else
        {
            _last = cut;
        }
    }

    _nth_insertion_(_first,
                    _last,
                    _comp);

    return;
}


//==============================================================================
// 2.  NTH_ELEMENT
//==============================================================================

/**
 * @brief Settles *_nth as if the range were sorted by _comp, by introselect.
 *
 * @param[in] _first  the first element.
 * @param[in] _nth    the place to settle.
 * @param[in] _last   one past the last element.
 * @param[in] _comp   the ordering, a strict weak order.
 * @post   After it, *_nth is the element a sort would put there, nothing before
 *         it is greater and nothing after it is less.
 */
template<typename RandomIt,
         typename Compare>
void
nth_element(
    RandomIt _first,
    RandomIt _nth,
    RandomIt _last,
    Compare  _comp
)
{
    typedef typename iterator_traits<RandomIt>::difference_type difference_type;

    if ( (_first == _last) ||
         (_nth   == _last) )
    {
        return;
    }

    difference_type len         = _last - _first;
    difference_type depth_limit = static_cast<difference_type>(2) *
                                  _nth_log2_floor_(len);

    _nth_introselect_(_first,
                      _nth,
                      _last,
                      depth_limit,
                      _comp);

    return;
}

/**
 * @brief Settles *_nth as if the range were sorted by operator<; as above, with
 *        re_std::less<value_type>().
 *
 * @param[in] _first  the first element.
 * @param[in] _nth    the place to settle.
 * @param[in] _last   one past the last element.
 * @post   After it, *_nth is the element a sort would put there, nothing before
 *         it is greater and nothing after it is less.
 */
template<typename RandomIt>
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
