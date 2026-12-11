/*******************************************************************************
* djinterp [cpp][utility]                                          heap_sort.hpp
*
* Heap sort: the sequential driver.
*   In-place, iterative, unstable, comparison-based. The range is first arranged
* into an implicit binary max-heap, bottom-up; then the root - the largest
* remaining element - is exchanged with the last element of the heap, the heap
* shrinks by one, and the new root is sifted back down. The sorted suffix grows
* by one element per extraction until it is the whole range. The driver is two
* loops around heap_sift_down; everything else lives in heap_sort_common.hpp.
*
*   No C twin. The C sort module has no heap sort. If one is added, the parity
* case selection_sort.hpp makes applies with more force: heap sort is not
* stable, and where it leaves equivalent elements depends on the heap's shape at
* every extraction, so two implementations agree only by making the same
* choices - strict comparisons in the sift, and the left child kept when the two
* children are equivalent.
*
*   Complexity:
*     best:     O(n log n)  (heapify reorders ordered input too)
*     average:  O(n log n)
*     worst:    O(n log n)  (guaranteed - no adversarial input exists)
*     space:    O(1)        (one held element per sift)
*     stable:   no          (extraction jumps the root over equivalents)
*
*   Requirements. RandomIterator must be a random-access iterator; the element
* type must be copy-constructible and copy-assignable, and swappable through
* std::iter_swap. Comparator must be a std::sort-convention binary predicate -
* which every model of is_comparator is, so the composed comparators from the
* functional layer drop in unchanged.
*
* HOW TO USE
* ----------
*   Include heap_sort.hpp and call heap_sort on a random-access range, with a
* comparator or without one (then std::less), or heap_sort_ordered with a
* sort_order:
*
*     heap_sort(v.begin(), v.end());
*     heap_sort(v.begin(), v.end(),
*               by_key(&person::age) | then(by_member(&person::name)));
*     heap_sort_ordered(v.begin(), v.end(), std::less<int>(),
*                       sort_order::descending);
*
* OPTIONS
* -------
*   The comparator and the sort_order, at each call.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/cpp/util/sort/heap_sort.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.03.22
*                                                            revised: 2026.12.06
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IMPLEMENTATION
    --------------
2.  ENTRY POINTS
    ------------
    1.  heap_sort(first, last, comp)
    2.  heap_sort(first, last) (C++11+)
    3.  heap_sort_ordered(first, last, comp, order)
*/

#ifndef DJINTERP_UTIL_SORT_HEAP_SORT_HPP
#define DJINTERP_UTIL_SORT_HEAP_SORT_HPP 1

// std
#include <algorithm>   // std::iter_swap
#include <functional>  // std::less
#include <iterator>    // std::iterator_traits
// djinterp
#include "../../djinterp.hpp"      // framework root
#include "./heap_sort_common.hpp"  // internal::heap_sift_down
#include "./sort_common.hpp"       // sort_order,
                                   // internal::DOrderComparator


NS_DJINTERP


//==============================================================================
// 1.  IMPLEMENTATION
//==============================================================================

