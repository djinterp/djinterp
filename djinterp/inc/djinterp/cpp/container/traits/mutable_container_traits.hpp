/*******************************************************************************
* djinterp [container]                              mutable_container_traits.hpp
*
* Structural traits for mutability: element, structural, or both.
*   Two independent capabilities are distinguished, then summarised:
*     Element mutation     overwriting an existing element in place, through a
*                          non-const operator[] or a non-const data() - the set
*                          of elements is unchanged, only their values;
*     Structural mutation  changing the set of elements - push / pop / insert /
*                          erase / clear / resize.
*   The two are genuinely orthogonal. A fixed inline array overwrites elements
* but cannot grow (element-only); an ordered set inserts and erases but exposes
* no writable element handle (structural-only); a vector does both. The four
* corners are named by the `DMutability` grade:
*     immutable           neither - only const observation
*     element_mutable     element mutation, no structural
*     structural_mutable  structural mutation, no element
*     fully_mutable       both
*   "Mutable" (the umbrella) is element or structural; "immutable" is a type
* that looks like a container (it has a size()) yet exposes neither.
*   The access dimension (a 2-D model). The grade is one dimension - which kinds
* of change are admitted (fixed / value / structure / both). A second,
* orthogonal dimension records, for the element-mutation capability, which
* coordinate the discipline leaves settable: an overlay may hold one coordinate
* const while freeing another - a set / multiset freezes its element, a map /
* multimap freezes its key while freeing the value, a plain sequence freezes
* neither - so that a non-const iteration reaches only the unconstrained
* coordinate (Iterability). mutability_of returns the grade;
* access_restriction_of returns the coordinate the discipline constrains; the
* two together locate a container in the model. The dimension is read from the
* discipline with the same local signals the overlay axis uses (a nested
* key_type, a pair value_type), keeping this module self-contained - free of the
* overlay / container_traits include graph.
*   Axis orthogonality. Mutability is independent of the lifetime, storage, and
* memory-discipline axes - no entailment is drawn here. A literal type may be
* mutated within a constexpr context (so compile-time lifetime does not imply
* immutability), and a bounded inline buffer may be grown structurally within
* its capacity (so structural mutation does not imply dynamic storage). The
* read-only / write-only / read-write access wrappers are a further, separate
* concern - a capability overlay imposed on a whole container, distinct from the
* per-coordinate access restriction above - and live with those wrappers, not in
* this file.
*   Portability. C++11 baseline; the `_v` companions the D_TYPE_TRAIT_* engine
* emits degrade with the language exactly as the rest of the trait family's do.
*
* HOW TO USE
* ----------
*   Include it and ask mutability_of, is_element_mutable_container,
* is_structurally_mutable_container, access_restriction_of and the rest, or read
* DMutableContainerClass<T>.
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
* path:      /inc/djinterp/cpp/container/traits/mutable_container_traits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.25
*                                                            revised: 2026.12.31
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SFINAE MUTATOR DETECTION
    ------------------------
2.  CAPABILITY UMBRELLAS
    --------------------
3.  THE MUTABILITY GRADE
    --------------------
4.  THE ACCESS DIMENSION (the 2-D model)
    ------------------------------------
5.  AGGREGATE SNAPSHOT
    ------------------
6.  FOLDED IN FROM mutable_container_traits_revised.hpp
    ---------------------------------------------------
    1.  The mutability grade (revised enum)
    2.  Access restriction (from overlays)
*/

#ifndef DJINTERP_CONTAINER_TRAITS_MUTABLE_CONTAINER_TRAITS_HPP
#define DJINTERP_CONTAINER_TRAITS_MUTABLE_CONTAINER_TRAITS_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <type_traits>  // std::integral_constant
#include <utility>      // std::declval
// djinterp
#include "../../djinterp.hpp"              // framework root
#include "../../meta/trait_detect.hpp"     // D_TYPE_TRAIT_* detection macros
#include "./bounded_container_traits.hpp"  // has_size_signal (single owner)


