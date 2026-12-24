/*******************************************************************************
* djinterp [container]                                  flat_iterator_traits.hpp
*
* Traits that classify how a container flattens to one sequence.
*   Detects whether a container's structure can be flattened into a single
* linear sequence, and classifies the best flattening strategy.
*   Flattenable containers fall into two categories:
*     1. Nested:        value_type is itself iterable (e.g.
*                       vector<vector<int>>, deque<string>).
*                       Flattening concatenates inner ranges.
*     2. Hierarchical:  container exposes children() returning
*                       child nodes (tree, graph, DOM).
*                       Flattening traverses DFS or BFS.
*   A container that is already flat and non-nested is trivially "flattenable"
* (identity - just iterate normally).
*   Dependencies:
*     container_traits.hpp   - hierarchy detection, iterability
*     iterator_traits.hpp    - iterator level detection
*
* HOW TO USE
* ----------
*   Include it and ask is_flattenable<C>, DNestingDepth, DFlattenStrategy or
* leaf_element_type_t, or read DFlatIteratorClass<C>.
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
* path:      /inc/djinterp/cpp/container/iterator/flat_iterator_traits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.03.24
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  NESTED ITERABLE DETECTION
    -------------------------
2.  HIERARCHICAL FLATTEN DETECTION
    ------------------------------
3.  FLATTEN STRATEGY CLASSIFICATION
    -------------------------------
4.  LEAF TYPE EXTRACTION
    --------------------
5.  CONVENIENCE PREDICATES
    ----------------------
6.  COMBINED CLASSIFICATION
    -----------------------
*/

#ifndef DJINTERP_CONTAINER_ITERATOR_FLAT_ITERATOR_TRAITS_HPP
#define DJINTERP_CONTAINER_ITERATOR_FLAT_ITERATOR_TRAITS_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <iterator>     // std::begin, std::end
#include <type_traits>  // std::void_t, std::false_type, std::true_type
// djinterp
#include "../../djinterp.hpp"                           // framework root
#include "../../meta/type_traits.hpp"                   // clean_t
#include "../traits/container_traits.hpp"               // D_TYPE_TRAIT_DETECTED
#include "./iterator_traits.hpp"                        // D_TYPE_TRAIT_DETECTED
#include "../traits/hierarchical_container_traits.hpp"  // the hierarchy trait
#include "../traits/flat_container_traits.hpp"          // is_flat_container_v


NS_DJINTERP
NS_CONTAINER
NS_TRAITS


//==============================================================================
// 1.  NESTED ITERABLE DETECTION
//==============================================================================
// Detects whether the container's value_type is itself an
// iterable range, enabling recursive flattening of nested
// containers (vector<vector<T>>, list<deque<T>>, etc.).

NS_INTERNAL

    template<typename Type,
             typename = void>
    struct flat_safe_value_type
    {
        using type = void;
    };

    template<typename Type>
    struct flat_safe_value_type<Type,
        std::void_t<typename Type::value_type>>
    {
        using type = typename Type::value_type;
    };

    template<typename Type>
    using flat_safe_value_type_t =
        typename flat_safe_value_type<Type>::type;

    // is_iterable_element
    //   helper: true if the container's value_type is itself iterable via
    // begin()/end().
    template<typename Elem,
             typename = void>
    struct is_iterable_element : std::false_type
    {};

    // is_iterable_element<Elem, std::void_t< decltype(std::begin(
    // std::declval<const Elem&>())), decltype(std::end( std::declval<const
    // Elem&>())) >>
    //   trait: the `std::void_t< decltype(std::begin( std::declval<const
    // Elem&>())), decltype(std::end( std::declval<const Elem&>())) >` case;
    // it reports true.
    template<typename Elem>
    struct is_iterable_element<Elem,
        std::void_t<
            decltype(std::begin(
                std::declval<const Elem&>())),
            decltype(std::end(
                std::declval<const Elem&>()))
        >> : std::true_type
    {};

    template<typename Elem,
             typename = void>
    struct nested_value_type
    {
        using type = void;
    };

    template<typename Elem>
    struct nested_value_type<Elem,
        std::void_t<decltype(
            *std::begin(
                std::declval<const Elem&>()))>>
    {
        using type = typename std::decay<
            decltype(*std::begin(
                std::declval<const Elem&>()))
        >::type;
    };

    template<typename Elem>
    using nested_value_type_t =
        typename nested_value_type<Elem>::type;

    // depth-2 nesting: value_type's value_type is
    template<typename Elem,
             typename = void>
    struct is_deeply_nested : std::false_type
    {};

    template<typename Elem>
    struct is_deeply_nested<Elem,
        std::enable_if_t<
            is_iterable_element<Elem>::value &&
            is_iterable_element<
                nested_value_type_t<Elem>
            >::value
        >> : std::true_type
    {};

