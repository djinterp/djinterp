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
*     1. Quicksort, with median-of-3 pivot and Hoare partition.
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
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*   - C++11+ moves the elements, C++98 copies them (internal::moved).
*   - Requires RandomAccessIterator.
*   - Two overloads: default operator< and custom comparator.
*
*   INTERNAL HELPERS:
*   The heapsort fallback is make_heap and sort_heap. nth_element divides
*   by the same _sort_partition_, and stable_sort begins with the same
*   _sort_insertion_.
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
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL: LOG2
    --------------
2.  INTERNAL: INSERTION SORT
    ------------------------
3.  INTERNAL: PARTITION
    -------------------
4.  INTERNAL: INTROSORT
    -------------------
5.  SORT (COMPARATOR FORM)
    ----------------------
6.  SORT (DEFAULT FORM)
    -------------------
*/

#ifndef RE_STD_ALGORITHM_SORT_HPP
#define RE_STD_ALGORITHM_SORT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "./iter_swap.hpp"                  // iter_swap
#include "./make_heap.hpp"                  // make_heap
#include "./sort_heap.hpp"                  // sort_heap
#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "../functional/less.hpp"           // less
#include "../utility/moved.hpp"             // moved


namespace re_std
{


//==============================================================================
// 1.  INTERNAL: LOG2
//==============================================================================

/**
 * @brief Gives the floor of the logarithm of a number to the base 2.
 *
 * @param[in] _n  the number, 1 at least.
 * @return it.
 */
template<typename Distance>
RE_STD_CONSTEXPR_CPP14
Distance
_sort_log2_floor_(
    Distance _n
)
{
    Distance result = 0;

    for (; _n >= 2; _n = static_cast<Distance>(_n / 2))
    {
        ++result;
    }

    return result;
}


//==============================================================================
// 2.  INTERNAL: INSERTION SORT
//==============================================================================

/**
 * @brief Sorts by putting each element where it belongs among those before it;
 *        O(N^2), and quick for a few. What is equal stays in its order.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _comp   whether one comes before another.
 */
template<typename RandomIt,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
void
_sort_insertion_(
    RandomIt _first,
    RandomIt _last,
    Compare& _comp
)
{
    typedef typename iterator_traits<RandomIt>::value_type value_type;

    if (_first == _last)
    {
        return;
    }

    for (RandomIt i = _first + 1; i != _last; ++i)
    {
        value_type value = internal::moved(*i);
        RandomIt   j     = i;

        while (j != _first)
        {
            const RandomIt before = j - 1;

            if (!_comp(value, *before))
            {
                break;
            }
            *j = internal::moved(*before);
            j  = before;
        }
        *j = internal::moved(value);
    }

    return;
}


//==============================================================================
// 3.  INTERNAL: PARTITION
//==============================================================================

/**
 * @brief Finds the middle one of three elements, by _comp.
 *
 * @param[in] _a     the one.
 * @param[in] _b     another.
 * @param[in] _c     the third.
 * @param[in] _comp  whether one comes before another.
 * @return the iterator of the three that is at it.
 */
template<typename RandomIt,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
RandomIt
_sort_middle_of_3_(
    RandomIt _a,
    RandomIt _b,
    RandomIt _c,
    Compare& _comp
)
{
    if (_comp(*_a, *_b))
    {
        return _comp(*_b, *_c) ? _b : (_comp(*_a, *_c) ? _c : _a);
    }

    return _comp(*_a, *_c) ? _a : (_comp(*_b, *_c) ? _c : _b);
}

/**
 * @brief Finds an element that a range is divided by: the middle one of three,
 *        or, where there are many, of the middle ones of three times three (J.
 *        W. Tukey's ninther).
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _comp   whether one comes before another.
 * @return an iterator at it.
 */
template<typename RandomIt,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
RandomIt
_sort_pivot_(
    RandomIt _first,
    RandomIt _last,
    Compare& _comp
)
{
    typedef typename iterator_traits<RandomIt>::difference_type difference_type;

    const difference_type length = _last - _first;
    const RandomIt        middle = _first + (length / 2);
    const RandomIt        end    = _last - 1;

    if (length <= 128)
    {
        return _sort_middle_of_3_<RandomIt,
                                  Compare>(_first, middle, end, _comp);
    }

    const difference_type step = static_cast<difference_type>(length / 8);

    return _sort_middle_of_3_<RandomIt, Compare>(
        _sort_middle_of_3_<RandomIt, Compare>(_first,
                                              _first + step,
                                              _first + (2 * step),
                                              _comp),
        _sort_middle_of_3_<RandomIt, Compare>(middle - step,
                                              middle,
                                              middle + step,
                                              _comp),
        _sort_middle_of_3_<RandomIt, Compare>(end - (2 * step),
                                              end - step,
                                              end,
                                              _comp),
        _comp);
}

/**
 * @brief Divides the range from both ends (C. A. R. Hoare), so that none after
 *        the cut comes before one that precedes it.
 *
 * @note  What is equal to the middle one is exchanged, too, so that a range of
 *        equal elements is cut in its middle.
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _comp   whether one comes before another.
 * @pre   There are three elements at least.
 * @return the cut: there is an element at least on either side.
 */
template<typename RandomIt,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
RandomIt
_sort_partition_(
    RandomIt _first,
    RandomIt _last,
    Compare& _comp
)
{
    RandomIt left  = _first + 1;
    RandomIt right = _last;

    re_std::iter_swap(_first,
                      _sort_pivot_<RandomIt, Compare>(left, _last, _comp));

    // of the three that it was the middle one of, one stops each of the two
    // before the end
    while (true)
    {
        while (_comp(*left, *_first))
        {
            ++left;
        }
        --right;
        while (_comp(*_first, *right))
        {
            --right;
        }
        if (!(left < right))
        {
            return left;
        }
        re_std::iter_swap(left, right);
        ++left;
    }
}


//==============================================================================
// 4.  INTERNAL: INTROSORT
//==============================================================================

/**
 * @brief Sorts by partition, the shorter part first; by a heap where the range
 *        was cut too often; and by insertion once few are left.
 *
 * @param[in] _first        the first element.
 * @param[in] _last         one past the last element.
 * @param[in] _depth_limit  how often it may be cut yet.
 * @param[in] _comp         whether one comes before another.
 */
template<typename RandomIt,
         typename Distance,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
void
_sort_introsort_loop_(
    RandomIt _first,
    RandomIt _last,
    Distance _depth_limit,
    Compare& _comp
)
{
    while ((_last - _first) > 16)
    {
        if (_depth_limit == 0)
        {
            re_std::make_heap(_first, _last, _comp);
            re_std::sort_heap(_first, _last, _comp);

            return;
        }
        --_depth_limit;

        const RandomIt cut = _sort_partition_(_first, _last, _comp);
        if ((cut - _first) < (_last - cut))
        {
            _sort_introsort_loop_(_first, cut, _depth_limit, _comp);
            _first = cut;
        }
        else
        {
            _sort_introsort_loop_(cut, _last, _depth_limit, _comp);
            _last = cut;
        }
    }
    _sort_insertion_(_first, _last, _comp);

    return;
}


//==============================================================================
// 5.  SORT (COMPARATOR FORM)
//==============================================================================

/**
 * @brief Sorts the range by _comp, not stably; O(N log N) at worst.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _comp   whether one comes before another.
 */
template<typename RandomIt,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
void
sort(
    RandomIt _first,
    RandomIt _last,
    Compare  _comp
)
{
    typedef typename iterator_traits<RandomIt>::difference_type difference_type;

    const difference_type length = _last - _first;
    if (length < 2)
    {
        return;
    }
    _sort_introsort_loop_(_first,
                          _last,
                          static_cast<difference_type>(
                              2 * _sort_log2_floor_(length)),
                          _comp);

    return;
}


//==============================================================================
// 6.  SORT (DEFAULT FORM)
//==============================================================================

/**
 * @brief Sorts the range by operator<, not stably.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 */
template<typename RandomIt>
RE_STD_CONSTEXPR_CPP14
void
sort(
    RandomIt _first,
    RandomIt _last
)
{
    typedef typename iterator_traits<RandomIt>::value_type value_type;

    re_std::sort(_first,
                 _last,
                 re_std::less<value_type>());

    return;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_SORT_HPP
