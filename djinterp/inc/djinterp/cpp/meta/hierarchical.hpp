/*******************************************************************************
* djinterp [meta]                                               hierarchical.hpp
*
* The hierarchical structural-kind tag: a container that nests.
*   It is an opt-in marker for the structure axis, declaring that a container
* nests - depth >= 2, a node summand present.
*   The model. A container type factors as T = tau + F[T]: a leaf summand (an
* element of the base type tau) and an optional node summand F[T] (a
* sub-container). The node summand is present exactly where nesting occurs, so
* its presence is hierarchy; the depth d counts nodes, and a container is
* hierarchical (nested) when d >= 2. This tag names that case. Where the nesting
* is regular - every leaf at one depth - the type collapses to an iterated
* container of fixed depth; in the general composite case two values may nest
* differently and depth is a property of values, but the type is hierarchical
* all the same.
*   Use - in conjunction with structural detection. The structure axis is
* decided primarily by structural SFINAE traits (see
* hierarchical_container_traits.hpp): a node_type member - the F[T] summand - is
* the strong, authoritative tell, and a container-shaped value_type is a weaker
* structural heuristic. This tag is the opt-in supplement a type carries through
* `using structure_category = hierarchical;`, asserting hierarchy that
* structural detection cannot see (a composite type whose recursion the
* value_type chain does not expose). Read it through the `nests` bit (true
* here), which the traits consult alongside the structural signals.
*   Portability. C++11 baseline.
*
* HOW TO USE
* ----------
*   Include it and declare using structure_category = hierarchical; in a
* container whose nesting the structural signals cannot see. The traits read the
* tag through its nests bit.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_ knob changes it, and it compiles at every level.
*
*
* path:      /inc/djinterp/cpp/meta/hierarchical.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.29
*                                                            revised: 2026.12.11
*******************************************************************************/

#ifndef DJINTERP_META_HIERARCHICAL_HPP
#define DJINTERP_META_HIERARCHICAL_HPP 1

// std
#include <cstddef>  // std::size_t
// djinterp
#include "../djinterp.hpp"  // framework root


NS_DJINTERP

// DHierarchical
//   tag: the structural kind of a container that nests (depth >= 2).
struct DHierarchical
{
    static D_CONSTEXPR_VAR bool        nests     = true;    // node summand
                                                            // present
    static D_CONSTEXPR_VAR std::size_t min_depth = 2;       // some component a
                                                            // node

    // name
    //   function: the kind's stable spelling.
    static
    D_CONSTEXPR
    const char* name() D_NOEXCEPT
    {
        return "hierarchical";
    }
};

// old name, until 0.9.0-rc.1
typedef DHierarchical hierarchical;

NS_END  // djinterp

#endif  // DJINTERP_META_HIERARCHICAL_HPP