NS_END  // internal

// has_nested_iterable_elements
//   type trait: true if container's value_type is itself iterable (depth-1
// nesting).
template<typename Type>
struct has_nested_iterable_elements
{
    using elem_type =
        internal::flat_safe_value_type_t<
            clean_t<Type>>;

    static constexpr bool value =
        internal::is_iterable_element<
            elem_type>::value;
};

template<typename Type>
inline constexpr bool
    has_nested_iterable_elements_v =
        has_nested_iterable_elements<Type>::value;

// has_deeply_nested_elements
//   type trait: true if nesting depth >= 2 (value_type's value_type is also
// iterable).
template<typename Type>
struct has_deeply_nested_elements
{
    using elem_type =
        internal::flat_safe_value_type_t<
            clean_t<Type>>;

    static constexpr bool value =
        internal::is_deeply_nested<
            elem_type>::value;
};

template<typename Type>
inline constexpr bool
    has_deeply_nested_elements_v =
        has_deeply_nested_elements<Type>::value;

// DNestingDepth
//   type trait: compile-time nesting depth. 0 = flat, 1 = vector<vector<T>>, 2
// = vector<vector<vector<T>>>
NS_INTERNAL

    template<typename Type,
             bool = is_iterable_element<Type>::value>
    struct nesting_depth_impl
    {
        static constexpr std::size_t value = 0;
    };

    template<typename Type>
    struct nesting_depth_impl<Type, true>
    {
        static constexpr std::size_t value =
            1 + nesting_depth_impl<
                    nested_value_type_t<Type>
                >::value;
    };

NS_END  // internal

template<typename Type>
struct DNestingDepth
{
    using elem_type =
        internal::flat_safe_value_type_t<
            clean_t<Type>>;

    static constexpr std::size_t value =
        internal::nesting_depth_impl<
            elem_type>::value;
};

template<typename Type>
inline constexpr std::size_t nesting_depth_v =
    DNestingDepth<Type>::value;


//==============================================================================
// 2.  HIERARCHICAL FLATTEN DETECTION
//==============================================================================
// Detects whether a hierarchical container can be
// flattened via DFS or BFS traversal of its children().

// is_hierarchy_flattenable
//   type trait: true if container is hierarchical and its children() returns
// an iterable of the same type (or a compatible node type).
template<typename Type>
struct is_hierarchy_flattenable
{
    using clean_type = clean_t<Type>;

    static constexpr bool value =
        ( is_hierarchical_container_v<clean_type> &&
          has_children_accessor_v<clean_type> );
};

template<typename Type>
inline constexpr bool is_hierarchy_flattenable_v =
    is_hierarchy_flattenable<Type>::value;

// has_sibling_accessor
//   type trait: true if container/node has a next_sibling() method for
// sibling-order traversal.
D_TYPE_TRAIT_DETECTED(has_sibling_accessor,
    decltype(
        std::declval<const Type&>().next_sibling()))

// has_prev_sibling_accessor
D_TYPE_TRAIT_DETECTED(has_prev_sibling_accessor,
    decltype(std::declval<const Type&>()
        .prev_sibling()))

// has_is_leaf_method
D_TYPE_TRAIT_DETECTED(has_is_leaf_method,
    decltype(
        std::declval<const Type&>().is_leaf()))

// has_is_root_method
D_TYPE_TRAIT_DETECTED(has_is_root_method,
    decltype(
        std::declval<const Type&>().is_root()))

// has_child_count_method
//   the canonical probe, from node_probes.hpp through container_traits.hpp:
// one owner for each tree probe, under this namespace's name too.
using ::djinterp::has_child_count_method;
using ::djinterp::has_child_count_method_v;


//==============================================================================
// 3.  FLATTEN STRATEGY CLASSIFICATION
//==============================================================================

// DFlattenStrategy
//   enum: compile-time flattening approach.
enum class DFlattenStrategy
{
    // already flat - identity iteration
    identity,

    // depth-1 nested - concatenate inner ranges
    concat,

    // depth-2+ nested - recursive concatenation
    recursive,

    // hierarchical - DFS traversal via children()
    dfs,

    // hierarchical - BFS traversal via children()
    bfs,

