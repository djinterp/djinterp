/*******************************************************************************
* djinterp [container]                           container_copy_merge_traits.hpp
*
* Copy and merge of container types: what each preserves and combines.
*   Copy and merge - two of the operations founded on comparison (the spec,
* Operations founded on comparison), the siblings of the conversion already in
* container_conversion_traits.hpp. Where conversion carries one container type
* to another and is classified by the content level it preserves, copy and merge
* are the identity-preserving and the combining operations, and this header says
* how each stands at the type level.
*   Copy. A copy of c is an independent container equal to c in content, in
* discipline, and in realization, differing from it only in identity - a fresh
* object holding the same value. Copy therefore preserves every axis of the
* anatomy (the one thing it does not preserve is identity), a guarantee the spec
* states and this header records as the note trait copy_preserves_all_axes. At
* the type level the capability is copy-constructibility of a container type;
* is_copyable_container asks exactly that.
*   Merge. A merge combines two containers at their shared discipline: two
* sequences concatenate, two sets/bags take a union, two maps take a keyed
* merge, and disciplines that do not agree do not merge. merge_kind_of reads the
* two operands' disciplines and names the combining operation, with three
* provisos from the spec attached:
*       - elements must be compatible (same or convertible) or there is no
*         merge;
*       - a keyed target may raise a key conflict (two entries at one key where
*         the result admits each key once) - merge_has_key_conflict;
*       - a bounded result may overflow its capacity, since a merge only grows -
*         DMergeMayOverflow (the capacity proviso).
*   The shared-discipline result type is taken as the left operand, the common
* convention where the two disciplines agree (merge_result_type).
*   Discipline, locally. Classifying an operand as sequence / set / multiset /
* map / multimap is the overlay reading of container_overlay_traits.hpp. To keep
* this module self-contained - free of the container_traits.hpp include graph
* the dedicated axis headers sit on - the few signals merge needs are detected
* here with their own structural probes, mirroring exactly the tells those axes
* use: a nested key_type is the duplicate-equivalence mark (set / map / ...
* versus a plain sequence), a value_type that is a pair is the keyed mark (map /
* multimap), and a single-element insert returning a `.second` is the unique
* mark (set / map versus multiset / multimap) - the same insert-signature split
* the multiplicity axis draws. Boundedness of the result mirrors the boundedness
* axis in the same way (a static extent, a tuple_size, static interval bounds,
* or a fixed capacity() without reserve()). This is the local-signal idiom the
* overlay header itself uses for its keyed / sorted hooks; the verdicts agree
* with the axis traits on the familiar containers.
*   Portability. C++11 baseline; `_v` companions degrade with the language, as
* elsewhere.
*
* HOW TO USE
* ----------
*   Include it and ask is_copyable_container<C>, merge_kind_of<L, R>,
* is_mergeable, merge_result_type_t, merge_has_key_conflict and
* DMergeMayOverflow, or read DMergeClass<L, R>.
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
* path:      /inc/djinterp/cpp/container/traits/container_copy_merge_traits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.03
*                                                            revised: 2027.01.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPERAND PREREQUISITES
    ---------------------
2.  COPY
    ----
3.  DISCIPLINE SIGNALS (the local overlay reading)
    ----------------------------------------------
4.  MERGE KIND
    ----------
5.  MERGE PROVISOS
    --------------
6.  AGGREGATE SNAPSHOT
    ------------------
*/

#ifndef DJINTERP_CONTAINER_TRAITS_CONTAINER_COPY_MERGE_TRAITS_HPP
#define DJINTERP_CONTAINER_TRAITS_CONTAINER_COPY_MERGE_TRAITS_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <tuple>        // std::tuple_size
#include <type_traits>  // std::integral_constant, std::true_type
#include <utility>      // std::declval
// djinterp
#include "../../djinterp.hpp"               // framework root
#include "../../meta/trait_detect.hpp"      // D_VOID_T, D_TYPE_TRAIT_* macros
#include "./element_relation_traits.hpp"    // elements_same /
                                            // elements_convertible
#include "./interval_protocol.hpp"          // interval_static_bounds
#include "./iterable_container_traits.hpp"  // is_iterable_container (guard)