NS_DJINTERP


//==============================================================================
// 1.  SFINAE MUTATOR DETECTION
//==============================================================================
//   Each detector is named with a `_signal` suffix to avoid clashing with any
// homonym elsewhere in the trait family.  A "signal" is one piece of evidence;
// the umbrellas below combine them.  Probes strip cv-ref via clean_t, so the
// answer agrees for C, const C, C&.

// --- structural mutators (change the SET of elements) ---

// has_push_back_signal
D_TYPE_TRAIT_TRUE(has_push_back_signal,
                  decltype(std::declval<clean_t<Type>&>().push_back(
                      std::declval<typename clean_t<Type>::value_type>())))

// has_push_front_signal
D_TYPE_TRAIT_TRUE(has_push_front_signal,
                  decltype(std::declval<clean_t<Type>&>().push_front(
                      std::declval<typename clean_t<Type>::value_type>())))

// has_insert_signal
D_TYPE_TRAIT_TRUE(has_insert_signal,
                  decltype(std::declval<clean_t<Type>&>().insert(
                      std::declval<typename clean_t<Type>::value_type>())))

// has_erase_signal
D_TYPE_TRAIT_TRUE(has_erase_signal,
                  decltype(std::declval<clean_t<Type>&>().erase(
                               std::declval<clean_t<Type>&>().begin())))

// has_clear_signal
D_TYPE_TRAIT_TRUE(has_clear_signal,
                  decltype(std::declval<clean_t<Type>&>().clear()))

// has_resize_signal
D_TYPE_TRAIT_TRUE(
    has_resize_signal,
    decltype(std::declval<clean_t<Type>&>().resize(std::size_t{})))

// --- element mutators (overwrite an EXISTING element in place) ---

// has_mutable_subscript_signal
//   trait: operator[] yields a non-const lvalue (the subscript is assignable).
D_TYPE_TRAIT_TRUE(has_mutable_subscript_signal,
                  decltype(std::declval<clean_t<Type>&>()[std::size_t{}] =
                           std::declval<typename clean_t<Type>::value_type>()))

// has_mutable_data_signal
//   trait: data() yields a non-const pointer (the pointee is assignable).
D_TYPE_TRAIT_TRUE(has_mutable_data_signal,
                  decltype(*std::declval<clean_t<Type>&>().data() =
                           std::declval<typename clean_t<Type>::value_type>()))

// --- const observation (the "looks like a container" marker) ---
//   has_size_signal now has a single owner in bounded_container_traits.hpp
// (included above); this file consumes it from there.


//==============================================================================
// 2.  CAPABILITY UMBRELLAS
//==============================================================================

// is_element_mutable_container
//   trait: true iff an existing element can be overwritten in place.
template<typename Type>
struct is_element_mutable_container
    : std::integral_constant<bool,
          ( has_mutable_subscript_signal<clean_t<Type>>::value ||
            has_mutable_data_signal<clean_t<Type>>::value )>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_element_mutable_container)

// is_structurally_mutable_container
//   trait: true iff the set of elements can be changed.
template<typename Type>
struct is_structurally_mutable_container
    : std::integral_constant<bool,
          ( has_push_back_signal<clean_t<Type>>::value   ||
            has_push_front_signal<clean_t<Type>>::value  ||
            has_insert_signal<clean_t<Type>>::value      ||
            has_erase_signal<clean_t<Type>>::value       ||
            has_clear_signal<clean_t<Type>>::value       ||
            has_resize_signal<clean_t<Type>>::value )>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_structurally_mutable_container)

// is_mutable_container
//   trait: true iff ANY mutator is present - element OR structural.
template<typename Type>
struct is_mutable_container
    : std::integral_constant<bool,
          ( is_element_mutable_container<clean_t<Type>>::value ||
            is_structurally_mutable_container<clean_t<Type>>::value )>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_mutable_container)

