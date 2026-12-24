/*******************************************************************************
* djinterp [container]                                      sorted_container.hpp
*
* The sortedness axis, and the run-time check of a sorted range.
*   The sortedness axis (the spec, Sortedness), layered on the Order axis.
* Sortedness presupposes positions: a container is sorted with respect to a
* comparator iff it is ordered and, along its positions, comp(e_i, e_{i+1}) is
* non-descending; it is unsorted iff ordered but not in the comparator's order
* (it still has an order, just not that one). For an unordered container
* positional sortedness is not applicable - it has no positions to be sorted -
* yet a comparator-equipped one (a set, a map) admits a unique monotone
* enumeration, "sorted by construction" as an invariant of how it enumerates
* rather than a checkable property of stored positions.
*   At the type level the axis reads:
*     non_container    - not an (iterable) container;
*     unordered        - unordered, no comparator: positional sortedness N/A,
*                        no monotone enumeration (a hash-ordered set / map);
*     monotone         - unordered but comparator-equipped:
*                        sorted-by-construction enumeration (an ordered set /
*                        map / multiset / multimap);
*     order_dependent  - ordered: sortedness is a property of the instance, not
*                        of the type (a plain sequence may or may not be
*                        sorted); and
*     sorted           - ordered and guaranteed in comparator order - a closed
*                        interval (arithmetic, monotone by construction) or a
*                        sequence that asserts a sorted invariant (opt-in).
*   For an order_dependent container the property is checkable at runtime, which
* is what is_sorted_range performs; for a monotone or sorted type, enumeration
* yields comparator order with no check needed. A comparator is detected as a
* key_compare alias; a sorted sequence opts in through a static
* `sorted_invariant` constant; and interval bounds mark the arithmetic sorted
* case.
*   Portability. C++11 baseline; `_v` companions degrade with the language as
* the rest do.
*
* HOW TO USE
* ----------
*   Include it and call is_sorted_range(c) (with a comparator, if not <) on an
* order-dependent container; the type-level verdicts are in
* traits/sorted_container_traits.hpp, which this includes.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/container/sorted_container.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.30
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SORTEDNESS CLASSIFIERS
    ----------------------
2.  INSTANCE-LEVEL SORTEDNESS (the checkable property)
    --------------------------------------------------
3.  AGGREGATE SNAPSHOT
    ------------------
*/

#ifndef DJINTERP_CONTAINER_SORTED_CONTAINER_HPP
#define DJINTERP_CONTAINER_SORTED_CONTAINER_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <algorithm>    // std::is_sorted
#include <iterator>     // std::begin, std::end
#include <type_traits>  // std::enable_if
// djinterp
#include "../djinterp.hpp"                       // framework root
#include "../meta/trait_detect.hpp"              // D_TYPE_TRAIT_* detection
                                                 // macros, D_VOID_T
#include "./traits/sorted_container_traits.hpp"  // DSortedness classifiers
                                                 // (canonical home)


NS_DJINTERP


//==============================================================================
// 1.  SORTEDNESS CLASSIFIERS
//==============================================================================
//   The sortedness signals (has_key_compare / interval-bounds /
// sorted_invariant
// helpers), the sortedness enum + sortedness_of, and the type-level predicates
// is_sorted_container / is_unsorted_container / is_monotone_container /
// admits_sorted_enumeration are owned by sorted_container_traits.hpp (included
// above) and re-exported through it. This file provides only the instance-level
// check (section 2) that the traits header defers here.  Earlier revisions
// carried a verbatim copy of the classifiers; the duplicates were removed to
// end the one-definition-rule conflict.


//==============================================================================
// 2.  INSTANCE-LEVEL SORTEDNESS (the checkable property)
//==============================================================================

// is_sorted_range
//   function: for an ORDERED container - whose sortedness is a property of the
// instance - reports whether THIS container's elements are in non-descending
// order along their positions. (For a monotone or sorted type no check is
// needed; enumeration is already in comparator order.)
template<typename Container>
typename std::enable_if<
    is_ordered_container<Container>::value,
    bool
>::type
is_sorted_range(
    const Container& _container
)
{
    return std::is_sorted(std::begin(_container), std::end(_container));
}

// is_sorted_range (custom comparator)
//   function: as above, against a supplied comparator.
template<typename Container,
         typename Compare>
typename std::enable_if<
    is_ordered_container<Container>::value,
    bool
>::type
is_sorted_range(
    const Container& _container,
    Compare           _cmp
)
{
    return std::is_sorted(std::begin(_container), std::end(_container), _cmp);
}


//==============================================================================
// 3.  AGGREGATE SNAPSHOT
//==============================================================================
//   DSortedContainerClass is owned by sorted_container_traits.hpp (included
// above); the duplicate that lived here was removed.

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_SORTED_CONTAINER_HPP
