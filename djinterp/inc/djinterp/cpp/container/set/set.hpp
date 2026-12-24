/*******************************************************************************
* djinterp [container]                                                   set.hpp
*
* The set family: overlay traits, concepts and four set containers.
*   The djinterp set family, in one header: the set overlay traits, their C++20
* concept faces, and the four concrete set containers. A set is the canonical
* overlay {mu_1^E} (the spec, Overlays): an unkeyed, unique discipline worn by
* an otherwise arbitrary backing. Its multiset sibling relaxes the uniqueness
* bound to {mu_m^E}, m > 1. Neither names its backing; conformance is a property
* of a container's contents, not its construction.
*   This header merges what were formerly set_traits.hpp, set_concepts.hpp, and
* set.hpp, and re-bases them on the current container subframework. Two changes
* are load-bearing and worth stating up front:
*     1. Namespace. The subframework is flat: axes, overlays, and concrete
*        containers all live directly in `djinterp` (no `container` / `traits`
*        sub-namespaces). Everything here follows suit.
*     2. The order-axis rename. In the current framework `is_ordered_container`
*        means positional identity - a container with a position function - and
*        a set, keyed and permutation-invariant, is therefore unordered (its
*        identity is its bag). A comparator-equipped set is monotone: it has no
*        positions, but enumerates in comparator order "by construction"
*        (sorted_container_traits.hpp). The old set traits used
*        "ordered"/"unordered" for the comparator/hash split, which now collides
*        with the axis. They are renamed:
*          old is_ordered_set   (std::set, comparator)       -> is_monotone_set
*          old is_unordered_set (std::unordered_set, hash)   -> is_hashed_set
*        The set layer defers the shared verdicts (multiplicity, sortedness,
*        overlay, mutability) to the subframework rather than re-deriving them,
*        so a set is classified consistently with every other container.
*   The four containers delegate to the corresponding standard container while
* exposing the structural surface the classifier reads (key_type / value_type, a
* comparator or hasher, a uniqueness-revealing insert, a const traversal, size).
* They carry `structure_category = flat` (a set is flat - depth 1 - whatever its
* element type), and their element access is const by construction (std::set's
* iterator dereferences to a const element), so the framework reads them as
* structure-mutable with an element-const access restriction, exactly the spec's
* Mutability row for a set.
*   Portability. The traits are a C++11 baseline: each `_v` companion is emitted
* through the trait_detect macros (inline variable on C++17+, variable template
* on C++14, absent on C++11). The concepts are C++20-only (Part II
* self-suppresses below it). The containers track their underlying std
* counterparts - std::set / std::unordered_set are C++11, but the node-handle
* surface they re-expose (node_type, extract, merge) is C++17, so the containers
* require C++17 in full; the has_set_extract / has_set_merge traits report this
* correctly by SFINAE.
*
* HOW TO USE
* ----------
*   Include it and use DSet, DMultiset, DUnorderedSet or DUnorderedMultiset as
* you would their std counterparts, or ask is_set_like, is_monotone_set,
* is_hashed_set and the rest of any type.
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
* path:      /inc/djinterp/cpp/container/set/set.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.06
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CORE STRUCTURAL DETECTION
    -------------------------
2.  BACKING / ENUMERATION AXIS (monotone vs hashed)
    -----------------------------------------------
3.  MULTIPLICITY AXIS (unique vs multi)
    -----------------------------------
4.  FLAT-SET BACKING DETECTION
    --------------------------
5.  COMPOUND CLASSIFICATIONS
    ------------------------
6.  OVERLAY BRIDGE (DCanonicalOverlay)
    ----------------------------------
7.  SET-SPECIFIC METHOD DETECTION
    -----------------------------
8.  STRATEGY ENUMS
    --------------
9.  DSetClass AGGREGATE SNAPSHOT
    ----------------------------
10. TYPE EXTRACTORS
    ---------------
11. SET - MONOTONE UNIQUE
    ---------------------
12. MULTISET - MONOTONE MULTI
    -------------------------
13. unordered_set - HASHED UNIQUE
    -----------------------------
14. unordered_multiset - HASHED MULTI
    ---------------------------------
*/

#ifndef DJINTERP_CONTAINER_SET_HPP
#define DJINTERP_CONTAINER_SET_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

#ifndef __cplusplus
    #error "set.hpp requires C++ compilation"
#endif  // __cplusplus

// std
#include <functional>        // std::equal_to, std::hash, std::less
#include <initializer_list>  // std::initializer_list
#include <memory>            // std::allocator
#include <set>               // std::multiset, std::set
#include <type_traits>       // std::integral_constant, std::false_type
#include <unordered_set>     // std::unordered_multiset, std::unordered_set
#include <utility>           // std::declval, std::pair, std::forward, std::move
// djinterp
#include "../../djinterp.hpp"              // framework root
#include "../../meta/trait_detect.hpp"     // D_TYPE_TRAIT_* detection macros,
                                           // D_VOID_T
#include "../../meta/member_types.hpp"     // has_key_type / has_value_type /
                                           // has_mapped_type
#include "../../meta/multiplicity.hpp"     // DMultiplicityKind vocabulary
#include "../../meta/flat.hpp"             // DFlat tag (structure_category
                                           // opt-in)
#include "../traits/container_traits.hpp"  // DContainerClass + the ordered /
                                           // sorted /

NS_DJINTERP

// ###########################################################################
// ##  PART I  -  TRAITS                                                    ##
// ###########################################################################


//==============================================================================
// 1.  CORE STRUCTURAL DETECTION
//==============================================================================
//   A type is SET-LIKE when it presents the associative surface of a set: it
// carries a key_type AND a value_type, is iterable, and does NOT expose a
// mapped_type (which would make it map-like - keyed, its elements not the
// keys).
// This is the structural gate every set trait below stands on; the richer
// verdicts (which multiplicity, which enumeration, which overlay) are deferred
// to the subframework, keyed off this gate.

// is_set_like
//   trait: true iff Type is a set-like associative container - key_type and
// value_type present, a const begin()/end() traversal, and no mapped_type.
template<typename Type,
         typename = void>
struct is_set_like : std::false_type
{};

// is_set_like specialization
//   helper: the detected case - selected when the type exposes the members
// `key_type`, `value_type`, `begin()` and `end()`.
template<typename Type>
struct is_set_like<Type, D_VOID_T<
    typename clean_t<Type>::key_type,
    typename clean_t<Type>::value_type,
    decltype(std::declval<const clean_t<Type>&>().begin()),
    decltype(std::declval<const clean_t<Type>&>().end())
>> : std::integral_constant<bool,
         !has_mapped_type<clean_t<Type>>::value>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_set_like)


//==============================================================================
// 2.  BACKING / ENUMERATION AXIS (monotone vs hashed)
//==============================================================================
//   A set's backing is deliberately forgotten by the overlay, but a set library
// must still tell the comparator-ordered form from the hash-ordered one,
// because only the former enumerates in comparator order and offers range
// lookups. The distinction rides the subframework's SORTEDNESS axis, not the
// (positional) order axis: a comparator-equipped set is MONOTONE
// (sorted-by-construction enumeration); a hash-based set is unordered with no
// such guarantee.
//
//   RENAME NOTE: is_monotone_set was is_ordered_set; is_hashed_set was
// is_unordered_set.  See the file header for why.

// is_monotone_set
//   trait: true iff Type is a set-like container whose enumeration is
// monotone - it is comparator-equipped (a key_compare, no hasher), so it
// enumerates in comparator order by construction. The std::set / std::multiset
// / flat_set family, and any structural equivalent maintaining sorted order.
template<typename Type>
struct is_monotone_set
    : std::integral_constant<bool,
            is_set_like<clean_t<Type>>::value
         && is_monotone_container<clean_t<Type>>::value>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_monotone_set)