NS_DJINTERP


//==============================================================================
// 1.  OPERAND PREREQUISITES
//==============================================================================
//   Both operations rest on the operand being a container, and merge on the two
// operands' elements being combinable.  Container-hood is is_iterable_container
// (a container one can read); element compatibility is same-type or convertible
// in either direction - enough that the survivors can inhabit one result.

// merge_elements_compatible
//   trait: the two operands are containers whose elements are the same, or are
// convertible one to the other - the element prerequisite of a merge.
template<typename Left,
         typename Right>
struct merge_elements_compatible
    : std::integral_constant<bool,
            ( is_iterable_container<clean_t<Left>>::value   &&
              is_iterable_container<clean_t<Right>>::value  &&
              ( elements_same_type<Left, Right>::value    ||
                elements_convertible<Left, Right>::value  ||
                elements_convertible<Right, Left>::value ) )>
{};

// merge_elements_compatible_v  (two-param, so the `_v` is written by hand)
#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
    template<typename Left,
             typename Right>
    inline constexpr bool merge_elements_compatible_v =
        merge_elements_compatible<Left, Right>::value;
#elif D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Left,
             typename Right>
    constexpr bool merge_elements_compatible_v =
        merge_elements_compatible<Left, Right>::value;
#endif


//==============================================================================
// 2.  COPY
//==============================================================================
//   A copy yields an independent container equal in content, discipline, and
// realization, differing only in identity.  The capability is container copy-
// construction; the preservation of every axis is a fact the spec supplies.

// is_copyable_container
//   trait: the type is a container that can be copy-constructed - a copy of a
// value is producible.
template<typename Type>
struct is_copyable_container
    : std::integral_constant<bool,
            ( is_iterable_container<clean_t<Type>>::value &&
              std::is_copy_constructible<clean_t<Type>>::value )>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_copyable_container)

// copy_preserves_all_axes
//   trait: the note (always true) that a copy preserves every axis of the
// anatomy - content, discipline, and realization alike - altering only
// identity. It is the type-level record of the spec's guarantee, not a
// detected property.
template<typename Type>
struct copy_preserves_all_axes : std::true_type
{};

D_TYPE_TRAIT_VALUE_BOOL(copy_preserves_all_axes)


//==============================================================================
// 3.  DISCIPLINE SIGNALS (the local overlay reading)
//==============================================================================

NS_INTERNAL

    // merge_equivalence_helper
    //   helper: a nested key_type - the duplicate-EQUIVALENCE mark
    // distinguishing an associative discipline (set / multiset / map /
    // multimap) from a plain comparator-less sequence.
    D_TYPE_TRAIT_TRUE(merge_equivalence_helper,
                      typename clean_t<Type>::key_type)

    // merge_keyed_value_helper
    //   helper: the value_type is a pair (first_type / second_type) - the
    // KEYED mark (map / multimap), mirroring is_keyed_container of the overlay
    // axis.
    D_TYPE_TRAIT_TRUE(merge_keyed_value_helper,
                      typename clean_t<Type>::value_type::first_type,
                      typename clean_t<Type>::value_type::second_type)

    // has_unique_insert_helper
    //   helper: a single-element insert whose result carries a `.second` (a
    // pair<iterator,bool>) - the UNIQUE mark (set / map) as against the plain
    // iterator a multiset / multimap returns, the multiplicity axis's own
    // split.
    template<typename Type,
             typename = void>
    struct has_unique_insert_helper : std::false_type
    {};

    // has_unique_insert_helper specialization
    //   helper: the detected case - selected when the type exposes the member
    // function `insert()`.
    template<typename Type>
    struct has_unique_insert_helper<Type,
        D_VOID_T<decltype(
            std::declval<clean_t<Type>&>().insert(
                std::declval<const typename clean_t<Type>::value_type&>())
                .second)>>
        : std::true_type
    {};

    // --- boundedness signals (mirroring bounded_container_traits) ---

    // has_extent_helper
    //   helper: a static `extent` constant - the fixed-capacity convention.
    D_TYPE_TRAIT_HAS_STATIC_MEMBER(has_extent_helper,
                                   extent)

    // has_tuple_size_helper
    //   helper: a std::tuple_size specialization - a fixed-size aggregate.
    D_TYPE_TRAIT_TRUE(has_tuple_size_helper,
                      decltype(std::tuple_size<clean_t<Type>>::value))

    // has_static_bounds_helper
    //   helper: static lower_bound / upper_bound - a finite closed-interval
    // domain.
    template<typename Type>
    struct has_static_bounds_helper
        : interval_static_bounds<clean_t<Type>>
    {};

    // has_capacity_helper
    //   helper: a const-callable capacity() accessor.
    D_TYPE_TRAIT_TRUE(has_capacity_helper,
                      decltype(std::declval<const clean_t<Type>&>().capacity()))

    // has_reserve_helper
    //   helper: a reserve(size) call - the growability anti-signal that keeps
    // a capacity() from meaning a FIXED bound.
    D_TYPE_TRAIT_TRUE(has_reserve_helper,
                      decltype(std::declval<clean_t<Type>&>().reserve(
                                   std::declval<std::size_t>())))

