/*******************************************************************************
* djinterp [container]                             sorted_container_concepts.hpp
*
* C++20 concepts for the sortedness axis.
*   The concepts add no policy. Each is exactly its trait, spelled so it can
* constrain a template instead of gating one through enable_if. The trait stays
* the single source of truth.
*   Names. Where the obvious name is taken by a container class in this
* namespace, the concept takes an adjective form instead. A concept and a class
* of the same name in one namespace is a hard redeclaration, and this framework
* has already been bitten by that three times.
*   Portability. Gated on C++20 + concepts. Below that the header is empty and
* callers use the `::value` / `_v` forms directly.
*
* HOW TO USE
* ----------
*   Include it and constrain a template with SortedEnumerable,
* MonotoneContainer, SortedContainer and the rest; each is exactly its trait in
* sorted_container_traits.hpp, whose ::value and _v forms serve below C++20.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++20 it is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/container/concepts/sorted_container_concepts.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.14
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE PROMISE THE TYPE MAKES
    --------------------------
*/

#ifndef DJINTERP_CONTAINER_CONCEPTS_SORTED_CONTAINER_CONCEPTS_HPP
#define DJINTERP_CONTAINER_CONCEPTS_SORTED_CONTAINER_CONCEPTS_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../djinterp.hpp"                     // framework root
#include "../traits/sorted_container_traits.hpp"  // admits_sorted_enumeration,
                                                  // is_monotone_container,
                                                  // is_sorted_container

#if D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS


NS_DJINTERP


//==============================================================================
// 1.  THE PROMISE THE TYPE MAKES
//==============================================================================

// SortedEnumerable
//   concept: enumerating it is GUARANTEED to yield comparator order -
// monotone (keyed, comparator-equipped) or sorted (positional, invariant-held).
// This is the property that lets a container be PRESENTED in order without
// sorting it, and it is the whole point of a radix tree.
template<typename Type>
concept SortedEnumerable = admits_sorted_enumeration_v<Type>;

// MonotoneContainer
//   concept: keyed AND comparator-equipped: no positions, but the enumeration
// is sorted by construction. A hash-ordered container has no comparator and is
// not this.
template<typename Type>
concept MonotoneContainer = is_monotone_container_v<Type>;

// SortedContainer
//   concept: positional, and the positions are held in comparator order by
// invariant. Named for the guarantee - `sorted_container` is a header and a
// mixin here.
template<typename Type>
concept SortedContainer = is_sorted_container_v<Type>;

// UnsortedContainer
//   concept: a container whose positions are NOT guaranteed in comparator
// order. Gated on being a container, so a non-container reports false rather
// than a vacuous true - which is what separates this from a bare negation.
template<typename Type>
concept UnsortedContainer = is_unsorted_container_v<Type>;

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_CONCEPTS_SORTED_CONTAINER_CONCEPTS_HPP
