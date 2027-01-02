/*******************************************************************************
* djinterp [container]                                          arena_traits.hpp
*
* The arena traits: compile-time detection and classification of arenas,
* their nodes, their link policies and their payloads. Detection is by
* structure alone, with no tag and no base class to check: a type is an arena
* node, an arena or a link policy when it has the members the arena protocol
* (arena.hpp) names, so a type written apart from arena.hpp passes as well.
*   The questions: whether a type can be a payload; whether a type is a link
* policy, which links it has and how many; whether a type is an arena node
* or an arena, and its payload and policy; whether two arenas can refer to
* each other's nodes by stable id; and DArenaClass, which answers them all
* for one arena type at once.
*
* HOW TO USE
* ----------
*   Include the header and ask a trait, by its value or, where the language
* has variable templates, by its _v companion:
*
*     is_arena<DDefaultArena<int>>::value        // true
*     has_link_flag_v<DLcrsLinkPolicy,
*                     DTreeLink::parent>         // false
*     DArenaClass<DDefaultArena<int>>::o1_detach // true
*
*   An extraction trait (arena_payload_type and the rest) gives `void` for a
* type that lacks what it extracts, so it can be asked of any type.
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
* path:      /inc/djinterp/cpp/container/arena/arena_traits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.03.18
*                                                            revised: 2027.01.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PAYLOADS
    --------
    1.  What a payload must be
         1.  is_arena_payload
2.  LINK POLICIES
    -------------
    1.  Detection
         1.  is_link_policy
    2.  Flags and links
         1.  has_link_flag
         2.  link_policy_flags
         3.  link_policy_num_links
3.  ARENA NODES
    -----------
    1.  Detection
         1.  is_arena_node
    2.  The parts of a node
         1.  arena_node_payload_type
         2.  arena_node_link_policy
4.  ARENAS
    ------
    1.  Detection
         1.  is_arena
    2.  The parts of an arena
         1.  arena_payload_type
         2.  arena_link_policy_type
5.  CROSS-ARENA REFERENCES
    ----------------------
    1.  Compatibility
         1.  arenas_cross_referenceable
6.  CLASSIFICATION
    --------------
    1.  Every answer at once
         1.  DArenaClass
*/

#ifndef DJINTERP_CONTAINER_ARENA_TRAITS_HPP
#define DJINTERP_CONTAINER_ARENA_TRAITS_HPP 1

// the floor, for now: below C++17 this file is empty rather than an error
// (round 2's rule); the owner's ruling is to compile at every level first,
// and port down only where something needs it
#include "../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <type_traits>  // std::enable_if, std::integral_constant, ...
#include <utility>      // std::declval
// djinterp
#include "../../djinterp.hpp"           // framework root
#include "../../meta/trait_detect.hpp"  // D_VOID_T, D_TYPE_TRAIT_*
#include "../../meta/type_utility.hpp"  // clean_t
#include "./arena.hpp"                  // DTreeLink, DNodeId


NS_DJINTERP


//==============================================================================
// 1.  PAYLOADS
//==============================================================================

// 1.1    What a payload must be
//------------------------------------------------------------------------------
// 1.1.1
// is_arena_payload
//   trait: whether a type can be an arena's payload: destructible, and
// movable or copyable.
NS_INTERNAL

    // is_arena_payload_helper
    //   trait: the primary template: not a payload.
    template<typename Type,
             typename Enable = void>
    struct is_arena_payload_helper : std::false_type
    {};

    // is_arena_payload_helper (a payload)
    //   trait: a destructible type that can be moved or copied.
    template<typename Type>
    struct is_arena_payload_helper<
        Type,
        typename std::enable_if<
            ( std::is_destructible<Type>::value &&
              ( std::is_move_constructible<Type>::value ||
                std::is_copy_constructible<Type>::value ) )
        >::type
    > : std::true_type
    {};

NS_END  // internal

// is_arena_payload
//   trait: true when Type can be an arena's payload.
template<typename Type>
struct is_arena_payload : internal::is_arena_payload_helper<Type>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    // is_arena_payload_v
    //   constant: is_arena_payload's value.
    template<typename Type>
    D_CONSTEXPR_VAR bool is_arena_payload_v = is_arena_payload<Type>::value;
#endif


//==============================================================================
// 2.  LINK POLICIES
//==============================================================================

// 2.1    Detection
//------------------------------------------------------------------------------
NS_INTERNAL

    // link_policy_names_flags / link_policy_names_num_links
    //   traits: whether Type has the static member `flags`, or `num_links`.
    D_TYPE_TRAIT_HAS_STATIC_MEMBER(link_policy_names_flags,
                                   flags)
    D_TYPE_TRAIT_HAS_STATIC_MEMBER(link_policy_names_num_links,
                                   num_links)

