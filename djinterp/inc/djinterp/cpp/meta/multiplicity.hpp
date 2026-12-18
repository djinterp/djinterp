/*******************************************************************************
* djinterp [meta]                                               multiplicity.hpp
*
* The multiplicity vocabulary: how many copies a container admits.
*   Programming-agnostic vocabulary for the multiplicity axis - the bound a
* container places on mutually interchangeable occurrences (the spec,
* Multiplicity). Multiplicity has two ingredients: a duplicate-equivalence E
* deciding which occurrences are copies, and a numeric bound on copies per
* class.
*   The bound. The multiplicity is
*       m in N-bar_{>=1} = {1,2,3,...} U {inf},
*   ordered 1 < 2 < ... < inf (larger = more permissive). An instance is valid
* only if every class occurs at most m times. Three positions carry distinct
* meaning: m = 1 admits each class at most once (set semantics); 1 < m = k < inf
* admits at most k copies (bounded multiset); m = inf places no cap (unbounded
* multiset). The floor is 1 - the value 0 is meaningful only for an uninhabited
* container and is excluded here; it never encodes "no comparator" or
* "unbounded".
*   The equivalence. With a comparator present the canonical E is its induced
* equivalence; with none, the default is identity (distinct values are never
* copies), under which a comparator-less sequence places no equivalence-based
* cap and so reads as m = inf. That inf is numerically equal to a multiset's inf
* but means something different - "no equivalence-based cap at all" versus "an
* explicit cap of none on a genuine equivalence" - so this vocabulary carries
* the equivalence flag alongside the bound and keeps the two infinities as
* distinct kinds (sequence vs unbounded_multiset).
*   This header defines vocabulary only - the kinds, the bound's value space and
* its chain algebra, and the equivalence-aware classifier. Detecting a concrete
* container's multiplicity is container_multiplicity_traits.hpp's concern.
*   Portability. C++11 baseline.
*
* HOW TO USE
* ----------
*   Include it and name a DMultiplicityKind; multiplicity_bound_of_kind gives
* its bound, and multiplicity_join and multiplicity_meet combine bounds.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It compiles at every level.
*
*
* path:      /inc/djinterp/cpp/meta/multiplicity.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.30
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE BOUND'S VALUE SPACE (N-bar_{>=1})
    -------------------------------------
2.  THE MULTIPLICITY KIND
    ---------------------
3.  KIND PREDICATES + ORDERING
    --------------------------
*/

#ifndef DJINTERP_META_MULTIPLICITY_HPP
#define DJINTERP_META_MULTIPLICITY_HPP 1

// std
#include <cstddef>  // std::size_t
// djinterp
#include "../djinterp.hpp"  // framework root


NS_DJINTERP


//==============================================================================
// 1.  THE BOUND'S VALUE SPACE (N-bar_{>=1})
//==============================================================================

// unbounded_multiplicity
//   constant: the sentinel for m = inf (the top of the value space - "no finite
// upper bound").  Distinct from the floor and from the excluded 0.
D_CONSTEXPR_VAR std::size_t unbounded_multiplicity =
    static_cast<std::size_t>(-1);

// unique_multiplicity
//   constant: the floor m = 1 (set semantics - each class at most once).
D_CONSTEXPR_VAR std::size_t unique_multiplicity = 1;

// is_finite_multiplicity
//   function: true iff a bound is finite (not the inf sentinel).
D_CONSTEXPR_REQ
bool
is_finite_multiplicity(
    std::size_t _m
) D_NOEXCEPT
{
    return _m != unbounded_multiplicity;
}

// multiplicity_join / multiplicity_meet
//   functions: the chain operations on N-bar_{>=1}, inf as the sentinel top.
// Join is the more-permissive bound (max), meet the less-permissive (min);
// since the inf sentinel is the largest representable value, plain max / min
// suffice.
D_CONSTEXPR_REQ
std::size_t
multiplicity_join(
    std::size_t _a,
    std::size_t _b
) D_NOEXCEPT
{
    return ( _a > _b ? _a : _b );
}

D_CONSTEXPR_REQ
std::size_t
multiplicity_meet(
    std::size_t _a,
    std::size_t _b
) D_NOEXCEPT
{
    return ( _a < _b ? _a : _b );
}


//==============================================================================
// 2.  THE MULTIPLICITY KIND
//==============================================================================

