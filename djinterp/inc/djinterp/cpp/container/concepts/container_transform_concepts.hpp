/*******************************************************************************
* djinterp [container]                          container_transform_concepts.hpp
*
* C++20 concepts for the transform axis.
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
*   Include it and constrain a template with TransformableContainer,
* NativelyTransformableContainer, TransformSourceContainer and the rest; each is
* exactly its trait in container_transform_traits.hpp, whose ::value and _v
* forms serve below C++20.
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
* path:      /inc/djinterp/cpp/container/concepts/container_transform_concepts.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.14
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TRANSFORMABILITY
    ----------------
*/

#ifndef DJINTERP_CONTAINER_CONCEPTS_CONTAINER_TRANSFORM_CONCEPTS_HPP
#define DJINTERP_CONTAINER_CONCEPTS_CONTAINER_TRANSFORM_CONCEPTS_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../djinterp.hpp"                        // framework root
#include "../traits/container_transform_traits.hpp"  // the wrapped traits

#if D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS


NS_DJINTERP


//==============================================================================
// 1.  TRANSFORMABILITY
//==============================================================================

// TransformableContainer
//   concept: can be transformed into a container of its own kind - walked AND
// rebuilt.
template<typename Type>
concept TransformableContainer = is_container_transformable_v<Type>;

// NativelyTransformableContainer
//   concept: carries its OWN transform, so it need not go through the generic
// walk- and-rebuild - and can keep structure the generic path would have to
// discard.
template<typename Type>
concept NativelyTransformableContainer = has_native_transform_v<Type>;

// TransformSourceContainer
//   concept: can be transformed FROM even if not INTO. The same asymmetry
// filtering has, and for the same reason: a container whose elements do not
// carry their keys can be read but not rebuilt elementwise.
template<typename Type>
concept TransformSourceContainer = is_transform_source_v<Type>;

// TransformInputOnlyContainer
//   concept: the explicit statement of that asymmetry: readable, not
// rebuildable.
template<typename Type>
concept TransformInputOnlyContainer = is_transform_input_only_v<Type>;

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_CONCEPTS_CONTAINER_TRANSFORM_CONCEPTS_HPP
