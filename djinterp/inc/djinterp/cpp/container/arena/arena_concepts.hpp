/*******************************************************************************
* djinterp [container]                                        arena_concepts.hpp
*
* The arena concepts: C++20 concepts over the arena traits (arena_traits.hpp),
* for readable requires-clauses on payloads, link policies, arena nodes,
* arenas, and pairs of arenas. The header is thin on purpose: no concept
* detects anything itself, each forwards to a trait, so a concept and its
* trait can never disagree.
*
* HOW TO USE
* ----------
*   Include the header and constrain a template with a concept:
*
*     template<o1_detachable_arena Arena>
*     void prune(Arena& _arena, DNodeId _id);
*
*   A concept removes references and cv-qualifiers from its argument before
* asking, so `const Arena&` satisfies what `Arena` does.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++17, and where the compiler
* lacks C++20 concepts, it is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/container/arena/arena_concepts.hpp
* link(s):   TBA
* author(s): OpenAI ChatGPT                                  created: 2026.04.07
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PAYLOADS
    --------
2.  LINK POLICIES
    -------------
    1.  The links
    2.  The layouts
3.  ARENA NODES
    -----------
4.  ARENAS
    ------
    1.  The protocol
    2.  The layouts
5.  CROSS-ARENA REFERENCES
    ----------------------
*/

#ifndef DJINTERP_CONTAINER_ARENA_CONCEPTS_HPP
#define DJINTERP_CONTAINER_ARENA_CONCEPTS_HPP 1

// the floor, for now: below C++17 this file is empty rather than an error
// (round 2's rule); the owner's ruling is to compile at every level first,
// and port down only where something needs it
#include "../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER,
                               // D_ENV_CPP_FEATURE_LANG_CONCEPTS_CPP20
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <type_traits>  // std::is_void_v
// djinterp
#include "../../djinterp.hpp"           // framework root
#include "../../meta/type_utility.hpp"  // clean_t
#include "./arena.hpp"                  // DTreeLink
#include "./arena_traits.hpp"           // the traits each concept asks


// below C++20 concepts this header is empty: a facility above its tier is
// absent, never an #error
#if D_ENV_CPP_FEATURE_LANG_CONCEPTS_CPP20

NS_DJINTERP


//==============================================================================
// 1.  PAYLOADS
//==============================================================================

// arena_payload
//   concept: a type that can be an arena's payload: destructible, and
// movable or copyable.
template<typename Type>
concept arena_payload = is_arena_payload<clean_t<Type>>::value;

// non_arena_payload
//   concept: a type that cannot be an arena's payload.
template<typename Type>
concept non_arena_payload = !arena_payload<Type>;


//==============================================================================
// 2.  LINK POLICIES
//==============================================================================

// 2.1    The links
//------------------------------------------------------------------------------
// link_policy
//   concept: a link policy: a type that declares num_links and flags.
template<typename Type>
concept link_policy = is_link_policy<clean_t<Type>>::value;

// first_child_link_policy
//   concept: a link policy with the first-child link.
template<typename Type>
concept first_child_link_policy =
    has_link_flag<clean_t<Type>, DTreeLink::first_child>::value;

// next_sibling_link_policy
//   concept: a link policy with the next-sibling link.
template<typename Type>
concept next_sibling_link_policy =
    has_link_flag<clean_t<Type>, DTreeLink::next_sibling>::value;

// parent_link_policy
//   concept: a link policy with the parent link.
template<typename Type>
concept parent_link_policy =
    has_link_flag<clean_t<Type>, DTreeLink::parent>::value;

// prev_sibling_link_policy
//   concept: a link policy with the previous-sibling link.
template<typename Type>
concept prev_sibling_link_policy =
    has_link_flag<clean_t<Type>, DTreeLink::prev_sibling>::value;

// last_child_link_policy
//   concept: a link policy with the last-child link.
template<typename Type>
concept last_child_link_policy =
    has_link_flag<clean_t<Type>, DTreeLink::last_child>::value;

// left_link_policy
//   concept: a link policy with the left-child link.
template<typename Type>
concept left_link_policy =
    has_link_flag<clean_t<Type>, DTreeLink::left>::value;

// right_link_policy
//   concept: a link policy with the right-child link.
template<typename Type>
concept right_link_policy =
    has_link_flag<clean_t<Type>, DTreeLink::right>::value;

// 2.2    The layouts
//------------------------------------------------------------------------------
// binary_link_policy_type
//   concept: a link policy with the binary left and right links. Not named
// DBinaryLinkPolicy, which arena.hpp gives the concrete binary policy, in
// the same namespace.
template<typename Type>
concept binary_link_policy_type =
    ( left_link_policy<Type> &&
      right_link_policy<Type> );

