/*******************************************************************************
* djinterp [utility]                                          selection_sort.hpp
*
* Selection sort: the sequential driver.
*   In-place, iterative, comparison-based, not stable. Each position takes the
* minimum of everything that remains, exchanged in from wherever it was found.
* The driver is a single call into selection_sort_common.hpp, so a concurrent
* driver - which parallelises the scan rather than the sort - shares the
* primitives rather than restating them.
*
*   Choose it for the writes, never for the comparisons. It always performs
* n(n-1)/2 comparisons, so insertion_sort beats it on every input, ordered or
* not. What it offers is at most n-1 exchanges regardless of how disordered the
* input is: an element travelling from the end of the range to the front costs
* one exchange, where bubble and insertion would touch every slot between. That
* trade pays when elements are large and comparison is cheap.
*
*   Why this is not the C module with a template on top, and why the answer is
* different this time. The practical half is unchanged: calling d_selection_sort
* would cost an indirect call per comparison, and this algorithm is nothing but
* comparisons, so it pays for that more heavily than the others do.
*
*   The other half changed. For bubble and insertion the duplication was free of
* risk, because those are stable and "sorted and stable" names exactly one
* arrangement - two correct implementations could not disagree. Selection is not
* stable, so the sorted arrangement is not unique and two correct
* implementations genuinely can differ. Agreement here is bought, not given, and
* what buys it is that both modules implement the same two normative choices:
* the scan runs forward, and only a strict precedence displaces the incumbent.
* Both are stated in selection_sort_common.hpp, and the parity check exercises
* them - for this algorithm that check can actually fail, which is not true of
* the two before it.
*
*   Complexity:
*     best:       O(n^2)    (the scan cannot be cut short)
*     average:    O(n^2)
*     worst:      O(n^2)
*     exchanges:  O(n)      (at most n-1; the reason to choose it)
*     space:      O(1)
*     stable:     no
*
*   Requirements. RandomIterator must be a random-access iterator; the element
* type must be swappable. Comparator must be a std::sort-convention binary
* predicate - which every model of is_comparator is, so the composed comparators
* from the functional layer drop in unchanged.
*
*   Note that composing a tie-break onto the comparator does not make this sort
* stable; it makes ties rarer. Only a total order on the elements would, at
* which point stability has no meaning.
*
* HOW TO USE
* ----------
*   Include selection_sort.hpp and call selection_sort on a random-access range,
* with a comparator or without one (then std::less), or selection_sort_ordered
* with a sort_order:
*
*     selection_sort(v.begin(), v.end());
*     selection_sort(v.begin(), v.end(), by_key(&person::age));
*     selection_sort_ordered(v.begin(), v.end(), std::less<int>(),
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
* path:      /inc/djinterp/cpp/util/sort/selection_sort.hpp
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
    1.  selection_sort(first, last, comp)
    2.  selection_sort(first, last) (C++11+)
    3.  selection_sort_ordered(first, last, comp, order)
*/

#ifndef DJINTERP_UTIL_SORT_SELECTION_SORT_HPP
#define DJINTERP_UTIL_SORT_SELECTION_SORT_HPP 1

// std
#include <functional>  // std::less
#include <iterator>    // std::iterator_traits
// djinterp
#include "../../djinterp.hpp"           // framework root
#include "./selection_sort_common.hpp"  // internal::selection_sort_apply
#include "./sort_common.hpp"            // sort_order,
                                        // internal::DOrderComparator


NS_DJINTERP


//==============================================================================
// 1.  IMPLEMENTATION
//==============================================================================

NS_INTERNAL

    /**
     * @brief Performs selection sort on [_first, _last).
     *
     * @note A single sweep is the whole sort, so like insertion_sort_apply and
     *       unlike bubble_sort_apply there is no loop here.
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
    selection_sort_apply(
        RandomIterator _first,
        RandomIterator _last,
        Comparator     _comparator
    )
    {
        typedef typename std::iterator_traits<RandomIterator>::difference_type
            difference_type;

        selection_pass(_first,
                       static_cast<difference_type>(0),
                       _last - _first,
                       _comparator);

        return;
    }

NS_END  // internal


//==============================================================================
// 2.  ENTRY POINTS
//==============================================================================

// 2.1    selection_sort(first, last, comp)
//------------------------------------------------------------------------------
/**
 * @brief Sorts the range [_first, _last) using selection sort with the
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
selection_sort(
    RandomIterator _first,
    RandomIterator _last,
    Comparator     _comparator
)
{
    internal::selection_sort_apply(_first,
                                   _last,
                                   _comparator);

    return;
}

// 2.2    selection_sort(first, last) (C++11+)
//------------------------------------------------------------------------------
// Uses operator< via std::less<value_type>.

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

/**
 * @brief Sorts the range [_first, _last) using selection sort with the default
 *        ascending comparator.
 *
 * @tparam    RandomIterator  a random-access iterator.
 * @param[in] _first          the range's first element.
 * @param[in] _last           one past the range's last element.
 */
template<typename RandomIterator>
void
selection_sort(
    RandomIterator _first,
    RandomIterator _last
)
{
    typedef typename std::iterator_traits<RandomIterator>::value_type
        value_type;

    internal::selection_sort_apply(_first,
                                   _last,
                                   std::less<value_type>());

    return;
}

#endif  // C++11

// 2.3    selection_sort_ordered(first, last, comp, order)
//------------------------------------------------------------------------------
// Wraps the comparator to honour sort_order at runtime.

/**
 * @brief Sorts the range [_first, _last) using selection sort, adapting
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
selection_sort_ordered(
    RandomIterator    _first,
    RandomIterator    _last,
    Comparator        _comparator,
    sort_order::value _order
)
{
    internal::DOrderComparator<Comparator> wrapped(_comparator,
                                                   _order);

    internal::selection_sort_apply(_first,
                                   _last,
                                   wrapped);

    return;
}

NS_END  // djinterp


#endif  // DJINTERP_UTIL_SORT_SELECTION_SORT_HPP
