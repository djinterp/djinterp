/*******************************************************************************
* re_std [algorithm]                                               push_heap.hpp
*
* push_heap algorithm header:
*   Treats [_first, _last - 1) as a max-heap and inserts *(_last - 1)
* into it by sifting that element upward toward the root until the heap
* property is restored.
*
*   PORTABILITY:
*   - std::push_heap is C++98.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*   - Requires RandomAccessIterator.
*   - Two overloads: default operator< and custom comparator.
*   - Implementation uses iter_swap-based sift-up; see header comment in
*     pop_heap.hpp for the swap-vs-hole-walking trade-off.
*
* HOW TO USE
* ----------
*   Include this header for re_std::push_heap, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/push_heap.hpp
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
1.  INTERNAL: SIFT-UP
    -----------------
2.  PUSH_HEAP
    ---------
*/

#ifndef RE_STD_ALGORITHM_PUSH_HEAP_HPP
#define RE_STD_ALGORITHM_PUSH_HEAP_HPP 1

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
// 1.  INTERNAL: SIFT-UP
//==============================================================================

/**
 * @brief Sifts the element at _start up the heap by _comp, while its parent is
 *        less.
 *
 * @note    The parent of index i is (i - 1) / 2.
 *
 * @param[in] _first  the heap's first element.
 * @param[in] _start  the index to sift.
 * @param[in] _comp   the ordering, a strict weak order.
 */
template<typename RandomIt,
         typename Distance,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
void
_push_heap_sift_up_(
    RandomIt _first,
    Distance _start,
    Compare  _comp
)
{
    Distance hole = _start;
    while (hole > 0)
    {
        Distance parent = static_cast<Distance>((hole - 1) / 2);
        if (!_comp(*(_first + parent), *(_first + hole)))
        {
            break;
        }

        re_std::iter_swap(_first + parent,
                          _first + hole);
        hole = parent;
    }

    return;
}


//==============================================================================
// 2.  PUSH_HEAP
//==============================================================================

/**
 * @brief Adds the range's last element to the max-heap before it, by _comp.
 *
 * @note    Fewer than two elements: nothing to do.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _comp   the ordering, a strict weak order.
 * @pre    [_first, _last - 1) is a max-heap by _comp.
 * @post   The whole range is a max-heap.
 */
template<typename RandomIt,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
void
push_heap(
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

    _push_heap_sift_up_<RandomIt, difference_type, Compare>(_first,
                                                            length - 1,
                                                            _comp);

    return;
}

/**
 * @brief Adds the range's last element to the max-heap before it, by operator<;
 *        as above, with re_std::less<value_type>().
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @pre    [_first, _last - 1) is a max-heap.
 */
template<typename RandomIt>
RE_STD_CONSTEXPR_CPP14
void
push_heap(
    RandomIt _first,
    RandomIt _last
)
{
    typedef typename iterator_traits<RandomIt>::value_type value_type;
    re_std::push_heap(_first,
                      _last,
                      re_std::less<value_type>());

    return;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_PUSH_HEAP_HPP
