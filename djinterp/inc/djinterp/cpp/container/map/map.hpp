/*******************************************************************************
* djinterp [container]                                                   map.hpp
*
* The map overlay: key-to-value semantics over any backing container.
*   Defines the compile-time traits, strategy dispatch, vocabulary types, CRTP
* base, and iterator adapters needed to overlay map (key -> value) semantics
* onto any djinterp container that meets the backing requirements.
*   A map overlay is not a container. It is a semantic layer that:
*     - enforces key uniqueness on insertion,
*     - provides key-based lookup, erasure, and access,
*     - delegates all storage and memory layout to an underlying
*       (backing) container.
*   The overlay adds no virtual functions, no RTTI, and no heap allocations of
* its own. Strategy selection is fully constexpr; dead branches are eliminated
* by if-constexpr dispatch.
*   The backing container must store elements convertible to DMapEntry<Key,
* Value> (a std::pair<const Key, Value> alias) and must be iterable with at
* least forward iteration. Additional capabilities (random-access, sorted
* invariant, native find) unlock more efficient overlay strategies.
*   This module is a dependency of bimap.hpp. The entry types, backing
* requirement traits, and lookup infrastructure are designed for reuse by
* bidirectional map overlays.
*   Overlay strategies:
*     identity        - backing already provides full map semantics.
*     sorted_flat     - backing is contiguous + random-access;
*                        binary-search maintenance (flat_map style).
*     sorted_node     - backing is sorted + node-based (tree/skip-list);
*                        logarithmic lookup via native ordering.
*     hashed          - backing provides bucket_count()/hash_function();
*                        O(1) amortized lookup via native hashing.
*     linear_scan     - fallback: O(n) key search on every operation.
*   Zero-overhead guarantee. When the overlay strategy is `identity` - i.e. the
* backing container natively satisfies every map invariant - the overlay is a
* zero-cost abstraction. is_zero_cost_map_overlay_v<M> provides a compile-time
* certificate of this property.
*   Namespace layout:
*     djinterp::container::map       - vocabulary types, CRTP base,
*                                       iterators, factory functions.
*     djinterp::container::traits    - backing requirement traits,
*                                       strategy deduction, classification
*                                       structs, C++20 concepts.
*   Dependencies:
*     djinterp.hpp                       - namespace macros, clean_t
*     type_traits.hpp                    - D_TYPE_TRAIT_TRUE, conjunction
*     container_traits.hpp               - container classification
*     container_compare_traits.hpp       - element compatibility
*     container_conversion_traits.hpp    - conversion tier
*
* HOW TO USE
* ----------
*   Include it and derive a map from DMapOverlayBase over a backing container of
* DMapEntry<Key, Value>; the overlay picks its lookup strategy from the backing,
* and is_zero_cost_map_overlay certifies the identity case.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++17 it is empty. Its concepts
* need C++20.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/container/map/map.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.03.30
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  NAMESPACE AND KEYWORDS
    ----------------------
2.  VOCABULARY TYPES
    ----------------
3.  MAP OVERLAY STRATEGY ENUM
    -------------------------
4.  BACKING REQUIREMENT TRAITS
    --------------------------
5.  ELEMENT COMPATIBILITY TRAITS
    ----------------------------
6.  STRATEGY DEDUCTION
    ------------------
7.  COMBINED CLASSIFICATION
    -----------------------
8.  ZERO-OVERHEAD VALIDATION
    ------------------------
9.  C++20 CONCEPTS
    --------------
10. MAP OVERLAY CRTP BASE
    ---------------------
    1.  Lookup dispatch (private)
    2.  Insertion dispatch (private)
11. KEY-PROJECTED ITERATORS
    -----------------------
12. VALUE-PROJECTED ITERATORS
    -------------------------
13. FACTORY FUNCTIONS
    -----------------
*/

#ifndef DJINTERP_CONTAINER_MAP_HPP
#define DJINTERP_CONTAINER_MAP_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <algorithm>    // std::lower_bound, std::move
#include <cstddef>      // std::ptrdiff_t, std::size_t
#include <functional>   // std::less
#include <iterator>     // std::iterator_traits
#include <type_traits>  // std::enable_if, std::enable_if_t, std::false_type
#include <utility>      // std::forward, std::declval, std::pair, std::move
// djinterp
#include "../../djinterp.hpp"                         // framework root
#include "../../meta/type_traits.hpp"                 // is_same_v
#include "../traits/container_traits.hpp"             // the container axes
#include "../traits/container_conversion_traits.hpp"  // the conversion axis
#include "../iterator/iterator_traits.hpp"            // is_iterable


NS_DJINTERP
NS_CONTAINER


//==============================================================================
// 1.  NAMESPACE AND KEYWORDS
//==============================================================================

#ifndef D_KEYWORD_MAP
    #define D_KEYWORD_MAP   map
