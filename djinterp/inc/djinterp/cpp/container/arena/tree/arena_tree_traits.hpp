/*******************************************************************************
* djinterp [cpp][container]                                arena_tree_traits.hpp
*
* The arena tree traits: compile-time detection and classification of arena
* trees, DArenaTree (arena_tree.hpp) and any other type with the arena tree
* protocol, an arena with a root. Detection is by structure alone.
*   The questions: whether a type has the root methods; whether it is an
* arena tree; which ways its link policy lets a walk go (up to the root,
* along the siblings, or every n-ary way), and whether it is binary or n-ary;
* and DArenaTreeClass, which answers them all for one type at once.
*   root(), has_root(), is_root(DNodeId), add_child(...) and
* remove_subtree(DNodeId) are probed by the shared node probes
* (traits/node_container_traits.hpp and traits/node_probes.hpp), which these
* traits use rather than repeat.
*
* HOW TO USE
* ----------
*   Include the header and ask a trait, by its value or its _v companion:
*
*     is_arena_tree<DArenaNaryTree<int>>::value        // true
*     is_fully_navigable_v<DArenaLcrsTree<int>>        // false
*     DArenaTreeClass<DArenaNaryTree<int>>::o1_detach  // true
*
*   A navigation trait asked of a type with no link policy is false.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header. Below C++17 it is empty.
*
*
* path:      /inc/djinterp/cpp/container/arena/tree/arena_tree_traits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.07
*                                                            revised: 2026.12.04
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ROOT METHODS
    ------------
    1.  has_set_root_method
    2.  has_create_root_method
2.  MUTATION METHODS
    ----------------
    1.  add_child, with an arena tree's arguments
3.  IDENTITY
    --------
    1.  is_arena_tree
    2.  is_rooted_arena
4.  NAVIGATION
    ----------
    1.  The policy, or none
    2.  is_parent_navigable
    3.  is_sibling_navigable
    4.  is_fully_navigable
    5.  is_binary_arena
    6.  is_nary_arena
5.  CLASSIFICATION
    --------------
    1.  DArenaTreeClass
*/

#ifndef DJINTERP_CONTAINER_ARENA_TREE_TRAITS_HPP
#define DJINTERP_CONTAINER_ARENA_TREE_TRAITS_HPP 1

// the floor, for now: below C++17 this file is empty rather than an error
// (round 2's rule); the owner's ruling is to compile at every level first,
// and port down only where something needs it
#include "../../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <type_traits>  // std::false_type, std::true_type
#include <utility>      // std::declval
// djinterp
#include "../../../djinterp.hpp"                   // framework root
#include "../../../meta/trait_detect.hpp"          // D_VOID_T
#include "../../../meta/type_utility.hpp"          // clean_t, void_t
#include "../../traits/node_container_traits.hpp"  // has_root_method,
                                                   // has_has_root_method,
                                                   // has_remove_subtree_method
#include "../../traits/node_probes.hpp"            // has_add_child_method
#include "../arena.hpp"                            // DNodeId
#include "../arena_traits.hpp"                     // is_arena


NS_DJINTERP


//==============================================================================
// 1.  ROOT METHODS
//==============================================================================
//   root(), has_root() and is_root(DNodeId) are node_container_traits.hpp's
// to probe (decision L1): has_root_method, has_has_root_method and
// has_is_root_method<const Type, DNodeId>.


// 1.1    has_set_root_method
//------------------------------------------------------------------------------
// has_set_root_method
//   trait: true when set_root(DNodeId) can be called on a Type lvalue.
template<typename Type,
         typename Enable = void>
struct has_set_root_method : std::false_type
{};

// has_set_root_method (the method is there)
//   trait: the detected case.
template<typename Type>
struct has_set_root_method<
    Type,
    void_t<decltype(std::declval<Type&>().set_root(std::declval<DNodeId>()))>
> : std::true_type
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    // has_set_root_method_v
    //   constant: has_set_root_method's value.
    template<typename Type>
    D_CONSTEXPR_VAR bool has_set_root_method_v =
        has_set_root_method<Type>::value;
#endif

// 1.2    has_create_root_method
//------------------------------------------------------------------------------
// has_create_root_method
//   trait: true when create_root(payload_type) can be called on a Type
// lvalue, payload_type being the one Type names.
template<typename Type,
         typename Enable = void>
struct has_create_root_method : std::false_type
{};

// has_create_root_method (the method is there)
//   trait: the detected case.
template<typename Type>
struct has_create_root_method<
    Type,
    void_t<decltype(std::declval<Type&>().create_root(
        std::declval<typename clean_t<Type>::payload_type>()))>
> : std::true_type
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    // has_create_root_method_v
    //   constant: has_create_root_method's value.
    template<typename Type>
    D_CONSTEXPR_VAR bool has_create_root_method_v =
        has_create_root_method<Type>::value;