// is_hashed_set
//   trait: true iff Type is a set-like container backed by hashing - it
// exposes a hasher alias and so enumerates in no comparator order. The
// std::unordered_set / std::unordered_multiset family, or any hash-based
// equivalent.
template<typename Type>
struct is_hashed_set
    : std::integral_constant<bool,
            is_set_like<clean_t<Type>>::value
         && has_hasher_type<clean_t<Type>>::value>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_hashed_set)


//==============================================================================
// 3.  MULTIPLICITY AXIS (unique vs multi)
//==============================================================================
//   Whether a set caps each value-class at one occurrence (mu_1, set semantics)
// or admits repeats (mu_m, m > 1, multiset semantics). The subframework decides
// this structurally - a unique associative's single-element insert returns a
// pair<iterator,bool>, a multiset's a plain iterator - so the set layer reads
// the verdict off multiplicity_kind_of rather than re-probing.

// is_unique_set
//   trait: true iff Type is a set-like container enforcing unique keys (mu =
// 1).
template<typename Type>
struct is_unique_set
    : std::integral_constant<bool,
            is_set_like<clean_t<Type>>::value
         && is_unique_container<clean_t<Type>>::value>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_unique_set)

// is_multi_set
//   trait: true iff Type is a set-like container admitting duplicate keys (mu
// > 1).
template<typename Type>
struct is_multi_set
    : std::integral_constant<bool,
            is_set_like<clean_t<Type>>::value
         && is_multiset_container<clean_t<Type>>::value>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_multi_set)


//==============================================================================
// 4.  FLAT-SET BACKING DETECTION
//==============================================================================

// is_flat_set
//   trait: true iff Type is a monotone set backed by another container - the
// flat_set / flat_multiset adaptor pattern (a sorted sequence viewed as a
// set). Detected via the framework's underlying-container signal: a flat set
// adaptor exposes `underlying_container_type`, the canonical mark of a
// container that delegates its storage rather than owning it.
template<typename Type>
struct is_flat_set
    : std::integral_constant<bool,
            is_monotone_set<clean_t<Type>>::value
         && is_underlying_container<clean_t<Type>>::value>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_flat_set)


//==============================================================================
// 5.  COMPOUND CLASSIFICATIONS
//==============================================================================
//   The backing axis crossed with the multiplicity axis: the six concrete
// set shapes the standard library and the flat adaptors realise.

// is_monotone_unique_set
//   trait: sorted + unique (std::set, and structural equivalents).
template<typename Type>
struct is_monotone_unique_set
    : std::integral_constant<bool,
            is_monotone_set<clean_t<Type>>::value
         && is_unique_set<clean_t<Type>>::value>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_monotone_unique_set)

// is_monotone_multi_set
//   trait: sorted + duplicates (std::multiset).
template<typename Type>
struct is_monotone_multi_set
    : std::integral_constant<bool,
            is_monotone_set<clean_t<Type>>::value
         && is_multi_set<clean_t<Type>>::value>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_monotone_multi_set)

// is_hashed_unique_set
//   trait: hashed + unique (std::unordered_set).
template<typename Type>
struct is_hashed_unique_set
    : std::integral_constant<bool,
            is_hashed_set<clean_t<Type>>::value
         && is_unique_set<clean_t<Type>>::value>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_hashed_unique_set)

// is_hashed_multi_set
//   trait: hashed + duplicates (std::unordered_multiset).
template<typename Type>
struct is_hashed_multi_set
    : std::integral_constant<bool,
            is_hashed_set<clean_t<Type>>::value
         && is_multi_set<clean_t<Type>>::value>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_hashed_multi_set)

// is_flat_unique_set
//   trait: flat backed + sorted + unique (flat_set).
template<typename Type>
struct is_flat_unique_set
    : std::integral_constant<bool,
            is_flat_set<clean_t<Type>>::value
         && is_unique_set<clean_t<Type>>::value>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_flat_unique_set)

// is_flat_multi_set
//   trait: flat backed + sorted + duplicates (flat_multiset).
template<typename Type>
struct is_flat_multi_set
    : std::integral_constant<bool,
            is_flat_set<clean_t<Type>>::value
         && is_multi_set<clean_t<Type>>::value>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_flat_multi_set)


//==============================================================================
// 6.  OVERLAY BRIDGE (DCanonicalOverlay)
//==============================================================================
//   A set IS a canonical overlay; these traits tie the set-local classification
// to the subframework's overlay verdict (container_overlay_traits.hpp), so a
// caller reasoning in overlay terms and one reasoning in set terms agree.  The
// bridge keys on canonical_overlay_of, which classifies by (multiplicity,
// keyed): an unkeyed unique container wears `DSet`, an unkeyed repeatable one
// `DMultiset`.

// wears_set_overlay
//   trait: true iff Type wears the canonical set overlay {mu_1^E} - unkeyed,
// unique. (The subframework's own name is DCanonicalOverlay::set.)
template<typename Type>
struct wears_set_overlay
    : std::integral_constant<bool,
          canonical_overlay_of<clean_t<Type>>::value
              == DCanonicalOverlay::set>
{};

D_TYPE_TRAIT_VALUE_BOOL(wears_set_overlay)

// wears_multiset_overlay
//   trait: true iff Type wears the canonical multiset overlay {mu_m^E}, m > 1
// - unkeyed, repeatable.
template<typename Type>
struct wears_multiset_overlay
    : std::integral_constant<bool,
          canonical_overlay_of<clean_t<Type>>::value
              == DCanonicalOverlay::multiset>
{};

D_TYPE_TRAIT_VALUE_BOOL(wears_multiset_overlay)


//==============================================================================
// 7.  SET-SPECIFIC METHOD DETECTION
//==============================================================================
//   The associative operations a set may expose.  These remain set-local (they
// are the set's own lookup / insert / erase surface); the strategy enums of
// section 8 pick the strongest available at compile time. Probes strip cv-ref
// via clean_t, matching the rest of the trait family.

// has_set_find
//   trait: true iff Type has find(key_type).
D_TYPE_TRAIT_TRUE(has_set_find,
    decltype(std::declval<const clean_t<Type>&>().find(
        std::declval<typename clean_t<Type>::key_type>())))

// has_set_count
//   trait: true iff Type has count(key_type).
D_TYPE_TRAIT_TRUE(has_set_count,
    decltype(std::declval<const clean_t<Type>&>().count(
        std::declval<typename clean_t<Type>::key_type>())))

// has_set_contains
//   trait: true iff Type has contains(key_type) (C++20).
D_TYPE_TRAIT_TRUE(has_set_contains,
    decltype(std::declval<const clean_t<Type>&>().contains(
        std::declval<typename clean_t<Type>::key_type>())))

// has_set_equal_range
//   trait: true iff Type has equal_range(key_type).
D_TYPE_TRAIT_TRUE(has_set_equal_range,
    decltype(std::declval<const clean_t<Type>&>().equal_range(
        std::declval<typename clean_t<Type>::key_type>())))

// has_set_lower_bound
//   trait: true iff Type has lower_bound(key_type) (monotone sets only).
D_TYPE_TRAIT_TRUE(has_set_lower_bound,
    decltype(std::declval<const clean_t<Type>&>().lower_bound(
        std::declval<typename clean_t<Type>::key_type>())))

// has_set_upper_bound
//   trait: true iff Type has upper_bound(key_type) (monotone sets only).
D_TYPE_TRAIT_TRUE(has_set_upper_bound,
    decltype(std::declval<const clean_t<Type>&>().upper_bound(
        std::declval<typename clean_t<Type>::key_type>())))

// has_set_insert
//   trait: true iff Type has insert(value_type).
D_TYPE_TRAIT_TRUE(has_set_insert,
    decltype(std::declval<clean_t<Type>&>().insert(
        std::declval<typename clean_t<Type>::value_type>())))

// has_set_emplace
//   trait: true iff Type has emplace(...).
D_TYPE_TRAIT_TRUE(has_set_emplace,
    decltype(std::declval<clean_t<Type>&>().emplace(
        std::declval<typename clean_t<Type>::value_type>())))