// is_immutable_container
//   trait: true iff the type LOOKS like a container (it has a size()) but
// exposes NONE of the mutation signals.
template<typename Type>
struct is_immutable_container
    : std::integral_constant<bool,
          ( has_size_signal<clean_t<Type>>::value &&
            !is_mutable_container<clean_t<Type>>::value )>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_immutable_container)


//==============================================================================
// 3.  THE MUTABILITY GRADE
//==============================================================================

// DMutability
//   enum: the summary of the two independent capabilities - the four corners
// of the (element, structural) square.
enum class DMutability
{
    immutable,          // neither capability
    element_mutable,    // element only
    structural_mutable, // structural only
    fully_mutable       // both
};

// mutability_name
//   function: a stable spelling, for diagnostics and agent-facing summaries.
constexpr
const char*
mutability_name(
    DMutability _m
) noexcept
{
    return ( _m == DMutability::immutable          ? "immutable"
           : _m == DMutability::element_mutable    ? "element_mutable"
           : _m == DMutability::structural_mutable ? "structural_mutable"
           :                                        "fully_mutable" );
}

// is_immutable_grade / is_element_mutable_grade / ...
//   function: value-level predicates over a mutability grade.
constexpr
bool
is_immutable_grade(
    DMutability _m
) noexcept
{
    return ( _m == DMutability::immutable );
}

constexpr
bool
is_element_mutable_grade(
    DMutability _m
) noexcept
{
    return ( _m == DMutability::element_mutable );
}

constexpr
bool
is_structural_mutable_grade(
    DMutability _m
) noexcept
{
    return ( _m == DMutability::structural_mutable );
}

constexpr
bool
is_fully_mutable_grade(
    DMutability _m
) noexcept
{
    return ( _m == DMutability::fully_mutable );
}

// grade_admits_element_mutation
//   function: true iff the grade permits overwriting elements (element OR
// full).
constexpr
bool
grade_admits_element_mutation(
    DMutability _m
) noexcept
{
    return ( ( _m == DMutability::element_mutable ) ||
             ( _m == DMutability::fully_mutable ) );
}

// grade_admits_structural_mutation
//   function: true iff the grade permits structural change (structural OR
// full).
constexpr
bool
grade_admits_structural_mutation(
    DMutability _m
) noexcept
{
    return ( ( _m == DMutability::structural_mutable ) ||
             ( _m == DMutability::fully_mutable ) );
}

// mutability_of
//   trait: the mutability grade of a container, from its two capability bits.
// (A type with no mutators reads as immutable whether or not it is a container;
//  pair with is_immutable_container when container-hood must be confirmed.)
template<typename Type>
struct mutability_of
{
private:
    using clean_type = clean_t<Type>;
    static constexpr bool element    =
        is_element_mutable_container<clean_type>::value;
    static constexpr bool structural =
        is_structurally_mutable_container<clean_type>::value;

public:
    static constexpr DMutability value =
        ( element &&
          structural ) ? DMutability::fully_mutable
      : ( structural ) ? DMutability::structural_mutable
      : ( element )    ? DMutability::element_mutable
      :                  DMutability::immutable;

    using type = std::integral_constant<DMutability, value>;
};

// mutability_of_t / mutability_of_v
//   type / value: the carrier and, where the language permits, the value
// companion of mutability_of.
template<typename Type>
using mutability_of_t = typename mutability_of<Type>::type;

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
    template<typename Type>
    inline constexpr DMutability mutability_of_v = mutability_of<Type>::value;
#elif D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr DMutability mutability_of_v = mutability_of<Type>::value;
#endif

// DMutabilityGrade / mutability_grade_of
//   alias: the GRADE dimension of the 2-D model is exactly the existing
// `DMutability` enum and `mutability_of` trait; these name them by their
// dimension, for callers that pair the grade with the access dimension below.
using DMutabilityGrade = DMutability;

template<typename Type>
using mutability_grade_of = mutability_of<Type>;