#endif  // D_KEYWORD_MAP

#ifndef NS_MAP
    #define NS_MAP          D_NAMESPACE(D_KEYWORD_MAP)
#endif  // NS_MAP


//==============================================================================
// 2.  VOCABULARY TYPES
//==============================================================================
// djinterp::container::map.
// DMapEntry is the canonical element type stored by any map
// overlay.  It is a type alias for std::pair<const Key, Value>,
// matching the STL convention.  Defined here so that backing
// containers, overlay bases, and bimap can all reference the
// same element type without circular dependencies.

NS_MAP

// DMapEntry
//   type: canonical key-value pair stored in a map overlay.
template<typename Key,
         typename Value>
using DMapEntry = std::pair<const Key, Value>;

// DMapResult
//   struct: result of a lookup or insertion operation.
// Holds an iterator to the element and a boolean indicating whether insertion
// took place (true) or the key already existed (false).
template<typename Iterator>
struct DMapResult
{
    Iterator m_iterator;
    bool      m_inserted;
};

NS_END  // map


//==============================================================================
// 3.  MAP OVERLAY STRATEGY ENUM
//==============================================================================
// djinterp::container::traits.

NS_TRAITS

// DMapOverlayStrategy
//   enum: classifies how the overlay enforces map semantics over the backing
// container. Strategy selection is fully constexpr.
enum class DMapOverlayStrategy
{
    // backing already provides full map semantics (key_type, mapped_type,
    // find-by-key, unique insert). overlay is zero-cost: pure forwarding.
    identity = 0,

    // backing is contiguous + random-access + sorted. binary-search lookup,
    // shift-based insert/erase. O(log n) lookup, O(n) insert/erase amortized.
    sorted_flat = 1,

    // backing is node-based + sorted (tree, skip-list). logarithmic lookup via
    // the backing's own ordering. O(log n) lookup, O(log n) insert/erase.
    sorted_node = 2,

    // backing provides hash-based lookup natively. O(1) amortized lookup,
    // insert, erase.
    hashed = 3,

    // fallback: no acceleration structure. O(n) key search on every operation.
    linear_scan = 4
};


//==============================================================================
// 4.  BACKING REQUIREMENT TRAITS
//==============================================================================
// djinterp::container::traits.
// Detect whether a container type can serve as the backing
// store for a map overlay.  Requirements are tiered:
//   Minimum:   iterable + value_type exists
//   Writable:  minimum + (push_back or insert) + erase
//   Full:      writable + element compatible with DMapEntry

// --- element pair detection ---

// has_pair_element
//   trait: true if the container's value_type is a std::pair instantiation.
NS_INTERNAL

    template<typename Type>
    struct is_pair_type : std::false_type
    {};

    template<typename A,
             typename B>
    struct is_pair_type<std::pair<A, B>> : std::true_type
    {};

NS_END  // internal

template<typename Container,
         typename = void>
struct has_pair_element : std::false_type
{};

// has_pair_element (specialization)
//   trait: the case its enable_if admits; it reports true.
template<typename Container>
struct has_pair_element<Container,
    std::enable_if_t<
        has_value_type_v<clean_t<Container>>  &&
        internal::is_pair_type<
            typename clean_t<
                Container>::value_type>::value
    >> : std::true_type
{};

template<typename Container>
inline constexpr bool has_pair_element_v =
    has_pair_element<Container>::value;

// --- key/value extraction from pair elements ---

// pair_key_type_of
//   trait: extracts the key type (first) from a container whose value_type is
// a std::pair. Yields void otherwise.
NS_INTERNAL

    template<typename Container,
             typename = void>
    struct pair_key_type_of_helper
    {
        using type = void;
    };

    template<typename Container>
    struct pair_key_type_of_helper<Container,
        std::enable_if_t<
            has_pair_element_v<Container>>>
    {
        using type = typename clean_t<
            Container>::value_type::first_type;
    };

NS_END  // internal

template<typename Container>
struct pair_key_type_of
{
    using type =
        typename internal::pair_key_type_of_helper<
            clean_t<Container>>::type;
};

// pair_key_type_of_t
//   type: the carrier of pair_key_type_of - its `::type`, for use where a
// type rather than a value is wanted.
template<typename Container>
using pair_key_type_of_t =
    typename pair_key_type_of<Container>::type;

// pair_mapped_type_of
//   trait: extracts the mapped type (second) from a container whose value_type
// is a std::pair. Yields void otherwise.
NS_INTERNAL

    template<typename Container,
             typename = void>
    struct pair_mapped_type_of_helper
    {
        using type = void;
    };

    template<typename Container>
    struct pair_mapped_type_of_helper<Container,
        std::enable_if_t<
            has_pair_element_v<Container>>>
    {
        using type = typename clean_t<
            Container>::value_type::second_type;
    };