// has_set_erase_key
//   trait: true iff Type has erase(key_type) (key-based removal).
D_TYPE_TRAIT_TRUE(has_set_erase_key,
    decltype(std::declval<clean_t<Type>&>().erase(
        std::declval<typename clean_t<Type>::key_type>())))

// has_set_erase_iterator
//   trait: true iff Type has erase(const_iterator) - the fallback removal
// path after a lookup, when no key-based erase is offered.
D_TYPE_TRAIT_TRUE(has_set_erase_iterator,
    decltype(std::declval<clean_t<Type>&>().erase(
        std::declval<typename clean_t<Type>::const_iterator>())))

// has_set_extract
//   trait: true iff Type has extract(key_type) (node extraction, C++17).
D_TYPE_TRAIT_TRUE(has_set_extract,
    decltype(std::declval<clean_t<Type>&>().extract(
        std::declval<typename clean_t<Type>::key_type>())))

// has_set_merge
//   trait: true iff Type has merge(other) (node splice, C++17).
D_TYPE_TRAIT_TRUE(has_set_merge,
    decltype(std::declval<clean_t<Type>&>().merge(
        std::declval<clean_t<Type>&>())))


//==============================================================================
// 8.  STRATEGY ENUMS
//==============================================================================
//   The dispatch a holder should use for the three set operations, each
// selected top-to-bottom (first match wins) by DSetClass in section 9.

// DSetLookupStrategy
//   enum: how to test membership.
enum class DSetLookupStrategy
{
    contains,      // contains() - the direct membership test (C++20)
    find,          // find() != end()
    count,         // count() > 0
    linear,        // linear scan via iterators (fallback)
    unsupported    // no lookup capability detected
};

// DSetInsertStrategy
//   enum: how to add an element.
enum class DSetInsertStrategy
{
    emplace,       // emplace() - in-place construction
    insert,        // insert(value_type)
    unsupported    // no insertion capability detected
};

// DSetEraseStrategy
//   enum: how to remove an element.
enum class DSetEraseStrategy
{
    erase_key,       // erase(key_type) - direct key removal
    erase_iterator,  // erase(iterator) after a lookup
    unsupported      // no erasure capability detected
};

// set_lookup_strategy_name / set_insert_strategy_name /
// set_erase_strategy_name
//   functions: stable spellings, for diagnostics and agent-facing summaries.
constexpr
const char*
set_lookup_strategy_name(
    DSetLookupStrategy _s
) noexcept
{
    return ( _s == DSetLookupStrategy::contains ? "contains"
           : _s == DSetLookupStrategy::find     ? "find"
           : _s == DSetLookupStrategy::count    ? "count"
           : _s == DSetLookupStrategy::linear   ? "linear"
           :                                       "unsupported" );
}

constexpr
const char*
set_insert_strategy_name(
    DSetInsertStrategy _s
) noexcept
{
    return ( _s == DSetInsertStrategy::emplace ? "emplace"
           : _s == DSetInsertStrategy::insert  ? "insert"
           :                                      "unsupported" );
}

constexpr
const char*
set_erase_strategy_name(
    DSetEraseStrategy _s
) noexcept
{
    return ( _s == DSetEraseStrategy::erase_key      ? "erase_key"
           : _s == DSetEraseStrategy::erase_iterator ? "erase_iterator"
           :                                            "unsupported" );
}


//==============================================================================
// 9.  DSetClass AGGREGATE SNAPSHOT
//==============================================================================
//   The full set-side classification of a type in one place - query this
// instead of the individual traits when the whole picture is wanted. The final
// block cross-references the shared subframework verdicts, so a set's location
// on the common axes (multiplicity, sortedness, overlay, mutability, iteration)
// sits beside its set-local classification.

template<typename Type>
struct DSetClass
{
private:
    using clean_type = clean_t<Type>;

public:
    // --- core classification ---
    static constexpr bool is_set             = is_set_like<clean_type>::value;
    static constexpr bool is_monotone        =
        is_monotone_set<clean_type>::value;
    static constexpr bool is_hashed          = is_hashed_set<clean_type>::value;
    static constexpr bool is_unique          = is_unique_set<clean_type>::value;
    static constexpr bool is_multi           = is_multi_set<clean_type>::value;
    static constexpr bool is_flat            = is_flat_set<clean_type>::value;

    // --- compound classifications ---
    static constexpr bool is_monotone_unique =
        is_monotone_unique_set<clean_type>::value;
    static constexpr bool is_monotone_multi  =
        is_monotone_multi_set<clean_type>::value;
    static constexpr bool is_hashed_unique   =
        is_hashed_unique_set<clean_type>::value;
    static constexpr bool is_hashed_multi    =
        is_hashed_multi_set<clean_type>::value;
    static constexpr bool is_flat_unique     =
        is_flat_unique_set<clean_type>::value;
    static constexpr bool is_flat_multi      =
        is_flat_multi_set<clean_type>::value;

    // --- method availability ---
    static constexpr bool has_find           = has_set_find<clean_type>::value;
    static constexpr bool has_count          = has_set_count<clean_type>::value;
    static constexpr bool has_contains       =
        has_set_contains<clean_type>::value;
    static constexpr bool has_equal_range    =
        has_set_equal_range<clean_type>::value;
    static constexpr bool has_lower_bound    =
        has_set_lower_bound<clean_type>::value;
    static constexpr bool has_upper_bound    =
        has_set_upper_bound<clean_type>::value;
    static constexpr bool has_insert         =
        has_set_insert<clean_type>::value;
    static constexpr bool has_emplace        =
        has_set_emplace<clean_type>::value;
    static constexpr bool has_erase_key      =
        has_set_erase_key<clean_type>::value;
    static constexpr bool has_erase_iterator =
        has_set_erase_iterator<clean_type>::value;
    static constexpr bool has_extract        =
        has_set_extract<clean_type>::value;
    static constexpr bool has_merge          = has_set_merge<clean_type>::value;

    // --- derived lookup support ---
    static constexpr bool has_range_lookup =
        ( has_lower_bound &&
          has_upper_bound );

    static constexpr bool has_full_lookup =
        ( has_find   &&
          has_count  &&
          has_equal_range );

    // --- strategies (first match wins) ---
    static constexpr DSetLookupStrategy lookup_strategy =
        ( has_contains ? DSetLookupStrategy::contains :
          has_find     ? DSetLookupStrategy::find     :
          has_count    ? DSetLookupStrategy::count    :
          is_set       ? DSetLookupStrategy::linear   :
                         DSetLookupStrategy::unsupported );

    static constexpr DSetInsertStrategy insert_strategy =
        ( has_emplace ? DSetInsertStrategy::emplace :
          has_insert  ? DSetInsertStrategy::insert  :
                        DSetInsertStrategy::unsupported );

    static constexpr DSetEraseStrategy erase_strategy =
        ( has_erase_key
              ? DSetEraseStrategy::erase_key :
          ( has_find && has_erase_iterator )
              ? DSetEraseStrategy::erase_iterator :
                DSetEraseStrategy::unsupported );

    // --- aggregate capability ---
    static constexpr bool is_readable =
        ( lookup_strategy != DSetLookupStrategy::unsupported );
    static constexpr bool is_writable =
        ( insert_strategy != DSetInsertStrategy::unsupported );
    static constexpr bool is_erasable =
        ( erase_strategy != DSetEraseStrategy::unsupported );
    static constexpr bool is_fully_mutable =
        ( is_writable &&
          is_erasable );

    // --- shared subframework cross-reference ---
    //   The set's location on the common container axes, taken straight from
    // the subframework so a set is described in the same vocabulary as every
    // other container. (Member names are chosen to not shadow the
    // namespace-scope enums / traits they draw from - e.g. `canonical` for the
    // overlay, `grade` for the mutability enum.)
    static constexpr DMultiplicityKind::value multiplicity =
        multiplicity_kind_of<clean_type>::value;
    static constexpr DSortedness               sorted_kind =
        sortedness_of<clean_type>::value;
    static constexpr bool                     sorted_enumeration =
        djinterp::admits_sorted_enumeration<clean_type>::value;
    static constexpr DCanonicalOverlay        canonical =
        canonical_overlay_of<clean_type>::value;
    static constexpr DMutability               grade =
        mutability_of<clean_type>::value;
    static constexpr DAccessRestriction       access =
        access_restriction_of<clean_type>::value;
    static constexpr DIterationMode           iteration =
        iteration_mode_of<clean_type>::value;