//==============================================================================
// 4.  THE ACCESS DIMENSION (the 2-D model)
//==============================================================================
// The grade above answers WHICH KINDS of change a container admits. This
// second, orthogonal dimension answers, for the element-mutation capability,
// WHICH COORDINATE the discipline leaves settable. An overlay may hold one
// coordinate const while freeing another (Overlays): a set or multiset holds
// its ELEMENT const - mutating it mid-traversal could break uniqueness or
// sortedness, so an in-place value change is barred and mutation is structural;
// a map or multimap holds its KEY const while leaving the VALUE settable; a
// plain sequence constrains neither. A non-const iteration therefore reaches
// only the unconstrained coordinate (Iterability). The coordinate is read from
// the discipline with the same local signals the overlay axis uses - a nested
// key_type is the duplicate-equivalence mark, a pair value_type the keyed mark
// - so this module needs no dependency on the overlay header.

NS_INTERNAL

    // access_equivalence_helper
    //   trait: a nested key_type - the duplicate-equivalence mark of an
    // associative discipline (set / multiset / map / multimap), as against a
    // comparator-less sequence which carries none.
    D_TYPE_TRAIT_TRUE(access_equivalence_helper,
                      typename clean_t<Type>::key_type)

    // access_keyed_value_helper
    //   trait: the value_type is a pair (first_type / second_type) - the keyed
    // mark (map / multimap), mirroring is_keyed_container of the overlay axis.
    D_TYPE_TRAIT_TRUE(access_keyed_value_helper,
                      typename clean_t<Type>::value_type::first_type,
                      typename clean_t<Type>::value_type::second_type)

NS_END  // internal

// DAccessRestriction
//   enum: which coordinate the discipline holds const - the access dimension.
// `none` for a plain sequence (the whole element is settable in place, if the
// grade allows); `element_const` for a set / multiset (the element is frozen,
// so no in-place value write - change is structural); `key_const` for a map /
// multimap (the key is frozen, the value settable).
enum class DAccessRestriction
{
    none,           // no coordinate held const by the discipline
    element_const,  // the element coordinate is held const (set / multiset)
    key_const       // the key held const, the value settable (map / multimap)
};

// access_restriction_name
//   function: a stable spelling, for diagnostics and agent-facing summaries.
constexpr
const char*
access_restriction_name(
    DAccessRestriction _a
) noexcept
{
    return ( _a == DAccessRestriction::none          ? "none"
           : _a == DAccessRestriction::element_const ? "element_const"
           :                                           "key_const" );
}

// access_restriction_of
//   trait: the coordinate a type's discipline holds const. A keyed (pair)
// value type freezes the KEY (map / multimap); else a duplicate-equivalence
// (key_type) freezes the ELEMENT (set / multiset); else nothing is frozen (a
// sequence, or a non-container, which constrains no coordinate).
template<typename Type>
struct access_restriction_of
{
private:
    using clean_type = clean_t<Type>;

public:
    static constexpr DAccessRestriction value =
        (  internal::access_keyed_value_helper<clean_type>::value )
              ? DAccessRestriction::key_const
      : (  internal::access_equivalence_helper<clean_type>::value )
              ? DAccessRestriction::element_const
      :         DAccessRestriction::none;

    using type = std::integral_constant<DAccessRestriction, value>;
};

// access_restriction_of_t / access_restriction_of_v
//   type / value: the carrier and, where the language permits, the value
// companion of access_restriction_of.
template<typename Type>
using access_restriction_of_t = typename access_restriction_of<Type>::type;

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
    template<typename Type>
    inline constexpr DAccessRestriction access_restriction_of_v =
        access_restriction_of<Type>::value;
#elif D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr DAccessRestriction access_restriction_of_v =
        access_restriction_of<Type>::value;
#endif

// constrains_element
//   trait: the discipline holds the ELEMENT const - a set or multiset, whose
// element is the constrained coordinate.
template<typename Type>
struct constrains_element
    : std::integral_constant<bool,
          access_restriction_of<clean_t<Type>>::value
              == DAccessRestriction::element_const>
{};