NS_END  // internal

template<typename Container>
struct pair_mapped_type_of
{
    using type =
        typename internal::pair_mapped_type_of_helper<
            clean_t<Container>>::type;
};

// pair_mapped_type_of_t
//   type: the carrier of pair_mapped_type_of - its `::type`, for use where a
// type rather than a value is wanted.
template<typename Container>
using pair_mapped_type_of_t =
    typename pair_mapped_type_of<Container>::type;

// --- backing requirement compounds ---

// is_map_backing_iterable
//   trait: true if the container is iterable and exposes a value_type. Minimum
// bar for read-only map overlay.
template<typename Container>
struct is_map_backing_iterable
{
    using C = clean_t<Container>;

    static constexpr bool value =
        ( is_iterable_container_v<C> &&
          has_value_type_v<C> );
};

template<typename Container>
inline constexpr bool is_map_backing_iterable_v =
    is_map_backing_iterable<Container>::value;

// is_map_backing_writable
//   trait: true if the container supports insertion and erasure in addition to
// iteration. Required for a mutable map overlay.
template<typename Container>
struct is_map_backing_writable
{
    using C = clean_t<Container>;

    static constexpr bool value =
        ( is_map_backing_iterable_v<C>  &&
          ( has_push_back_v<C> ||
            has_insert_v<C> )           &&
          has_erase_v<C> );
};

template<typename Container>
inline constexpr bool is_map_backing_writable_v =
    is_map_backing_writable<Container>::value;

// is_map_backing_compatible
//   trait: true if the container's elements are pair-typed AND the container
// is writable. Full compatibility for a mutable map overlay without element
// conversion.
template<typename Container>
struct is_map_backing_compatible
{
    using C = clean_t<Container>;

    static constexpr bool value =
        ( is_map_backing_writable_v<C> &&
          has_pair_element_v<C> );
};

template<typename Container>
inline constexpr bool is_map_backing_compatible_v =
    is_map_backing_compatible<Container>::value;


//==============================================================================
// 5.  ELEMENT COMPATIBILITY TRAITS
//==============================================================================
// djinterp::container::traits.
// Detect whether the backing container's pair element types
// are compatible with a specific Key and Value type.

// has_compatible_map_key
//   trait: true if the backing container's pair first_type is the same as or
// convertible to Key.
template<typename Container,
         typename Key>
struct has_compatible_map_key
{
    using C = clean_t<Container>;

    static constexpr bool value =
        ( has_pair_element_v<C> &&
          ( std::is_same_v<
                pair_key_type_of_t<C>,
                const Key>  ||
            std::is_same_v<
                std::remove_const_t<
                    pair_key_type_of_t<C>>,
                Key>        ||
            std::is_convertible_v<
                pair_key_type_of_t<C>,
                Key> ) );
};

template<typename Container,
         typename Key>
inline constexpr bool has_compatible_map_key_v =
    has_compatible_map_key<Container, Key>::value;

// has_compatible_map_value
//   trait: true if the backing container's pair second_type is the same as or
// convertible to Value.
template<typename Container,
         typename Value>
struct has_compatible_map_value
{
    using C = clean_t<Container>;

    static constexpr bool value =
        ( has_pair_element_v<C> &&
          ( std::is_same_v<
                pair_mapped_type_of_t<C>,
                Value>                ||
            std::is_convertible_v<
                pair_mapped_type_of_t<C>,
                Value> ) );
};

template<typename Container,
         typename Value>
inline constexpr bool has_compatible_map_value_v =
    has_compatible_map_value<Container, Value>::value;

// has_compatible_map_entry
//   trait: true if the backing container's pair element is compatible with
// DMapEntry<Key, Value>.
template<typename Container,
         typename Key,
         typename Value>
struct has_compatible_map_entry
{
    static constexpr bool value =
        ( has_compatible_map_key_v<Container, Key>   &&
          has_compatible_map_value_v<Container, Value> );
};

template<typename Container,
         typename Key,
         typename Value>
inline constexpr bool has_compatible_map_entry_v =
    has_compatible_map_entry<
        Container, Key, Value>::value;


//==============================================================================
// 6.  STRATEGY DEDUCTION
//==============================================================================
// djinterp::container::traits.
// Given a backing container, deduce the best overlay strategy
// at compile time.  The deduction considers:
//   1. Does the backing already expose full map semantics?
//      (key_type + mapped_type + find-by-key)  -> identity
//   2. Does the backing have hash infrastructure?
//      (hasher + bucket_count + hash_function) -> hashed
//   3. Is the backing sorted + contiguous + random-access?
//      (key_compare + data() + random-access)  -> sorted_flat
//   4. Is the backing sorted + node-based?
//      (key_compare + no data())               -> sorted_node
//   5. Otherwise                               -> linear_scan

// --- native map detection ---

