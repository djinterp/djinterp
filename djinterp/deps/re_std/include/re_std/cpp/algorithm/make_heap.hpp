/*******************************************************************************
* re_std [algorithm]                                               make_heap.hpp
*
* make_heap algorithm header:
*   Rearranges [_first, _last) into a max-heap per operator< (or _comp).
* Uses the bottom-up sift-down construction (Floyd's algorithm), which
* is O(N) — strictly faster than N successive push_heap calls (O(N log
* N)).
*
*   PORTABILITY:
*   - std::make_heap is C++98.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*   - Requires RandomAccessIterator.
*   - Two overloads: default operator< and custom comparator.
*
* HOW TO USE
* ----------
*   Include this header for re_std::make_heap, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/make_heap.hpp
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
2.  MAKE_HEAP
    ---------
*/

#ifndef RE_STD_ALGORITHM_MAKE_HEAP_HPP
#define RE_STD_ALGORITHM_MAKE_HEAP_HPP 1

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
_make_heap_sift_down_(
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
// 2.  MAKE_HEAP
//==============================================================================

/**
 * @brief Arranges the range into a max-heap by _comp, bottom up: each non-leaf,
 *        last to first, sifted down; O(N).
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _comp   the ordering, a strict weak order.
 */
template<typename RandomIt,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
void
make_heap(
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

    // last non-leaf is at index (length / 2) - 1
    for (difference_type i = length / 2 - 1; i >= 0; --i)
    {
        _make_heap_sift_down_<RandomIt, difference_type, Compare>(
            _first, i, length, _comp);
    }

    return;
}

/**
 * @brief Arranges the range into a max-heap by operator<; as above, with
 *        re_std::less<value_type>().
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 */
template<typename RandomIt>
RE_STD_CONSTEXPR_CPP14
void
make_heap(
    RandomIt _first,
    RandomIt _last
)
{
    typedef typename iterator_traits<RandomIt>::value_type value_type;
    re_std::make_heap(_first,
                      _last,
                      re_std::less<value_type>());

    return;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_MAKE_HEAP_HPP
