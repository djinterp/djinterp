/*******************************************************************************
* djinterp [container]                           write_only_container_traits.hpp
*
* The write-only corner of the access axis.
*   The write_only corner of the access axis: is_write_only_container, true iff
* a handle to the type grants mutation but not observation of element values - a
* sink. It is the restriction below the read_write baseline
* (read_write_container_traits.hpp) opposite read_only, and it defers entirely
* to that baseline's classifier - it adds no detection of its own, only the
* predicate that picks out the write_only verdict. The shared machinery (the
* structural read / write probes, the `capability` opt-in, the enum and its tag
* re-emission) lives once in the baseline; this header names its write_only
* face.
*   A write_only handle is detected either by its stamped `capability =
* write_only` tag (read back for posterity) or, absent a tag, structurally: a
* mutator is present (push_back / emplace_back / push_front / clear / assignable
* operator[]) while every value observer is absent. Crucially, the value-free
* metadata size() / empty() is not an observer, so a sink that exposes only
* those plus the append surface still reads write-only - which is exactly the
* write_only_container wrapper's contract.
*   Orthogonality. write_only here is the access capability of a handle, not the
* intrinsic mutability grade (mutable_container_traits.hpp): it is a restriction
* on the handle, orthogonal to what the underlying container could do.
*   Portability. C++11 baseline; the `_v` companion degrades with the language
* as the rest do.
*
* HOW TO USE
* ----------
*   Include it and ask is_write_only_container<T>; the probes it reads are in
* read_write_container_traits.hpp.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/container/traits/write_only_container_traits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.01
*                                                            revised: 2026.12.29
*******************************************************************************/

#ifndef DJINTERP_CONTAINER_TRAITS_WRITE_ONLY_CONTAINER_TRAITS_HPP
#define DJINTERP_CONTAINER_TRAITS_WRITE_ONLY_CONTAINER_TRAITS_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <type_traits>  // std::integral_constant
// djinterp
#include "../../djinterp.hpp"                 // framework root
#include "../../meta/trait_detect.hpp"        // D_TYPE_TRAIT_VALUE_BOOL
#include "./read_write_container_traits.hpp"  // DAccessCapability,
                                              // access_capability_of


NS_DJINTERP

// is_write_only_container
//   trait: true iff a handle to the type grants mutation only (an append-only
// sink) - the write_only corner of the access lattice. Delegates to the
// baseline access classifier.
template<typename Type>
struct is_write_only_container
    : std::integral_constant<bool,
          access_capability_of<clean_t<Type>>::value
              == DAccessCapability::write_only>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_write_only_container)

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TRAITS_WRITE_ONLY_CONTAINER_TRAITS_HPP