// has_native_map_find
//   trait: true if the container has a find() that accepts a key_type argument.
template<typename Container,
         typename = void>
struct has_native_map_find : std::false_type
{};

// has_native_map_find<Container, std::void_t< decltype(std::declval<const
// Container&>().find( std::declval< typename Container::key_type const&>()))
// >>
//   trait: the `std::void_t< decltype(std::declval<const Container&>().find(
// std::declval< typename Container::key_type const&>())) >` case; it reports
// true.
template<typename Container>
struct has_native_map_find<Container,
    std::void_t<
        decltype(std::declval<const Container&>().find(
            std::declval<
                typename Container::key_type
                    const&>()))
    >> : std::true_type
{};

template<typename Container>
inline constexpr bool has_native_map_find_v =
    has_native_map_find<Container>::value;

// has_native_map_semantics
//   trait: true if the backing container already provides full associative map
// semantics (key_type, mapped_type, find-by-key, unique keys).
template<typename Container>
struct has_native_map_semantics
{
    using C = clean_t<Container>;

    static constexpr bool value =
        ( has_key_type_v<C>           &&
          has_mapped_type_v<C>        &&
          has_native_map_find_v<C>    &&
          is_iterable_container_v<C>  &&
          enforces_uniqueness_v<C> );
};

template<typename Container>
inline constexpr bool has_native_map_semantics_v =
    has_native_map_semantics<Container>::value;

// --- hash infrastructure detection ---

// has_map_hash_infrastructure
//   trait: true if the container provides hash-based lookup infrastructure
// sufficient for map overlay dispatch.
template<typename Container>
struct has_map_hash_infrastructure
{
    using C = clean_t<Container>;

    static constexpr bool value =
        ( has_hasher_type_v<C> &&
          has_native_map_find_v<C> );
};

template<typename Container>
inline constexpr bool has_map_hash_infrastructure_v =
    has_map_hash_infrastructure<Container>::value;

// --- sorted + contiguous detection ---

// has_sorted_contiguous_layout
//   trait: true if the container is sorted, contiguous, and random-access -
// the flat-map pattern.
template<typename Container>
struct has_sorted_contiguous_layout
{
    using C = clean_t<Container>;

    static constexpr bool value =
        ( is_sorted_container_v<C>  &&
          has_data_accessor_v<C>    &&
          is_random_access_iterable_v<C> );
};

template<typename Container>
inline constexpr bool has_sorted_contiguous_layout_v =
    has_sorted_contiguous_layout<Container>::value;

// has_sorted_node_layout
//   trait: true if the container is sorted but not contiguous - tree-like or
// skip-list-like.
template<typename Container>
struct has_sorted_node_layout
{
    using C = clean_t<Container>;

    static constexpr bool value =
        ( is_sorted_container_v<C>  &&
          !has_data_accessor_v<C>   &&
          is_iterable_container_v<C> );
};

template<typename Container>
inline constexpr bool has_sorted_node_layout_v =
    has_sorted_node_layout<Container>::value;

// --- strategy deduction ---

// map_overlay_strategy_for
//   trait: deduces the optimal DMapOverlayStrategy for a given backing
// container.
template<typename Container>
struct map_overlay_strategy_for
{
    using C = clean_t<Container>;

    static constexpr DMapOverlayStrategy value =
        has_native_map_semantics_v<C>
            ? DMapOverlayStrategy::identity

        : has_map_hash_infrastructure_v<C>
            ? DMapOverlayStrategy::hashed

        : has_sorted_contiguous_layout_v<C>
            ? DMapOverlayStrategy::sorted_flat

        : has_sorted_node_layout_v<C>
            ? DMapOverlayStrategy::sorted_node

        : DMapOverlayStrategy::linear_scan;
};

template<typename Container>
inline constexpr DMapOverlayStrategy
    map_overlay_strategy_for_v =
        map_overlay_strategy_for<Container>::value;


//==============================================================================
// 7.  COMBINED CLASSIFICATION
//==============================================================================
// djinterp::container::traits.

// DMapOverlayClass
//   struct: complete compile-time classification of a
// map overlay over a specific backing container with given key and value types.
template<typename Container,
         typename Key,
         typename Value>
struct DMapOverlayClass
{
    using C = clean_t<Container>;

    // --- backing compatibility ---
    static constexpr bool is_iterable    =
        is_map_backing_iterable_v<C>;
    static constexpr bool is_writable    =
        is_map_backing_writable_v<C>;
    static constexpr bool is_compatible  =
        is_map_backing_compatible_v<C>;

    // --- element compatibility ---
    static constexpr bool has_pair       =
        has_pair_element_v<C>;
    static constexpr bool key_matches    =
        has_compatible_map_key_v<C, Key>;
    static constexpr bool mapped_matches =
        has_compatible_map_value_v<C, Value>;
    static constexpr bool entry_matches  =
        has_compatible_map_entry_v<C, Key, Value>;

