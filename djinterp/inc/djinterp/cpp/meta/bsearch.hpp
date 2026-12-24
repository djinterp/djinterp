/*******************************************************************************
* djinterp [meta]                                                    bsearch.hpp
*
* A compile-time binary search over a typename pack.
*   A single compile-time binary-search engine over a typename pack, agnostic to
* what the entries are and how they are ordered. The caller injects the ordering
* as two template-template predicates with the search target ("needle") baked
* in:
*     Below<Entry>  : true iff Entry sorts before the needle
*     Above<Entry>  : true iff Entry sorts after  the needle
*   and a hit is simply (!Below && !Above). Because the needle never appears as
* an engine parameter - only inside the predicates the caller forms - one engine
* serves an NTTP needle and a type needle equally. The predicate shape matches
* find_by_pred (lookup.hpp): a template<typename> class exposing `static
* constexpr bool ::value`.
*   This header is deliberately key-convention-agnostic: it knows nothing about
* ::key or ::key_type. The convention-specific shorthands (DFindByKeyBsearch /
* DFindByTypeKeyBsearch) live in lookup.hpp, which owns those conventions; they
* are thin adapters that form the predicates and call DBsearchBy here.
*   Precondition for any search: the pack is sorted ascending under the same
* order the predicates encode. Misses yield lookup_npos / DLookupNotFound (both
* from lookup_sentinels.hpp, shared with lookup.hpp so the engine and the search
* families agree on miss values without a cyclic include).
*   Complexity: O(log N) recursion depth. As with any compile-time search the
* instantiation count is not strictly log N (each index probe is itself an
* O(index) pack walk via pack_element); the win is bounded depth, which matters
* mainly for large N against -ftemplate-depth. For small N a linear find_by_* is
* usually cheaper to compile.
*
* HOW TO USE
* ----------
*   Include it and form the two predicates for your needle, then read
* DBsearchBy<Below, Above, Entries...>::index and ::found, and bsearch_by_t for
* the entry (DLookupNotFound on a miss). lookup.hpp's DFindByKeyBsearch and
* DFindByTypeKeyBsearch form the predicates for the ::key conventions.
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
* path:      /inc/djinterp/cpp/meta/bsearch.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.03
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  pack_element_or
    ---------------
2.  DBsearchBy
    ----------
*/

#ifndef DJINTERP_META_BSEARCH_HPP
#define DJINTERP_META_BSEARCH_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
// djinterp
#include "../djinterp.hpp"                      // framework root
#include "./pack_element.hpp"                   // pack_element_t
#include "../util/lookup/lookup_sentinels.hpp"  // DLookupNotFound, lookup_npos


NS_DJINTERP


//==============================================================================
// 1.  pack_element_or
//==============================================================================

// pack_element_or
//   trait: pack_element_t<Index, Pack...> when Ok is true, else
// Fallback.  The point is INSTANTIATION DEFERRAL: a plain
// std::conditional_t would form BOTH branch types, instantiating
// pack_element_t with a possibly-invalid index (e.g. lookup_npos) and
// hard-erroring.  Routing the real access through a partial
// specialization means pack_element_t is touched ONLY when Ok holds.
//
//   Lives here rather than in type_traits because its sole purpose is
// to guard the miss path of a search; it is the search engine's
// companion, not a general type utility.
template<bool         Ok,
         std::size_t  Index,
         typename     Fallback,
         typename...  Pack>
struct pack_element_or
{
    using type = Fallback;
};

template<std::size_t Index,
         typename    Fallback,
         typename... Pack>
struct pack_element_or<true, Index, Fallback, Pack...>
{
    using type = pack_element_t<Index, Pack...>;
};

// pack_element_or_t
//   alias: shorthand for pack_element_or<...>::type.
template<bool         Ok,
         std::size_t  Index,
         typename     Fallback,
         typename...  Pack>
using pack_element_or_t =
    typename pack_element_or<Ok, Index, Fallback, Pack...>::type;


//==============================================================================
// 2.  DBsearchBy
//==============================================================================