NS_END  // internal

// DMergeDiscipline
//   enum: the combining-relevant discipline of a single operand - the overlay
// it wears, read locally. A non-container is `unknown`; a comparator-less
// container is a `DSequence`; the associative disciplines split by keyed? and
// unique?.
enum class DMergeDiscipline
{
    unknown,    // not a container
    sequence,   // comparator-less (concatenates)
    set,        // unkeyed, unique       (set union)
    multiset,   // unkeyed, repeatable   (multiset union)
    map,        // keyed, unique keys    (keyed merge)
    multimap    // keyed, repeatable keys(keyed merge)
};

// merge_discipline_name
//   function: a stable spelling, for diagnostics and agent-facing summaries.
constexpr
const char*
merge_discipline_name(
    DMergeDiscipline _d
) noexcept
{
    return ( _d == DMergeDiscipline::unknown  ? "unknown"
           : _d == DMergeDiscipline::sequence ? "sequence"
           : _d == DMergeDiscipline::set      ? "set"
           : _d == DMergeDiscipline::multiset ? "multiset"
           : _d == DMergeDiscipline::map      ? "map"
           :                                    "multimap" );
}

// discipline_is_sequence / discipline_is_bag / discipline_is_keyed
//   function: the three merge families - a comparator-less sequence, an
// unkeyed bag (set or multiset), and a keyed map (map or multimap).
constexpr
bool
discipline_is_sequence(
    DMergeDiscipline _d
) noexcept
{
    return ( _d == DMergeDiscipline::sequence );
}

constexpr
bool
discipline_is_bag(
    DMergeDiscipline _d
) noexcept
{
    return ( (_d == DMergeDiscipline::set) ||
             (_d == DMergeDiscipline::multiset) );
}

constexpr
bool
discipline_is_keyed(
    DMergeDiscipline _d
) noexcept
{
    return ( (_d == DMergeDiscipline::map) ||
             (_d == DMergeDiscipline::multimap) );
}

// merge_discipline_of
//   trait: the discipline a single operand wears, from the local signals. Not
// a container -> unknown; a pair value_type -> map / multimap by uniqueness;
// else an equivalence (key_type) -> set / multiset by uniqueness; else a
// sequence.
template<typename Type>
struct merge_discipline_of
{
private:
    using clean_type = clean_t<Type>;

public:
    static constexpr DMergeDiscipline value =
        ( !is_iterable_container<clean_type>::value )
              ? DMergeDiscipline::unknown
      : (  internal::merge_keyed_value_helper<clean_type>::value )
              ? (  internal::has_unique_insert_helper<clean_type>::value
                       ? DMergeDiscipline::map
                       : DMergeDiscipline::multimap )
      : (  internal::merge_equivalence_helper<clean_type>::value )
              ? (  internal::has_unique_insert_helper<clean_type>::value
                       ? DMergeDiscipline::set
                       : DMergeDiscipline::multiset )
      :         DMergeDiscipline::sequence;

    using type = std::integral_constant<DMergeDiscipline, value>;
};

