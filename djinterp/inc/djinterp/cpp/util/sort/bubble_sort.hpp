/*******************************************************************************
* djinterp [utility]                                             bubble_sort.hpp
*
* Bubble sort: the sequential driver.
*   In-place, iterative, stable, comparison-based. Each pass sweeps the adjacent
* pairs of the unsorted region and exchanges those out of order, which carries
* the largest remaining element to the region's end. The driver is a loop around
* bubble_pass; everything it does lives in bubble_sort_common.hpp, so a
* concurrent driver added later shares those primitives rather than restating
* them.
*
*   Why this is not the C module with a template on top. Two reasons, one
* practical and one about what the algorithm guarantees.
*
*   The practical one: calling d_bubble_sort would cost everything the erased
* interface costs - an indirect call per comparison and a width-driven exchange,
* neither visible to the optimiser, measured at roughly 3x.
*
*   The other one is why the duplication is safe. Bubble sort is stable, and
* sortedness plus stability leaves exactly one possible arrangement of any
* input. Two correct stable implementations therefore cannot disagree about the
* result: their agreement follows from the algorithm's contract, not from shared
* code. (This does not extend to the unstable algorithms - selection, quick and
* heap leave the arrangement of equivalent elements to choices no contract pins
* down, so the case for sharing text there must be made on its own.)
*
*   Complexity:
*     best:     O(n)        (already sorted - one pass, no exchanges)
*     average:  O(n^2)
*     worst:    O(n^2)
*     space:    O(1)        (one carried element)
*     stable:   yes         (only a strict precedence exchanges a pair)
*
*   Requirements. RandomIterator must be a random-access iterator; the element
* type must be copy-constructible and copy-assignable. Comparator must be a
* std::sort-convention binary predicate - which every model of is_comparator is,
* so the composed comparators from the functional layer drop in unchanged.
*
* HOW TO USE
* ----------
*   Include bubble_sort.hpp and call bubble_sort on a random-access range, with
* a comparator or without one (then std::less), or bubble_sort_ordered with a
* sort_order:
*
*     bubble_sort(v.begin(), v.end());
*     bubble_sort(v.begin(), v.end(),
*                 by_key(&person::age) | then(by_member(&person::name)));
*     bubble_sort_ordered(v.begin(), v.end(), std::less<int>(),
*                         sort_order::descending);
*
* OPTIONS
* -------
*   The comparator and the sort_order, at each call.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/util/sort/bubble_sort.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.03.22
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IMPLEMENTATION
    --------------
2.  ENTRY POINTS
    ------------
    1.  bubble_sort(first, last, comp)
    2.  bubble_sort(first, last) (C++11+)
    3.  bubble_sort_ordered(first, last, comp, order)
*/

#ifndef DJINTERP_UTIL_SORT_BUBBLE_SORT_HPP
#define DJINTERP_UTIL_SORT_BUBBLE_SORT_HPP 1

// std
#include <functional>  // std::less
#include <iterator>    // std::iterator_traits
// djinterp
#include "../../djinterp.hpp"        // framework root
#include "./bubble_sort_common.hpp"  // internal::bubble_sort_apply
#include "./sort_common.hpp"         // sort_order,
                                     // internal::DOrderComparator


NS_DJINTERP


//==============================================================================
// 1.  IMPLEMENTATION
//==============================================================================

NS_INTERNAL

    /**
     * @brief Performs bubble sort on [_first, _last).
     *
     * @note THE SHRINKING BOUND. Each pass returns the index of its last
     *       exchange, and that becomes the next pass's bound: nothing at or
     *       after it moved, so every element from there on is in final
     *       position. A pass that exchanges nothing returns 0, which ends the
     *       loop - so the O(n) best case on ordered input costs no separate
     *       test to obtain.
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
    bubble_sort_apply(
        RandomIterator _first,
        RandomIterator _last,
        Comparator     _comparator
    )
    {
        typedef typename std::iterator_traits<RandomIterator>::difference_type
            difference_type;

        difference_type end = _last - _first;

        // a range of 0 or 1 elements is already sorted
        while (end > 1)
        {
            end = bubble_pass(_first,
                              static_cast<difference_type>(1),
                              end,
                              _comparator);
        }

        return;
    }

NS_END  // internal


//==============================================================================
// 2.  ENTRY POINTS
//==============================================================================

// 2.1    bubble_sort(first, last, comp)
//------------------------------------------------------------------------------
/**
 * @brief Sorts the range [_first, _last) using bubble sort with the comparator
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
bubble_sort(
    RandomIterator _first,
    RandomIterator _last,
    Comparator     _comparator
)
{
    internal::bubble_sort_apply(_first,
                                _last,
                                _comparator);

    return;
}

// 2.2    bubble_sort(first, last) (C++11+)
//------------------------------------------------------------------------------
// Uses operator< via std::less<value_type>.

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

/**
 * @brief Sorts the range [_first, _last) using bubble sort with the default
 *        ascending comparator.
 *
 * @tparam    RandomIterator  a random-access iterator.
 * @param[in] _first          the range's first element.
 * @param[in] _last           one past the range's last element.
 */
template<typename RandomIterator>
void
bubble_sort(
    RandomIterator _first,
    RandomIterator _last
)
{
    typedef typename std::iterator_traits<RandomIterator>::value_type
        value_type;

    internal::bubble_sort_apply(_first,
                                _last,
                                std::less<value_type>());

    return;
}

#endif  // C++11

// 2.3    bubble_sort_ordered(first, last, comp, order)
//------------------------------------------------------------------------------
// Wraps the comparator to honour sort_order at runtime.

/**
 * @brief Sorts the range [_first, _last) using bubble sort, adapting
 *        _comparator to the requested _order. The C++ counterpart of the C
 *        module's _order parameter: there the direction is passed to the call,
 *        here it is folded into the comparator, which costs the same and
 *        composes better.
 *
 * @note Takes a sort_order rather than a bool, matching merge_sort_ordered,
 *       heap_sort_ordered and quick_sort_ordered, and matching what
 *       internal::DOrderComparator's constructor accepts - the previous `bool
 *       _ascending` parameter could not compile, since sort_order is a scoped
 *       enum and admits no implicit conversion from bool.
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
bubble_sort_ordered(
    RandomIterator    _first,
    RandomIterator    _last,
    Comparator        _comparator,
    sort_order::value _order
)
{
    internal::DOrderComparator<Comparator> wrapped(_comparator,
                                                   _order);

    internal::bubble_sort_apply(_first,
                                _last,
                                wrapped);

    return;
}

NS_END  // djinterp


#endif  // DJINTERP_UTIL_SORT_BUBBLE_SORT_HPP
