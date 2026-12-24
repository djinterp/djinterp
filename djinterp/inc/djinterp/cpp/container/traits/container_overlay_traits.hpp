/*******************************************************************************
* djinterp [container]                              container_overlay_traits.hpp
*
* The overlay view of a container: the restrictions its contents satisfy.
*   SFINAE traits for the overlay view of a container (the spec, Restrictions /
* Overlays). An overlay is the synthesis the earlier axes were building toward:
* a finite set of restrictions a container's contents satisfy, with the backing
* (vector, list, tree, array) deliberately forgotten. The named containers are
* canonical overlays - set, multiset, map, multimap - and bounded or interval
* variants are mere conjunctions.
*   Restrictions and scope. A restriction is a predicate on containers; its
* scope records what it inspects - static (the value type alone), bag-level (the
* value bag, blind to order and construction), or sequence-level (the ordered
* sequence). The vocabulary, drawn from the earlier axes:
*     multiplicity  mu_m^E   (bag-level)       #_E(c,x) <= m per class
*     capacity      gamma_k  (bag-level)       |c| <= kappa
*     domain        delta_I  (bag-level)       every value in <I>
*     sorted        sigma    (sequence-level)  ordered along positions
*     keyed         eta      (static)          value type is a pair Key x Val
*   An overlay is order-blind when every restriction it bears is bag-level or
* static - it then sees a container only through its bag, so a list, a tree, an
* array, and a vector with the same contents wear it alike (conformance is a
* property of contents, not construction). The canonical overlays are all
* order-blind; a comparator merely supplies a sorted presentation without that
* order joining the overlay's identity. Sorted (sigma) is therefore an opt-in
* addition here - not inferred from a container being associative - and is the
* proper concern of the forthcoming Sortedness axis, to which this hook defers.
*   Composition and strength. Overlays form a meet-semilattice: the meet unions
* restrictions (extensions intersect), the top is the empty overlay worn by
* everything, and one overlay is stronger than another (subsumes it) exactly
* when its extension is contained - it admits fewer containers. overlay_meet and
* overlay_subsumes realise these; the latter is the strength order container
* comparison consumes.
*   This header synthesises the multiplicity and boundedness axes - it sources
* mu / gamma / delta from them - and adds the eta (keyed) and sigma (sorted)
* signals locally.
*   Portability. C++11 baseline; `_v` companions degrade with the language as
* the rest do.
*
* HOW TO USE
* ----------
*   Include it and ask overlay_of<C>, canonical_overlay_of,
* is_order_blind_overlay and is_keyed_container, and combine overlays with
* overlay_meet and overlay_subsumes; a type opts into sorted with a
* sorted_invariant marker.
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
* path:      /inc/djinterp/cpp/container/traits/container_overlay_traits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.30
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  RESTRICTION VOCABULARY
    ----------------------
2.  OVERLAY-SPECIFIC SIGNALS (eta, sigma)
    -------------------------------------
3.  THE OVERLAY DESCRIPTOR + ALGEBRA
    --------------------------------
4.  THE OVERLAY A CONTAINER WEARS
    -----------------------------
5.  CANONICAL OVERLAYS
    ------------------
6.  AGGREGATE SNAPSHOT
    ------------------
*/

#ifndef DJINTERP_CONTAINER_TRAITS_CONTAINER_OVERLAY_TRAITS_HPP
#define DJINTERP_CONTAINER_TRAITS_CONTAINER_OVERLAY_TRAITS_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <type_traits>  // std::integral_constant
// djinterp
#include "../../djinterp.hpp"                   // framework root
#include "../../meta/trait_detect.hpp"          // D_TYPE_TRAIT_* detection
                                                // macros, D_VOID_T
#include "../../meta/multiplicity.hpp"          // DMultiplicityKind + ranks
#include "./container_multiplicity_traits.hpp"  // multiplicity_kind_of (mu, the
                                                // E+m parameter)
#include "./bounded_container_traits.hpp"       // is_bounded_container (gamma),
                                                // is_domain_bounded_container
                                                // (delta)


NS_DJINTERP