// merge_discipline_of_t / merge_discipline_of_v
//   type / value: the carrier and, where the language permits, the value
// companion of merge_discipline_of.
template<typename Type>
using merge_discipline_of_t = typename merge_discipline_of<Type>::type;

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
    template<typename Type>
    inline constexpr DMergeDiscipline merge_discipline_of_v =
        merge_discipline_of<Type>::value;
#elif D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr DMergeDiscipline merge_discipline_of_v =
        merge_discipline_of<Type>::value;
#endif


//==============================================================================
// 4.  MERGE KIND
//==============================================================================

// DMergeKind
//   enum: the combining operation of a pair, chosen at the shared discipline.
// `incompatible` covers both a discipline mismatch and incompatible elements.
enum class DMergeKind
{
    concatenation,   // two sequences, appended
    set_union,       // two sets, deduplicating union
    multiset_union,  // an unkeyed union that keeps repeats (a multiset present)
    keyed_merge,     // two maps, merged by key
    incompatible     // disciplines disagree, or elements do not combine
};

// merge_kind_name
//   function: a stable spelling, for diagnostics and agent-facing summaries.
constexpr
const char*
merge_kind_name(
    DMergeKind _k
) noexcept
{
    return ( _k == DMergeKind::concatenation  ? "concatenation"
           : _k == DMergeKind::set_union      ? "set_union"
           : _k == DMergeKind::multiset_union ? "multiset_union"
           : _k == DMergeKind::keyed_merge    ? "keyed_merge"
           :                                    "incompatible" );
}

// merge_kind_from_disciplines
//   function: the combining operation of two disciplines. Two sequences
// concatenate; two unkeyed bags union (a set_union only when BOTH are unique,
// else a multiset_union, since the union may repeat); two keyed maps merge by
// key; anything across the three families is incompatible.
constexpr
DMergeKind
merge_kind_from_disciplines(
    DMergeDiscipline _a,
    DMergeDiscipline _b
) noexcept
{
    return ( (discipline_is_sequence(_a)) &&
             (discipline_is_sequence(_b)) )
               ? DMergeKind::concatenation
         : ( (discipline_is_bag(_a)) &&
             (discipline_is_bag(_b)) )
               ? (    ( ( _a == DMergeDiscipline::set ) &&
                        ( _b == DMergeDiscipline::set ) )
                          ? DMergeKind::set_union
                          : DMergeKind::multiset_union )
         : ( (discipline_is_keyed(_a)) &&
             (discipline_is_keyed(_b)) )
               ? DMergeKind::keyed_merge
         :         DMergeKind::incompatible;
}

// merge_kind_of
//   trait: the combining operation of a Left / Right pair. Incompatible
// elements admit no merge; otherwise the two disciplines decide it.
template<typename Left,
         typename Right>
struct merge_kind_of
{
private:
    using left_type  = clean_t<Left>;
    using right_type = clean_t<Right>;

public:
    static constexpr DMergeKind value =
        ( !merge_elements_compatible<left_type, right_type>::value )
              ? DMergeKind::incompatible
      :         merge_kind_from_disciplines(
                    merge_discipline_of<left_type>::value,
                    merge_discipline_of<right_type>::value);

    using type = std::integral_constant<DMergeKind, value>;
};

// merge_kind_of_t / merge_kind_of_v
//   type / value: the carrier and, where the language permits, the value
// companion of merge_kind_of.
template<typename Left,
         typename Right>
using merge_kind_of_t = typename merge_kind_of<Left, Right>::type;

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
    template<typename Left,
             typename Right>
    inline constexpr DMergeKind merge_kind_of_v =
        merge_kind_of<Left, Right>::value;
#elif D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Left,
             typename Right>
    constexpr DMergeKind merge_kind_of_v =
        merge_kind_of<Left, Right>::value;
#endif

// is_mergeable
//   trait: a merge of the pair is defined (the kind is not incompatible).
template<typename Left,
         typename Right>
struct is_mergeable
    : std::integral_constant<bool,
          merge_kind_of<Left, Right>::value != DMergeKind::incompatible>
{};

// is_mergeable_v  (two-param, so the `_v` is written by hand)
#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
    template<typename Left,
             typename Right>
    inline constexpr bool is_mergeable_v =
        is_mergeable<Left, Right>::value;
#elif D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Left,
             typename Right>
    constexpr bool is_mergeable_v =
        is_mergeable<Left, Right>::value;
