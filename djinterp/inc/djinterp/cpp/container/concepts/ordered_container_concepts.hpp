/*******************************************************************************
* djinterp [container]                            ordered_container_concepts.hpp
*
* C++20 concepts for the order axis.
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
*   Include it and constrain a template with OrderedContainer,
* UnorderedContainer and the rest; each is exactly its trait in
* ordered_container_traits.hpp, whose ::value and _v forms serve below C++20.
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
* path:      /inc/djinterp/cpp/container/concepts/ordered_container_concepts.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.14
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  POSITIONAL IDENTITY
    -------------------
*/

#ifndef DJINTERP_CONTAINER_CONCEPTS_ORDERED_CONTAINER_CONCEPTS_HPP
#define DJINTERP_CONTAINER_CONCEPTS_ORDERED_CONTAINER_CONCEPTS_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../djinterp.hpp"                      // framework root
#include "../traits/ordered_container_traits.hpp"  // is_ordered_container,
                                                   // is_unordered_container

#if D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS


NS_DJINTERP


//==============================================================================
// 1.  POSITIONAL IDENTITY
//==============================================================================

// OrderedContainer
//   concept: iterable and carrying no key_type - a positional sequence, where
// position MEANS something. Named in PascalCase; every concept is, so a
// concept and a same-named snake_case class cannot collide and the natural
// name is safe.
template<typename Type>
concept OrderedContainer = is_ordered_container_v<Type>;

// UnorderedContainer
//   concept: iterable and keyed - identity is the BAG, not any order. An
// associative container is this, and so is a radix tree, even though its
// enumeration happens to come out sorted (that is sortedness, a different
// axis).
template<typename Type>
concept UnorderedContainer = is_unordered_container_v<Type>;

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_CONCEPTS_ORDERED_CONTAINER_CONCEPTS_HPP