#endif


//==============================================================================
// 2.  MUTATION METHODS
//==============================================================================
//   add_child(...) and remove_subtree(DNodeId) are node_container_traits.hpp's
// to probe: an arena tree's are has_add_child_method<Type, DNodeId,
// payload_type> and has_remove_subtree_method<Type, DNodeId>.


// 2.1    add_child, with an arena tree's arguments
//------------------------------------------------------------------------------
// arena_has_add_child
//   trait: has_add_child_method asked with an arena tree's arguments, a
// DNodeId and the payload_type Type names.
NS_INTERNAL

    // arena_has_add_child
    //   trait: the primary template: a type without a payload_type.
    template<typename Type,
             typename Enable = void>
    struct arena_has_add_child : std::false_type
    {};

    // arena_has_add_child (a type with a payload_type)
    //   trait: whether add_child(DNodeId, payload_type) can be called.
    template<typename Type>
    struct arena_has_add_child<
        Type,
        D_VOID_T<typename clean_t<Type>::payload_type>
    > : has_add_child_method<Type,
                             DNodeId,
                             typename clean_t<Type>::payload_type>
    {};

NS_END  // internal


//==============================================================================
// 3.  IDENTITY
//==============================================================================


// 3.1    is_arena_tree
//------------------------------------------------------------------------------
// is_arena_tree
//   trait: true when Type has the arena tree protocol: an arena with root()
// and has_root().
template<typename Type>
struct is_arena_tree
{
    static D_CONSTEXPR_VAR bool value =
        ( is_arena<Type>::value        &&
          has_root_method<Type>::value &&
          has_has_root_method<Type>::value );
};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    // is_arena_tree_v
    //   constant: is_arena_tree's value.
    template<typename Type>
    D_CONSTEXPR_VAR bool is_arena_tree_v = is_arena_tree<Type>::value;
#endif

// 3.2    is_rooted_arena
//------------------------------------------------------------------------------
// is_rooted_arena
//   trait: another name for is_arena_tree.
template<typename Type>
struct is_rooted_arena : is_arena_tree<Type>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    // is_rooted_arena_v
    //   constant: is_rooted_arena's value.
    template<typename Type>
    D_CONSTEXPR_VAR bool is_rooted_arena_v = is_rooted_arena<Type>::value;
#endif


//==============================================================================
// 4.  NAVIGATION
//==============================================================================
//   Each trait reads the link policy Type names, and is false for a type
// that names none.


// 4.1    The policy, or none
//------------------------------------------------------------------------------
// safe_link_policy
//   trait: the link policy Type names, or a policy with no links.
NS_INTERNAL

    // safe_link_policy
    //   trait: the primary template: a policy with no links, for a type
    // that names none.
    template<typename Type,
             typename Enable = void>
    struct safe_link_policy
    {
        // type
        //   struct: the policy with no links: every flag false, every count
        // zero.
        struct type
        {
            static D_CONSTEXPR_VAR unsigned    flags            = 0;
            static D_CONSTEXPR_VAR std::size_t num_links        = 0;
            static D_CONSTEXPR_VAR bool        has_first_child  = false;
            static D_CONSTEXPR_VAR bool        has_next_sibling = false;
            static D_CONSTEXPR_VAR bool        has_parent       = false;
            static D_CONSTEXPR_VAR bool        has_prev_sibling = false;
            static D_CONSTEXPR_VAR bool        has_last_child   = false;
            static D_CONSTEXPR_VAR bool        has_left         = false;
            static D_CONSTEXPR_VAR bool        has_right        = false;
        };
    };

    // safe_link_policy (a type that names a policy)
    //   trait: the policy Type names.
    template<typename Type>
    struct safe_link_policy<
        Type,
        void_t<typename clean_t<Type>::link_policy>
    >
    {
        using type = typename clean_t<Type>::link_policy;
    };

    // safe_link_policy_t
    //   type: safe_link_policy's type.
    template<typename Type>
    using safe_link_policy_t = typename safe_link_policy<Type>::type;

NS_END  // internal

// 4.2    is_parent_navigable
//------------------------------------------------------------------------------
// is_parent_navigable
//   trait: true when a walk can go from a node up to the root: the parent
// link.
template<typename Type>
struct is_parent_navigable
{
    using policy = internal::safe_link_policy_t<Type>;

    static D_CONSTEXPR_VAR bool value = policy::has_parent;
};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    // is_parent_navigable_v
    //   constant: is_parent_navigable's value.
    template<typename Type>
    D_CONSTEXPR_VAR bool is_parent_navigable_v =
        is_parent_navigable<Type>::value;
#endif

// 4.3    is_sibling_navigable
//------------------------------------------------------------------------------
// is_sibling_navigable
//   trait: true when a walk can go both ways along the siblings: the next-
// and previous-sibling links.
template<typename Type>
struct is_sibling_navigable
{
    using policy = internal::safe_link_policy_t<Type>;

