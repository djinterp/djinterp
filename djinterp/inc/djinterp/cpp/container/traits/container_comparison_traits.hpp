/*******************************************************************************
* djinterp [container]                           container_comparison_traits.hpp
*
* The comparison profile of two container types, axis by axis.
*   The comparison of two container types: where they stand, axis by axis, on
* the content, discipline, and realization scales - their comparison profile. A
* profile is deliberately a vector, not a scalar: two containers a permutation
* apart and two an allocator apart are incomparably different, not more-or-less
* different, and this module keeps them on separate axes.
*   Three groups of axis, following the formal model:
*     Content      an equivalence hierarchy - structural, sequential, multiset,
*                  set, nested finest-to-coarsest. A type carries a native
*                  level lambda (a set compares at =set, a sequence at =seq, a
*                  nested container at =str); two types compare at the coarser
*                  of their natives. The native level is a type-level fact and
*                  is what this module reports. Deciding the actual =L between
*                  two container values is a value-level operation (it reads
*                  contents) and is left to a companion.
*     Discipline   the overlay strength order - one discipline may be at least
*                  as restrictive as another (guaranteeing at least as much),
*                  refine it either way, or be incomparable. Read straight off
*                  overlay_subsumes.
*     Realization  three content-blind preorders. Lifetime (a two-point total
*                  order, compile-time the more static end). Iterability (the
*                  five-element capability lattice: not-iterable at the
*                  bottom, then the stage x mode kinds, which reduce to a
*                  product of compile-reachable and non-const-reachable).
*                  Storage (an equivalence: same siting).
*   The per-axis relations combine into one product refinement: a type refines
* another only if it stands at least as high on every type-decidable axis at
* once - stronger discipline, and every realization at least as capable. Mutual
* refinement is agreement; a mixed verdict is incomparability. The landmarks of
* the introduction sit on this order: Equal is mutual refinement on discipline
* and realization (value and realization agree, up to content and identity), and
* equivalent-on-S is mutual refinement on the axes of S.
*   Direction. A relation is read of the left operand against the right:
* `greater` is Left the stronger / finer / more-capable / more-static, `less`
* the reverse, `equivalent` agreement, `incomparable` a genuine mismatch. An
* equivalence axis (storage) yields only `equivalent` or `incomparable`, never
* an ordering.
*
* HOW TO USE
* ----------
*   Include it and ask native_content_level_of<C>, discipline_relation,
* lifetime_relation and storage_relation of a pair, or read the whole
* DComparisonProfile<L, R> and refinement_of.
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
* path:      /inc/djinterp/cpp/container/traits/container_comparison_traits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.30
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  COMPARISON RELATIONS
    --------------------
2.  CONTENT: THE NATIVE LEVEL LAMBDA
    --------------------------------
3.  DISCIPLINE: THE OVERLAY STRENGTH ORDER
    --------------------------------------
4.  REALIZATION PREORDERS
    ---------------------
    1.  Lifetime
    2.  Iterability (the five-element capability lattice)
    3.  Storage (an equivalence: same siting)
5.  THE COMPARISON PROFILE
    ----------------------
*/

#ifndef DJINTERP_CONTAINER_TRAITS_CONTAINER_COMPARISON_TRAITS_HPP
#define DJINTERP_CONTAINER_TRAITS_CONTAINER_COMPARISON_TRAITS_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <type_traits>  // std::integral_constant
// djinterp
#include "../../djinterp.hpp"                   // framework root
#include "../../meta/lifetime.hpp"              // DLifetime, is_compile_time
#include "../../meta/storage.hpp"               // DStorageDuration, storage_of
#include "../../meta/multiplicity.hpp"          // DMultiplicityKind
#include "./constexpr_container_traits.hpp"     // container_lifetime_of
#include "./iterable_container_traits.hpp"      // is_iterable_container,
                                                // iteration_mode_of
#include "./container_overlay_traits.hpp"       // overlay_of, overlay_subsumes
#include "./hierarchical_container_traits.hpp"  // is_hierarchical_container


NS_DJINTERP


//==============================================================================
// 1.  COMPARISON RELATIONS
//==============================================================================

// DOrderRelation
//   enum: the standing of a left operand against a right, on one axis. On a
// preorder axis all four arise; on an equivalence axis only equivalent and
// incomparable do.
enum class DOrderRelation
{
    equivalent,     // the two agree on this axis
    less,           // left is the weaker / coarser / less-capable
    greater,        // left is the stronger / finer / more-capable
    incomparable    // each stands somewhere the other does not
};