    static constexpr const char*        overlay_name =
        canonical_overlay_name(canonical);
    static constexpr const char*        multiplicity_name =
        multiplicity_kind_name(multiplicity);
};


//==============================================================================
// 10.  TYPE EXTRACTORS
//==============================================================================
//   SFINAE-safe extraction of a set's characteristic member types, each
// yielding void when the type does not carry it. Built through the framework's
// extract-or-fall-back macro (emits `<name>` and `<name>_t`).

// set_key_type_of / _t
//   the element (== key) type of a set, or void.
D_TYPE_TRAIT_MEMBER_TYPE_OR(set_key_type_of, key_type, void)

// set_value_type_of / _t
//   the value type of a set (== key_type for a genuine set), or void.
D_TYPE_TRAIT_MEMBER_TYPE_OR(set_value_type_of, value_type, void)

// set_key_compare_of / _t
//   the comparator of a monotone set, or void.
D_TYPE_TRAIT_MEMBER_TYPE_OR(set_key_compare_of, key_compare, void)

// set_hasher_of / _t
//   the hasher of a hashed set, or void.
D_TYPE_TRAIT_MEMBER_TYPE_OR(set_hasher_of, hasher, void)

// ###########################################################################
// ##  PART II  -  CONCEPTS  (C++20)                                        ##
// ###########################################################################
//   The concept faces of the Part I traits.  Named in PascalCase after their
// trait (leading is_/has_ dropped), per the framework's concept-naming
// convention; each is a thin face over the corresponding `_v` shorthand, for
// call sites that prefer concept syntax to the SFINAE traits. Empty below
// C++20.

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

// --- core / backing / multiplicity ----------------------------------------

// SetLike           face of is_set_like.
template<typename Type>
concept SetLike = is_set_like_v<Type>;

// MonotoneSet face of is_monotone_set (comparator-ordered; was ordered_set).
template<typename Type>
concept MonotoneSet = is_monotone_set_v<Type>;

// HashedSet         face of is_hashed_set (hash-ordered; was unordered_set).
template<typename Type>
concept HashedSet = is_hashed_set_v<Type>;

// UniqueSet         face of is_unique_set.
template<typename Type>
concept UniqueSet = is_unique_set_v<Type>;

// MultiSet          face of is_multi_set.
template<typename Type>
concept MultiSet = is_multi_set_v<Type>;

// FlatSet           face of is_flat_set.
template<typename Type>
concept FlatSet = is_flat_set_v<Type>;

// --- compound -------------------------------------------------------------

// MonotoneUniqueSet face of is_monotone_unique_set (std::set).
template<typename Type>
concept MonotoneUniqueSet = is_monotone_unique_set_v<Type>;

// MonotoneMultiSet  face of is_monotone_multi_set (std::multiset).
template<typename Type>
concept MonotoneMultiSet = is_monotone_multi_set_v<Type>;

// HashedUniqueSet   face of is_hashed_unique_set (std::unordered_set).
template<typename Type>
concept HashedUniqueSet = is_hashed_unique_set_v<Type>;

// HashedMultiSet    face of is_hashed_multi_set (std::unordered_multiset).
template<typename Type>
concept HashedMultiSet = is_hashed_multi_set_v<Type>;

// FlatUniqueSet     face of is_flat_unique_set (flat_set).
template<typename Type>
concept FlatUniqueSet = is_flat_unique_set_v<Type>;

// FlatMultiSet      face of is_flat_multi_set (flat_multiset).
template<typename Type>
concept FlatMultiSet = is_flat_multi_set_v<Type>;

// --- overlay bridge -------------------------------------------------------

// SetOverlay        face of wears_set_overlay (DCanonicalOverlay::set).
template<typename Type>
concept SetOverlay = wears_set_overlay_v<Type>;

// MultisetOverlay face of wears_multiset_overlay (DCanonicalOverlay::multiset).
template<typename Type>
concept MultisetOverlay = wears_multiset_overlay_v<Type>;

// --- method availability --------------------------------------------------

// SetFind           face of has_set_find.
template<typename Type>
concept SetFind = has_set_find_v<Type>;

// SetCount          face of has_set_count.
template<typename Type>
concept SetCount = has_set_count_v<Type>;

// SetContains       face of has_set_contains.
template<typename Type>
concept SetContains = has_set_contains_v<Type>;

// SetEqualRange     face of has_set_equal_range.
template<typename Type>
concept SetEqualRange = has_set_equal_range_v<Type>;

// SetLowerBound     face of has_set_lower_bound.
template<typename Type>
concept SetLowerBound = has_set_lower_bound_v<Type>;

// SetUpperBound     face of has_set_upper_bound.
template<typename Type>
concept SetUpperBound = has_set_upper_bound_v<Type>;

// SetInsert         face of has_set_insert.
template<typename Type>
concept SetInsert = has_set_insert_v<Type>;

// SetEmplace        face of has_set_emplace.
template<typename Type>
concept SetEmplace = has_set_emplace_v<Type>;

// SetEraseKey       face of has_set_erase_key.
template<typename Type>
concept SetEraseKey = has_set_erase_key_v<Type>;

// SetExtract        face of has_set_extract.
template<typename Type>
concept SetExtract = has_set_extract_v<Type>;

// SetMerge          face of has_set_merge.
template<typename Type>
concept SetMerge = has_set_merge_v<Type>;

// RangeLookupSet    lower_bound AND upper_bound (a derived capability).
template<typename Type>
concept RangeLookupSet = DSetClass<Type>::has_range_lookup;

// FullLookupSet     find AND count AND equal_range.
template<typename Type>
concept FullLookupSet = DSetClass<Type>::has_full_lookup;

// --- strategy faces -------------------------------------------------------

// ContainsLookupSet lookup strategy prefers contains().
template<typename Type>
concept ContainsLookupSet =
    ( DSetClass<Type>::lookup_strategy == DSetLookupStrategy::contains );

// FindLookupSet     lookup strategy prefers find().
template<typename Type>
concept FindLookupSet =
    ( DSetClass<Type>::lookup_strategy == DSetLookupStrategy::find );

// CountLookupSet    lookup strategy prefers count().
template<typename Type>
concept CountLookupSet =
    ( DSetClass<Type>::lookup_strategy == DSetLookupStrategy::count );

// LinearLookupSet   lookup strategy falls back to a linear scan.
template<typename Type>
concept LinearLookupSet =
    ( DSetClass<Type>::lookup_strategy == DSetLookupStrategy::linear );

// EmplacingSet      insertion strategy prefers emplace().
template<typename Type>
concept EmplacingSet =
    ( DSetClass<Type>::insert_strategy == DSetInsertStrategy::emplace );

// InsertingSet      insertion strategy prefers insert(value_type).
template<typename Type>
concept InsertingSet =
    ( DSetClass<Type>::insert_strategy == DSetInsertStrategy::insert );

// KeyEraseSet       erasure strategy prefers erase(key_type).
template<typename Type>
concept KeyEraseSet =
    ( DSetClass<Type>::erase_strategy == DSetEraseStrategy::erase_key );

// IteratorEraseSet  erasure strategy uses erase(iterator) after a lookup.
template<typename Type>
concept IteratorEraseSet =
    ( DSetClass<Type>::erase_strategy == DSetEraseStrategy::erase_iterator );

// --- aggregate capability -------------------------------------------------

// ReadableSet       has a supported lookup strategy.
template<typename Type>
concept ReadableSet = DSetClass<Type>::is_readable;

// WritableSet       has a supported insertion strategy.
template<typename Type>
concept WritableSet = DSetClass<Type>::is_writable;

// ErasableSet       has a supported erasure strategy.
template<typename Type>
concept ErasableSet = DSetClass<Type>::is_erasable;