NS_INTERNAL

    /**
     * @brief Performs heap sort on [_first, _last).
     *
     * @note HEAPIFY, BOTTOM-UP. Every internal node is sifted, from the last
     *       parent back to the root. Each sub-tree is already a heap when its
     *       root is sifted, which is what heap_sift_down assumes, and is why
     *       building the heap this way costs O(n) rather than O(n log n).
     *
     * @note EXTRACT. The root is the largest element left in the heap. It is
     *       exchanged with the heap's last element, which is its final
     *       position; the heap shrinks by one and the element that took the
     *       root's place is sifted down.
     *
     * @tparam    RandomIterator  a random-access iterator.
     * @tparam    Comparator      a strict weak order on the elements.
     * @param[in] _first          the range's first element.
     * @param[in] _last           one past the range's last element.
     * @param[in] _comparator     the comparison, a strict weak order.
     */
    template<typename RandomIterator,
             typename Comparator>
    void
    heap_sort_apply(
        RandomIterator _first,
        RandomIterator _last,
        Comparator     _comparator
    )
    {
        typedef typename std::iterator_traits<RandomIterator>::difference_type
            difference_type;

        difference_type size;
        difference_type index;

        size = _last - _first;

        // a range of 0 or 1 elements is already sorted
        if (size < 2)
        {
            return;
        }

        // heapify: the last parent first, the root last
        index = heap_parent(size - 1);

        for (;;)
        {
            heap_sift_down(_first,
                           size,
                           index,
                           _comparator);

            if (index == 0)
            {
                break;
            }

            --index;
        }

        // extract: the root to the end of the shrinking heap
        for (index = size - 1; index > 0; --index)
        {
            std::iter_swap(_first,
                           _first + index);

            heap_sift_down(_first,
                           index,
                           static_cast<difference_type>(0),
                           _comparator);
        }

        return;
    }

NS_END  // internal


//==============================================================================
// 2.  ENTRY POINTS
//==============================================================================

// 2.1    heap_sort(first, last, comp)
//------------------------------------------------------------------------------
/**
 * @brief Sorts the range [_first, _last) using heap sort with the comparator
 *        _comparator.
 *
 * @tparam    RandomIterator  a random-access iterator.
 * @tparam    Comparator      a strict weak order on the elements.
 * @param[in] _first          the range's first element.
 * @param[in] _last           one past the range's last element.
 * @param[in] _comparator     the comparison, a strict weak order.
 */
template<typename RandomIterator,
         typename Comparator>
void
heap_sort(
    RandomIterator _first,
    RandomIterator _last,
    Comparator     _comparator
)
{
    internal::heap_sort_apply(_first,
                              _last,
                              _comparator);

    return;
}

// 2.2    heap_sort(first, last) (C++11+)
//------------------------------------------------------------------------------
// Uses operator< via std::less<value_type>.

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

/**
 * @brief Sorts the range [_first, _last) using heap sort with the default
 *        ascending comparator.
 *
 * @tparam    RandomIterator  a random-access iterator.
 * @param[in] _first          the range's first element.
 * @param[in] _last           one past the range's last element.
 */
template<typename RandomIterator>
void
heap_sort(
    RandomIterator _first,
    RandomIterator _last
)
{
    typedef typename std::iterator_traits<RandomIterator>::value_type
        value_type;

    internal::heap_sort_apply(_first,
                              _last,
                              std::less<value_type>());

    return;
}

#endif  // C++11

// 2.3    heap_sort_ordered(first, last, comp, order)
//------------------------------------------------------------------------------
// Wraps the comparator to honour sort_order at runtime.

/**
 * @brief Sorts the range [_first, _last) using heap sort, adapting _comparator
 *        to the requested _order. The C++ counterpart of the C module's _order
 *        parameter: there the direction is passed to the call, here it is
 *        folded into the comparator, which costs the same and composes better.
 *
 * @tparam    RandomIterator  a random-access iterator.
 * @tparam    Comparator      a strict weak order on the elements.
 * @param[in] _first          the range's first element.
 * @param[in] _last           one past the range's last element.
 * @param[in] _comparator     the comparison, a strict weak order.
 * @param[in] _order          ascending or descending.
 */
template<typename RandomIterator,
         typename Comparator>
void
heap_sort_ordered(
    RandomIterator    _first,
    RandomIterator    _last,
    Comparator        _comparator,
    sort_order::value _order
)
{
    internal::DOrderComparator<Comparator> wrapped(_comparator,
                                                   _order);

    internal::heap_sort_apply(_first,
                              _last,
                              wrapped);

    return;
}

NS_END  // djinterp

#endif  // DJINTERP_UTIL_SORT_HEAP_SORT_HPP
