/*******************************************************************************
* djinterp [container]                       container_multiplicity_concepts.hpp
*
* C++20 concepts for the multiplicity axis.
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
*   Include it and constrain a template with UniqueContainer, MultisetContainer,
* CountableContainer and the rest; each is exactly its trait in
* container_multiplicity_traits.hpp, whose ::value and _v forms serve below
* C++20.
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
* path:      /inc/djinterp/cpp/container/concepts/container_multiplicity_concepts.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.14
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE OCCURRENCE BOUND M
    ----------------------
2.  SIGNALS
    -------
*/

#ifndef DJINTERP_CONTAINER_CONCEPTS_CONTAINER_MULTIPLICITY_CONCEPTS_HPP
#define DJINTERP_CONTAINER_CONCEPTS_CONTAINER_MULTIPLICITY_CONCEPTS_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../djinterp.hpp"                           // framework root
#include "../traits/container_multiplicity_traits.hpp"  // the wrapped traits

#if D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS


NS_DJINTERP


//==============================================================================
// 1.  THE OCCURRENCE BOUND M
//==============================================================================

// UniqueContainer
//   concept: one occurrence per equivalence class, m = 1 - set semantics.
template<typename Type>
concept UniqueContainer = is_unique_container_v<Type>;

// MultisetContainer
//   concept: a genuine equivalence with m > 1 - duplicates admitted.
template<typename Type>
concept MultisetContainer = is_multiset_container_v<Type>;

// SequenceMultiplicityContainer
//   concept: comparator-less: identity equivalence, m = infinity, copies
// distinguished by position. Named in PascalCase; every concept is, so a
// concept and a same-named snake_case class cannot collide and the natural
// name is safe.
template<typename Type>
concept SequenceMultiplicityContainer = is_sequence_container_v<Type>;


//==============================================================================
// 2.  SIGNALS
//==============================================================================

// CountableContainer
//   concept: the axis guard - a value_type and a const-callable size().
template<typename Type>
concept CountableContainer = is_countable_container_v<Type>;

// DeclaresMultiplicityBound
//   concept: carries the opt-in static `DMultiplicity` - the authoritative
// override, and the only way to state a bound with no structural tell (a
// bounded multiset, or a keyed container whose insert takes a key and a value
// rather than one value_type).
template<typename Type>
concept DeclaresMultiplicityBound = has_multiplicity_bound_v<Type>;

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_CONCEPTS_CONTAINER_MULTIPLICITY_CONCEPTS_HPP