NS_END  // internal

// 2.1.1
// is_link_policy
//   trait: true when Type, references and cv-qualifiers removed, declares
// the static members `num_links` and `flags`, as a link policy does.
template<typename Type>
struct is_link_policy
    : std::integral_constant<bool,
          ( (internal::link_policy_names_num_links<clean_t<Type>>::value) &&
            (internal::link_policy_names_flags<clean_t<Type>>::value) )>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    // is_link_policy_v
    //   constant: is_link_policy's value.
    template<typename Type>
    D_CONSTEXPR_VAR bool is_link_policy_v = is_link_policy<Type>::value;
#endif

// 2.2    Flags and links
//------------------------------------------------------------------------------
// 2.2.1
// has_link_flag
//   trait: true when Policy is a link policy with the link Flag, one of the
// DTreeLink constants.
template<typename Policy,
         unsigned Flag,
         typename Enable = void>
struct has_link_flag : std::false_type
{};

// has_link_flag (a policy with the link)
//   trait: the detected case: a policy whose flags hold Flag.
template<typename Policy,
         unsigned Flag>
struct has_link_flag<
    Policy,
    Flag,
    typename std::enable_if<
        ( is_link_policy<Policy>::value &&
          ((clean_t<Policy>::flags & Flag) != 0) )
    >::type
> : std::true_type
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    // has_link_flag_v
    //   constant: has_link_flag's value.
    template<typename Policy,
             unsigned Flag>
    D_CONSTEXPR_VAR bool has_link_flag_v = has_link_flag<Policy, Flag>::value;
#endif

// 2.2.2
// link_policy_flags
//   trait: a link policy's flags, its links as a bitmask; 0 for a type that
// is not a policy.
NS_INTERNAL

    // link_policy_flags_helper
    //   trait: the primary template: no flags.
    template<typename Policy,
             typename Enable = void>
    struct link_policy_flags_helper
    {
        static D_CONSTEXPR_VAR unsigned value = 0;
    };

    // link_policy_flags_helper (a policy)
    //   trait: the policy's own flags.
    template<typename Policy>
    struct link_policy_flags_helper<
        Policy,
        typename std::enable_if<
            link_policy_names_flags<clean_t<Policy>>::value>::type
    >
    {
        static D_CONSTEXPR_VAR unsigned value = clean_t<Policy>::flags;
    };

NS_END  // internal

// link_policy_flags
//   trait: the flags of Policy, or 0.
template<typename Policy>
struct link_policy_flags
{
    static D_CONSTEXPR_VAR unsigned value =
        internal::link_policy_flags_helper<Policy>::value;
};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    // link_policy_flags_v
    //   constant: link_policy_flags' value.
    template<typename Policy>
    D_CONSTEXPR_VAR unsigned link_policy_flags_v =
        link_policy_flags<Policy>::value;
#endif

// 2.2.3
// link_policy_num_links
//   trait: how many links a link policy gives a node; 0 for a type that is
// not a policy.
NS_INTERNAL

    // link_policy_num_links_helper
    //   trait: the primary template: no links.
    template<typename Policy,
             typename Enable = void>
    struct link_policy_num_links_helper
    {
        static D_CONSTEXPR_VAR std::size_t value = 0;
    };

    // link_policy_num_links_helper (a policy)
    //   trait: the policy's own count.
    template<typename Policy>
    struct link_policy_num_links_helper<
        Policy,
        typename std::enable_if<
            link_policy_names_num_links<clean_t<Policy>>::value>::type
    >
    {
        static D_CONSTEXPR_VAR std::size_t value = clean_t<Policy>::num_links;
    };

NS_END  // internal

// link_policy_num_links
//   trait: the link count of Policy, or 0.
template<typename Policy>
struct link_policy_num_links
{
    static D_CONSTEXPR_VAR std::size_t value =
        internal::link_policy_num_links_helper<Policy>::value;
};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    // link_policy_num_links_v
    //   constant: link_policy_num_links' value.
    template<typename Policy>
    D_CONSTEXPR_VAR std::size_t link_policy_num_links_v =
        link_policy_num_links<Policy>::value;
#endif


//==============================================================================
// 3.  ARENA NODES
//==============================================================================

// 3.1    Detection
//------------------------------------------------------------------------------
// 3.1.1
// is_arena_node
//   trait: true when Type is node-like: it names payload_type, link_policy
// and num_links, and has the fields stable_id and alive.
template<typename Type,
         typename Enable = void>
