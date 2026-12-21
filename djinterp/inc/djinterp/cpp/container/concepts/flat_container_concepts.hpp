/*******************************************************************************
* djinterp [container]                               flat_container_concepts.hpp
*
* C++20 concepts for the flat side of the structure axis.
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
*   Include it and constrain a template with LeafOnlyContainer,
* StrictlyLeafOnlyContainer and the rest; each is exactly its trait in
* flat_container_traits.hpp, whose ::value and _v forms serve below C++20.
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
* path:      /inc/djinterp/cpp/container/concepts/flat_container_concepts.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.14
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FLATNESS (the complement of nesting)
    ------------------------------------
*/

#ifndef DJINTERP_CONTAINER_CONCEPTS_FLAT_CONTAINER_CONCEPTS_HPP
#define DJINTERP_CONTAINER_CONCEPTS_FLAT_CONTAINER_CONCEPTS_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../djinterp.hpp"                   // framework root
#include "../traits/flat_container_traits.hpp"  // is_flat_container,
                                                // is_strictly_flat_container

#if D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS


NS_DJINTERP


//==============================================================================
// 1.  FLATNESS (the complement of nesting)
//==============================================================================

// LeafOnlyContainer
//   concept: a container that does NOT nest - depth 1, leaves only. Defined
// as the complement of nesting over container-shaped types, so every nuance of
// that verdict carries over: a node_type keeps a type OUT of this.
template<typename Type>
concept LeafOnlyContainer = is_flat_container_v<Type>;

// StrictlyLeafOnlyContainer
//   concept: flat AND of value_type-chain depth exactly 1 - flat by the DEPTH
// measure, not merely by the absence of the hierarchy signals. The two differ
// only for a type whose flatness rests on a tag.
template<typename Type>
concept StrictlyLeafOnlyContainer = is_strictly_flat_container_v<Type>;

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_CONCEPTS_FLAT_CONTAINER_CONCEPTS_HPP