D_TYPE_TRAIT_VALUE_BOOL(constrains_element)

// constrains_key
//   trait: the discipline holds the KEY const while freeing the value - a map
// or multimap.
template<typename Type>
struct constrains_key
    : std::integral_constant<bool,
          access_restriction_of<clean_t<Type>>::value
              == DAccessRestriction::key_const>
{};

D_TYPE_TRAIT_VALUE_BOOL(constrains_key)


//==============================================================================
// 5.  AGGREGATE SNAPSHOT
//==============================================================================

template<typename Type>
struct DMutableContainerClass
{
private:
    using clean_type = clean_t<Type>;

public:
    // individual signals
    static constexpr bool can_push_back =
        has_push_back_signal<clean_type>::value;
    static constexpr bool can_push_front =
        has_push_front_signal<clean_type>::value;
    static constexpr bool can_insert =
        has_insert_signal<clean_type>::value;
    static constexpr bool can_erase =
        has_erase_signal<clean_type>::value;
    static constexpr bool can_clear =
        has_clear_signal<clean_type>::value;
    static constexpr bool can_resize =
        has_resize_signal<clean_type>::value;
    static constexpr bool can_overwrite_element =
        is_element_mutable_container<clean_type>::value;

    // capabilities and grade
    static constexpr bool       is_element_mutable =
        is_element_mutable_container<clean_type>::value;
    static constexpr bool       is_structurally_mutable =
        is_structurally_mutable_container<clean_type>::value;
    static constexpr bool       is_mutable =
        is_mutable_container<clean_type>::value;
    static constexpr bool       is_immutable =
        is_immutable_container<clean_type>::value;
    static constexpr DMutability grade =
        mutability_of<clean_type>::value;
    static constexpr const char* grade_name = mutability_name(grade);

    // access dimension (the 2-D model's second coordinate)
    static constexpr DAccessRestriction access =
        access_restriction_of<clean_type>::value;
    static constexpr const char* access_name = access_restriction_name(access);
    static constexpr bool constrains_element =
        djinterp::constrains_element<clean_type>::value;
    static constexpr bool constrains_key =
        djinterp::constrains_key<clean_type>::value;
};


//==============================================================================
// 6.  FOLDED IN FROM mutable_container_traits_revised.hpp
//==============================================================================
//   That file, now deleted, was a parallel rework of this one. Its load-bearing
// API - mutability, mutability_of, mutability_name, is_mutable_container,
// is_immutable_container, and the 2-D access model (access_restriction_of,
// constrains_element, constrains_key) - is what the rest of the framework
// consumes (container_traits, the concept modules, the audit), so THIS file
// stays canonical and keeps all of it unchanged.
//
//   What the revised file added is folded in below as ADDITIONS, not
// replacements:
//   - DRefinedMutabilityGrade: a four-grade refinement (fixed / value_mutable
//     / structure_mutable / fully_mutable) with its _name and predicates, a
//     finer companion to `DMutability` above. The name `DMutabilityGrade` is
//     already taken: it aliases `DMutability` as the grade DIMENSION of the
//     2-D model, and stays because existing callers name it.
//   - settable_coordinate_of and DCoordinateAccessRestriction: a
//     coordinate-indexed view of the access dimension, left as the documented
//     stub it was, pending is_keyed_container / is_unique_container from
//     container_overlay_traits.hpp.
//   The revised file also re-declared has_size_signal locally; this file does
// NOT - it takes has_size_signal from its single owner,
// bounded_container_traits.hpp, to avoid the duplicate-definition bug.

// 6.1    The mutability grade (revised enum)
//------------------------------------------------------------------------------
//   Four grades in a chain of increasing freedom:
//     fixed < value_mutable < fully_mutable
//   (structure_mutable is orthogonal, degenerate, not shown here)

