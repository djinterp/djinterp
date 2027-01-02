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
*   - The element is taken out, and those above it that it comes after go
*     down into the place that is free, so that each is moved once
*     (heap_sift.hpp).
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
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PUSH_HEAP (COMPARATOR FORM)
    ---------------------------
2.  PUSH_HEAP (DEFAULT FORM)
    ------------------------
*/

#ifndef RE_STD_ALGORITHM_PUSH_HEAP_HPP
#define RE_STD_ALGORITHM_PUSH_HEAP_HPP 1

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
// 1.  PUSH_HEAP (COMPARATOR FORM)
//==============================================================================

/**
 * @brief Takes the last element into the heap that the others are, by _comp;
 *        O(log N).
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _comp   whether one comes before another.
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
    typedef typename iterator_traits<RandomIt>::value_type      value_type;

    difference_type length = _last - _first;
    if (length < 2)
    {
        return;
    }

    value_type value = internal::moved(*(_last - 1));
    _heap_sift_up_(_first,
                   static_cast<difference_type>(length - 1),
                   static_cast<difference_type>(0),
                   value,
                   _comp);

    return;
}


//==============================================================================
// 2.  PUSH_HEAP (DEFAULT FORM)
//==============================================================================

/**
 * @brief Takes the last element into the heap that the others are, by
 *        operator<.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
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
