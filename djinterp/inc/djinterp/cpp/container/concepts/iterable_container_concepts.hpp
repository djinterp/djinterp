/*******************************************************************************
* djinterp [container]                           iterable_container_concepts.hpp
*
* C++20 concepts for the iterability axis.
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
*   Include it and constrain a template with IterableContainer,
* ConstIterableContainer, MutablyIterableContainer and the rest; each is exactly
* its trait in iterable_container_traits.hpp, whose ::value and _v forms serve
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
* path:      /inc/djinterp/cpp/container/concepts/iterable_container_concepts.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.14
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TRAVERSAL
    ---------
2.  MODE (a capability order: none < const < non-const)
    ---------------------------------------------------
*/

#ifndef DJINTERP_CONTAINER_CONCEPTS_ITERABLE_CONTAINER_CONCEPTS_HPP
#define DJINTERP_CONTAINER_CONCEPTS_ITERABLE_CONTAINER_CONCEPTS_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../djinterp.hpp"                       // framework root
#include "../traits/iterable_container_traits.hpp"  // the wrapped traits

#if D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS


NS_DJINTERP


//==============================================================================
// 1.  TRAVERSAL
//==============================================================================

// IterableContainer
//   concept: exposes a begin()/end() traversal. Two thirds of the trait system
// keys on this - copy, merge, filter, conversion, transform all walk elements
// - so a container without it is not less convenient, it is INVISIBLE.
template<typename Type>
concept IterableContainer = is_iterable_container_v<Type>;

// PositionalOnlyContainer
//   concept: looks like a container (it has value_type) but offers NO
// traversal - positional access only.
template<typename Type>
concept PositionalOnlyContainer = is_non_iterable_container_v<Type>;


//==============================================================================
// 2.  MODE (a capability order: none < const < non-const)
//==============================================================================

// ConstIterableContainer
//   concept: a read-only visit is available.
template<typename Type>
concept ConstIterableContainer = is_const_iterable_container_v<Type>;

// MutablyIterableContainer
//   concept: *begin() is a settable lvalue - values may be REPLACED at
// existing positions. This does NOT subsume insertion or erasure; that is the
// Mutability axis.
template<typename Type>
concept MutablyIterableContainer = is_mutable_iterable_container_v<Type>;

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_CONCEPTS_ITERABLE_CONTAINER_CONCEPTS_HPP