enum class DRefinedMutabilityGrade
{
    fixed,              // no change
    value_mutable,      // values at positions may change; structure fixed
    structure_mutable,  // structure (positions) may change; values const
    fully_mutable       // both kinds change permitted
};

constexpr
const char*
refined_grade_name(
    DRefinedMutabilityGrade _g
) noexcept
{
    using G = DRefinedMutabilityGrade;

    return ( _g == G::fixed              ? "fixed"
           : _g == G::value_mutable      ? "value_mutable"
           : _g == G::structure_mutable  ? "structure_mutable"
           :                               "fully_mutable" );
}

constexpr
bool
is_fixed_grade(
    DRefinedMutabilityGrade _g
) noexcept
{
    return ( _g == DRefinedMutabilityGrade::fixed );
}

constexpr
bool
is_value_mutable_grade(
    DRefinedMutabilityGrade _g
) noexcept
{
    return ( _g == DRefinedMutabilityGrade::value_mutable );
}

constexpr
bool
is_structure_mutable_grade(
    DRefinedMutabilityGrade _g
) noexcept
{
    return ( _g == DRefinedMutabilityGrade::structure_mutable );
}

constexpr
bool
is_fully_mutable_grade(
    DRefinedMutabilityGrade _g
) noexcept
{
    return ( _g == DRefinedMutabilityGrade::fully_mutable );
}

constexpr
bool
grade_permits_element_mutation(
    DRefinedMutabilityGrade _g
) noexcept
{
    return ( ( _g == DRefinedMutabilityGrade::value_mutable ) ||
             ( _g == DRefinedMutabilityGrade::fully_mutable ) );
}

constexpr
bool
grade_permits_structural_mutation(
    DRefinedMutabilityGrade _g
) noexcept
{
    return ( ( _g == DRefinedMutabilityGrade::structure_mutable ) ||
             ( _g == DRefinedMutabilityGrade::fully_mutable ) );
}

// 6.2    Access restriction (from overlays)
//------------------------------------------------------------------------------
//   For keyed and uniqueness-guarded containers, one or more coordinates are
// forced const by the overlay invariant.  This is orthogonal to grade.

enum class DCoordinateAccessRestriction
{
    none,               // no coordinate is constrained (sequence, multiset)
    element_const,      // element is const (set, unique-element containers)
    key_const,          // key is const, value settable (map, multimap)
    both_const          // both key and value const (rare; very restrictive)
};

constexpr
const char*
coordinate_access_restriction_name(
    DCoordinateAccessRestriction _r
) noexcept
{
    using R = DCoordinateAccessRestriction;

    return ( _r == R::none          ? "none"
           : _r == R::element_const ? "element_const"
           : _r == R::key_const     ? "key_const"
           :                          "both_const" );
}

// coordinate_settable
//   function: true iff a coordinate is NOT constrained and may be assigned.
constexpr
bool
is_coordinate_settable(
    DCoordinateAccessRestriction _r,
    int                          _coordinate
) noexcept
{
    // _coordinate: 0 = element (or key for keyed), 1 = value (for keyed)
    using R = DCoordinateAccessRestriction;

    return ( ( _r == R::none ) ||
             ( (_r == R::key_const) &&
               (_coordinate == 1) ) );
}

// settable_coordinate_of
//   trait: the access restriction imposed by an overlay on a container. Keyed
// containers: key_const (keys are unique/identity). Sets / uniqueness-guarded:
// element_const (element uniqueness). Sequences, multisets: none
// (unrestricted).
template<typename Type,
         typename = void>
struct settable_coordinate_of
    : std::integral_constant<DCoordinateAccessRestriction,
                             DCoordinateAccessRestriction::none>
{};

// Specialization hook for keyed detection (requires overlay_of or
// is_keyed_container). NOTE: This is left as a stub; the real implementation
// depends on is_keyed_container and is_unique_container probes from
// container_overlay_traits.hpp.

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TRAITS_MUTABLE_CONTAINER_TRAITS_HPP
