/*******************************************************************************
* djinterp [container]                              runtime_container_traits.hpp
*
* Structural traits for the run-time end of the lifetime axis.
*   Structural traits for the runtime end of a container's Lifetime axis. A
* container is "runtime-only" when its value cannot be settled in a constant
* expression - heap-backed dynamic storage, virtual functions, or accessors not
* declared constexpr - so its defining data come into being only as the program
* runs. This module is the structural complement of
* constexpr_container_traits.hpp and shares its DContainerLifetime verdict:
*       is_runtime_container<T> == "looks like a container" and
*                                  container_lifetime_of<T> is runtime-only
* i.e. the container shape is present but the compile-time bit is absent.
*   Detection signals:
*     1. the type "looks like a container" - exposes a size() accessor;
*     2. its DContainerLifetime carries no compile-time bit (dynamic
*        lifetime);
*     3. (stronger) heap-storage indicators - an allocator_type alias, or a
*        reserve(size_type) member - which actively require runtime storage.
*   Lifetime vs storage. "Runtime-only" here is a Lifetime statement (when the
* data are fixed), not a Storage one (where the cells live); the two axes are
* linked but distinct, and the only entailment runs from inline storage to a
* compile-time-expressible size. requires_runtime_storage isolates the genuine
* storage signals.
*   Portability. C++11 baseline. Every `_v` companion is emitted through the
* canonical trait_detect macros (inline variable on C++17+, variable template on
* C++14, absent on C++11 - the `::value` member is always present).
*
* HOW TO USE
* ----------
*   Include it and ask is_runtime_container or requires_runtime_storage, or read
* DRuntimeContainerClass<T>.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++17 it is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/container/traits/runtime_container_traits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.25
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  STRUCTURAL SIGNALS
    ------------------
2.  CLASSIFICATION UMBRELLA
    -----------------------
3.  AGGREGATE SNAPSHOT
    ------------------
*/

#ifndef DJINTERP_CONTAINER_TRAITS_RUNTIME_CONTAINER_TRAITS_HPP
#define DJINTERP_CONTAINER_TRAITS_RUNTIME_CONTAINER_TRAITS_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <utility>  // std::declval
// djinterp
#include "../../djinterp.hpp"                // framework root
#include "../../meta/trait_detect.hpp"       // D_TYPE_TRAIT_* macros
#include "../../meta/lifetime.hpp"           // DLifetime, is_runtime_only
#include "./constexpr_container_traits.hpp"  // DContainerLifetime


NS_DJINTERP


//==============================================================================
// 1.  STRUCTURAL SIGNALS
//==============================================================================
//   All probes strip cv-ref via clean_t so the answer agrees for T, const T,
// T&.

// has_size_accessor_signal
//   trait: structural detection of any size() accessor (constexpr or not). The
// "is a container" signal for this module.
D_TYPE_TRAIT_TRUE(has_size_accessor_signal,
    decltype(std::declval<const clean_t<Type>&>().size()))

// has_allocator_alias
//   trait: detects an `allocator_type` member alias - a strong signal of
// heap-backed dynamic storage.
D_TYPE_TRAIT_HAS_TYPE(has_allocator_alias, allocator_type)

// has_reserve_method_signal
//   trait: detects `reserve(size_type)`, present on growable runtime
// containers.
D_TYPE_TRAIT_TRUE(has_reserve_method_signal,
    decltype(std::declval<clean_t<Type>&>().reserve(
        std::declval<std::size_t>())))


//==============================================================================
// 2.  CLASSIFICATION UMBRELLA
//==============================================================================

// is_runtime_container
//   trait: true iff Type is container-shaped yet NOT constexpr-capable - its
// DContainerLifetime is the runtime stage exclusively (a DYNAMIC lifetime).
template<typename Type>
struct is_runtime_container
{
private:
    using clean_type = clean_t<Type>;

public:
    static constexpr bool value =
        ( has_size_accessor_signal<clean_type>::value &&
          is_runtime_only(container_lifetime_of<clean_type>::value) );
};

D_TYPE_TRAIT_VALUE_BOOL(is_runtime_container)

// requires_runtime_storage
//   trait: stronger signal - the container actively requires runtime-only
// storage (a heap allocator and/or growable capacity).
template<typename Type>
struct requires_runtime_storage
{
private:
    using clean_type = clean_t<Type>;

public:
    static constexpr bool value =
        (    has_allocator_alias<clean_type>::value
          || has_reserve_method_signal<clean_type>::value );
};

D_TYPE_TRAIT_VALUE_BOOL(requires_runtime_storage)


//==============================================================================
// 3.  AGGREGATE SNAPSHOT
//==============================================================================

// DRuntimeContainerClass
//   struct: a one-stop summary of the runtime signals and the resulting
// Lifetime verdict, for diagnostics and agent-facing reports.
template<typename Type>
struct DRuntimeContainerClass
{
private:
    using clean_type = clean_t<Type>;

public:
    static constexpr bool is_container_shape =
        has_size_accessor_signal<clean_type>::value;
    static constexpr bool is_runtime =
        is_runtime_container<clean_type>::value;
    static constexpr bool requires_runtime =
        requires_runtime_storage<clean_type>::value;
    static constexpr bool has_allocator =
        has_allocator_alias<clean_type>::value;
    static constexpr DLifetime::value life =
        container_lifetime_of<clean_type>::value;
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TRAITS_RUNTIME_CONTAINER_TRAITS_HPP
