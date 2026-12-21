/*******************************************************************************
* djinterp [meta]                                           storage_concepts.hpp
*
* C++20 concepts over storage.hpp's siting traits.
*   The concepts add no policy. Each is exactly one of storage.hpp's
* storage-siting traits, spelled so it can constrain a template instead of
* gating one through enable_if. The trait stays the single source of truth.
*   Names. meta/concepts.hpp already owns the general type-level concepts (the
* `_c` family), and constexpr_iterator_concepts.hpp the constexpr-iteration
* ones; neither is duplicated here. Where an obvious name is otherwise taken,
* the concept takes a form that cannot collide - a concept and a class of one
* name in one namespace is a hard redeclaration.
*   Portability. Gated on C++20 + concepts. Below that the header declares no
* concept, and callers use the traits' `::value` / `_v` forms directly.
*
* HOW TO USE
* ----------
*   Include it and constrain a template with StaticStorageTyped<T>,
* DynamicStorageTyped<T>, HybridStorageTyped<T> or DeclaresStorageDuration<T>.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty, and below
* C++20 or without concepts it declares no concept.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/meta/concepts/storage_concepts.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.14
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SITING, AT THE TYPE LEVEL
    -------------------------
2.  THE OPT-IN
    ----------
*/

#ifndef DJINTERP_META_CONCEPTS_STORAGE_CONCEPTS_HPP
#define DJINTERP_META_CONCEPTS_STORAGE_CONCEPTS_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../djinterp.hpp"   // framework root
#include "../type_utility.hpp"  // clean_t
#include "../storage.hpp"       // is_*_storage_type_v, has_storage_duration_*

#if D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS


NS_DJINTERP


//==============================================================================
// 1.  SITING, AT THE TYPE LEVEL
//==============================================================================

// StaticStorageTyped
// concept: the type IS its own storage duration - statically sited. This is
// the meta-level predicate on a type; the container-level view
// (StaticStorageContainer) is built on top of it and is usually what you want.
template<typename Type>
concept StaticStorageTyped =
    is_static_storage_type_v<clean_t<Type>>;

// DynamicStorageTyped
//   concept: dynamically sited at the type level - cells acquired out of line.
template<typename Type>
concept DynamicStorageTyped =
    is_dynamic_storage_type_v<clean_t<Type>>;

// HybridStorageTyped
// concept: spans both at the type level - small-buffer optimisation, which is
// declared and not detected.
template<typename Type>
concept HybridStorageTyped =
    is_hybrid_storage_type_v<clean_t<Type>>;


//==============================================================================
// 2.  THE OPT-IN
//==============================================================================

// DeclaresStorageDuration
// concept: carries the static `storage_duration_category` member - the
// highest- priority signal, the way a type corrects a misread or pins SBO.
template<typename Type>
concept DeclaresStorageDuration =
    has_storage_duration_category_v<clean_t<Type>>;

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS

#endif  // floor, for now


#endif  // DJINTERP_META_CONCEPTS_STORAGE_CONCEPTS_HPP
