/*******************************************************************************
* djinterp [container]                             element_relation_concepts.hpp
*
* C++20 concepts for the element relations.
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
*   Include it and constrain a template with EqualityComparableElements,
* TotallyOrderedElements, EqualityComparableContainer and the rest; each is
* exactly its trait in element_relation_traits.hpp, whose ::value and _v forms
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
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/container/concepts/element_relation_concepts.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.14
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT THE ELEMENTS SUPPORT
    -------------------------
2.  WHAT THE CONTAINER ITSELF SUPPORTS
    ----------------------------------
*/

#ifndef DJINTERP_CONTAINER_CONCEPTS_ELEMENT_RELATION_CONCEPTS_HPP
#define DJINTERP_CONTAINER_CONCEPTS_ELEMENT_RELATION_CONCEPTS_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../djinterp.hpp"                     // framework root
#include "../traits/element_relation_traits.hpp"  // the wrapped traits

#if D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS


NS_DJINTERP


//==============================================================================
// 1.  WHAT THE ELEMENTS SUPPORT
//==============================================================================

// EqualityComparableElements
//   concept: the ELEMENTS compare for equality. This is the precondition for
// content equality of the containers - not the same thing as the containers
// themselves being comparable.
template<typename Type>
concept EqualityComparableElements = has_equality_comparable_elements_v<Type>;

// OrderedComparableElements
//   concept: the elements admit <, so the container can be ordered by content.
template<typename Type>
concept OrderedComparableElements = has_less_than_comparable_elements_v<Type>;

// TotallyOrderedElements
//   concept: the elements are TOTALLY ordered - every pair is comparable,
// which is what a sort actually needs and what < alone does not promise.
template<typename Type>
concept TotallyOrderedElements = has_totally_ordered_elements_v<Type>;


//==============================================================================
// 2.  WHAT THE CONTAINER ITSELF SUPPORTS
//==============================================================================

// EqualityComparableContainer
//   concept: the CONTAINER compares for equality, directly.
template<typename Type>
concept EqualityComparableContainer = is_equality_comparable_container_v<Type>;

// OrderedComparableContainer
//   concept: the container compares with <.
template<typename Type>
concept OrderedComparableContainer = is_ordered_comparable_container_v<Type>;

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_CONCEPTS_ELEMENT_RELATION_CONCEPTS_HPP