NS_INTERNAL

    // bsearch_by_step / _range
    //   helper: half-open [Lo, Hi) search driven by the two needle
    // predicates.  The empty-range terminator is a SEPARATE
    // specialization (not a ternary), because a ternary in the
    // initializer would still instantiate DBsearchByRange on an empty
    // range and probe pack_element out of bounds - template
    // instantiation is not lazy across ?:.  A hit short-circuits: the
    // matched index is carried in Found and reported immediately
    // rather than by collapsing the range (which would not converge).
    //
    //   Branch directions (the easy thing to get backwards):
    //     Below<mid> -> mid sorts before needle -> go RIGHT
    //     Above<mid> -> mid sorts after  needle -> go LEFT
    // forward declarations
    template<bool                      Done,
             std::size_t               Found,
             template<typename> class  Below,
             template<typename> class  Above,
             std::size_t               Lo,
             std::size_t               Hi,
             typename...               Entries>
    struct bsearch_by_step;

    template<std::size_t               Found,
             template<typename> class  Below,
             template<typename> class  Above,
             std::size_t               Lo,
             std::size_t               Hi,
             typename...               Entries>
    struct DBsearchByRange
    {
    private:
        static constexpr std::size_t mid = Lo + (Hi - Lo) / 2;

        using mid_entry = pack_element_t<mid, Entries...>;

        static constexpr bool go_right = Below<mid_entry>::value;
        static constexpr bool go_left  = Above<mid_entry>::value;
        static constexpr bool hit      = (!go_left && !go_right);

        static constexpr std::size_t next_lo = go_right ? (mid + 1) : Lo;
        static constexpr std::size_t next_hi = go_left  ? mid       : Hi;

    public:
        static constexpr std::size_t value =
            bsearch_by_step<hit, mid, Below, Above, next_lo, next_hi,
                            Entries...>::value;
    };

    // still searching, non-empty range
    template<std::size_t               Found,
             template<typename> class  Below,
             template<typename> class  Above,
             std::size_t               Lo,
             std::size_t               Hi,
             typename...               Entries>
    struct bsearch_by_step<false, Found, Below, Above, Lo, Hi, Entries...>
    {
        static constexpr std::size_t value =
            DBsearchByRange<Found, Below, Above, Lo, Hi,
                             Entries...>::value;
    };

    // still searching, EMPTY range -> miss (more specialized; wins)
    template<std::size_t               Found,
             template<typename> class  Below,
             template<typename> class  Above,
             std::size_t               LoHi,
             typename...               Entries>
    struct bsearch_by_step<false, Found, Below, Above, LoHi, LoHi, Entries...>
    {
        static constexpr std::size_t value = lookup_npos;
    };

    // hit -> report index, stop
    template<std::size_t               Found,
             template<typename> class  Below,
             template<typename> class  Above,
             std::size_t               Lo,
             std::size_t               Hi,
             typename...               Entries>
    struct bsearch_by_step<true, Found, Below, Above, Lo, Hi, Entries...>
    {
        static constexpr std::size_t value = Found;
    };

NS_END  // internal

// DBsearchBy
//   trait: THE engine.  Binary-search Entries (sorted ascending under
// the order encoded by Below / Above) for the entry the predicates
// identify as equal to the implicit needle.
//
//   Result members mirror lookup.hpp's find_* family:
//     ::type   = matching entry | DLookupNotFound
//     ::found  = bool
//     ::index  = position        | lookup_npos
//
//   Most callers want a key-convention shorthand from lookup.hpp
// (DFindByKeyBsearch / DFindByTypeKeyBsearch).  Use DBsearchBy
// directly when neither convention fits: a custom projection, a
// reversed order, or a heterogeneous key.
template<template<typename> class Below,
         template<typename> class Above,
         typename...              Entries>
struct DBsearchBy
{
private:
    static constexpr std::size_t idx =
        internal::bsearch_by_step<false, lookup_npos, Below, Above,
                                  0, sizeof...(Entries), Entries...>::value;

public:
    using type =
        pack_element_or_t<(idx != lookup_npos), idx,
                          DLookupNotFound, Entries...>;

    static D_CONSTEXPR bool        found = (idx != lookup_npos);
    static D_CONSTEXPR std::size_t index = idx;
};

// bsearch_by_t
//   type: convenience alias for DBsearchBy<...>::type.
template<template<typename> class Below,
         template<typename> class Above,
         typename...              Entries>
using bsearch_by_t = typename DBsearchBy<Below, Above, Entries...>::type;

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_META_BSEARCH_HPP
