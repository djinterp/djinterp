/*******************************************************************************
* djinterp [re_std]                                                sort_heap.hpp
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
*   - Each step is pop_heap's, on a heap that is one shorter.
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
* path:      /inc/re_std/cpp/algorithm/sort_heap.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SORT_HEAP (COMPARATOR FORM)
    ---------------------------
2.  SORT_HEAP (DEFAULT FORM)
    ------------------------
*/

#ifndef RE_STD_ALGORITHM_SORT_HEAP_HPP
#define RE_STD_ALGORITHM_SORT_HEAP_HPP 1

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
// 1.  SORT_HEAP (COMPARATOR FORM)
//==============================================================================

/**
 * @brief Sorts a heap, by _comp: the greatest of what is left goes to the end;
 *        O(N log N).
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _comp   whether one comes before another.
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
    typedef typename iterator_traits<RandomIt>::value_type      value_type;

    difference_type length = _last - _first;
    if (length < 2)
    {
        return;
    }

    for (; length > 1; --length)
    {
        value_type value = internal::moved(*(_first + (length - 1)));

        *(_first + (length - 1)) = internal::moved(*_first);
        _heap_sift_down_(_first,
                         static_cast<difference_type>(0),
                         static_cast<difference_type>(length - 1),
                         value,
                         _comp);
    }

    return;
}


//==============================================================================
// 2.  SORT_HEAP (DEFAULT FORM)
//==============================================================================

/**
 * @brief Sorts a heap, by operator<.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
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
