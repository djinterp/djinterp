/*******************************************************************************
* djinterp [container]                       hierarchical_container_concepts.hpp
*
* C++20 concepts for the nesting side of the structure axis.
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
*   Include it and constrain a template with ContainerShaped,
* HierarchicalContainer, DeclaresNodeSummand and the rest; each is exactly its
* trait in hierarchical_container_traits.hpp, whose ::value and _v forms serve
* below C++20.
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
* path:      /inc/djinterp/cpp/container/concepts/hierarchical_container_concepts.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.14
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  NESTING
    -------
*/

#ifndef DJINTERP_CONTAINER_CONCEPTS_HIERARCHICAL_CONTAINER_CONCEPTS_HPP
#define DJINTERP_CONTAINER_CONCEPTS_HIERARCHICAL_CONTAINER_CONCEPTS_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../djinterp.hpp"                           // framework root
#include "../traits/hierarchical_container_traits.hpp"  // the wrapped traits

#if D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS


NS_DJINTERP


//==============================================================================
// 1.  NESTING
//==============================================================================

// ContainerShaped
//   concept: quacks like a container - a value_type and a const size(). The
// recursion guard the whole structure axis rests on.
template<typename Type>
concept ContainerShaped = is_container_shape_v<Type>;

// HierarchicalContainer
//   concept: it NESTS: T = tau + F[T] with the node summand present, depth >=
// 2. Named in PascalCase; every concept is, so a concept and a same-named
// snake_case class cannot collide and the natural name is safe.
template<typename Type>
concept HierarchicalContainer = is_hierarchical_container_v<Type>;

// DeclaresNodeSummand
//   concept: advertises F[T] directly - a node_type that is itself
// container-shaped. The STRONG signal: it decides outright, and a flat tag
// cannot override it. One does not un-nest a declared node summand.
template<typename Type>
concept DeclaresNodeSummand = has_node_summand_v<Type>;

// DeclaresStructureCategory
//   concept: carries the opt-in flat / hierarchical tag. The way to assert
// nesting the value_type chain cannot expose - a trie, whose value_type is
// just its mapped type, is exactly this case.
template<typename Type>
concept DeclaresStructureCategory = has_structure_category_v<Type>;

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_CONCEPTS_HIERARCHICAL_CONTAINER_CONCEPTS_HPP