    // not flattenable
    unsupported
};

NS_INTERNAL

    template<typename Type>
    struct flatten_strategy_impl
    {
        using C = clean_t<Type>;

        static constexpr DFlattenStrategy value =
            // hierarchical with children()
            is_hierarchy_flattenable_v<C>
                ? DFlattenStrategy::dfs

            // deeply nested (depth >= 2)
            : has_deeply_nested_elements_v<C>
                ? DFlattenStrategy::recursive

            // depth-1 nested
            : has_nested_iterable_elements_v<C>
                ? DFlattenStrategy::concat

            // already flat and iterable
            : is_iterable_container_v<C>
                ? DFlattenStrategy::identity

            : DFlattenStrategy::unsupported;
    };

NS_END  // internal

template<typename Type>
struct container_flatten_strategy
{
    static constexpr DFlattenStrategy value =
        internal::flatten_strategy_impl<
            Type>::value;
};

template<typename Type>
inline constexpr DFlattenStrategy
    container_flatten_strategy_v =
        container_flatten_strategy<Type>::value;


//==============================================================================
// 4.  LEAF TYPE EXTRACTION
//==============================================================================
// Extracts the innermost (leaf) element type after full
// recursive flattening.

NS_INTERNAL

    template<typename Type,
             bool = is_iterable_element<Type>::value>
    struct leaf_type_impl
    {
        using type = Type;
    };

    template<typename Type>
    struct leaf_type_impl<Type, true>
    {
        using type =
            typename leaf_type_impl<
                nested_value_type_t<Type>
            >::type;
    };

NS_END  // internal

// DLeafElementType
//   type trait: the innermost element type after recursive flattening. For
// vector<vector<int>>, this is int.
template<typename Type>
struct DLeafElementType
{
    using elem_type =
        internal::flat_safe_value_type_t<
            clean_t<Type>>;

    using type =
        typename internal::leaf_type_impl<
            elem_type>::type;
};

// leaf_element_type_t
//   type: the carrier of DLeafElementType - its `::type`, for use where a
// type rather than a value is wanted.
template<typename Type>
using leaf_element_type_t =
    typename DLeafElementType<Type>::type;


//==============================================================================
// 5.  CONVENIENCE PREDICATES
//==============================================================================

// is_flattenable
//   type trait: true if the container can be flattened via any mechanism.
template<typename Type>
struct is_flattenable
{
    static constexpr bool value =
        ( container_flatten_strategy_v<Type> !=
          DFlattenStrategy::unsupported  &&
          container_flatten_strategy_v<Type> !=
          DFlattenStrategy::identity );
};

template<typename Type>
inline constexpr bool is_flattenable_v =
    is_flattenable<Type>::value;

// DNeedsRecursiveFlatten
//   type trait: true if flattening requires recursion (depth >= 2 nesting or
// hierarchical traversal).
template<typename Type>
struct DNeedsRecursiveFlatten
{
    static constexpr DFlattenStrategy s =
        container_flatten_strategy_v<Type>;

    static constexpr bool value =
        ( s == DFlattenStrategy::recursive  ||
          s == DFlattenStrategy::dfs        ||
          s == DFlattenStrategy::bfs );
};

template<typename Type>
inline constexpr bool needs_recursive_flatten_v =
    DNeedsRecursiveFlatten<Type>::value;


//==============================================================================
// 6.  COMBINED CLASSIFICATION
//==============================================================================

template<typename Type>
struct DFlatIteratorClass
{
    // nesting
    static constexpr bool nested_elements =
        has_nested_iterable_elements_v<Type>;
    static constexpr bool deeply_nested =
        has_deeply_nested_elements_v<Type>;
    static constexpr std::size_t depth =
        nesting_depth_v<Type>;

    // hierarchical
    static constexpr bool hierarchy_flattenable =
        is_hierarchy_flattenable_v<Type>;
    static constexpr bool has_siblings =
        has_sibling_accessor_v<Type>;
    static constexpr bool has_is_leaf =
        has_is_leaf_method_v<Type>;
    static constexpr bool has_child_count =
        has_child_count_method_v<Type>;

    // strategy
    static constexpr DFlattenStrategy strategy =
        container_flatten_strategy_v<Type>;

    // aggregate
    static constexpr bool is_flattenable =
        is_flattenable_v<Type>;
    static constexpr bool recursive =
        needs_recursive_flatten_v<Type>;
};

NS_END  // traits
NS_END  // container
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_ITERATOR_FLAT_ITERATOR_TRAITS_HPP