// nary_link_policy
//   concept: a link policy with the n-ary first-child and next-sibling links.
template<typename Type>
concept nary_link_policy =
    ( first_child_link_policy<Type> &&
      next_sibling_link_policy<Type> );

// o1_detach_link_policy
//   concept: a link policy whose nodes detach in O(1): previous- and
// next-sibling links.
template<typename Type>
concept o1_detach_link_policy =
    ( prev_sibling_link_policy<Type> &&
      next_sibling_link_policy<Type> );

// o1_append_link_policy
//   concept: a link policy whose nodes take a last child in O(1): first- and
// last-child links.
template<typename Type>
concept o1_append_link_policy =
    ( first_child_link_policy<Type> &&
      last_child_link_policy<Type> );


//==============================================================================
// 3.  ARENA NODES
//==============================================================================

// arena_node_type
//   concept: a type with the arena node protocol. Not named DArenaNode,
// which was DArenaNode's old name.
template<typename Type>
concept arena_node_type = is_arena_node<clean_t<Type>>::value;

// typed_arena_node
//   concept: a node-like type that names a payload_type.
template<typename Type>
concept typed_arena_node =
    !std::is_void_v<arena_node_payload_type_t<clean_t<Type>>>;

// policy_aware_arena_node
//   concept: a node-like type that names a link_policy.
template<typename Type>
concept policy_aware_arena_node =
    !std::is_void_v<arena_node_link_policy_t<clean_t<Type>>>;

// valid_payload_arena_node
//   concept: a node-like type whose payload_type can be an arena's payload.
template<typename Type>
concept valid_payload_arena_node =
    ( typed_arena_node<Type> &&
      is_arena_payload<arena_node_payload_type_t<clean_t<Type>>>::value );

// classified_arena_node
//   concept: a type the node traits recognize by any of their tests.
template<typename Type>
concept classified_arena_node =
    ( arena_node_type<Type>   ||
      typed_arena_node<Type>  ||
      policy_aware_arena_node<Type> );


//==============================================================================
// 4.  ARENAS
//==============================================================================

// 4.1    The protocol
//------------------------------------------------------------------------------
// arena_like
//   concept: a type with the arena protocol.
template<typename Type>
concept arena_like = is_arena<clean_t<Type>>::value;

// non_arena_like
//   concept: a type without the arena protocol.
template<typename Type>
concept non_arena_like = !arena_like<Type>;

// typed_arena
//   concept: an arena-like type that names a payload_type.
template<typename Type>
concept typed_arena = !std::is_void_v<arena_payload_type_t<clean_t<Type>>>;

// policy_aware_arena
//   concept: an arena-like type that names a link_policy.
template<typename Type>
concept policy_aware_arena =
    !std::is_void_v<arena_link_policy_type_t<clean_t<Type>>>;

// valid_payload_arena
//   concept: an arena whose payload_type can be an arena's payload.
template<typename Type>
concept valid_payload_arena =
    ( typed_arena<Type> &&
      is_arena_payload<arena_payload_type_t<clean_t<Type>>>::value );

// 4.2    The layouts
//------------------------------------------------------------------------------
// parent_traversable_arena
//   concept: an arena whose nodes link to their parents.
template<typename Type>
concept parent_traversable_arena =
    DArenaClass<clean_t<Type>>::supports_parent_traversal;

// binary_arena
//   concept: an arena with the binary left and right links.
template<typename Type>
concept binary_arena = DArenaClass<clean_t<Type>>::is_binary;

// nary_arena
//   concept: an arena with the n-ary first-child and next-sibling links.
template<typename Type>
concept nary_arena = DArenaClass<clean_t<Type>>::is_nary;

// o1_detachable_arena
//   concept: an arena whose nodes detach in O(1).
template<typename Type>
concept o1_detachable_arena = DArenaClass<clean_t<Type>>::o1_detach;

// o1_appendable_arena
//   concept: an arena whose nodes take a last child in O(1).
template<typename Type>
concept o1_appendable_arena = DArenaClass<clean_t<Type>>::o1_append;

// classified_arena
//   concept: a type the arena traits recognize by any of their tests.
template<typename Type>
concept classified_arena =
    ( arena_like<Type>                ||
      parent_traversable_arena<Type>  ||
      binary_arena<Type>              ||
      nary_arena<Type>                ||
      o1_detachable_arena<Type>       ||
      o1_appendable_arena<Type> );


//==============================================================================
// 5.  CROSS-ARENA REFERENCES
//==============================================================================

// cross_referenceable_arenas
//   concept: two arenas whose nodes can name each other's by stable id.
template<typename ArenaA,
         typename ArenaB>
concept cross_referenceable_arenas =
    arenas_cross_referenceable<clean_t<ArenaA>, clean_t<ArenaB>>::value;

NS_END  // djinterp

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS_CPP20

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_CONTAINER_ARENA_CONCEPTS_HPP