// FullyMutableSet   supports both insertion and erasure.
template<typename Type>
concept FullyMutableSet = DSetClass<Type>::is_fully_mutable;

// ClassifiedSet     shorthand for any type recognised as set-like by DSetClass.
template<typename Type>
concept ClassifiedSet = DSetClass<Type>::is_set;

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS

// ###########################################################################
// ##  PART III  -  CONTAINERS                                              ##
// ###########################################################################
//   The four concrete sets.  Each delegates to the corresponding standard
// container and re-exposes the surface the classifier reads: the member types,
// a comparator or hasher, a uniqueness-revealing insert (a pair<iterator,bool>
// for the unique sets, a plain iterator for the multi sets), a const traversal,
// and size().  `structure_category = flat` marks them depth-1 whatever the
// element type (the spec's Structure row for a set), and the standard
// containers' const element iterators give them the element-const access
// restriction of the spec's Mutability row for free.


//==============================================================================
// 11.  SET - MONOTONE UNIQUE
//==============================================================================

// DSet
//   class: a sorted, unique-key associative container - the canonical set
// overlay {mu_1^E} on a balanced-tree backing. Elements are the keys.
// Classifies as: set-like, unordered (bag identity) yet monotone (sorted-by-
// construction enumeration), unique, flat, dynamic storage, structure-mutable
// with an element-const access restriction, bidirectional const iteration.
template<typename Key,
         typename Compare   = std::less<Key>,
         typename Allocator = std::allocator<Key>>
class DSet
{
private:
    using underlying_type = std::set<Key, Compare, Allocator>;

    underlying_type m_data;

public:
    // --- structural classification surface ---
    using structure_category     = DFlat;

    // --- member types ---
    using key_type               = Key;
    using value_type             = Key;
    using key_compare            = Compare;
    using value_compare          = Compare;
    using allocator_type         = Allocator;
    using size_type              = typename underlying_type::size_type;
    using difference_type        = typename underlying_type::difference_type;
    using reference              = typename underlying_type::reference;
    using const_reference        = typename underlying_type::const_reference;
    using iterator               = typename underlying_type::iterator;
    using const_iterator         = typename underlying_type::const_iterator;
    using reverse_iterator       = typename underlying_type::reverse_iterator;
    using const_reverse_iterator =
        typename underlying_type::const_reverse_iterator;
    using node_type              = typename underlying_type::node_type;

    // --- constructors ---

    DSet() = default;

    explicit
    DSet(
        const Compare&   _comp,
        const Allocator& _allocator = Allocator()
    )
        : m_data(_comp, _allocator)
    {}

    template<typename InputIt>
    DSet(
        InputIt          _first,
        InputIt          _last,
        const Compare&   _comp = Compare(),
        const Allocator& _allocator = Allocator()
    )
        : m_data(_first, _last, _comp, _allocator)
    {}

    DSet(
        std::initializer_list<Key> _init,
        const Compare&             _comp = Compare(),
        const Allocator&           _allocator = Allocator()
    )
        : m_data(_init, _comp, _allocator)
    {}

    DSet(
        const DSet&
    ) = default;

    DSet(
        DSet&&
    ) = default;

    DSet& operator=(
        const DSet&
    ) = default;

    DSet& operator=(
        DSet&&
    ) = default;

    // --- iteration (const traversal only; the element is frozen) ---

    iterator begin() noexcept
    {
        return m_data.begin();
    }

    const_iterator begin() const noexcept
    {
        return m_data.begin();
    }

    iterator end() noexcept
    {
        return m_data.end();
    }

    const_iterator end() const noexcept
    {
        return m_data.end();
    }

    const_iterator cbegin() const noexcept
    {
        return m_data.cbegin();
    }

    const_iterator cend() const noexcept
    {
        return m_data.cend();
    }

    reverse_iterator rbegin() noexcept
    {
        return m_data.rbegin();
    }

    const_reverse_iterator rbegin() const noexcept
    {
        return m_data.rbegin();
    }

    reverse_iterator rend() noexcept
    {
        return m_data.rend();
    }

    const_reverse_iterator rend() const noexcept
    {
        return m_data.rend();
    }

    // --- capacity ---

    bool empty() const noexcept
    {
        return m_data.empty();
    }

    size_type size() const noexcept
    {
        return m_data.size();
    }

    size_type max_size() const noexcept
    {
        return m_data.max_size();
    }

    // --- modifiers ---

    void clear() noexcept
    {
        m_data.clear();
        return;
    }

    std::pair<iterator, bool> insert(
        const value_type& _value
    )
    {
        return m_data.insert(_value);
    }

    std::pair<iterator, bool> insert(
        value_type&& _value
    )
    {
        return m_data.insert(std::move(_value));
    }

    iterator insert(
        const_iterator    _hint,
        const value_type& _value
    )
    {
        return m_data.insert(_hint, _value);
    }

    template<typename InputIt>
    void insert(
        InputIt _first,
        InputIt _last
    )
    {
        m_data.insert(_first, _last);
        return;
    }

    void insert(
        std::initializer_list<value_type> _init
    )
    {
        m_data.insert(_init);
        return;
    }

    template<typename... Args>
    std::pair<iterator, bool> emplace(
        Args&&... _args
    )
    {
        return m_data.emplace(std::forward<Args>(_args)...);
    }

    template<typename... Args>
    iterator emplace_hint(
        const_iterator _hint,
        Args&&...      _args
    )
    {
        return m_data.emplace_hint(_hint, std::forward<Args>(_args)...);
    }

    iterator erase(
        const_iterator _pos
    )
    {
        return m_data.erase(_pos);
    }

    iterator erase(
        const_iterator _first,
        const_iterator _last
    )
    {
        return m_data.erase(_first, _last);
    }

    size_type erase(
        const key_type& _key
    )
    {
        return m_data.erase(_key);
    }

    void swap(
        DSet& _other
    ) noexcept
    {
        m_data.swap(_other.m_data);
        return;
    }

    node_type extract(
        const_iterator _pos
    )
    {
        return m_data.extract(_pos);
    }

    node_type extract(
        const key_type& _key
    )
    {
        return m_data.extract(_key);
    }

    template<typename Comp2>
    void merge(
        std::set<Key, Comp2, Allocator>& _source
    )
    {
        m_data.merge(_source);
        return;
    }

    void merge(
        DSet& _source
    )
    {
        m_data.merge(_source.m_data);
        return;
    }

    // --- lookup ---

    size_type count(
        const key_type& _key
    ) const
    {
        return m_data.count(_key);
    }

    iterator find(
        const key_type& _key
    )
    {
        return m_data.find(_key);
    }

    const_iterator find(
        const key_type& _key
    ) const
    {
        return m_data.find(_key);
    }

    bool contains(
        const key_type& _key
    ) const
    {
        return m_data.count(_key) > 0;
    }

    std::pair<iterator, iterator> equal_range(
        const key_type& _key
    )
    {
        return m_data.equal_range(_key);
    }

    std::pair<const_iterator, const_iterator> equal_range(
        const key_type& _key
    ) const
    {
        return m_data.equal_range(_key);
    }

    iterator lower_bound(
        const key_type& _key
    )
    {
        return m_data.lower_bound(_key);
    }

    const_iterator lower_bound(
        const key_type& _key
    ) const
    {
        return m_data.lower_bound(_key);
    }

    iterator upper_bound(
        const key_type& _key
    )
    {
        return m_data.upper_bound(_key);
    }

    const_iterator upper_bound(
        const key_type& _key
    ) const
    {
        return m_data.upper_bound(_key);
    }

    // --- observers ---

    key_compare key_comp() const
    {
        return m_data.key_comp();
    }

    value_compare value_comp() const
    {
        return m_data.value_comp();
    }

    // --- comparison operators ---

    friend
    bool operator==(
        const DSet& _lhs,
        const DSet& _rhs
    )
    {
        return _lhs.m_data == _rhs.m_data;
    }