//==============================================================================
// 1.  RESTRICTION VOCABULARY
//==============================================================================

// DRestrictionScope
//   enum: what part of a container a restriction inspects.
enum class DRestrictionScope
{
    static_scope,    // the value type alone (checkable from the type)
    bag_level,       // the value bag (order- and construction-blind)
    sequence_level   // the ordered sequence
};

// DRestrictionKind
//   enum: the basic restrictions furnished by the earlier axes.
enum class DRestrictionKind
{
    multiplicity,    // mu_m^E
    capacity,        // gamma_kappa
    domain,          // delta_I
    sorted,          // sigma
    keyed            // eta_{Key,Val}
};

// restriction_scope_name / restriction_kind_name
constexpr
const char*
restriction_scope_name(
    DRestrictionScope _s
) noexcept
{
    return ( _s == DRestrictionScope::static_scope   ? "static"
           : _s == DRestrictionScope::bag_level      ? "bag_level"
           :                                           "sequence_level" );
}

constexpr
const char*
restriction_kind_name(
    DRestrictionKind _k
) noexcept
{
    return ( _k == DRestrictionKind::multiplicity ? "multiplicity"
           : _k == DRestrictionKind::capacity     ? "capacity"
           : _k == DRestrictionKind::domain       ? "domain"
           : _k == DRestrictionKind::sorted       ? "sorted"
           :                                        "keyed" );
}

// scope_of_restriction
//   function: the scope each restriction kind carries. Only sorted is
// sequence- level (the rest are bag-level or static), which is what makes an
// overlay without it order-blind.
constexpr
DRestrictionScope
scope_of_restriction(
    DRestrictionKind _k
) noexcept
{
    return ( _k == DRestrictionKind::keyed  ? DRestrictionScope::static_scope
           : _k == DRestrictionKind::sorted ? DRestrictionScope::sequence_level
           :                                  DRestrictionScope::bag_level );
}


//==============================================================================
// 2.  OVERLAY-SPECIFIC SIGNALS (eta, sigma)
//==============================================================================

// is_keyed_container
//   trait: the keyed restriction eta (static) - the value type is a pair Key x
// Val, detected by its first_type / second_type aliases. A keyed value type
// re-bases the duplicate-equivalence onto the key, but eta itself asserts only
// the pair SHAPE and so is independent of uniqueness (a sequence of pairs is
// keyed yet wears no mu_1).
D_TYPE_TRAIT_TRUE(is_keyed_container,
    typename clean_t<Type>::value_type::first_type,
    typename clean_t<Type>::value_type::second_type)

NS_INTERNAL

    // overlay_sorted_invariant_helper
    //   helper: the sorted restriction sigma (sequence-level) is opt-in - a
    // container asserts sorted order as part of its IDENTITY via a static
    // `sorted_invariant` constant. It is NOT inferred from associativity,
    // whose sorting is mere presentation. The Sortedness axis will own this;
    // until then the hook reads the opt-in and otherwise reports false
    // (order-blind).
    //   It reads `sorted_invariant` as sorted_container_traits.hpp's
    // sorted_invariant_helper does, with the same shape (D_TYPE_TRAIT_OPT_IN),
    // so the two read one declaration alike: the constant's value where it is
    // usable as a bool template argument, and false otherwise - a static
    // member function or a non-static data member asserts nothing. (A
    // function used to assert, decaying to a never-null pointer.)
    D_TYPE_TRAIT_OPT_IN(overlay_sorted_invariant_helper, sorted_invariant)

NS_END  // internal


//==============================================================================
// 3.  THE OVERLAY DESCRIPTOR + ALGEBRA
//==============================================================================

// DOverlay
//   value type: the restrictions a container's contents bear. mu is carried as
// its DMultiplicityKind (the E + m parameterisation - sequence is the vacuous
// cap); the remaining restrictions are present/absent flags. A literal type,
// so it composes and compares at compile time.
struct DOverlay
{
    DMultiplicityKind::value m_mult;             // mu  (bag-level): the E + m
                                               // parameter
    bool                     m_keyed;            // eta (static)
    bool                     m_sorted;           // sigma (sequence-level)
    bool                     m_capacity_bounded; // gamma (bag-level)
    bool                     m_domain_bounded;   // delta (bag-level)
};