#endif


//==============================================================================
// 5.  MERGE PROVISOS
//==============================================================================

// merge_result_type
//   trait: the shared-discipline result type of a merge. Where the disciplines
// agree the result wears that discipline, taken here as the LEFT operand (the
// common convention); the alias is meaningful only when the merge is defined.
template<typename Left,
         typename Right>
struct merge_result_type
{
    using type = clean_t<Left>;
};

// merge_result_type_t
//   type: the carrier of merge_result_type - its `::type`, for use where a
// type rather than a value is wanted.
template<typename Left,
         typename Right>
using merge_result_type_t = typename merge_result_type<Left, Right>::type;

// merge_has_key_conflict
//   trait: a keyed merge whose result admits each key at most once (a map on
// either side) may raise a key CONFLICT - two entries at one key. A merge of
// multimaps, whose keys may repeat, raises none.
template<typename Left,
         typename Right>
struct merge_has_key_conflict
    : std::integral_constant<bool,
            ( merge_kind_of<Left, Right>::value == DMergeKind::keyed_merge )
         && (    merge_discipline_of<clean_t<Left>>::value
                     == DMergeDiscipline::map
              || merge_discipline_of<clean_t<Right>>::value
                     == DMergeDiscipline::map )>
{};

// merge_has_key_conflict_v  (two-param, so the `_v` is written by hand)
#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
    template<typename Left,
             typename Right>
    inline constexpr bool merge_has_key_conflict_v =
        merge_has_key_conflict<Left, Right>::value;
#elif D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Left,
             typename Right>
    constexpr bool merge_has_key_conflict_v =
        merge_has_key_conflict<Left, Right>::value;
#endif

// DMergeMayOverflow
//   trait: the capacity proviso - a defined merge whose RESULT type is
// capacity- bounded may overflow, since a merge only grows the container. The
// result type (the left operand) decides it, mirroring
// bounded_container_traits.
template<typename Left,
         typename Right>
struct DMergeMayOverflow
{
private:
    using result_type = merge_result_type_t<Left, Right>;

public:
    static constexpr bool value =
        ( is_mergeable<Left, Right>::value &&
          ( internal::has_extent_helper<clean_t<result_type>>::value  ||
            internal::has_tuple_size_helper<result_type>::value       ||
            internal::has_static_bounds_helper<result_type>::value    ||
            ( internal::has_capacity_helper<result_type>::value &&
              !internal::has_reserve_helper<result_type>::value ) ) );
};

// merge_may_overflow_v  (two-param, so the `_v` is written by hand)
#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
    template<typename Left,
             typename Right>
    inline constexpr bool merge_may_overflow_v =
        DMergeMayOverflow<Left, Right>::value;
#elif D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Left,
             typename Right>
    constexpr bool merge_may_overflow_v =
        DMergeMayOverflow<Left, Right>::value;
#endif


//==============================================================================
// 6.  AGGREGATE SNAPSHOT
//==============================================================================

// DMergeClass
//   trait: the assembled reading of a Left / Right merge - the two disciplines,
// the combining kind, whether the elements combine, whether a key conflict is
// possible, and whether the bounded result may overflow.
template<typename Left,
         typename Right>
struct DMergeClass
{
private:
    using left_type  = clean_t<Left>;
    using right_type = clean_t<Right>;

public:
    static constexpr DMergeDiscipline left_discipline =
        merge_discipline_of<left_type>::value;
    static constexpr DMergeDiscipline right_discipline =
        merge_discipline_of<right_type>::value;
    static constexpr DMergeKind kind =
        merge_kind_of<left_type, right_type>::value;
    static constexpr const char* kind_name = merge_kind_name(kind);
    static constexpr bool elements_ok =
        merge_elements_compatible<left_type, right_type>::value;
    static constexpr bool mergeable =
        is_mergeable<left_type, right_type>::value;
    static constexpr bool key_conflict =
        merge_has_key_conflict<left_type, right_type>::value;
    static constexpr bool may_overflow =
        DMergeMayOverflow<left_type, right_type>::value;
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TRAITS_CONTAINER_COPY_MERGE_TRAITS_HPP