    friend
    bool operator!=(
        const DSet& _lhs,
        const DSet& _rhs
    )
    {
        return _lhs.m_data != _rhs.m_data;
    }

    friend
    bool operator<(
        const DSet& _lhs,
        const DSet& _rhs
    )
    {
        return _lhs.m_data < _rhs.m_data;
    }

    friend
    bool operator<=(
        const DSet& _lhs,
        const DSet& _rhs
    )
    {
        return _lhs.m_data <= _rhs.m_data;
    }

    friend
    bool operator>(
        const DSet& _lhs,
        const DSet& _rhs
    )
    {
        return _lhs.m_data > _rhs.m_data;
    }

    friend
    bool operator>=(
        const DSet& _lhs,
        const DSet& _rhs
    )
    {
        return _lhs.m_data >= _rhs.m_data;
    }
};


//==============================================================================
// 12.  MULTISET - MONOTONE MULTI
//==============================================================================

// DMultiset
//   class: a sorted associative container admitting duplicate keys - the
// canonical multiset overlay {mu_m^E}, m > 1, on a balanced-tree backing.
// Classifies as: set-like, monotone, multi, flat, dynamic, structure-mutable
// (element-const), bidirectional const iteration.
template<typename Key,
         typename Compare   = std::less<Key>,
         typename Allocator = std::allocator<Key>>
class DMultiset
{
private:
    using underlying_type = std::multiset<Key, Compare, Allocator>;

    underlying_type m_data;

public:
    // --- structural classification surface ---
    using structure_category     = DFlat;

    // --- member types ---
    using key_type               = Key;
    using value_type             = Key;
    using key_compare            = Compare;
    using value_compare          = Compare;
    using allocator_type         = Allocator;
    using size_type              = typename underlying_type::size_type;
    using difference_type        = typename underlying_type::difference_type;
    using reference              = typename underlying_type::reference;
    using const_reference        = typename underlying_type::const_reference;
    using iterator               = typename underlying_type::iterator;
    using const_iterator         = typename underlying_type::const_iterator;
    using reverse_iterator       = typename underlying_type::reverse_iterator;
    using const_reverse_iterator =
        typename underlying_type::const_reverse_iterator;
    using node_type              = typename underlying_type::node_type;

    // --- constructors ---

    DMultiset() = default;

    explicit
    DMultiset(
        const Compare&   _comp,
        const Allocator& _allocator = Allocator()
    )
        : m_data(_comp, _allocator)
    {}

    template<typename InputIt>
    DMultiset(
        InputIt          _first,
        InputIt          _last,
        const Compare&   _comp = Compare(),
        const Allocator& _allocator = Allocator()
    )
        : m_data(_first, _last, _comp, _allocator)
    {}

    DMultiset(
        std::initializer_list<Key> _init,
        const Compare&             _comp = Compare(),
        const Allocator&           _allocator = Allocator()
    )
        : m_data(_init, _comp, _allocator)
    {}

    DMultiset(
        const DMultiset&
    ) = default;

    DMultiset(
        DMultiset&&
    ) = default;

    DMultiset& operator=(
        const DMultiset&
    ) = default;

    DMultiset& operator=(
        DMultiset&&
    ) = default;

    // --- iteration ---

    iterator begin() noexcept
    {
        return m_data.begin();
    }

    const_iterator begin() const noexcept
    {
        return m_data.begin();
    }

    iterator end() noexcept
    {
        return m_data.end();
    }

    const_iterator end() const noexcept
    {
        return m_data.end();
    }

    const_iterator cbegin() const noexcept
    {
        return m_data.cbegin();
    }

    const_iterator cend() const noexcept
    {
        return m_data.cend();
    }

    reverse_iterator rbegin() noexcept
    {
        return m_data.rbegin();
    }

    const_reverse_iterator rbegin() const noexcept
    {
        return m_data.rbegin();
    }

    reverse_iterator rend() noexcept
    {
        return m_data.rend();
    }

    const_reverse_iterator rend() const noexcept
    {
        return m_data.rend();
    }

    // --- capacity ---

    bool empty() const noexcept
    {
        return m_data.empty();
    }

    size_type size() const noexcept
    {
        return m_data.size();
    }

    size_type max_size() const noexcept
    {
        return m_data.max_size();
    }

    // --- modifiers ---
    //   NOTE: the single-element insert returns a plain iterator (no bool), the
    // structural mark that separates multiset from set semantics for the
    // multiplicity classifier (has_unique_insert).

    void clear() noexcept
    {
        m_data.clear();
        return;
    }

    iterator insert(
        const value_type& _value
    )
    {
        return m_data.insert(_value);
    }

    iterator insert(
        value_type&& _value
    )
    {
        return m_data.insert(std::move(_value));
    }

    iterator insert(
        const_iterator    _hint,
        const value_type& _value
    )
    {
        return m_data.insert(_hint, _value);
    }

    template<typename InputIt>
    void insert(
        InputIt _first,
        InputIt _last
    )
    {
        m_data.insert(_first, _last);
        return;
    }

    void insert(
        std::initializer_list<value_type> _init
    )
    {
        m_data.insert(_init);
        return;
    }

    template<typename... Args>
    iterator emplace(
        Args&&... _args
    )
    {
        return m_data.emplace(std::forward<Args>(_args)...);
    }

    template<typename... Args>
    iterator emplace_hint(
        const_iterator _hint,
        Args&&...      _args
    )
    {
        return m_data.emplace_hint(_hint, std::forward<Args>(_args)...);
    }

    iterator erase(
        const_iterator _pos
    )
    {
        return m_data.erase(_pos);
    }

    iterator erase(
        const_iterator _first,
        const_iterator _last
    )
    {
        return m_data.erase(_first, _last);
    }

    size_type erase(
        const key_type& _key
    )
    {
        return m_data.erase(_key);
    }

    void swap(
        DMultiset& _other
    ) noexcept
    {
        m_data.swap(_other.m_data);
        return;
    }

    node_type extract(
        const_iterator _pos
    )
    {
        return m_data.extract(_pos);
    }

    node_type extract(
        const key_type& _key
    )
    {
        return m_data.extract(_key);
    }

    template<typename Comp2>
    void merge(
        std::multiset<Key, Comp2, Allocator>& _source
    )
    {
        m_data.merge(_source);
        return;
    }

    void merge(
        DMultiset& _source
    )
    {
        m_data.merge(_source.m_data);
        return;
    }

    // --- lookup ---

    size_type count(
        const key_type& _key
    ) const
    {
        return m_data.count(_key);
    }

    iterator find(
        const key_type& _key
    )
    {
        return m_data.find(_key);
    }

    const_iterator find(
        const key_type& _key
    ) const
    {
        return m_data.find(_key);
    }

    bool contains(
        const key_type& _key
    ) const
    {
        return m_data.count(_key) > 0;
    }

    std::pair<iterator, iterator> equal_range(
        const key_type& _key
    )
    {
        return m_data.equal_range(_key);
    }

    std::pair<const_iterator, const_iterator> equal_range(
        const key_type& _key
    ) const
    {
        return m_data.equal_range(_key);
    }

    iterator lower_bound(
        const key_type& _key
    )
    {
        return m_data.lower_bound(_key);
    }

    const_iterator lower_bound(
        const key_type& _key
    ) const
    {
        return m_data.lower_bound(_key);
    }

    iterator upper_bound(
        const key_type& _key
    )
    {
        return m_data.upper_bound(_key);
    }

    const_iterator upper_bound(
        const key_type& _key
    ) const
    {
        return m_data.upper_bound(_key);
    }

    // --- observers ---

    key_compare key_comp() const
    {
        return m_data.key_comp();
    }

    value_compare value_comp() const
    {
        return m_data.value_comp();
    }

    // --- comparison operators ---

    friend
    bool operator==(
        const DMultiset& _lhs,
        const DMultiset& _rhs
    )
    {
        return _lhs.m_data == _rhs.m_data;
    }

    friend
    bool operator!=(
        const DMultiset& _lhs,
        const DMultiset& _rhs
    )
    {
        return _lhs.m_data != _rhs.m_data;
    }

