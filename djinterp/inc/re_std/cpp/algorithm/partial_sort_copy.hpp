/*******************************************************************************
* djinterp [re_std]                                        partial_sort_copy.hpp
*
* partial_sort_copy algorithm header:
*   Copies the smallest min(N, M) elements of [_first, _last) into
* [_d_first, _d_last) in sorted order, where N = _last - _first and
* M = _d_last - _d_first. Returns the iterator one past the last
* element written.
*
*   ALGORITHM:
*   Heap-based, mirror of partial_sort:
*     1. Copy the first min(N, M) input elements directly into the
*        output range.
*     2. Make a max-heap of what was copied.
*     3. For each remaining input element: if smaller than the heap's
*        max, write it into *_d_first and sift down.
*     4. sort_heap on the populated output range.
*   Complexity O(N log M) where M = min(input_size, output_capacity).
*
*   PORTABILITY:
*   - std::partial_sort_copy is C++98.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*   - Input may be an input iterator; output must be random access.
*   - Two overloads: default operator< and custom comparator.
*
*   INTERNAL HELPERS:
*   As partial_sort.hpp's: make_heap, sort_heap and _heap_sift_down_.
*
* HOW TO USE
* ----------
*   Include this header for re_std::partial_sort_copy, part of re_std's
* <algorithm>.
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
* path:      /inc/re_std/cpp/algorithm/partial_sort_copy.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PARTIAL_SORT_COPY (COMPARATOR FORM)
    -----------------------------------
2.  PARTIAL_SORT_COPY (DEFAULT FORM)
    --------------------------------
*/

#ifndef RE_STD_ALGORITHM_PARTIAL_SORT_COPY_HPP
#define RE_STD_ALGORITHM_PARTIAL_SORT_COPY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "./heap_sift.hpp"                  // _heap_sift_down_, _heap_sift_up_
#include "./make_heap.hpp"                  // make_heap
#include "./sort_heap.hpp"                  // sort_heap
#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "../functional/less.hpp"           // less


namespace re_std
{


//==============================================================================
// 1.  PARTIAL_SORT_COPY (COMPARATOR FORM)
//==============================================================================

/**
 * @brief Copies the first elements that a sort by _comp would give, as many as
 *        there are places, in order; O(N log M).
 *
 * @param[in] _first    the first element.
 * @param[in] _last     one past the last element.
 * @param[in] _d_first  where the first goes.
 * @param[in] _d_last   the end of the places.
 * @param[in] _comp     whether one comes before another.
 * @return one past the last that was written.
 */
template<typename InputIt,
         typename RandomIt,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
RandomIt
partial_sort_copy(
    InputIt  _first,
    InputIt  _last,
    RandomIt _d_first,
    RandomIt _d_last,
    Compare  _comp
)
{
    typedef typename iterator_traits<RandomIt>::difference_type difference_type;
    typedef typename iterator_traits<RandomIt>::value_type      value_type;

    difference_type length = 0;
    RandomIt        out    = _d_first;

    for (; ( (_first != _last) && (out != _d_last) ); ++out)
    {
        *out = *_first;
        ++_first;
        ++length;
    }
    if (length == 0)
    {
        return out;
    }

    // a heap of the least that were seen, the greatest of them on top
    re_std::make_heap(_d_first, out, _comp);
    for (; _first != _last; ++_first)
    {
        if (_comp(*_first, *_d_first))
        {
            value_type value(*_first);

            _heap_sift_down_(_d_first,
                             static_cast<difference_type>(0),
                             length,
                             value,
                             _comp);
        }
    }
    re_std::sort_heap(_d_first, out, _comp);

    return out;
}


//==============================================================================
// 2.  PARTIAL_SORT_COPY (DEFAULT FORM)
//==============================================================================

/**
 * @brief Copies the first elements that a sort by operator< would give, as many
 *        as there are places, in order.
 *
 * @param[in] _first    the first element.
 * @param[in] _last     one past the last element.
 * @param[in] _d_first  where the first goes.
 * @param[in] _d_last   the end of the places.
 * @return one past the last that was written.
 */
template<typename InputIt,
         typename RandomIt>
RE_STD_CONSTEXPR_CPP14
RandomIt
partial_sort_copy(
    InputIt  _first,
    InputIt  _last,
    RandomIt _d_first,
    RandomIt _d_last
)
{
    typedef typename iterator_traits<RandomIt>::value_type value_type;

    return re_std::partial_sort_copy(_first,
                                     _last,
                                     _d_first,
                                     _d_last,
                                     re_std::less<value_type>());
}

}  // re_std


#endif  // RE_STD_ALGORITHM_PARTIAL_SORT_COPY_HPP