    // --- native capability detection ---
    static constexpr bool has_native_find =
        has_native_map_find_v<C>;
    static constexpr bool has_native_map  =
        has_native_map_semantics_v<C>;
    static constexpr bool has_hash        =
        has_map_hash_infrastructure_v<C>;
    static constexpr bool is_sorted_flat  =
        has_sorted_contiguous_layout_v<C>;
    static constexpr bool is_sorted_node  =
        has_sorted_node_layout_v<C>;

    // --- overlay strategy ---
    static constexpr DMapOverlayStrategy strategy =
        map_overlay_strategy_for_v<C>;

    // --- zero-overhead check ---
    static constexpr bool is_zero_cost   =
        ( strategy == DMapOverlayStrategy::identity );

    // --- from underlying DContainerClass ---
    static constexpr bool is_backed      =
        is_underlying_container_v<C>;
    static constexpr bool is_fundamental =
        is_fundamental_container_v<C>;
};


//==============================================================================
// 8.  ZERO-OVERHEAD VALIDATION
//==============================================================================
// djinterp::container::traits.

// is_zero_cost_map_overlay
//   trait: true if the map overlay adds no runtime cost over the backing
// container - i.e. the strategy is identity.
template<typename Container>
struct is_zero_cost_map_overlay
{
    static constexpr bool value =
        ( map_overlay_strategy_for_v<
              clean_t<Container>> ==
          DMapOverlayStrategy::identity );
};

template<typename Container>
inline constexpr bool is_zero_cost_map_overlay_v =
    is_zero_cost_map_overlay<Container>::value;

// is_efficient_map_overlay
//   trait: true if the overlay strategy provides sub-linear lookup (identity,
// hashed, sorted_flat, or sorted_node). False only for linear_scan.
template<typename Container>
struct is_efficient_map_overlay
{
    static constexpr bool value =
        ( map_overlay_strategy_for_v<
              clean_t<Container>> !=
          DMapOverlayStrategy::linear_scan );
};

template<typename Container>
inline constexpr bool is_efficient_map_overlay_v =
    is_efficient_map_overlay<Container>::value;


//==============================================================================
// 9.  C++20 CONCEPTS
//==============================================================================
// djinterp::container::traits.

#if D_ENV_LANG_IS_CPP20_OR_HIGHER

    // map_backing
    //   concept: constrains C to types that satisfy the full map backing
    // requirements for key type K and value type V.
    template<typename C,
             typename K,
             typename V>
    concept map_backing =
        is_map_backing_compatible_v<C> &&
        has_compatible_map_entry_v<C, K, V>;

    // efficient_map_backing
    //   concept: constrains C to types that provide sub-linear lookup as a
    // map backing.
    template<typename C>
    concept efficient_map_backing =
        is_map_backing_compatible_v<C> &&
        is_efficient_map_overlay_v<C>;

    // zero_cost_map_backing
    //   concept: constrains C to types where the map overlay is a zero-cost
    // abstraction.
    template<typename C>
    concept zero_cost_map_backing =
        is_map_backing_compatible_v<C> &&
        is_zero_cost_map_overlay_v<C>;

#endif  // C++20

NS_END  // traits


//==============================================================================
// 10.  MAP OVERLAY CRTP BASE
//==============================================================================
// djinterp::container::map.
// The overlay base provides the map-semantic API.  The
// Derived class owns the backing container and exposes it
// via the CRTP hook backing().
//
// Template parameters:
//   Derived     - the concrete map type (CRTP).
//   Key         - the key type.
//   Value       - the mapped value type.
//   Backing     - the backing container type.
//   Compare     - the key comparison function object type.
//                   defaults to std::less<Key>.
//
// The Derived type must provide:
//   Backing&       backing()       noexcept;
//   const Backing& backing() const noexcept;

NS_MAP

template<typename Derived,
         typename Key,
         typename Value,
         typename Backing,
         typename Compare = std::less<Key>>
class DMapOverlayBase
{
private:
    using self_type    = DMapOverlayBase;
    using derived_type = Derived;

    static constexpr traits::DMapOverlayStrategy
        m_strategy =
            traits::map_overlay_strategy_for_v<Backing>;

    // --- CRTP access ---

    constexpr
    derived_type& m_derived() noexcept
    {
        return static_cast<derived_type&>(*this);
    }

    constexpr
    const derived_type& m_derived() const noexcept
    {
        return static_cast<const derived_type&>(
            *this);
    }

public:
    // --- public type aliases ---

    using key_type               = Key;
    using mapped_type            = Value;
    using value_type             =
        DMapEntry<Key, Value>;
    using key_compare            = Compare;
    using backing_container_type = Backing;
    using size_type              = std::size_t;
    using difference_type        = std::ptrdiff_t;

