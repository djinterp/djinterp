/*******************************************************************************
* re_std [algorithm]                                               sort_heap.hpp
*
* sort_heap algorithm header:
*   Converts the max-heap [_first, _last) into a non-descending sorted
* range. Repeatedly pops the heap's max to the end of the shrinking
* heap; O(N log N).
*
*   PORTABILITY:
*   - std::sort_heap is C++98.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*   - Requires RandomAccessIterator.
*   - Two overloads: default operator< and custom comparator.
*   - Inlines a private _sift_down_ rather than depending on pop_heap
*     to avoid the per-pop range-length recheck and to keep
*     translation-unit dependencies orthogonal. The two implementations
*     are observably equivalent.
*
* HOW TO USE
* ----------
*   Include this header for re_std::sort_heap, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/sort_heap.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
0.  COMPATIBILITY MACROS
    --------------------
1.  INTERNAL: SIFT-DOWN
    -------------------
2.  SORT_HEAP
    ---------
*/

#ifndef RE_STD_ALGORITHM_SORT_HEAP_HPP
#define RE_STD_ALGORITHM_SORT_HEAP_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "./iter_swap.hpp"                  // iter_swap
#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "../functional/less.hpp"           // less


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  INTERNAL: SIFT-DOWN
//==============================================================================

/**
 * @brief Sifts the element at _start down through the heap's first _length
 *        elements by _comp, until neither child is greater.
 *
 * @note    The children of index i are at 2i + 1 and 2i + 2.
 * @note    Repeated from the other heap files, so the file stands alone.
 *
 * @param[in] _first   the heap's first element.
 * @param[in] _start   the index to sift.
 * @param[in] _length  the heap's length.
 * @param[in] _comp    the ordering, a strict weak order.
 */
template<typename RandomIt,
         typename Distance,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
void
_sort_heap_sift_down_(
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
// 2.  SORT_HEAP
//==============================================================================

/**
 * @brief Turns a max-heap into a sorted range by _comp: the root swapped to the
 *        end, the heap shortened, the new root sifted down, N - 1 times.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _comp   the ordering, a strict weak order.
 * @pre    The range is a max-heap by _comp.
 */
template<typename RandomIt,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
void
sort_heap(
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

    for (difference_type i = length - 1; i > 0; --i)
    {
        re_std::iter_swap(_first,
                          _first + i);
        _sort_heap_sift_down_<RandomIt, difference_type, Compare>(
            _first, static_cast<difference_type>(0), i, _comp);
    }

    return;
}

/**
 * @brief Turns a max-heap into a sorted range by operator<; as above, with
 *        re_std::less<value_type>().
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @pre    The range is a max-heap.
 */
template<typename RandomIt>
RE_STD_CONSTEXPR_CPP14
void
sort_heap(
    RandomIt _first,
    RandomIt _last
)
{
    typedef typename iterator_traits<RandomIt>::value_type value_type;
    re_std::sort_heap(_first,
                      _last,
                      re_std::less<value_type>());

    return;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_SORT_HEAP_HPP
