/*******************************************************************************
* djinterp [container]                                 flat_container_traits.hpp
*
* The flat side of the structure axis: a container of leaves only.
*   SFINAE structural traits for the flat side of the structure axis - whether a
* container holds only leaves (depth 1, the leaf summand alone, no node summand
* F[T]). Flatness is the complement of hierarchy over container-shaped types: a
* container is flat exactly when it is not hierarchical.
*   The heavy lifting - the container-shape guard, the depth recursion, the
* node_type tell, and the structure_category tag reading - lives in
* hierarchical_container_traits.hpp; this header is thin by design. Because the
* flat verdict is the negation of is_hierarchical_container, every nuance of
* that verdict carries over for free: a flat tag that suppresses the weak depth
* heuristic makes the type read as flat here, while a node_type (the strong
* signal) keeps it hierarchical and so not flat - one cannot flatten a declared
* node summand by tagging.
*   A flat tag is thus the opt-in way to assert leaf-ness where only the depth
* heuristic would otherwise nest a container-shaped element (a string); it is
* consulted through is_hierarchical_container, not re-read here. The axis is
* orthogonal to the other intrinsic axes.
*   Portability. C++11 baseline; `_v` companions degrade with the language as
* the rest do.
*
* HOW TO USE
* ----------
*   Include it and ask is_flat_container or is_strictly_flat_container, or read
* DFlatContainerClass<T>.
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
* path:      /inc/djinterp/cpp/container/traits/flat_container_traits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.25
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FLAT CLASSIFICATION
    -------------------
2.  AGGREGATE SNAPSHOT
    ------------------
*/

#ifndef DJINTERP_CONTAINER_TRAITS_FLAT_CONTAINER_TRAITS_HPP
#define DJINTERP_CONTAINER_TRAITS_FLAT_CONTAINER_TRAITS_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <type_traits>  // std::integral_constant
// djinterp
#include "../../djinterp.hpp"                   // framework root
#include "../../meta/trait_detect.hpp"          // D_TYPE_TRAIT_* detection
                                                // macros
#include "../../meta/flat.hpp"                  // DFlat tag (structure_category
                                                // opt-in)
#include "./hierarchical_container_traits.hpp"  // is_container_shape,
                                                // is_hierarchical_container,
                                                // container_depth,
                                                // DStructureKind


NS_DJINTERP


//==============================================================================
// 1.  FLAT CLASSIFICATION
//==============================================================================

// is_flat_container
//   trait: true iff the type is a container that does NOT nest -
// container-shaped and not hierarchical (depth 1, leaves only). Defined as the
// complement of is_hierarchical_container over container-shaped types, so it
// inherits that verdict's signal precedence (node_type strong, depth heuristic
// weak and flat- tag-suppressible).
template<typename Type>
struct is_flat_container
    : std::integral_constant<bool,
            is_container_shape<clean_t<Type>>::value
         && !is_hierarchical_container<clean_t<Type>>::value>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_flat_container)

// is_strictly_flat_container
//   trait: true iff the container is flat AND its value_type-chain depth is
// exactly 1 - i.e. flat by the depth measure itself, not only by the absence
// of the hierarchy signals. (For an ordinary flat container the two coincide;
// they can differ only for a type whose flatness rests on a tag rather than
// depth.)
template<typename Type>
struct is_strictly_flat_container
    : std::integral_constant<bool,
            is_flat_container<clean_t<Type>>::value
         && (container_depth<clean_t<Type>>::value == 1)>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_strictly_flat_container)


//==============================================================================
// 2.  AGGREGATE SNAPSHOT
//==============================================================================

// DFlatContainerClass
//   trait: one-shot snapshot of the structure (flat side) axis for `Type`.
// Gathers every
// signal and verdict this header computes into a single instantiation, so
// a caller that needs several of them pays for detection once rather than per
// query.
template<typename Type>
struct DFlatContainerClass
{
private:
    using clean_type = clean_t<Type>;

public:
    static constexpr bool        is_container =
        is_container_shape<clean_type>::value;
    static constexpr std::size_t depth =
        container_depth<clean_type>::value;
    static constexpr bool        is_flat =
        is_flat_container<clean_type>::value;
    static constexpr bool        is_strictly_flat =
        is_strictly_flat_container<clean_type>::value;

    // shared summary (from hierarchical_container_traits.hpp)
    static constexpr DStructureKind kind =
        structure_kind_of<clean_type>::value;
    static constexpr const char*    kind_name = structure_kind_name(kind);
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TRAITS_FLAT_CONTAINER_TRAITS_HPP