// DMultiplicityKind
//   enum: a container's qualitative multiplicity, the equivalence folded in so
// the two infinities stay distinct.
struct DMultiplicityKind
{
    enum value
    {
        unknown,            // not a container / indeterminate
        sequence,           // no equivalence (identity default); m = inf,
                            // copies by position
        unique,             // m = 1 under a genuine equivalence (set semantics)
        bounded_multiset,   // 1 < m < inf under a genuine equivalence
        unbounded_multiset  // m = inf under a genuine equivalence (multiset)
    };
};

// old name, until 0.9.0-rc.1
typedef DMultiplicityKind multiplicity_kind;

// multiplicity_kind_name
//   function: a stable spelling, for diagnostics and agent-facing summaries.
D_CONSTEXPR_REQ
const char*
multiplicity_kind_name(
    DMultiplicityKind::value _k
) D_NOEXCEPT
{
    return ( _k == DMultiplicityKind::unknown          ? "unknown"
           : _k == DMultiplicityKind::sequence         ? "sequence"
           : _k == DMultiplicityKind::unique           ? "unique"
           : _k == DMultiplicityKind::bounded_multiset ? "bounded_multiset"
           :                                             "unbounded_multiset" );
}

// make_multiplicity_kind
//   function: classify an (equivalence-present?, bound) pair into a kind.
// Absent an equivalence the result is sequence whatever the bound (identity
// default); with one, the bound selects unique (1), unbounded_multiset (inf),
// or bounded_multiset (1 < m < inf).  A bound of 0 is below the working floor
// and maps to unknown.
D_CONSTEXPR_REQ
DMultiplicityKind::value
make_multiplicity_kind(
    bool        _has_equivalence,
    std::size_t _m
) D_NOEXCEPT
{
    return ( !_has_equivalence
                 ? DMultiplicityKind::sequence
           : _m == 0
                 ? DMultiplicityKind::unknown
           : _m == unique_multiplicity
                 ? DMultiplicityKind::unique
           : _m == unbounded_multiplicity
                 ? DMultiplicityKind::unbounded_multiset
           :       DMultiplicityKind::bounded_multiset );
}

// multiplicity_bound_of_kind
//   function: the numeric bound a kind implies, where the kind determines it.
// unique -> 1; sequence and unbounded_multiset -> inf.  A bounded_multiset's k
// is not recoverable from the kind alone (the kind is qualitative); inf is
// returned as its permissive upper envelope, the concrete k being carried
// alongside by whoever produced the kind.
D_CONSTEXPR_REQ
std::size_t
multiplicity_bound_of_kind(
    DMultiplicityKind::value _k
) D_NOEXCEPT
{
    return ( _k == DMultiplicityKind::unique ? unique_multiplicity
                                             : unbounded_multiplicity );
}


//==============================================================================
// 3.  KIND PREDICATES + ORDERING
//==============================================================================

// is_unique_kind
//   function: true for the set-semantics kind (m = 1).
D_CONSTEXPR_REQ
bool
is_unique_kind(
    DMultiplicityKind::value _k
) D_NOEXCEPT
{
    return _k == DMultiplicityKind::unique;
}

// is_multiset_kind
//   function: true for either multiset kind (a genuine equivalence with m > 1).
D_CONSTEXPR_REQ
bool
is_multiset_kind(
    DMultiplicityKind::value _k
) D_NOEXCEPT
{
    return (    _k == DMultiplicityKind::bounded_multiset
             || _k == DMultiplicityKind::unbounded_multiset );
}

// is_sequence_kind
//   function: true for the comparator-less kind (identity default).
D_CONSTEXPR_REQ
bool
is_sequence_kind(
    DMultiplicityKind::value _k
) D_NOEXCEPT
{
    return _k == DMultiplicityKind::sequence;
}

// multiplicity_kind_rank
//   function: a permissiveness rank for ordering, by the underlying bound -
// unique (1) below bounded_multiset (k) below the two inf kinds (sequence and
// unbounded_multiset share the top).  unknown sits below the working floor.
// The companion COMPARISON axis consumes this; the equivalence distinction
// between the two top kinds is meaning, not magnitude, so they rank equal.
D_CONSTEXPR_REQ
int
multiplicity_kind_rank(
    DMultiplicityKind::value _k
) D_NOEXCEPT
{
    // the two inf kinds, sequence and unbounded_multiset, rank 2
    return ( _k == DMultiplicityKind::unknown          ? -1
           : _k == DMultiplicityKind::unique           ?  0
           : _k == DMultiplicityKind::bounded_multiset ?  1
           :                                              2 );
}

NS_END  // djinterp

#endif  // DJINTERP_META_MULTIPLICITY_HPP
