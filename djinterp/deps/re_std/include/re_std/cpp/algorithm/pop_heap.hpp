/*******************************************************************************
* re_std [algorithm]                                                pop_heap.hpp
*
* pop_heap algorithm header:
*   Swaps the root (*_first) with the last element (*(_last - 1)) of
* the max-heap [_first, _last), then re-establishes the heap property
* on the shrunken range [_first, _last - 1). After return, the former
* maximum sits at *(_last - 1) and [_first, _last - 1) is a valid heap.
*
*   IMPLEMENTATION:
*   Uses iter_swap-based sift-down. The classical alternative is
* "hole-walking": save the displaced last value, sift the hole down
* (one move per level instead of three reads + writes per swap), then
* place the saved value into the final hole position. Hole-walking is
* ~30% faster on heaps of non-trivial element types and is what
* libstdc++/libc++ ship. re_std's swap-based form is simpler and
* matches the private _sift_down_ helpers already used in sort.hpp,
* partial_sort.hpp, etc.; a perf-pass refactor can introduce the
* hole-walking form later.
*
*   PORTABILITY:
*   - std::pop_heap is C++98.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*   - Requires RandomAccessIterator.
*   - Two overloads: default operator< and custom comparator.
*
* HOW TO USE
* ----------
*   Include this header for re_std::pop_heap, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/pop_heap.hpp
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
2.  POP_HEAP
    --------
*/

#ifndef RE_STD_ALGORITHM_POP_HEAP_HPP
#define RE_STD_ALGORITHM_POP_HEAP_HPP 1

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
_pop_heap_sift_down_(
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
// 2.  POP_HEAP
//==============================================================================

/**
 * @brief Moves the max-heap's largest element to the end, and makes the rest a
 *        heap again, by _comp.
 *
 * @note    Fewer than two elements: nothing to do.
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
pop_heap(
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

    re_std::iter_swap(_first,
                      _last - 1);
    _pop_heap_sift_down_<RandomIt, difference_type, Compare>(
        _first, static_cast<difference_type>(0), length - 1, _comp);

    return;
}

/**
 * @brief Moves the max-heap's largest element to the end by operator<; as
 *        above, with re_std::less<value_type>().
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @pre    The range is a max-heap by operator<.
 */
template<typename RandomIt>
RE_STD_CONSTEXPR_CPP14
void
pop_heap(
    RandomIt _first,
    RandomIt _last
)
{
    typedef typename iterator_traits<RandomIt>::value_type value_type;
    re_std::pop_heap(_first,
                     _last,
                     re_std::less<value_type>());

    return;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_POP_HEAP_HPP