    static D_CONSTEXPR_VAR bool value =
        ( policy::has_next_sibling &&
          policy::has_prev_sibling );
};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    // is_sibling_navigable_v
    //   constant: is_sibling_navigable's value.
    template<typename Type>
    D_CONSTEXPR_VAR bool is_sibling_navigable_v =
        is_sibling_navigable<Type>::value;
#endif

// 4.4    is_fully_navigable
//------------------------------------------------------------------------------
// is_fully_navigable
//   trait: true when every n-ary walk is possible: the first- and last-child,
// next- and previous-sibling, and parent links.
template<typename Type>
struct is_fully_navigable
{
    using policy = internal::safe_link_policy_t<Type>;

    static D_CONSTEXPR_VAR bool value =
        ( policy::has_first_child  &&
          policy::has_last_child   &&
          policy::has_next_sibling &&
          policy::has_prev_sibling &&
          policy::has_parent );
};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    // is_fully_navigable_v
    //   constant: is_fully_navigable's value.
    template<typename Type>
    D_CONSTEXPR_VAR bool is_fully_navigable_v = is_fully_navigable<Type>::value;
#endif

// 4.5    is_binary_arena
//------------------------------------------------------------------------------
// is_binary_arena
//   trait: true when the policy has the binary left and right links.
template<typename Type>
struct is_binary_arena
{
    using policy = internal::safe_link_policy_t<Type>;

    static D_CONSTEXPR_VAR bool value =
        ( policy::has_left &&
          policy::has_right );
};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    // is_binary_arena_v
    //   constant: is_binary_arena's value.
    template<typename Type>
    D_CONSTEXPR_VAR bool is_binary_arena_v = is_binary_arena<Type>::value;
#endif

// 4.6    is_nary_arena
//------------------------------------------------------------------------------
// is_nary_arena
//   trait: true when the policy has the n-ary first-child and next-sibling
// links, as the left-child/right-sibling family does.
template<typename Type>
struct is_nary_arena
{
    using policy = internal::safe_link_policy_t<Type>;

    static D_CONSTEXPR_VAR bool value =
        ( policy::has_first_child &&
          policy::has_next_sibling );
};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    // is_nary_arena_v
    //   constant: is_nary_arena's value.
    template<typename Type>
    D_CONSTEXPR_VAR bool is_nary_arena_v = is_nary_arena<Type>::value;
#endif


//==============================================================================
// 5.  CLASSIFICATION
//==============================================================================


// 5.1    DArenaTreeClass
//------------------------------------------------------------------------------
// DArenaTreeClass
//   struct: everything the traits above say of one arena tree type: what it
// is, its topology, the walks it allows, the operations it has, what its
// links make O(1), and its link budget.
template<typename Type>
struct DArenaTreeClass
{
    // the link policy, or the one with no links
    using policy = internal::safe_link_policy_t<Type>;

    // identity
    static D_CONSTEXPR_VAR bool is_arena_type = is_arena<Type>::value;
    static D_CONSTEXPR_VAR bool is_tree       = is_arena_tree<Type>::value;

    // topology
    static D_CONSTEXPR_VAR bool is_binary = is_binary_arena<Type>::value;
    static D_CONSTEXPR_VAR bool is_nary   = is_nary_arena<Type>::value;

    // the walks
    static D_CONSTEXPR_VAR bool parent_navigable  =
        is_parent_navigable<Type>::value;
    static D_CONSTEXPR_VAR bool sibling_navigable =
        is_sibling_navigable<Type>::value;
    static D_CONSTEXPR_VAR bool fully_navigable   =
        is_fully_navigable<Type>::value;

    // the operations
    static D_CONSTEXPR_VAR bool has_create_root    =
        has_create_root_method<Type>::value;
    static D_CONSTEXPR_VAR bool has_add_child      =
        internal::arena_has_add_child<Type>::value;
    static D_CONSTEXPR_VAR bool has_remove_subtree =
        has_remove_subtree_method<Type, DNodeId>::value;

    // what the links make O(1)
    static D_CONSTEXPR_VAR bool o1_detach =
        ( policy::has_prev_sibling &&
          policy::has_next_sibling );
    static D_CONSTEXPR_VAR bool o1_append =
        ( policy::has_first_child &&
          policy::has_last_child );

    // the link budget
    static D_CONSTEXPR_VAR std::size_t num_links  = policy::num_links;
    static D_CONSTEXPR_VAR unsigned    link_flags = policy::flags;
};

// arena_tree_class
//   type: DArenaTreeClass's old name, until 0.9.0-rc.1.
template<typename Type>
using arena_tree_class = DArenaTreeClass<Type>;


NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

#endif  // DJINTERP_CONTAINER_ARENA_TREE_TRAITS_HPP
