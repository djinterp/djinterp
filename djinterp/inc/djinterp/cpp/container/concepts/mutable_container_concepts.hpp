/*******************************************************************************
* djinterp [container]                            mutable_container_concepts.hpp
*
* C++20 concepts for the mutability axis.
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
*   Include it and constrain a template with MutableContainerType,
* ElementMutableContainerType, StructurallyMutableContainerType and the rest;
* each is exactly its trait in mutable_container_traits.hpp, whose ::value and
* _v forms serve below C++20.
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
* path:      /inc/djinterp/cpp/container/concepts/mutable_container_concepts.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.14
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT MAY CHANGE
    ---------------
*/

#ifndef DJINTERP_CONTAINER_CONCEPTS_MUTABLE_CONTAINER_CONCEPTS_HPP
#define DJINTERP_CONTAINER_CONCEPTS_MUTABLE_CONTAINER_CONCEPTS_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../djinterp.hpp"                      // framework root
#include "../traits/mutable_container_traits.hpp"  // the wrapped traits

#if D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS


NS_DJINTERP


//==============================================================================
// 1.  WHAT MAY CHANGE
//==============================================================================

// MutableContainerType
//   concept: something may change - values, structure, or both.
template<typename Type>
concept MutableContainerType = is_mutable_container_v<Type>;

// ImmutableContainerType
//   concept: container-shaped and nothing may change.
template<typename Type>
concept ImmutableContainerType = is_immutable_container_v<Type>;

// ElementMutableContainerType
//   concept: an EXISTING element may be overwritten in place. The probe is
// sequence- shaped (a settable operator[] or data()), so an associative
// container - std::map included - does not read as this. Not a bug: it is
// what the structural probe can see.
template<typename Type>
concept ElementMutableContainerType = is_element_mutable_container_v<Type>;

// StructurallyMutableContainerType
//   concept: the SET of elements may change - insert, erase, clear, resize.
template<typename Type>
concept StructurallyMutableContainerType =
    is_structurally_mutable_container_v<Type>;

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_CONCEPTS_MUTABLE_CONTAINER_CONCEPTS_HPP
