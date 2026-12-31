/*******************************************************************************
* re_std [algorithm]                                       partial_sort_copy.hpp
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
*   - constexpr in std from C++26; re_std does NOT lift (mirrors std).
*   - Input may be a forward iterator; output must be random access.
*   - Two overloads: default operator< and custom comparator.
*
*   INTERNAL HELPERS:
*   Duplicates _partial_sort_copy_sift_down_ here. Same cleanup note as
*   partial_sort.hpp: refactor to call public heap primitives when
*   those land.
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
* path:      /include/re_std/cpp/algorithm/partial_sort_copy.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
0.  INTERNAL
    --------
1.  PARTIAL_SORT_COPY
    -----------------
*/

#ifndef RE_STD_ALGORITHM_PARTIAL_SORT_COPY_HPP
#define RE_STD_ALGORITHM_PARTIAL_SORT_COPY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "./iter_swap.hpp"                  // iter_swap
#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "../functional/less.hpp"           // less


namespace re_std
{


//==============================================================================
// 0.  INTERNAL
//==============================================================================

/**
 * @brief Sifts the element at _start down through the heap's first _length
 *        elements by _comp, until neither child is greater.
 *
 * @note    The children of index i are at 2i + 1 and 2i + 2.
 * @note    Repeated from sort.hpp and partial_sort.hpp, so the file stands
 *          alone.
 *
 * @param[in] _first   the heap's first element.
 * @param[in] _start   the index to sift.
 * @param[in] _length  the heap's length.
 * @param[in] _comp    the ordering, a strict weak order.
 */
template<typename RandomIt,
         typename Distance,
         typename Compare>
void
_partial_sort_copy_sift_down_(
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
// 1.  PARTIAL_SORT_COPY
//==============================================================================

/**
 * @brief Copies the smallest min(N, M) elements of the input, sorted by _comp,
 *        into [_d_first, _d_last).
 *
 * @param[in] _first    the first element.
 * @param[in] _last     one past the last element.
 * @param[in] _d_first  the output's first element.
 * @param[in] _d_last   one past its last.
 * @param[in] _comp     the ordering, a strict weak order.
 * @return one past the last element written.
 */
template<typename InputIt,
         typename RandomIt,
         typename Compare>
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

    if (_d_first == _d_last)
    {
        // empty output; consume nothing
        return _d_first;
    }

    if (_first == _last)
    {
        return _d_first;
    }

    // 1. copy up to M elements into the output
    RandomIt out = _d_first;
    while ( (_first != _last) &&
            (out    != _d_last) )
    {
        *out = *_first;
        ++out;
        ++_first;
    }
    difference_type populated = out - _d_first;

    // 2. heapify what we copied
    for (difference_type i = populated / 2 - 1; i >= 0; --i)
    {
        _partial_sort_copy_sift_down_(_d_first,
                                      i,
                                      populated,
                                      _comp);
    }

    // 3. stream the rest of the input
    for (; _first != _last; ++_first)
    {
        if (_comp(*_first, *_d_first))
        {
            *_d_first = *_first;
            _partial_sort_copy_sift_down_(_d_first,
                                          static_cast<difference_type>(0),
                                          populated,
                                          _comp);
        }
    }

    // 4. sort_heap on the populated prefix
    for (difference_type i = populated - 1; i > 0; --i)
    {
        re_std::iter_swap(_d_first,
                          _d_first + i);
        _partial_sort_copy_sift_down_(_d_first, static_cast<difference_type>(0),
                                      i, _comp);
    }

    return _d_first + populated;
}

/**
 * @brief Copies the smallest min(N, M) elements of the input, sorted by
 *        operator<, into [_d_first, _d_last); as above, with
 *        re_std::less<value_type>().
 *
 * @param[in] _first    the first element.
 * @param[in] _last     one past the last element.
 * @param[in] _d_first  the output's first element.
 * @param[in] _d_last   one past its last.
 * @return one past the last element written.
 */
template<typename InputIt,
         typename RandomIt>
RandomIt
partial_sort_copy(
    InputIt  _first,
    InputIt  _last,
    RandomIt _d_first,
    RandomIt _d_last
)
{
    typedef typename iterator_traits<RandomIt>::value_type value_type;

    return re_std::partial_sort_copy(_first, _last, _d_first, _d_last,
                                     re_std::less<value_type>());
}

}  // re_std


#endif  // RE_STD_ALGORITHM_PARTIAL_SORT_COPY_HPP