    using iterator = decltype(std::declval<Backing&>().begin());
    using const_iterator = decltype(std::declval<
                               const Backing&>().cbegin());

    using insert_result = DMapResult<iterator>;

    // --- overlay strategy introspection ---

    static constexpr traits::DMapOverlayStrategy
        overlay_strategy = m_strategy;

    // --- capacity ---

    constexpr
    size_type size() const noexcept
    {
        return m_derived().backing().size();
    }

    constexpr
    bool empty() const noexcept
    {
        return m_derived().backing().empty();
    }

    // --- iteration ---

    constexpr
    iterator begin() noexcept
    {
        return m_derived().backing().begin();
    }

    constexpr
    const_iterator begin() const noexcept
    {
        return m_derived().backing().cbegin();
    }

    constexpr
    iterator end() noexcept
    {
        return m_derived().backing().end();
    }

    constexpr
    const_iterator end() const noexcept
    {
        return m_derived().backing().cend();
    }

    constexpr
    const_iterator cbegin() const noexcept
    {
        return m_derived().backing().cbegin();
    }

    constexpr
    const_iterator cend() const noexcept
    {
        return m_derived().backing().cend();
    }

    // --- lookup ---

    // find
    //   returns an iterator to the entry with the given key, or end() if not
    // found. Dispatch is compile-time via overlay strategy.
    constexpr
    const_iterator find(
        const Key& _key
    ) const
    {
        return m_find_impl(_key);
    }

    constexpr
    iterator find(
        const Key& _key
    )
    {
        return m_find_impl_mut(_key);
    }

    // contains
    //   returns true if an entry with the given key exists.
    constexpr
    bool contains(
        const Key& _key
    ) const
    {
        return (find(_key) != cend());
    }

    // count
    //   returns 0 or 1 (map enforces uniqueness).
    constexpr
    size_type count(
        const Key& _key
    ) const
    {
        return contains(_key) ? 1 : 0;
    }

    // at
    //   returns a reference to the mapped value for _key. precondition: _key
    // exists in the map. undefined behavior if _key is not found.
    constexpr
    const Value& at(
        const Key& _key
    ) const
    {
        auto it = find(_key);

        return it->second;
    }

    constexpr
    Value& at(
        const Key& _key
    )
    {
        auto it = find(_key);

        return it->second;
    }

    // --- insertion ---

    // insert
    //   inserts a key-value pair if the key does not already exist. Returns a
    // DMapResult with an iterator and a boolean indicating whether insertion
    // occurred.
    constexpr
    insert_result insert(
        const value_type& _entry
    )
    {
        return m_insert_impl(_entry);
    }

    constexpr
    insert_result insert(
        value_type&& _entry
    )
    {
        return m_insert_impl(std::move(_entry));
    }

    // insert_or_assign
    //   inserts a key-value pair if the key does not exist, or assigns the
    // value if it does.
    template<typename V>
    constexpr
    insert_result insert_or_assign(
        const Key& _key,
        V&&        _value
    )
    {
        auto it = m_find_impl_mut(_key);

        // key exists: assign
        if (it != m_derived().backing().end())
        {
            it->second = std::forward<V>(_value);

            return { it, false };
        }

        // key does not exist: insert
        return m_insert_impl(
            value_type(_key,
                       std::forward<V>(_value)));
    }

    // --- erasure ---

    // erase
    //   erases the entry with the given key. Returns the number of entries
    // erased (0 or 1).
    constexpr
    size_type erase(
        const Key& _key
    )
    {
        auto it = m_find_impl_mut(_key);

        if (it == m_derived().backing().end())
        {
            return 0;
        }

        m_derived().backing().erase(it);

        return 1;
    }

    // erase (iterator)
    //   erases the entry at the given iterator position.
    constexpr
    iterator erase(
        const_iterator _pos
    )
    {
        return m_derived().backing().erase(_pos);
    }

    // clear
    //   erases all entries.
    constexpr
    void clear()
    {
        m_derived().backing().clear();

        return;
    }

    // --- comparison ---

    constexpr
    key_compare key_comp() const
    {
        return Compare{};
    }

protected:
    DMapOverlayBase() = default;

    ~DMapOverlayBase() = default;

    DMapOverlayBase(
        const DMapOverlayBase&
    ) = default;

    DMapOverlayBase& operator=(
        const DMapOverlayBase&
    ) = default;

    DMapOverlayBase(
        DMapOverlayBase&&
    ) = default;

    DMapOverlayBase& operator=(
        DMapOverlayBase&&
    ) = default;

private:

    // 10.1   Lookup dispatch (private)
    //--------------------------------------------------------------------------
    // Each strategy has its own find implementation.  The
    // if-constexpr branches ensure only the matching path
    // is compiled.

