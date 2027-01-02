/*******************************************************************************
* djinterp [container]                         threadsafe_container_concepts.hpp
*
* C++20 concepts for the lock surface of the thread-safety axis.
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
*   Include it and constrain a template with ThreadsafeContainer,
* SharedLockableContainer, VersionedContainer and the rest; each is exactly its
* trait in threadsafe_container_traits.hpp, whose ::value and _v forms serve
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
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/container/concepts/threadsafe_container_concepts.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.14
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE LOCK SURFACE
    ----------------
*/

#ifndef DJINTERP_CONTAINER_CONCEPTS_THREADSAFE_CONTAINER_CONCEPTS_HPP
#define DJINTERP_CONTAINER_CONCEPTS_THREADSAFE_CONTAINER_CONCEPTS_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// djinterp
#include "../../djinterp.hpp"                         // framework root
#include "../traits/threadsafe_container_traits.hpp"  // has_lock_method,
                                                      // has_lock_policy_type,
                                                      // has_lock_shared_method

#if D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS


NS_DJINTERP


//==============================================================================
// 1.  THE LOCK SURFACE
//==============================================================================

// ThreadsafeContainer
//   concept: exposes lock() / unlock(). Named `lockable_`:
// threadsafe_container is a class in this namespace.
template<typename Type>
concept ThreadsafeContainer =
    ( has_lock_method_v<clean_t<Type>> &&
      has_unlock_method_v<clean_t<Type>> );

// SharedLockableContainer
//   concept: exposes lock_shared() - many readers, one writer.
template<typename Type>
concept SharedLockableContainer = has_lock_shared_method_v<Type>;

// TryLockableContainer
//   concept: exposes try_lock() - acquisition that may FAIL rather than
// block, which is the only kind a caller can back out of.
template<typename Type>
concept TryLockableContainer = has_try_lock_method_v<Type>;

// DeclaresLockPolicy
//   concept: carries a lock_policy_type - it names HOW it is guarded, rather
// than leaving the caller to infer it from the surface.
template<typename Type>
concept DeclaresLockPolicy = has_lock_policy_type_v<Type>;

// VersionedContainer
//   concept: exposes a version stamp - the basis of optimistic reads, where
// you check afterwards whether what you read was torn.
template<typename Type>
concept VersionedContainer = has_version_method_v<Type>;

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_CONCEPTS_THREADSAFE_CONTAINER_CONCEPTS_HPP