// order_relation_name
//   function: a stable spelling, for diagnostics and agent-facing summaries.
constexpr
const char*
order_relation_name(
    DOrderRelation _r
) noexcept
{
    return ( _r == DOrderRelation::equivalent   ? "equivalent"
           : _r == DOrderRelation::less         ? "less"
           : _r == DOrderRelation::greater      ? "greater"
           :                                      "incomparable" );
}

// order_relation_meet
//   function: the product-order combination of two axis relations. Agreement
// is the unit; a shared direction is preserved; opposing directions - or any
// incomparability - collapse to incomparable. This is how the per-axis
// verdicts fold into the single refinement relation.
constexpr
DOrderRelation
order_relation_meet(
    DOrderRelation _a,
    DOrderRelation _b
) noexcept
{
    return ( _a == DOrderRelation::incomparable
          || _b == DOrderRelation::incomparable ) ? DOrderRelation::incomparable
         : ( _a == DOrderRelation::equivalent )   ? _b
         : ( _b == DOrderRelation::equivalent )   ? _a
         : ( _a == _b )                           ? _a  // both less, or both
                                                        // greater
         : DOrderRelation::incomparable;
}


//==============================================================================
// 2.  CONTENT: THE NATIVE LEVEL LAMBDA
//==============================================================================

// DContentLevel
//   enum: a rung of the content hierarchy, coarsest to finest. A type's native
// rung is fixed by its discipline, exactly as the frontier equalities nest.
enum class DContentLevel
{
    none,       // not a container / indeterminate
    set,        // support only            (=set)  - a set's native rung
    bag,        // counts                  (=bag)  - a multiset's native rung
    seq,        // leaf order              (=seq)  - a sequence's native rung
    str         // shape and values        (=str)  - a nested container's native
                // rung
};

// content_level_name
constexpr
const char*
content_level_name(
    DContentLevel _l
) noexcept
{
    return ( _l == DContentLevel::none ? "none"
           : _l == DContentLevel::set  ? "set"
           : _l == DContentLevel::bag  ? "bag"
           : _l == DContentLevel::seq  ? "seq"
           :                             "str" );
}

// content_level_rank
//   function: fineness as an integer (none coarsest, str finest); the enum is
// declared in that order, so the cast is the rank.
constexpr
int
content_level_rank(
    DContentLevel _l
) noexcept
{
    return static_cast<int>(_l);
}

// content_level_coarser
//   function: the coarser of two rungs - the rung at which two types compare,
// per the formal ``coarser of the two native levels''.
constexpr
DContentLevel
content_level_coarser(
    DContentLevel _a,
    DContentLevel _b
) noexcept
{
    return ( content_level_rank(_a) <= content_level_rank(_b) ) ? _a : _b;
}

NS_INTERNAL

    // native_content_level_helper
    //   helper: the native rung from the structure and multiplicity verdicts.
    // A nested container compares structurally; otherwise the multiplicity
    // kind fixes the rung - a sequence at seq, a multiset at bag, a unique
    // discipline at set.
    constexpr
    DContentLevel
    native_content_level_helper(
        bool                     _hierarchical,
        DMultiplicityKind::value _mk
    ) noexcept
    {
        return _hierarchical
                   ? DContentLevel::str
             : ( _mk == DMultiplicityKind::sequence )
                   ? DContentLevel::seq
             : ( _mk == DMultiplicityKind::bounded_multiset
              || _mk == DMultiplicityKind::unbounded_multiset )
                   ? DContentLevel::bag
             : ( _mk == DMultiplicityKind::unique )
                   ? DContentLevel::set
             :     DContentLevel::none;
    }

NS_END  // internal

// native_content_level_of
//   trait: the content rung at which a type natively compares.
template<typename Type>
struct native_content_level_of
{
private:
    using clean_type = clean_t<Type>;

public:
    static constexpr DContentLevel value =
        internal::native_content_level_helper(
            is_hierarchical_container<clean_type>::value,
            overlay_of<clean_type>::mult );
};

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
    template<typename Type>
    inline constexpr DContentLevel native_content_level_of_v =
        native_content_level_of<Type>::value;