// overlay_top
//   function: the empty overlay (top) - no restrictions, worn by everything.
constexpr
DOverlay
overlay_top() noexcept
{
    return DOverlay{ DMultiplicityKind::sequence, false, false, false, false };
}

// is_order_blind
//   function: true iff the overlay bears no sequence-level restriction - i.e.
// it is not sorted, so it observes a container only through its bag.
constexpr
bool
is_order_blind(
    DOverlay _o
) noexcept
{
    return !_o.m_sorted;
}

// overlay_subsumes
//   function: the strength order - true iff _a <= _b, i.e. [_a] is contained
// in [_b] (_a is the MORE restrictive, admitting fewer containers).
// Component-wise: _a's multiplicity is at least as tight (smaller rank), and
// _a bears every flag-restriction _b requires.
constexpr
bool
overlay_subsumes(
    DOverlay _a,
    DOverlay _b
) noexcept
{
    return
        ( ( multiplicity_kind_rank(_a.m_mult)
                <= multiplicity_kind_rank(_b.m_mult) )         &&
          ( !_b.m_keyed            || _a.m_keyed )             &&
          ( !_b.m_sorted           || _a.m_sorted )            &&
          ( !_b.m_capacity_bounded || _a.m_capacity_bounded )  &&
          ( !_b.m_domain_bounded   || _a.m_domain_bounded ) );
}

// overlay_meet
//   function: the composition (meet) - the union of two overlays'
// restrictions, the stronger combined overlay. Multiplicity takes the tighter
// (smaller-rank) kind; the flag-restrictions take the disjunction.
constexpr
DOverlay
overlay_meet(
    DOverlay _a,
    DOverlay _b
) noexcept
{
    return DOverlay{
        (   multiplicity_kind_rank(_a.m_mult)
                <= multiplicity_kind_rank(_b.m_mult)
                ? _a.m_mult : _b.m_mult ),
        _a.m_keyed            || _b.m_keyed,
        _a.m_sorted           || _b.m_sorted,
        _a.m_capacity_bounded || _b.m_capacity_bounded,
        _a.m_domain_bounded   || _b.m_domain_bounded
    };
}


//==============================================================================
// 4.  THE OVERLAY A CONTAINER WEARS
//==============================================================================

// overlay_of
//   trait: assembles the overlay a type wears from the per-axis verdicts -
// multiplicity from the multiplicity axis, capacity and domain from
// boundedness, keyed and sorted from the local signals. Each restriction is
// exposed as a static member, and value() materialises the descriptor for the
// algebra.
template<typename Type>
struct overlay_of
{
private:
    using clean_type = clean_t<Type>;

public:
    static constexpr DMultiplicityKind::value mult =
        multiplicity_kind_of<clean_type>::value;
    static constexpr bool keyed =
        is_keyed_container<clean_type>::value;
    static constexpr bool sorted =
        internal::overlay_sorted_invariant_helper<clean_type>::value;
    static constexpr bool capacity_bounded =
        is_bounded_container<clean_type>::value;
    static constexpr bool domain_bounded =
        is_domain_bounded_container<clean_type>::value;

    // value
    //   the assembled descriptor (a function, to sidestep an out-of-line
    // definition for a static member of class type pre-C++17).
    static constexpr
    DOverlay value() noexcept
    {
        return DOverlay{ mult, keyed, sorted, capacity_bounded,
                         domain_bounded };
    }
};

// is_order_blind_overlay
//   trait: true iff the overlay a type wears is order-blind (bears no sigma).
template<typename Type>
struct is_order_blind_overlay
    : std::integral_constant<bool, !overlay_of<clean_t<Type>>::sorted>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_order_blind_overlay)

// wears_overlay
//   function: true iff a type's overlay is at least as strong as a target -
// i.e. the type conforms to (wears) the target overlay. A function template -
// the target is a constexpr argument, not a class-type non-type parameter,
// which the C++11 baseline does not admit - constexpr-evaluable at usage sites.
template<typename Type>
constexpr bool
wears_overlay(DOverlay _target) noexcept
{
    return overlay_subsumes(
               overlay_of<clean_t<Type>>::value(), _target );
}


