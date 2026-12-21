/*******************************************************************************
* djinterp [container]                          read_only_container_concepts.hpp
*
* C++20 concepts for the read-only corner of the access axis.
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
*   Include it and constrain a template with ReadOnlyContainer and the rest;
* each is exactly its trait in read_only_container_traits.hpp, whose ::value and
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
* path:      /inc/djinterp/cpp/container/concepts/read_only_container_concepts.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.14
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  RESTRICTION: OBSERVE ONLY
    -------------------------
*/

#ifndef DJINTERP_CONTAINER_CONCEPTS_READ_ONLY_CONTAINER_CONCEPTS_HPP
#define DJINTERP_CONTAINER_CONCEPTS_READ_ONLY_CONTAINER_CONCEPTS_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../djinterp.hpp"                        // framework root
#include "../traits/read_only_container_traits.hpp"  // is_read_only_container

#if D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS


NS_DJINTERP


//==============================================================================
// 1.  RESTRICTION: OBSERVE ONLY
//==============================================================================

// ReadOnlyContainer
//   concept: a handle grants observation but NOT mutation. This is the
// capability of the HANDLE, not the intrinsic mutability of the type: a
// read_only handle to a fully mutable container reads read_only, and should.
template<typename Type>
concept ReadOnlyContainer = is_read_only_container_v<Type>;

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_CONCEPTS_READ_ONLY_CONTAINER_CONCEPTS_HPP