#elif D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr DContentLevel native_content_level_of_v =
        native_content_level_of<Type>::value;
#endif


//==============================================================================
// 3.  DISCIPLINE: THE OVERLAY STRENGTH ORDER
//==============================================================================

// discipline_relation
//   trait: how two types' disciplines compare under the overlay strength
// order. `greater` is the left more restrictive (it wears every restriction
// the right does, and more); mutual containment is discipline-equality.
template<typename Left,
         typename Right>
struct discipline_relation
{
private:
    static constexpr bool left_subsumes_right =
        overlay_subsumes( overlay_of<clean_t<Left>>::value(),
                          overlay_of<clean_t<Right>>::value() );
    static constexpr bool right_subsumes_left =
        overlay_subsumes( overlay_of<clean_t<Right>>::value(),
                          overlay_of<clean_t<Left>>::value() );

public:
    static constexpr DOrderRelation value =
        ( left_subsumes_right && right_subsumes_left )
            ? DOrderRelation::equivalent
      : ( left_subsumes_right )
            ? DOrderRelation::greater
      : ( right_subsumes_left )
            ? DOrderRelation::less
      :     DOrderRelation::incomparable;
};


//==============================================================================
// 4.  REALIZATION PREORDERS
//==============================================================================

// 4.1    Lifetime
//------------------------------------------------------------------------------
// A two-point total order, compile-time the more static end.

NS_INTERNAL

    // is_compile_stage_helper
    //   helper: whether a type's defining data are fixed by compile time - the
    // stage the Lifetime axis reports, taken as the more static (higher) end.
    template<typename Type>
    struct is_compile_stage_helper
        : std::integral_constant<bool,
              is_compile_time( container_lifetime_of<clean_t<Type>>::value )>
    {};

NS_END  // internal

// lifetime_relation
//   trait: how two types stand on staticity. A total order - never incomparable
// - with the compile-time stage the stronger (greater).
template<typename Left,
         typename Right>
struct lifetime_relation
{
private:
    static constexpr bool left_static  =
        internal::is_compile_stage_helper<Left>::value;
    static constexpr bool right_static =
        internal::is_compile_stage_helper<Right>::value;

public:
    static constexpr DOrderRelation value =
        ( left_static == right_static ) ? DOrderRelation::equivalent
      : ( left_static )                 ? DOrderRelation::greater
      :                                   DOrderRelation::less;
};

// 4.2    Iterability (the five-element capability lattice)
//------------------------------------------------------------------------------
NS_INTERNAL

    // iterability_relation_helper
    //   helper: the capability lattice as a product. Not-iterable is the
    // bottom; among iterables the order is the product of compile-reachable
    // traversal and non-const-reachable traversal, so the two mixed kinds -
    // compile/const and runtime/non-const - are incomparable, as the lattice
    // has them.
    constexpr
    DOrderRelation
    iterability_relation_helper(
        bool _iter_l,
        bool _stage_l,
        bool _mode_l,
        bool _iter_r,
        bool _stage_r,
        bool _mode_r
    ) noexcept
    {
        return ( !_iter_l && !_iter_r ) ? DOrderRelation::equivalent
             : ( !_iter_r )             ? DOrderRelation::greater
             : ( !_iter_l )             ? DOrderRelation::less
             : ( _stage_l == _stage_r
              && _mode_l  == _mode_r )  ? DOrderRelation::equivalent
             : ( _stage_l >= _stage_r
              && _mode_l  >= _mode_r )  ? DOrderRelation::greater
             : ( _stage_l <= _stage_r
              && _mode_l  <= _mode_r )  ? DOrderRelation::less
             :                            DOrderRelation::incomparable;
    }

    // non_const_reachable_helper
    //   helper: whether a type admits a non-const (settable) traversal.
    template<typename Type>
    struct non_const_reachable_helper
        : std::integral_constant<bool,
              iteration_mode_of<clean_t<Type>>::value
                  == DIterationMode::non_const>
    {};

NS_END  // internal

// DIterabilityRelation
//   trait: how two types compare on traversal capability, in the five-element
// lattice. The compile-reachable bit is read from the Lifetime axis, per the
// formal entailment that a compile-time-fixed container traverses at compile
// time.
template<typename Left,
         typename Right>