struct is_arena_node : std::false_type
{};

// is_arena_node (a node)
//   trait: the detected case: every member is there.
template<typename Type>
struct is_arena_node<
    Type,
    D_VOID_T<typename clean_t<Type>::payload_type,
             typename clean_t<Type>::link_policy,
             typename std::enable_if<
                 internal::link_policy_names_num_links<
                     clean_t<Type>>::value>::type,
             decltype(std::declval<const Type&>().stable_id),
             decltype(std::declval<const Type&>().alive)>
> : std::true_type
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    // is_arena_node_v
    //   constant: is_arena_node's value.
    template<typename Type>
    D_CONSTEXPR_VAR bool is_arena_node_v = is_arena_node<Type>::value;
#endif

// 3.2    The parts of a node
//------------------------------------------------------------------------------
// 3.2.1
// arena_node_payload_type
//   trait: an arena node's payload_type, or void for a type without one.
NS_INTERNAL

    // arena_node_payload_type_helper
    //   trait: the primary template: void.
    template<typename Type,
             typename Enable = void>
    struct arena_node_payload_type_helper
    {
        using type = void;
    };

    // arena_node_payload_type_helper (a node)
    //   trait: the node's own payload_type.
    template<typename Type>
    struct arena_node_payload_type_helper<
        Type,
        D_VOID_T<typename clean_t<Type>::payload_type>
    >
    {
        using type = typename clean_t<Type>::payload_type;
    };

NS_END  // internal

// arena_node_payload_type
//   trait: the payload_type of Type, or void, as `type`.
template<typename Type>
struct arena_node_payload_type
    : internal::arena_node_payload_type_helper<Type>
{};

// arena_node_payload_type_t
//   type: arena_node_payload_type's type.
template<typename Type>
using arena_node_payload_type_t =
    typename arena_node_payload_type<Type>::type;

// 3.2.2
// arena_node_link_policy
//   trait: an arena node's link_policy, or void for a type without one.
NS_INTERNAL

    // arena_node_link_policy_helper
    //   trait: the primary template: void.
    template<typename Type,
             typename Enable = void>
    struct arena_node_link_policy_helper
    {
        using type = void;
    };

    // arena_node_link_policy_helper (a node)
    //   trait: the node's own link_policy.
    template<typename Type>
    struct arena_node_link_policy_helper<
        Type,
        D_VOID_T<typename clean_t<Type>::link_policy>
    >
    {
        using type = typename clean_t<Type>::link_policy;
    };

NS_END  // internal

// arena_node_link_policy
//   trait: the link_policy of Type, or void, as `type`.
template<typename Type>
struct arena_node_link_policy
    : internal::arena_node_link_policy_helper<Type>
{};

// arena_node_link_policy_t
//   type: arena_node_link_policy's type.
template<typename Type>
using arena_node_link_policy_t =
    typename arena_node_link_policy<Type>::type;


//==============================================================================
// 4.  ARENAS
//==============================================================================

// 4.1    Detection
//------------------------------------------------------------------------------
// 4.1.1
// is_arena
//   trait: true when Type is arena-like: it names payload_type and
// link_policy, and a const one can be indexed by a DNodeId.
template<typename Type,
         typename Enable = void>
struct is_arena : std::false_type
{};

// is_arena (an arena)
//   trait: the detected case: both names, and the indexing.
template<typename Type>
struct is_arena<
    Type,
    D_VOID_T<typename clean_t<Type>::payload_type,
             typename clean_t<Type>::link_policy,
             decltype(std::declval<const Type&>()[std::declval<DNodeId>()])>
> : std::true_type
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    // is_arena_v
    //   constant: is_arena's value.
    template<typename Type>
    D_CONSTEXPR_VAR bool is_arena_v = is_arena<Type>::value;
#endif

// 4.2    The parts of an arena
//------------------------------------------------------------------------------
// 4.2.1
// arena_payload_type
//   trait: an arena's payload_type, or void for a type without one.
NS_INTERNAL

    // arena_payload_type_helper
    //   trait: the primary template: void.
    template<typename Type,
             typename Enable = void>
    struct arena_payload_type_helper
    {
        using type = void;
    };

    // arena_payload_type_helper (an arena)
    //   trait: the arena's own payload_type.
    template<typename Type>
    struct arena_payload_type_helper<
        Type,
        D_VOID_T<typename clean_t<Type>::payload_type>
    >
    {
        using type = typename clean_t<Type>::payload_type;
    };

NS_END  // internal

// arena_payload_type
//   trait: the payload_type of Type, or void, as `type`.
template<typename Type>
struct arena_payload_type : internal::arena_payload_type_helper<Type>
{};

