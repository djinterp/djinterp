/*******************************************************************************
* djinterp [container]                                   arena_tree_concepts.hpp
*
* The arena tree concepts: C++20 concepts over the arena tree traits
* (arena_tree_traits.hpp) and the shared node probes, for readable
* requires-clauses on root ownership, the tree's mutations, the walks a tree
* allows, and its topology. The header is thin on purpose: no concept detects
* anything itself, each forwards to a trait.
*
* HOW TO USE
* ----------
*   Include the header and constrain a template with a concept:
*
*     template<mutable_arena_tree Tree>
*     void graft(Tree& _tree, DNodeId _parent);
*
*   A concept removes references and cv-qualifiers from its argument before
* asking, so `const Tree&` satisfies what `Tree` does.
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
* path:      /inc/djinterp/cpp/container/arena/tree/arena_tree_concepts.hpp
* link(s):   TBA
* author(s): OpenAI ChatGPT                                  created: 2026.04.07
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ROOT OWNERSHIP
    --------------
2.  MUTATION
    --------
3.  NAVIGATION
    ----------
4.  TOPOLOGY AND COMPLEXITY
    -----------------------
*/

#ifndef DJINTERP_CONTAINER_ARENA_TREE_CONCEPTS_HPP
#define DJINTERP_CONTAINER_ARENA_TREE_CONCEPTS_HPP 1

// the floor, for now: below C++17 this file is empty rather than an error
// (round 2's rule); the owner's ruling is to compile at every level first,
// and port down only where something needs it
#include "../../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER,
                                  // D_ENV_CPP_FEATURE_LANG_CONCEPTS_CPP20
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// djinterp
#include "../../../djinterp.hpp"                   // framework root
#include "../../../meta/type_utility.hpp"          // clean_t
#include "../../traits/node_container_traits.hpp"  // has_root_method,
                                                   // has_has_root_method,
                                                   // has_is_root_method,
                                                   // has_remove_subtree_method
#include "../arena.hpp"                            // DNodeId
#include "./arena_tree_traits.hpp"                 // the traits each concept
                                                   // asks


// below C++20 concepts this header is empty: a facility above its tier is
// absent, never an #error
#if D_ENV_CPP_FEATURE_LANG_CONCEPTS_CPP20

NS_DJINTERP


//==============================================================================
// 1.  ROOT OWNERSHIP
//==============================================================================

// root_query_arena
//   concept: a type with root().
template<typename Type>
concept root_query_arena = has_root_method<clean_t<Type>>::value;

// root_presence_query_arena
//   concept: a type with has_root().
template<typename Type>
concept root_presence_query_arena = has_has_root_method<clean_t<Type>>::value;

// root_testable_arena
//   concept: a type with is_root(DNodeId), callable on a const object.
template<typename Type>
concept root_testable_arena =
    has_is_root_method<const clean_t<Type>, DNodeId>::value;

// root_assignable_arena
//   concept: a type with set_root(DNodeId).
template<typename Type>
concept root_assignable_arena = has_set_root_method<clean_t<Type>>::value;

// arena_tree_like
//   concept: a type with the arena tree protocol. Named as
// arena_concepts.hpp names arena_like, since arena_tree is DArenaTree's old
// name.
template<typename Type>
concept arena_tree_like = is_arena_tree<clean_t<Type>>::value;

// rooted_arena
//   concept: a rooted arena, which is an arena tree.
template<typename Type>
concept rooted_arena = is_rooted_arena<clean_t<Type>>::value;

// non_arena_tree_like
//   concept: a type without the arena tree protocol.
template<typename Type>
concept non_arena_tree_like = !arena_tree_like<Type>;


//==============================================================================
// 2.  MUTATION
//==============================================================================

// create_root_arena
//   concept: a type with create_root(payload_type).
template<typename Type>
concept create_root_arena = has_create_root_method<clean_t<Type>>::value;

// child_addable_arena
//   concept: a type with add_child(DNodeId, payload_type).
template<typename Type>
concept child_addable_arena =
    internal::arena_has_add_child<clean_t<Type>>::value;

// subtree_removable_arena
//   concept: a type with remove_subtree(DNodeId).
template<typename Type>
concept subtree_removable_arena =
    has_remove_subtree_method<clean_t<Type>, DNodeId>::value;

// mutable_arena_tree
//   concept: an arena tree that can make its root and add children.
template<typename Type>
concept mutable_arena_tree =
    ( arena_tree_like<Type>    &&
      create_root_arena<Type>  &&
      child_addable_arena<Type> );


//==============================================================================
// 3.  NAVIGATION
//==============================================================================

// parent_navigable_arena
//   concept: a type whose walks can go up to the root.
template<typename Type>
concept parent_navigable_arena = is_parent_navigable<clean_t<Type>>::value;

// sibling_navigable_arena
//   concept: a type whose walks can go both ways along the siblings.
template<typename Type>
concept sibling_navigable_arena = is_sibling_navigable<clean_t<Type>>::value;

// fully_navigable_arena
//   concept: a type whose walks can go every n-ary way.
template<typename Type>
concept fully_navigable_arena = is_fully_navigable<clean_t<Type>>::value;


//==============================================================================
// 4.  TOPOLOGY AND COMPLEXITY
//==============================================================================

// binary_arena_tree
//   concept: a type with the binary left and right links.
template<typename Type>
concept binary_arena_tree = is_binary_arena<clean_t<Type>>::value;

// nary_arena_tree
//   concept: a type with the n-ary first-child and next-sibling links.
template<typename Type>
concept nary_arena_tree = is_nary_arena<clean_t<Type>>::value;

// o1_detachable_arena_tree
//   concept: a type whose nodes detach in O(1).
template<typename Type>
concept o1_detachable_arena_tree = DArenaTreeClass<clean_t<Type>>::o1_detach;

// o1_appendable_arena_tree
//   concept: a type whose nodes take a last child in O(1).
template<typename Type>
concept o1_appendable_arena_tree = DArenaTreeClass<clean_t<Type>>::o1_append;

// classified_arena_tree
//   concept: a type the arena tree traits recognize by any of their tests.
template<typename Type>
concept classified_arena_tree =
    ( arena_tree_like<Type>          ||
      rooted_arena<Type>             ||
      parent_navigable_arena<Type>   ||
      sibling_navigable_arena<Type>  ||
      fully_navigable_arena<Type>    ||
      binary_arena_tree<Type>        ||
      nary_arena_tree<Type> );

NS_END  // djinterp

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS_CPP20

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_CONTAINER_ARENA_TREE_CONCEPTS_HPP