    friend
    bool operator<(
        const DMultiset& _lhs,
        const DMultiset& _rhs
    )
    {
        return _lhs.m_data < _rhs.m_data;
    }

    friend
    bool operator<=(
        const DMultiset& _lhs,
        const DMultiset& _rhs
    )
    {
        return _lhs.m_data <= _rhs.m_data;
    }

    friend
    bool operator>(
        const DMultiset& _lhs,
        const DMultiset& _rhs
    )
    {
        return _lhs.m_data > _rhs.m_data;
    }

    friend
    bool operator>=(
        const DMultiset& _lhs,
        const DMultiset& _rhs
    )
    {
        return _lhs.m_data >= _rhs.m_data;
    }
};


//==============================================================================
// 13.  unordered_set - HASHED UNIQUE
//==============================================================================

// DUnorderedSet
//   class: a hash-based unique-key associative container - the set overlay
// {mu_1^E} on a hash-table backing. Classifies as: set-like, unordered (bag
// identity, NO monotone enumeration - hash-ordered), unique, flat, dynamic,
// structure-mutable (element-const), forward const iteration.
template<typename Key,
         typename Hash      = std::hash<Key>,
         typename KeyEqual  = std::equal_to<Key>,
         typename Allocator = std::allocator<Key>>
class DUnorderedSet
{
private:
    using underlying_type = std::unordered_set<Key, Hash, KeyEqual, Allocator>;

    underlying_type m_data;

public:
    // --- structural classification surface ---
    using structure_category = DFlat;

    // --- member types ---
    using key_type        = Key;
    using value_type      = Key;
    using hasher          = Hash;
    using key_equal       = KeyEqual;
    using allocator_type  = Allocator;
    using size_type       = typename underlying_type::size_type;
    using difference_type = typename underlying_type::difference_type;
    using reference       = typename underlying_type::reference;
    using const_reference = typename underlying_type::const_reference;
    using iterator        = typename underlying_type::iterator;
    using const_iterator  = typename underlying_type::const_iterator;
    using node_type       = typename underlying_type::node_type;

    // --- constructors ---

    DUnorderedSet() = default;

    explicit
    DUnorderedSet(
        size_type        _bucket_count,
        const Hash&      _hash = Hash(),
        const KeyEqual&  _equal = KeyEqual(),
        const Allocator& _allocator = Allocator()
    )
        : m_data(_bucket_count, _hash, _equal, _allocator)
    {}

    template<typename InputIt>
    DUnorderedSet(
        InputIt          _first,
        InputIt          _last,
        size_type        _bucket_count = 0,
        const Hash&      _hash = Hash(),
        const KeyEqual&  _equal = KeyEqual(),
        const Allocator& _allocator = Allocator()
    )
        : m_data(_first, _last, _bucket_count, _hash, _equal, _allocator)
    {}

    DUnorderedSet(
        std::initializer_list<Key> _init,
        size_type                  _bucket_count = 0,
        const Hash&                _hash = Hash(),
        const KeyEqual&            _equal = KeyEqual(),
        const Allocator&           _allocator = Allocator()
    )
        : m_data(_init, _bucket_count, _hash, _equal, _allocator)
    {}

    DUnorderedSet(
        const DUnorderedSet&
    ) = default;

    DUnorderedSet(
        DUnorderedSet&&
    ) = default;

    DUnorderedSet& operator=(
        const DUnorderedSet&
    ) = default;

    DUnorderedSet& operator=(
        DUnorderedSet&&
    ) = default;

    // --- iteration ---

    iterator begin() noexcept
    {
        return m_data.begin();
    }

    const_iterator begin() const noexcept
    {
        return m_data.begin();
    }

    iterator end() noexcept
    {
        return m_data.end();
    }

    const_iterator end() const noexcept
    {
        return m_data.end();
    }

    const_iterator cbegin() const noexcept
    {
        return m_data.cbegin();
    }

    const_iterator cend() const noexcept
    {
        return m_data.cend();
    }

    // --- capacity ---

    bool empty() const noexcept
    {
        return m_data.empty();
    }

    size_type size() const noexcept
    {
        return m_data.size();
    }

    size_type max_size() const noexcept
    {
        return m_data.max_size();
    }

    // --- modifiers ---

    void clear() noexcept
    {
        m_data.clear();
        return;
    }

    std::pair<iterator, bool> insert(
        const value_type& _value
    )
    {
        return m_data.insert(_value);
    }

    std::pair<iterator, bool> insert(
        value_type&& _value
    )
    {
        return m_data.insert(std::move(_value));
    }

    iterator insert(
        const_iterator    _hint,
        const value_type& _value
    )
    {
        return m_data.insert(_hint, _value);
    }

    template<typename InputIt>
    void insert(
        InputIt _first,
        InputIt _last
    )
    {
        m_data.insert(_first, _last);
        return;
    }

    void insert(
        std::initializer_list<value_type> _init
    )
    {
        m_data.insert(_init);
        return;
    }

    template<typename... Args>
    std::pair<iterator, bool> emplace(
        Args&&... _args
    )
    {
        return m_data.emplace(std::forward<Args>(_args)...);
    }

    template<typename... Args>
    iterator emplace_hint(
        const_iterator _hint,
        Args&&...      _args
    )
    {
        return m_data.emplace_hint(_hint, std::forward<Args>(_args)...);
    }

    iterator erase(
        const_iterator _pos
    )
    {
        return m_data.erase(_pos);
    }

    iterator erase(
        const_iterator _first,
        const_iterator _last
    )
    {
        return m_data.erase(_first, _last);
    }

    size_type erase(
        const key_type& _key
    )
    {
        return m_data.erase(_key);
    }

    void swap(
        DUnorderedSet& _other
    ) noexcept
    {
        m_data.swap(_other.m_data);
        return;
    }

    node_type extract(
        const_iterator _pos
    )
    {
        return m_data.extract(_pos);
    }

    node_type extract(
        const key_type& _key
    )
    {
        return m_data.extract(_key);
    }

    void merge(
        DUnorderedSet& _source
    )
    {
        m_data.merge(_source.m_data);
        return;
    }

    // --- lookup ---

    size_type count(
        const key_type& _key
    ) const
    {
        return m_data.count(_key);
    }

    iterator find(
        const key_type& _key
    )
    {
        return m_data.find(_key);
    }

    const_iterator find(
        const key_type& _key
    ) const
    {
        return m_data.find(_key);
    }

    bool contains(
        const key_type& _key
    ) const
    {
        return m_data.count(_key) > 0;
    }

    std::pair<iterator, iterator> equal_range(
        const key_type& _key
    )
    {
        return m_data.equal_range(_key);
    }

    std::pair<const_iterator, const_iterator> equal_range(
        const key_type& _key
    ) const
    {
        return m_data.equal_range(_key);
    }

    // --- bucket interface ---

    size_type bucket_count() const
    {
        return m_data.bucket_count();
    }

    size_type max_bucket_count() const
    {
        return m_data.max_bucket_count();
    }

    size_type bucket_size(
        size_type _n
    ) const
    {
        return m_data.bucket_size(_n);
    }

    size_type bucket(
        const key_type& _key
    ) const
    {
        return m_data.bucket(_key);
    }

    // --- hash policy ---

    float load_factor() const
    {
        return m_data.load_factor();
    }

    float max_load_factor() const
    {
        return m_data.max_load_factor();
    }

    void max_load_factor(
        float _mlf
    )
    {
        m_data.max_load_factor(_mlf);
        return;
    }

    void rehash(
        size_type _count
    )
    {
        m_data.rehash(_count);
        return;
    }

    void reserve(
        size_type _count
    )
    {
        m_data.reserve(_count);
        return;
    }

    // --- observers ---

    hasher hash_function() const
    {
        return m_data.hash_function();
    }

    key_equal key_eq() const
    {
        return m_data.key_eq();
    }

    // --- comparison operators ---

