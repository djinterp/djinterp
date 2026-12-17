/*******************************************************************************
* djinterp [meta]                                                       flat.hpp
*
* The flat structural-kind tag: a container that holds only leaves.
*   It is an opt-in marker for the structure axis, declaring that a container
* holds only leaves - depth 1, no node summand.
*   The model. A container type factors as T = tau + F[T]: a leaf summand (an
* element of the base type tau) and an optional node summand F[T] (a
* sub-container), the latter present only where nesting occurs. The depth d
* counts nodes: a container is flat when d = 1 (every component a leaf) and
* hierarchical when d >= 2 (some component a node). This tag names the flat
* case.
*   Use - in conjunction with structural detection. The structure axis is
* decided primarily by structural SFINAE traits (see flat_container_traits.hpp /
* hierarchical_container_traits.hpp): a node_type member is the strong tell for
* hierarchy. This tag is the opt-in supplement a type carries through `using
* structure_category = flat;`. Because the strong structural signal is
* authoritative, a flat tag never overrides a node_type; what it does is assert
* leaf-ness where only the weak heuristic (a container-shaped value_type, e.g. a
* string element) would otherwise read as nested - there the author's flat tag
* suppresses that heuristic. Read it through the `nests` bit (false here), which
* the traits consult.
*   Portability. C++11 baseline.
*
* HOW TO USE
* ----------
*   Include it and declare using structure_category = flat; in a container whose
* element type would otherwise read as nested. The traits read the tag through
* its nests bit.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It compiles at every level.
*
*
* path:      /inc/djinterp/cpp/meta/flat.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.29
*                                                            revised: 2026.12.15
*******************************************************************************/

#ifndef DJINTERP_META_FLAT_HPP
#define DJINTERP_META_FLAT_HPP 1

// std
#include <cstddef>  // std::size_t
// djinterp
#include "../djinterp.hpp"  // framework root


NS_DJINTERP

// DFlat
//   tag: the structural kind of a container that holds only leaves (depth 1).
struct DFlat
{
    static D_CONSTEXPR_VAR bool        nests     = false;   // no node summand
    static D_CONSTEXPR_VAR std::size_t min_depth = 1;       // every component a
                                                            // leaf

    // name
    //   function: the kind's stable spelling (a function, not a data member, so
    // taking the name never requires an out-of-line definition).
    static
    D_CONSTEXPR
    const char* name() D_NOEXCEPT
    {
        return "flat";
    }
};

// old name, until 0.9.0-rc.1
typedef DFlat flat;

NS_END  // djinterp

#endif  // DJINTERP_META_FLAT_HPP
