/*******************************************************************************
* djinterp [re_std]                                                 pop_heap.hpp
*
* pop_heap algorithm header:
*   Swaps the root (*_first) with the last element (*(_last - 1)) of
* the max-heap [_first, _last), then re-establishes the heap property
* on the shrunken range [_first, _last - 1). After return, the former
* maximum sits at *(_last - 1) and [_first, _last - 1) is a valid heap.
*
*   IMPLEMENTATION:
*   By "hole-walking": the last value is taken out, the root takes its
* place, the hole at the root goes down (one move per level), and the
* value goes into the place where it ends (heap_sift.hpp).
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
* path:      /inc/re_std/cpp/algorithm/pop_heap.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  POP_HEAP (COMPARATOR FORM)
    --------------------------
2.  POP_HEAP (DEFAULT FORM)
    -----------------------
*/

#ifndef RE_STD_ALGORITHM_POP_HEAP_HPP
#define RE_STD_ALGORITHM_POP_HEAP_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "./heap_sift.hpp"                  // _heap_sift_down_, _heap_sift_up_
#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "../functional/less.hpp"           // less
#include "../utility/moved.hpp"             // moved


namespace re_std
{


//==============================================================================
// 1.  POP_HEAP (COMPARATOR FORM)
//==============================================================================

/**
 * @brief Moves the greatest element of the heap, by _comp, to the end, and
 *        leaves a heap of the others; O(log N).
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _comp   whether one comes before another.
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
    typedef typename iterator_traits<RandomIt>::value_type      value_type;

    difference_type length = _last - _first;
    if (length < 2)
    {
        return;
    }

    value_type value = internal::moved(*(_last - 1));
    *(_last - 1) = internal::moved(*_first);
    _heap_sift_down_(_first,
                     static_cast<difference_type>(0),
                     static_cast<difference_type>(length - 1),
                     value,
                     _comp);

    return;
}


//==============================================================================
// 2.  POP_HEAP (DEFAULT FORM)
//==============================================================================

/**
 * @brief Moves the greatest element of the heap, by operator<, to the end, and
 *        leaves a heap of the others.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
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