    friend
    bool operator==(
        const DUnorderedSet& _lhs,
        const DUnorderedSet& _rhs
    )
    {
        return _lhs.m_data == _rhs.m_data;
    }

    friend
    bool operator!=(
        const DUnorderedSet& _lhs,
        const DUnorderedSet& _rhs
    )
    {
        return _lhs.m_data != _rhs.m_data;
    }
};


//==============================================================================
// 14.  unordered_multiset - HASHED MULTI
//==============================================================================

// DUnorderedMultiset
//   class: a hash-based associative container admitting duplicate keys - the
// multiset overlay {mu_m^E}, m > 1, on a hash-table backing. Classifies as:
// set-like, unordered (hash-ordered), multi, flat, dynamic, structure-mutable
// (element-const), forward const iteration.
template<typename Key,
         typename Hash      = std::hash<Key>,
         typename KeyEqual  = std::equal_to<Key>,
         typename Allocator = std::allocator<Key>>
class DUnorderedMultiset
{
private:
    using underlying_type =
        std::unordered_multiset<Key, Hash, KeyEqual, Allocator>;

    underlying_type m_data;

public:
    // --- structural classification surface ---
    using structure_category = DFlat;

    // --- member types ---
    using key_type        = Key;
    using value_type      = Key;
    using hasher          = Hash;
    using key_equal       = KeyEqual;
    using allocator_type  = Allocator;
    using size_type       = typename underlying_type::size_type;
    using difference_type = typename underlying_type::difference_type;
    using reference       = typename underlying_type::reference;
    using const_reference = typename underlying_type::const_reference;
    using iterator        = typename underlying_type::iterator;
    using const_iterator  = typename underlying_type::const_iterator;
    using node_type       = typename underlying_type::node_type;

    // --- constructors ---

    DUnorderedMultiset() = default;

    explicit
    DUnorderedMultiset(
        size_type        _bucket_count,
        const Hash&      _hash = Hash(),
        const KeyEqual&  _equal = KeyEqual(),
        const Allocator& _allocator = Allocator()
    )
        : m_data(_bucket_count, _hash, _equal, _allocator)
    {}

    template<typename InputIt>
    DUnorderedMultiset(
        InputIt          _first,
        InputIt          _last,
        size_type        _bucket_count = 0,
        const Hash&      _hash = Hash(),
        const KeyEqual&  _equal = KeyEqual(),
        const Allocator& _allocator = Allocator()
    )
        : m_data(_first, _last, _bucket_count, _hash, _equal, _allocator)
    {}

    DUnorderedMultiset(
        std::initializer_list<Key> _init,
        size_type                  _bucket_count = 0,
        const Hash&                _hash = Hash(),
        const KeyEqual&            _equal = KeyEqual(),
        const Allocator&           _allocator = Allocator()
    )
        : m_data(_init, _bucket_count, _hash, _equal, _allocator)
    {}

    DUnorderedMultiset(
        const DUnorderedMultiset&
    ) = default;

    DUnorderedMultiset(
        DUnorderedMultiset&&
    ) = default;

    DUnorderedMultiset& operator=(
        const DUnorderedMultiset&
    ) = default;

    DUnorderedMultiset& operator=(
        DUnorderedMultiset&&
    ) = default;

    // --- iteration ---

    iterator begin() noexcept
    {
        return m_data.begin();
    }

    const_iterator begin() const noexcept
    {
        return m_data.begin();
    }

    iterator end() noexcept
    {
        return m_data.end();
    }

    const_iterator end() const noexcept
    {
        return m_data.end();
    }

    const_iterator cbegin() const noexcept
    {
        return m_data.cbegin();
    }

    const_iterator cend() const noexcept
    {
        return m_data.cend();
    }

    // --- capacity ---

    bool empty() const noexcept
    {
        return m_data.empty();
    }

    size_type size() const noexcept
    {
        return m_data.size();
    }

    size_type max_size() const noexcept
    {
        return m_data.max_size();
    }

    // --- modifiers (single-element insert returns a plain iterator) ---

    void clear() noexcept
    {
        m_data.clear();
        return;
    }

    iterator insert(
        const value_type& _value
    )
    {
        return m_data.insert(_value);
    }

    iterator insert(
        value_type&& _value
    )
    {
        return m_data.insert(std::move(_value));
    }

    iterator insert(
        const_iterator    _hint,
        const value_type& _value
    )
    {
        return m_data.insert(_hint, _value);
    }

    template<typename InputIt>
    void insert(
        InputIt _first,
        InputIt _last
    )
    {
        m_data.insert(_first, _last);
        return;
    }

    void insert(
        std::initializer_list<value_type> _init
    )
    {
        m_data.insert(_init);
        return;
    }

    template<typename... Args>
    iterator emplace(
        Args&&... _args
    )
    {
        return m_data.emplace(std::forward<Args>(_args)...);
    }

    template<typename... Args>
    iterator emplace_hint(
        const_iterator _hint,
        Args&&...      _args
    )
    {
        return m_data.emplace_hint(_hint, std::forward<Args>(_args)...);
    }

    iterator erase(
        const_iterator _pos
    )
    {
        return m_data.erase(_pos);
    }

    iterator erase(
        const_iterator _first,
        const_iterator _last
    )
    {
        return m_data.erase(_first, _last);
    }

    size_type erase(
        const key_type& _key
    )
    {
        return m_data.erase(_key);
    }

    void swap(
        DUnorderedMultiset& _other
    ) noexcept
    {
        m_data.swap(_other.m_data);
        return;
    }

    node_type extract(
        const_iterator _pos
    )
    {
        return m_data.extract(_pos);
    }

    node_type extract(
        const key_type& _key
    )
    {
        return m_data.extract(_key);
    }

    void merge(
        DUnorderedMultiset& _source
    )
    {
        m_data.merge(_source.m_data);
        return;
    }

    // --- lookup ---

    size_type count(
        const key_type& _key
    ) const
    {
        return m_data.count(_key);
    }

    iterator find(
        const key_type& _key
    )
    {
        return m_data.find(_key);
    }

    const_iterator find(
        const key_type& _key
    ) const
    {
        return m_data.find(_key);
    }

    bool contains(
        const key_type& _key
    ) const
    {
        return m_data.count(_key) > 0;
    }

    std::pair<iterator, iterator> equal_range(
        const key_type& _key
    )
    {
        return m_data.equal_range(_key);
    }

    std::pair<const_iterator, const_iterator> equal_range(
        const key_type& _key
    ) const
    {
        return m_data.equal_range(_key);
    }

    // --- bucket interface ---

    size_type bucket_count() const
    {
        return m_data.bucket_count();
    }

    size_type max_bucket_count() const
    {
        return m_data.max_bucket_count();
    }

    size_type bucket_size(
        size_type _n
    ) const
    {
        return m_data.bucket_size(_n);
    }

    size_type bucket(
        const key_type& _key
    ) const
    {
        return m_data.bucket(_key);
    }

    // --- hash policy ---

    float load_factor() const
    {
        return m_data.load_factor();
    }

    float max_load_factor() const
    {
        return m_data.max_load_factor();
    }

    void max_load_factor(
        float _mlf
    )
    {
        m_data.max_load_factor(_mlf);
        return;
    }

    void rehash(
        size_type _count
    )
    {
        m_data.rehash(_count);
        return;
    }

    void reserve(
        size_type _count
    )
    {
        m_data.reserve(_count);
        return;
    }

    // --- observers ---

    hasher hash_function() const
    {
        return m_data.hash_function();
    }

    key_equal key_eq() const
    {
        return m_data.key_eq();
    }

    // --- comparison operators ---

    friend
    bool operator==(
        const DUnorderedMultiset& _lhs,
        const DUnorderedMultiset& _rhs
    )
    {
        return _lhs.m_data == _rhs.m_data;
    }

    friend
    bool operator!=(
        const DUnorderedMultiset& _lhs,
        const DUnorderedMultiset& _rhs
    )
    {
        return _lhs.m_data != _rhs.m_data;
    }
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_SET_HPP