    constexpr
    const_iterator m_find_impl(
        const Key& _key
    ) const
    {
        // identity: delegate to the backing's native find
        if constexpr (
            m_strategy ==
                traits::DMapOverlayStrategy::identity)
        {
            return m_derived().backing().find(_key);
        }

        // hashed: delegate to the backing's native find
        else if constexpr (
            m_strategy ==
                traits::DMapOverlayStrategy::hashed)
        {
            return m_derived().backing().find(_key);
        }

        // sorted_flat or sorted_node: binary search
        else if constexpr (
            m_strategy ==
                traits::DMapOverlayStrategy::sorted_flat
            ||
            m_strategy ==
                traits::DMapOverlayStrategy::sorted_node)
        {
            return m_sorted_find(
                m_derived().backing().cbegin(),
                m_derived().backing().cend(),
                _key);
        }

        // linear_scan: O(n) walk
        else
        {
            return m_linear_find(
                m_derived().backing().cbegin(),
                m_derived().backing().cend(),
                _key);
        }
    }

    constexpr
    iterator m_find_impl_mut(
        const Key& _key
    )
    {
        // identity or hashed: delegate to native find
        if constexpr (
            m_strategy ==
                traits::DMapOverlayStrategy::identity
            ||
            m_strategy ==
                traits::DMapOverlayStrategy::hashed)
        {
            return m_derived().backing().find(_key);
        }

        // sorted_flat or sorted_node: binary search
        else if constexpr (
            m_strategy ==
                traits::DMapOverlayStrategy::sorted_flat
            ||
            m_strategy ==
                traits::DMapOverlayStrategy::sorted_node)
        {
            return m_sorted_find(
                m_derived().backing().begin(),
                m_derived().backing().end(),
                _key);
        }

        // linear_scan: O(n) walk
        else
        {
            return m_linear_find(
                m_derived().backing().begin(),
                m_derived().backing().end(),
                _key);
        }
    }

    // --- sorted find (lower_bound + key match) ---

    template<typename Iter>
    static constexpr
    Iter m_sorted_find(
        Iter       _begin,
        Iter       _end,
        const Key& _key
    )
    {
        Compare comp{};

        auto it = std::lower_bound(
            _begin, _end, _key,
            [&comp](const auto& _entry,
                    const Key& _k)
            {
                return comp(_entry.first, _k);
            });

        // lower_bound found a position; check exact match
        if ( it != _end              &&
             !comp(_key, it->first) )
        {
            return it;
        }

        return _end;
    }

    // --- linear find ---

    template<typename Iter>
    static constexpr
    Iter m_linear_find(
        Iter       _begin,
        Iter       _end,
        const Key& _key
    )
    {
        Compare comp{};

        for (auto it = _begin; it != _end; ++it)
        {
            // equivalence: !comp(a,b) && !comp(b,a)
            if ( !comp(it->first, _key) &&
                 !comp(_key, it->first) )
            {
                return it;
            }
        }

        return _end;
    }

    // 10.2   Insertion dispatch (private)
    //--------------------------------------------------------------------------
    template<typename Entry>
    constexpr
    insert_result m_insert_impl(
        Entry&& _entry
    )
    {
        // identity or hashed: delegate to the backing
        if constexpr (
            m_strategy ==
                traits::DMapOverlayStrategy::identity
            ||
            m_strategy ==
                traits::DMapOverlayStrategy::hashed)
        {
            auto result = m_derived().backing().insert(
                std::forward<Entry>(_entry));

            return { result.first, result.second };
        }

        // sorted_flat or sorted_node: find insertion
        // point, check for duplicate, insert at position
        else if constexpr (
            m_strategy ==
                traits::DMapOverlayStrategy::sorted_flat
            ||
            m_strategy ==
                traits::DMapOverlayStrategy::sorted_node)
        {
            return m_sorted_insert(
                std::forward<Entry>(_entry));
        }

        // linear_scan: check for duplicate, append
        else
        {
            return m_linear_insert(
                std::forward<Entry>(_entry));
        }
    }

    template<typename Entry>
    constexpr
    insert_result m_sorted_insert(
        Entry&& _entry
    )
    {
        Compare comp{};

        auto it = std::lower_bound(
            m_derived().backing().begin(),
            m_derived().backing().end(),
            _entry.first,
            [&comp](const auto& _existing,
                    const Key& _k)
            {
                return comp(_existing.first, _k);
            });

        // duplicate check
        if ( it != m_derived().backing().end() &&
             !comp(_entry.first, it->first) )
        {
            return { it, false };
        }

        // insert at sorted position
        auto pos = m_derived().backing().insert(
            it, std::forward<Entry>(_entry));

        return { pos, true };
    }

