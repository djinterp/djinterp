/*******************************************************************************
* djinterp [re_std]                                                make_heap.hpp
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
* path:      /inc/re_std/cpp/algorithm/make_heap.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MAKE_HEAP (COMPARATOR FORM)
    ---------------------------
2.  MAKE_HEAP (DEFAULT FORM)
    ------------------------
*/

#ifndef RE_STD_ALGORITHM_MAKE_HEAP_HPP
#define RE_STD_ALGORITHM_MAKE_HEAP_HPP 1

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
// 1.  MAKE_HEAP (COMPARATOR FORM)
//==============================================================================

/**
 * @brief Makes a max-heap of the range, by _comp, from the last parent up;
 *        O(N).
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _comp   whether one comes before another.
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
    typedef typename iterator_traits<RandomIt>::value_type      value_type;

    difference_type length = _last - _first;
    if (length < 2)
    {
        return;
    }

    for (difference_type i = length / 2; i > 0; --i)
    {
        value_type value = internal::moved(*(_first + (i - 1)));

        _heap_sift_down_(_first,
                         static_cast<difference_type>(i - 1),
                         length,
                         value,
                         _comp);
    }

    return;
}


//==============================================================================
// 2.  MAKE_HEAP (DEFAULT FORM)
//==============================================================================

/**
 * @brief Makes a max-heap of the range, by operator<.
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
