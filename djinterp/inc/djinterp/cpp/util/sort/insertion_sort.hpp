/*******************************************************************************
* djinterp [utility]                                          insertion_sort.hpp
*
* Insertion sort: the sequential driver.
*   In-place, iterative, stable, comparison-based. Each element is placed into
* the ordered run growing behind it, so the sorted prefix extends by exactly one
* element per step until it is the whole range. The driver is a single call into
* insertion_sort_common.hpp, so a concurrent driver - or quicksort's small-range
* fallback - shares the primitives rather than restating them.
*
*   One sweep, not many. Insertion and bubble move elements the same way, one
* place at a time between adjacent neighbours, and differ in when they stop.
* Bubble sweeps until a sweep exchanges nothing; insertion sweeps once, because
* each step leaves the prefix fully ordered rather than only pushing one element
* to its end. That, plus assigning rather than exchanging, is why insertion
* beats bubble on the same input despite sharing its complexity class.
*
*   Why this is not the C module with a template on top. Calling
* d_insertion_sort would cost what the erased interface costs - an indirect call
* per comparison and a width-driven shift, neither visible to the optimiser. The
* duplication is safe because insertion sort is stable, and sortedness plus
* stability leaves exactly one possible arrangement of any input: two correct
* stable implementations cannot disagree about the result. Their agreement
* follows from the algorithm's contract, not from shared code.
*
*   Complexity:
*     best:     O(n)        (already sorted - one comparison per element,
*                            and no writes at all)
*     average:  O(n^2)
*     worst:    O(n^2)
*     space:    O(1)        (one held candidate)
*     stable:   yes         (a candidate never travels past an equivalent)
*
*   Requirements. RandomIterator must be a random-access iterator; the element
* type must be copy-constructible and copy-assignable. Comparator must be a
* std::sort-convention binary predicate - which every model of is_comparator is,
* so the composed comparators from the functional layer drop in unchanged.
*
* HOW TO USE
* ----------
*   Include insertion_sort.hpp and call insertion_sort on a random-access range,
* with a comparator or without one (then std::less), or insertion_sort_ordered
* with a sort_order:
*
*     insertion_sort(v.begin(), v.end());
*     insertion_sort(v.begin(), v.end(),
*                    by_key(&person::age) | then(by_member(&person::name)));
*     insertion_sort_ordered(v.begin(), v.end(), std::less<int>(),
*                            sort_order::descending);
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
* path:      /inc/djinterp/cpp/util/sort/insertion_sort.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.03.22
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IMPLEMENTATION
    --------------
2.  ENTRY POINTS
    ------------
    1.  insertion_sort(first, last, comp)
    2.  insertion_sort(first, last) (C++11+)
    3.  insertion_sort_ordered(first, last, comp, order)
*/

#ifndef DJINTERP_UTIL_SORT_INSERTION_SORT_HPP
#define DJINTERP_UTIL_SORT_INSERTION_SORT_HPP 1

// std
#include <functional>  // std::less
#include <iterator>    // std::iterator_traits
// djinterp
#include "../../djinterp.hpp"           // framework root
#include "./insertion_sort_common.hpp"  // internal::insertion_sort_apply
#include "./sort_common.hpp"            // sort_order,
                                        // internal::DOrderComparator


NS_DJINTERP


//==============================================================================
// 1.  IMPLEMENTATION
//==============================================================================

NS_INTERNAL

    /**
     * @brief Performs insertion sort on [_first, _last).
     *
     * @note A single sweep is the whole sort, so unlike bubble_sort_apply there
     *       is no loop here. What would be the driver's loop lives inside
     *       placement instead, as the backward scan that finds where one
     *       element belongs.
     *
     * @note Quick_sort.hpp calls this for the sub-ranges it stops subdividing,
     *       so the name is load-bearing beyond this header.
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
    insertion_sort_apply(
        RandomIterator _first,
        RandomIterator _last,
        Comparator     _comparator
    )
    {
        typedef typename std::iterator_traits<RandomIterator>::difference_type
            difference_type;

        insertion_pass(_first,
                       static_cast<difference_type>(0),
                       _last - _first,
                       _comparator);

        return;
    }

NS_END  // internal


//==============================================================================
// 2.  ENTRY POINTS
//==============================================================================

// 2.1    insertion_sort(first, last, comp)
//------------------------------------------------------------------------------
/**
 * @brief Sorts the range [_first, _last) using insertion sort with the
 *        comparator _comparator.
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
insertion_sort(
    RandomIterator _first,
    RandomIterator _last,
    Comparator     _comparator
)
{
    internal::insertion_sort_apply(_first,
                                   _last,
                                   _comparator);

    return;
}

// 2.2    insertion_sort(first, last) (C++11+)
//------------------------------------------------------------------------------
// Uses operator< via std::less<value_type>.

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

/**
 * @brief Sorts the range [_first, _last) using insertion sort with the default
 *        ascending comparator.
 *
 * @tparam    RandomIterator  a random-access iterator.
 * @param[in] _first          the range's first element.
 * @param[in] _last           one past the range's last element.
 */
template<typename RandomIterator>
void
insertion_sort(
    RandomIterator _first,
    RandomIterator _last
)
{
    typedef typename std::iterator_traits<RandomIterator>::value_type
        value_type;

    internal::insertion_sort_apply(_first,
                                   _last,
                                   std::less<value_type>());

    return;
}

#endif  // C++11

// 2.3    insertion_sort_ordered(first, last, comp, order)
//------------------------------------------------------------------------------
// Wraps the comparator to honour sort_order at runtime.

/**
 * @brief Sorts the range [_first, _last) using insertion sort, adapting
 *        _comparator to the requested _order. The C++ counterpart of the C
 *        module's _order parameter: there the direction is passed to the call,
 *        here it is folded into the comparator, which costs the same and
 *        composes better.
 *
 * @note Takes a sort_order rather than a bool, matching the other _ordered
 *       entry points and matching what internal::DOrderComparator's constructor
 *       accepts - the previous `bool _ascending` parameter could not compile,
 *       since sort_order is a scoped enum and admits no implicit conversion
 *       from bool.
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
insertion_sort_ordered(
    RandomIterator    _first,
    RandomIterator    _last,
    Comparator        _comparator,
    sort_order::value _order
)
{
    internal::DOrderComparator<Comparator> wrapped(_comparator,
                                                   _order);

    internal::insertion_sort_apply(_first,
                                   _last,
                                   wrapped);

    return;
}

NS_END  // djinterp


#endif  // DJINTERP_UTIL_SORT_INSERTION_SORT_HPP
