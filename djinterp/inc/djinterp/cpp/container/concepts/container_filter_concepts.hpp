/*******************************************************************************
* djinterp [container]                             container_filter_concepts.hpp
*
* C++20 concepts for the filtering axis.
*   The concepts add no policy. Each is exactly its trait, spelled so it can
* constrain a template instead of gating one through enable_if. The trait stays
* the single source of truth; if a classification is wrong, it is wrong in one
* place. That is the whole point of generating these rather than restating the
* detection logic in `requires` clauses.
*   Portability. Gated on C++20 + concepts. Below that the header is empty and
* callers use the `::value` / `_v` forms directly - which is why nothing else in
* the framework may depend on these concepts.
*
* HOW TO USE
* ----------
*   Include it and constrain a template with filterable_container,
* natively_filterable_container, order_preserving_filter and the rest; each is
* exactly its trait in container_filter_traits.hpp, whose ::value and _v forms
* serve below C++20.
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
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/container/concepts/container_filter_concepts.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.14
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FILTERABILITY
    -------------
2.  WHAT SURVIVES A FILTER
    ----------------------
*/

#ifndef DJINTERP_CONTAINER_CONCEPTS_CONTAINER_FILTER_CONCEPTS_HPP
#define DJINTERP_CONTAINER_CONCEPTS_CONTAINER_FILTER_CONCEPTS_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// djinterp
#include "../../djinterp.hpp"                     // framework root
#include "../traits/container_filter_traits.hpp"  // the wrapped traits

#if D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS


NS_DJINTERP


//==============================================================================
// 1.  FILTERABILITY
//==============================================================================

// filterable_container
//   concept: can be filtered into a container of its own kind - it can be
// walked AND rebuilt.
template<typename Type>
concept filterable_container =
    is_container_filterable_v<clean_t<Type>>;

// natively_filterable_container
//   concept: carries its OWN filter - so filtering need not go through the
// generic walk-and-rebuild path, and can keep structure the generic path would
// have to discard.
template<typename Type>
concept natively_filterable_container =
    has_native_filter_v<clean_t<Type>>;

// filter_source_container
//   concept: can be filtered FROM even if not INTO. A container that can be
// read but not rebuilt elementwise - a radix tree is exactly this, because an
// element carries no key - is a source and not a sink.
template<typename Type>
concept filter_source_container =
    is_filter_source_v<clean_t<Type>>;

// filter_input_only_container
//   concept: the explicit statement of that asymmetry: readable, not
// rebuildable.
template<typename Type>
concept filter_input_only_container =
    is_filter_input_only_v<clean_t<Type>>;


//==============================================================================
// 2.  WHAT SURVIVES A FILTER
//==============================================================================

// order_preserving_filter
//   concept: filtering keeps the order. A filter removes elements; whether the
// SURVIVORS keep their relations is a separate question per axis, and these
// three answer it.
template<typename Type>
concept order_preserving_filter =
    filter_preserves_order_v<clean_t<Type>>;

// uniqueness_preserving_filter
//   concept: filtering cannot introduce duplicates - a restriction of an
// injective map is injective.
template<typename Type>
concept uniqueness_preserving_filter =
    filter_preserves_uniqueness_v<clean_t<Type>>;

// sortedness_preserving_filter
//   concept: filtering keeps the sort - a subsequence of a sorted sequence is
// sorted.
template<typename Type>
concept sortedness_preserving_filter =
    filter_preserves_sortedness_v<clean_t<Type>>;

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_CONCEPTS_CONTAINER_FILTER_CONCEPTS_HPP