    template<typename Entry>
    constexpr
    insert_result m_linear_insert(
        Entry&& _entry
    )
    {
        // check for duplicate via linear scan
        auto it = m_linear_find(m_derived().backing().begin(),
                                m_derived().backing().end(),
                                _entry.first);

        if (it != m_derived().backing().end())
        {
            return { it, false };
        }

        // append to end
        if constexpr (
            has_push_back_v<Backing>)
        {
            m_derived().backing().push_back(
                std::forward<Entry>(_entry));

            auto last = m_derived().backing().end();
            --last;

            return { last, true };
        }
        else
        {
            auto pos = m_derived().backing().insert(
                m_derived().backing().end(),
                std::forward<Entry>(_entry));

            return { pos, true };
        }
    }
};


//==============================================================================
// 11.  KEY-PROJECTED ITERATORS
//==============================================================================
// djinterp::container::map.
// Wraps an iterator over DMapEntry elements and yields only
// the key (first) on dereference.

template<typename Iterator>
class DKeyIterator
{
public:
    using base_traits      =
        std::iterator_traits<Iterator>;
    using difference_type  =
        typename base_traits::difference_type;
    using value_type       =
        typename std::remove_const<
            typename base_traits::
                value_type::first_type
        >::type;
    using reference        = const value_type&;
    using pointer          = const value_type*;
    using iterator_category =
        typename base_traits::iterator_category;

    constexpr
    DKeyIterator() = default;

    constexpr explicit
    DKeyIterator(
        Iterator _it
    )
        : m_it(_it)
    {}

    constexpr
    reference operator*() const
    {
        return m_it->first;
    }

    constexpr
    pointer operator->() const
    {
        return &(m_it->first);
    }

    constexpr
    DKeyIterator& operator++()
    {
        ++m_it;

        return *this;
    }

    constexpr
    DKeyIterator operator++(
        int
    )
    {
        auto tmp = *this;
        ++m_it;

        return tmp;
    }

    constexpr
    DKeyIterator& operator--()
    {
        --m_it;

        return *this;
    }

    constexpr
    DKeyIterator operator--(
        int
    )
    {
        auto tmp = *this;
        --m_it;

        return tmp;
    }

    constexpr
    Iterator base() const
    {
        return m_it;
    }

    friend constexpr
    bool operator==(
        DKeyIterator _a,
        DKeyIterator _b
    )
    {
        return (_a.m_it == _b.m_it);
    }

    friend constexpr
    bool operator!=(
        DKeyIterator _a,
        DKeyIterator _b
    )
    {
        return (_a.m_it != _b.m_it);
    }

private:
    Iterator m_it;
};


//==============================================================================
// 12.  VALUE-PROJECTED ITERATORS
//==============================================================================
// djinterp::container::map.
// Wraps an iterator over DMapEntry elements and yields only
// the mapped value (second) on dereference.

template<typename Iterator>
class DValueIterator
{
public:
    using base_traits      =
        std::iterator_traits<Iterator>;
    using difference_type  =
        typename base_traits::difference_type;
    using value_type       =
        typename base_traits::
            value_type::second_type;
    using reference        = const value_type&;
    using pointer          = const value_type*;
    using iterator_category =
        typename base_traits::iterator_category;

    constexpr
    DValueIterator() = default;

    constexpr explicit
    DValueIterator(
        Iterator _it
    )
        : m_it(_it)
    {}

    constexpr
    reference operator*() const
    {
        return m_it->second;
    }

    constexpr
    pointer operator->() const
    {
        return &(m_it->second);
    }

    constexpr
    DValueIterator& operator++()
    {
        ++m_it;

        return *this;
    }

    constexpr
    DValueIterator operator++(
        int
    )
    {
        auto tmp = *this;
        ++m_it;

        return tmp;
    }

    constexpr
    DValueIterator& operator--()
    {
        --m_it;

        return *this;
    }

    constexpr
    DValueIterator operator--(
        int
    )
    {
        auto tmp = *this;
        --m_it;

        return tmp;
    }

    constexpr
    Iterator base() const
    {
        return m_it;
    }

    friend constexpr
    bool operator==(
        DValueIterator _a,
        DValueIterator _b
    )
    {
        return (_a.m_it == _b.m_it);
    }

    friend constexpr
    bool operator!=(
        DValueIterator _a,
        DValueIterator _b
    )
    {
        return (_a.m_it != _b.m_it);
    }

private:
    Iterator m_it;
};


//==============================================================================
// 13.  FACTORY FUNCTIONS
//==============================================================================
// djinterp::container::map.

// make_key_iterator
template<typename Iterator>
constexpr
DKeyIterator<Iterator>
make_key_iterator(
    Iterator _it
)
{
    return DKeyIterator<Iterator>(_it);
}

// make_value_iterator
template<typename Iterator>
constexpr
DValueIterator<Iterator>
make_value_iterator(
    Iterator _it
)
{
    return DValueIterator<Iterator>(_it);
}

NS_END  // map
NS_END  // container
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_MAP_HPP