//==============================================================================
// 5.  CANONICAL OVERLAYS
//==============================================================================

// DCanonicalOverlay
//   enum: the named overlays - the 2x2 of keyed? against may-repeat? A type
// that wears none of them (a plain sequence, or a non-container) is `none`.
enum class DCanonicalOverlay
{
    none,        // wears the trivial overlay (a sequence) / not a container
    set,         // {mu_1^E}                 unkeyed, unique
    multiset,    // {mu_m^E}, m>1            unkeyed, repeatable
    map,         // {eta, mu_1^E_key}        keyed, unique
    multimap     // {eta, mu_m^E_key}, m>1   keyed, repeatable
};

// canonical_overlay_name
constexpr
const char*
canonical_overlay_name(
    DCanonicalOverlay _c
) noexcept
{
    return ( _c == DCanonicalOverlay::none     ? "none"
           : _c == DCanonicalOverlay::set      ? "set"
           : _c == DCanonicalOverlay::multiset ? "multiset"
           : _c == DCanonicalOverlay::map      ? "map"
           :                                     "multimap" );
}

// classify_canonical
//   function: the named overlay from the two distinguishing axes - the
// multiplicity (unique vs repeatable) and whether the value type is keyed. A
// sequence (the vacuous cap, no equivalence) or an unknown wears none.
constexpr
DCanonicalOverlay
classify_canonical(
    DMultiplicityKind::value _m,
    bool                     _keyed
) noexcept
{
    return ( _m == DMultiplicityKind::unique
                 ? ( _keyed ? DCanonicalOverlay::map : DCanonicalOverlay::set )
           : is_multiset_kind(_m)
                 ? ( _keyed ? DCanonicalOverlay::multimap
                            : DCanonicalOverlay::multiset )
           :       DCanonicalOverlay::none );
}

// canonical_overlay_of
//   trait: the named overlay a type wears (its multiplicity-canonical base;
// bounded / domain variants are recorded separately in overlay_of).
template<typename Type>
struct canonical_overlay_of
{
private:
    using clean_type = clean_t<Type>;

public:
    static constexpr DCanonicalOverlay value =
        classify_canonical(
            multiplicity_kind_of<clean_type>::value,
            is_keyed_container<clean_type>::value );

    using type = std::integral_constant<DCanonicalOverlay, value>;
};

// canonical_overlay_of_t / canonical_overlay_of_v
//   type / value: the carrier and, where the language permits, the value
// companion of canonical_overlay_of.
template<typename Type>
using canonical_overlay_of_t = typename canonical_overlay_of<Type>::type;

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
    template<typename Type>
    inline constexpr DCanonicalOverlay canonical_overlay_of_v =
        canonical_overlay_of<Type>::value;
#elif D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr DCanonicalOverlay canonical_overlay_of_v =
        canonical_overlay_of<Type>::value;
#endif


//==============================================================================
// 6.  AGGREGATE SNAPSHOT
//==============================================================================

template<typename Type>
struct DOverlayContainerClass
{
private:
    using clean_type = clean_t<Type>;

public:
    // borne restrictions
    static constexpr DMultiplicityKind::value mult =
        overlay_of<clean_type>::mult;
    static constexpr bool keyed =
        overlay_of<clean_type>::keyed;
    static constexpr bool sorted =
        overlay_of<clean_type>::sorted;
    static constexpr bool capacity_bounded =
        overlay_of<clean_type>::capacity_bounded;
    static constexpr bool domain_bounded =
        overlay_of<clean_type>::domain_bounded;

    // derived
    static constexpr bool order_blind =
        is_order_blind_overlay<clean_type>::value;
    static constexpr DCanonicalOverlay canonical =
        canonical_overlay_of<clean_type>::value;
    static constexpr const char* canonical_name =
        canonical_overlay_name(canonical);
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TRAITS_CONTAINER_OVERLAY_TRAITS_HPP
