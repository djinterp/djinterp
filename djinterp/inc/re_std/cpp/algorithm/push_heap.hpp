/*******************************************************************************
* djinterp [re_std]                                                push_heap.hpp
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
* path:      /inc/re_std/cpp/algorithm/push_heap.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.21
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

// _push_heap_sift_up_
//   function: sifts the element at index _start in [_first, _first + _length)
// upward, swapping with its parent while it compares greater than that
// parent under _comp. The parent of index i is (i - 1) / 2.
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

// push_heap (comparator)
//   function: inserts *(_last - 1) into the max-heap that [_first,
// _last - 1) is assumed to be. After return, [_first, _last) is a
// valid heap. No-op if the input range has fewer than two elements.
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

// push_heap (default operator<)
//   function: as above with re_std::less<value_type>().
template<typename RandomIt>
RE_STD_CONSTEXPR_CPP14
void
push_heap(
    RandomIt _first,
    RandomIt _last
)
{
    typedef typename iterator_traits<RandomIt>::value_type value_type;
    push_heap(_first,
              _last,
              re_std::less<value_type>());

    return;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_PUSH_HEAP_HPP
