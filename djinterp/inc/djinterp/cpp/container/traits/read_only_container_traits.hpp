/*******************************************************************************
* djinterp [container]                            read_only_container_traits.hpp
*
* The read-only corner of the access axis.
*   The read_only corner of the access axis: is_read_only_container, true iff a
* handle to the type grants observation but not mutation. It is one of the two
* restrictions below the read_write baseline (read_write_container_traits.hpp),
* and it defers entirely to that baseline's classifier - it adds no detection of
* its own, only the predicate that picks out the read_only verdict. The shared
* machinery (the structural read / write probes, the `capability` opt-in, the
* enum and its tag re-emission) lives once in the baseline; this header names
* its read_only face.
*   A read_only handle is detected either by its stamped `capability =
* read_only` tag (read back for posterity) or, absent a tag, structurally: a
* value observer is present (const operator[] / front / data / begin) while
* every mutator is absent. This mirrors the read_only_container wrapper, which
* forwards only the const surface.
*   Orthogonality. read_only here is the access capability of a handle, not the
* intrinsic mutability grade (mutable_container_traits.hpp): a read_only handle
* to a fully mutable container reads as read_only regardless of what the
* underlying type could do.
*   Portability. C++11 baseline; the `_v` companion degrades with the language
* as the rest do.
*
* HOW TO USE
* ----------
*   Include it and ask is_read_only_container<T>; the probes it reads are in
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
* path:      /inc/djinterp/cpp/container/traits/read_only_container_traits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.01
*                                                            revised: 2026.12.29
*******************************************************************************/

#ifndef DJINTERP_CONTAINER_TRAITS_READ_ONLY_CONTAINER_TRAITS_HPP
#define DJINTERP_CONTAINER_TRAITS_READ_ONLY_CONTAINER_TRAITS_HPP 1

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

// is_read_only_container
//   trait: true iff a handle to the type grants observation only - the
// read_only corner of the access lattice. Delegates to the baseline access
// classifier.
template<typename Type>
struct is_read_only_container
    : std::integral_constant<bool,
          access_capability_of<clean_t<Type>>::value
              == DAccessCapability::read_only>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_read_only_container)

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TRAITS_READ_ONLY_CONTAINER_TRAITS_HPP