struct DIterabilityRelation
{
private:
    using L = clean_t<Left>;
    using R = clean_t<Right>;

public:
    static constexpr DOrderRelation value =
        internal::iterability_relation_helper(
            is_iterable_container<L>::value,
            is_iterable_container<L>::value
                && internal::is_compile_stage_helper<L>::value,
            internal::non_const_reachable_helper<L>::value,
            is_iterable_container<R>::value,
            is_iterable_container<R>::value
                && internal::is_compile_stage_helper<R>::value,
            internal::non_const_reachable_helper<R>::value );
};

// 4.3    Storage (an equivalence: same siting)
//------------------------------------------------------------------------------
// storage_relation
//   trait: whether two types share a storage class. An equivalence axis -
// content is invariant under siting - so the verdict is only equivalent or
// incomparable, never an ordering.
template<typename Left,
         typename Right>
struct storage_relation
{
    static constexpr DOrderRelation value =
        ( storage_of<clean_t<Left>>::value
              == storage_of<clean_t<Right>>::value )
            ? DOrderRelation::equivalent
            : DOrderRelation::incomparable;
};


//==============================================================================
// 5.  THE COMPARISON PROFILE
//==============================================================================

// DComparisonProfile
//   trait: the assembled comparison of two types - the native content rungs and
// the rung they share, the discipline order, and the three realization
// preorders, together with the product refinement over the type-decidable axes
// (discipline and realization). The content =L itself reads values and is not
// decided here; the shared rung bounds the level at which it could be.
template<typename Left,
         typename Right>
struct DComparisonProfile
{
private:
    using L = clean_t<Left>;
    using R = clean_t<Right>;

public:
    // content (native rungs; the shared rung is the coarser)
    static constexpr DContentLevel content_left =
        native_content_level_of<L>::value;
    static constexpr DContentLevel content_right =
        native_content_level_of<R>::value;
    static constexpr DContentLevel content_shared =
        content_level_coarser(content_left, content_right);

    // discipline + realization
    static constexpr DOrderRelation discipline_order =
        discipline_relation<L, R>::value;
    static constexpr DOrderRelation lifetime_order =
        lifetime_relation<L, R>::value;
    static constexpr DOrderRelation iterability_order =
        DIterabilityRelation<L, R>::value;
    static constexpr DOrderRelation storage_order =
        storage_relation<L, R>::value;

    // the product refinement over the type-decidable axes
    static constexpr DOrderRelation refinement =
        order_relation_meet(
            order_relation_meet(
                order_relation_meet(discipline_order, lifetime_order),
                iterability_order),
            storage_order );
};

// refinement_of
//   trait: the product refinement relation alone - the standing of two types
// over discipline and realization together.
template<typename Left,
         typename Right>
struct refinement_of
{
    static constexpr DOrderRelation value =
        DComparisonProfile<Left, Right>::refinement;
};

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
    template<typename Left, typename Right>
    inline constexpr DOrderRelation refinement_of_v =
        refinement_of<Left, Right>::value;
#elif D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Left, typename Right>
    constexpr DOrderRelation refinement_of_v =
        refinement_of<Left, Right>::value;
#endif

// realization_equal
//   trait: true iff two types agree on discipline and every realization axis -
// the type-decidable half of ``equal''. Full equality adds agreement of the
// contents at the shared level, a value-level fact.
template<typename Left,
         typename Right>
struct realization_equal
    : std::integral_constant<bool,
          refinement_of<Left, Right>::value == DOrderRelation::equivalent>
{};

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
    template<typename Left, typename Right>
    inline constexpr bool realization_equal_v =
        realization_equal<Left, Right>::value;
#elif D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Left, typename Right>
    constexpr bool realization_equal_v =
        realization_equal<Left, Right>::value;
#endif

// realization_comparable
//   trait: true iff two types are ordered (or equal) on the refinement order -
// i.e. not incomparable. When false, the two differ in ways that make neither
// a refinement of the other (a permutation against an allocator difference,
// say).
template<typename Left,
         typename Right>
struct realization_comparable
    : std::integral_constant<bool,
          refinement_of<Left, Right>::value != DOrderRelation::incomparable>
{};

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
    template<typename Left, typename Right>
    inline constexpr bool realization_comparable_v =
        realization_comparable<Left, Right>::value;
#elif D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Left, typename Right>
    constexpr bool realization_comparable_v =
        realization_comparable<Left, Right>::value;
#endif

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TRAITS_CONTAINER_COMPARISON_TRAITS_HPP