// arena_payload_type_t
//   type: arena_payload_type's type.
template<typename Type>
using arena_payload_type_t = typename arena_payload_type<Type>::type;

// 4.2.2
// arena_link_policy_type
//   trait: an arena's link_policy, or void for a type without one.
NS_INTERNAL

    // arena_link_policy_type_helper
    //   trait: the primary template: void.
    template<typename Type,
             typename Enable = void>
    struct arena_link_policy_type_helper
    {
        using type = void;
    };

    // arena_link_policy_type_helper (an arena)
    //   trait: the arena's own link_policy.
    template<typename Type>
    struct arena_link_policy_type_helper<
        Type,
        D_VOID_T<typename clean_t<Type>::link_policy>
    >
    {
        using type = typename clean_t<Type>::link_policy;
    };

NS_END  // internal

// arena_link_policy_type
//   trait: the link_policy of Type, or void, as `type`.
template<typename Type>
struct arena_link_policy_type : internal::arena_link_policy_type_helper<Type>
{};

// arena_link_policy_type_t
//   type: arena_link_policy_type's type.
template<typename Type>
using arena_link_policy_type_t = typename arena_link_policy_type<Type>::type;


//==============================================================================
// 5.  CROSS-ARENA REFERENCES
//==============================================================================

// 5.1    Compatibility
//------------------------------------------------------------------------------
// 5.1.1
// arenas_cross_referenceable
//   trait: true when two types are both arenas, so a node of one can name a
// node of the other by stable id; their payloads may differ.
template<typename ArenaA,
         typename ArenaB>
struct arenas_cross_referenceable
{
    static D_CONSTEXPR_VAR bool value =
        ( is_arena<ArenaA>::value &&
          is_arena<ArenaB>::value );
};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    // arenas_cross_referenceable_v
    //   constant: arenas_cross_referenceable's value.
    template<typename ArenaA,
             typename ArenaB>
    D_CONSTEXPR_VAR bool arenas_cross_referenceable_v =
        arenas_cross_referenceable<ArenaA, ArenaB>::value;
#endif


//==============================================================================
// 6.  CLASSIFICATION
//==============================================================================

// 6.1    Every answer at once
//------------------------------------------------------------------------------
// 6.1.1
// DArenaClass
//   struct: everything the traits above say of one arena type: whether it is
// an arena, its payload and policy, each link it has, and what those links
// make O(1). A type that is not an arena has every flag false.
template<typename Type>
struct DArenaClass
{
    // the payload and the policy, or void
    using payload_type = arena_payload_type_t<Type>;
    using policy_type  = arena_link_policy_type_t<Type>;

    // identity
    static D_CONSTEXPR_VAR bool is_arena_type = is_arena<Type>::value;
    static D_CONSTEXPR_VAR bool valid_payload =
        is_arena_payload<payload_type>::value;
    static D_CONSTEXPR_VAR bool has_policy =
        is_link_policy<policy_type>::value;

    // the links the policy has
    static D_CONSTEXPR_VAR bool has_first_child  =
        has_link_flag<policy_type, DTreeLink::first_child>::value;
    static D_CONSTEXPR_VAR bool has_next_sibling =
        has_link_flag<policy_type, DTreeLink::next_sibling>::value;
    static D_CONSTEXPR_VAR bool has_parent       =
        has_link_flag<policy_type, DTreeLink::parent>::value;
    static D_CONSTEXPR_VAR bool has_prev_sibling =
        has_link_flag<policy_type, DTreeLink::prev_sibling>::value;
    static D_CONSTEXPR_VAR bool has_last_child   =
        has_link_flag<policy_type, DTreeLink::last_child>::value;
    static D_CONSTEXPR_VAR bool has_left         =
        has_link_flag<policy_type, DTreeLink::left>::value;
    static D_CONSTEXPR_VAR bool has_right        =
        has_link_flag<policy_type, DTreeLink::right>::value;

    // what the links make possible
    static D_CONSTEXPR_VAR bool o1_detach =
        ( has_prev_sibling &&
          has_next_sibling );
    static D_CONSTEXPR_VAR bool o1_append =
        ( has_first_child &&
          has_last_child );
    static D_CONSTEXPR_VAR bool supports_parent_traversal = has_parent;
    static D_CONSTEXPR_VAR bool is_binary =
        ( has_left &&
          has_right );
    static D_CONSTEXPR_VAR bool is_nary =
        ( has_first_child &&
          has_next_sibling );
};

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_CONTAINER_ARENA_TRAITS_HPP
