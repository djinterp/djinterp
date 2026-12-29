/*******************************************************************************
* djinterp [utility]                                                  lookup.hpp
*
* Compile-time lookup-by-key idioms over type packs.
*   Domain-agnostic: knows nothing about options, settings, commands, configs,
* or any other downstream concept. Whatever your domain is, if its entries
* expose either a value-key (a static `::key` member) or a type-key (a
* `::key_type` alias), the traits here can search, count, locate, and project
* them.
*   Four families:
*     Value-keyed entries (entry::key is an NTTP value):
*       find_by_key<Key, Entries...>          - first match or sentinel
*       contains_key<Key, Entries...>         - bool trait
*       key_index_of<Key, Entries...>         - size_t (or lookup_npos)
*       keys_of<Entries...>                    - DValuePack of every key
*     Type-keyed entries (entry::key_type is a type):
*       find_by_type_key<Type, Entries...>    - first match or sentinel
*       contains_type_key<Type, Entries...>   - bool trait
*       type_key_index_of<Type, Entries...>   - size_t (or lookup_npos)
*       type_keys_of<Entries...>               - DTypePack of every key
*     Predicate-driven (no key convention; caller supplies the match):
*       find_by_pred<Predicate, Entries...>   - first match or sentinel
*       contains_pred<Predicate, Entries...>  - bool trait
*       pred_index_of<Predicate, Entries...>  - size_t (or lookup_npos)
*     Sorted-key binary search (value-/type-keyed; opt-in fast path):
*       DFindByKeyBsearch<Key, Entries...>          - O(log N) depth
*       DFindByTypeKeyBsearch<Cmp, Type, E...>    - comparator-ordered
*       find_by_key_auto<Key, Entries...>             - dispatch on sorted
*   Plus two carrier shapes:
*
*     DValuePack<auto...>     - results carrier for NTTP packs
*     DTypePack<typename...>  - results carrier for type packs
*
*   And two NTTP-pack predicates (also useful in their own right):
*
*     value_pack_contains<Needle, Haystack...>    - bool trait
*     value_pack_unique<Haystack...>               - bool trait
*
*   Search policy is first-match-wins on a left-to-right walk, matching the
* intuition from std::find / std::ranges::find. Misses yield the
* `DLookupNotFound` sentinel and the `lookup_npos` index, both well-typed and
* inspectable. Linear recursion is O(N) per lookup; the boolean predicates
* short-circuit via the recursive ||. The optional sorted family (VIII) trades
* the O(N) walk for O(log N) recursion depth via the binary-search engine in
* bsearch.hpp - see that header and section 8 for the
* depth-vs-instantiation-count caveat.
*
* HOW TO USE
* ----------
*   Search a pack of entries at compile time:
*
*     struct a { static constexpr int key = 1; };
*     struct b { static constexpr int key = 2; };
*
*     using hit = find_by_key_t<2, a, b>;            // b
*     static_assert(key_index_of<3, a, b>::value == lookup_npos,
*                   "");
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The traits are answered
* at compile time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/util/lookup/lookup.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.24
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SENTINELS AND CONSTANTS
    -----------------------
2.  RESULT CARRIERS
    ---------------
3.  NTTP-PACK PREDICATES
    --------------------
4.  TYPE-PACK PREDICATES
    --------------------
5.  VALUE-KEYED LOOKUP
    ------------------
6.  TYPE-KEYED LOOKUP
    -----------------
7.  PREDICATE-DRIVEN LOOKUP
    -----------------------
8.  SORTED VALUE-KEY LOOKUP
    -----------------------
    1.  is_key_sorted (value-key precondition predicate)
    2.  DFindByKeyBsearch (value-key shorthand)
    3.  DFindByTypeKeyBsearch (type-key shorthand; comparator required)
    4.  find_by_key_auto (dispatch - read the caveat)
*/

#ifndef DJINTERP_UTIL_LOOKUP_HPP
#define DJINTERP_UTIL_LOOKUP_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <type_traits>  // std::false_type, std::integral_constant
// djinterp
#include "../../djinterp.hpp"      // framework root
#include "../../meta/bsearch.hpp"  // DBsearchBy (engine for section 8)
#include "./lookup_sentinels.hpp"  // DLookupNotFound, lookup_npos (shared)


NS_DJINTERP


//==============================================================================
// 1.  SENTINELS AND CONSTANTS
//==============================================================================
//   DLookupNotFound and lookup_npos are defined in lookup_sentinels.hpp
// (included below, before NS_DJINTERP) so that bsearch.hpp can share
// them without a cyclic include back into this header.  They remain
// part of lookup.hpp's public surface - consumers including lookup.hpp
// see both names exactly as before.


//==============================================================================
// 2.  RESULT CARRIERS
//==============================================================================

// DTypePack
//   trait: a type-level carrier for a pack of types.  Used as
// the result carrier for type_keys_of<...> and any trait that
// emits a type pack.
//
// Example:
//   using ts = DTypePack<int, double, char>;
//   static_assert(ts::size == 3, "");
template<typename... Types>
struct DTypePack
{
    static D_CONSTEXPR_VAR std::size_t size = sizeof...(Types);
};

// DValuePack
//   trait: a type-level carrier for a pack of NTTP values.
// Used as the result carrier for keys_of<...> and as a return
// shape for any trait that emits a value pack.  Carries no
// instance state; only the pack and its size.
//
// Example:
//   using ks = DValuePack<1, 2, 3>;
//   static_assert(ks::size == 3, "");
template<auto... Values>
struct DValuePack
{
    static D_CONSTEXPR_VAR std::size_t size = sizeof...(Values);
};


//==============================================================================
// 3.  NTTP-PACK PREDICATES
//==============================================================================

// value_pack_contains
//   trait: true iff some value in the NTTP pack equals Needle.
// Short-circuits on the first match via the recursive ||.
template<auto    Needle,
         auto... Haystack>
struct value_pack_contains;

template<auto Needle>
struct value_pack_contains<Needle> : std::false_type
{};

template<auto    Needle,
         auto    First,
         auto... Rest>
struct value_pack_contains<Needle, First, Rest...>
    : std::integral_constant<bool,
          ( (Needle == First) ||
            (value_pack_contains<Needle, Rest...>::value) )>
{};

// value_pack_contains_v
//   value: convenience alias.
template<auto    Needle,
         auto... Haystack>
D_CONSTEXPR_INLINE_VAR bool value_pack_contains_v =
    value_pack_contains<Needle, Haystack...>::value;

// value_pack_unique
//   trait: true iff every value in the NTTP pack is distinct.
// O(N^2): each step checks whether the head appears in the
// tail, then recurses on the tail.
template<auto... Haystack>
struct value_pack_unique;

template<>
struct value_pack_unique<> : std::true_type
{};

template<auto    First,
         auto... Rest>
struct value_pack_unique<First, Rest...>
    : std::integral_constant<bool,
                             ((!value_pack_contains<First, Rest...>::value) &&
                                      value_pack_unique<Rest...>::value )>
{};

// value_pack_unique_v
//   value: convenience alias.
template<auto... Haystack>
D_CONSTEXPR_INLINE_VAR bool value_pack_unique_v =
    value_pack_unique<Haystack...>::value;


//==============================================================================
// 4.  TYPE-PACK PREDICATES
//==============================================================================

// type_pack_contains
//   trait: true iff some type in the pack is the same as
// Needle.  Short-circuits on the first match.
template<typename    Needle,
         typename... Haystack>
struct type_pack_contains;

template<typename Needle>
struct type_pack_contains<Needle> : std::false_type
{};

template<typename    Needle,
         typename    First,
         typename... Rest>
struct type_pack_contains<Needle, First, Rest...>
    : std::integral_constant<bool,
        ( std::is_same<Needle, First>::value ||
          type_pack_contains<Needle, Rest...>::value )>
{};

// type_pack_contains_v
//   value: convenience alias.
template<typename    Needle,
         typename... Haystack>
D_CONSTEXPR_INLINE_VAR bool type_pack_contains_v =
    type_pack_contains<Needle, Haystack...>::value;

// type_pack_unique
//   trait: true iff every type in the pack is distinct.
template<typename... Haystack>
struct type_pack_unique;

template<>
struct type_pack_unique<> : std::true_type
{};

template<typename    First,
         typename... Rest>
struct type_pack_unique<First, Rest...>
    : std::integral_constant<bool,
        ( !type_pack_contains<First, Rest...>::value &&
          type_pack_unique<Rest...>::value )>
{};

// type_pack_unique_v
//   value: convenience alias.
template<typename... Haystack>
D_CONSTEXPR_INLINE_VAR bool type_pack_unique_v =
    type_pack_unique<Haystack...>::value;


//==============================================================================
// 5.  VALUE-KEYED LOOKUP
//==============================================================================
//   Convention: each entry exposes a static NTTP member named
// ::key, whose value is the entry's lookup key.  Lookup matches
// via `==` between the needle and entry::key.

// find_by_key
//   trait: finds the first entry whose ::key equals Needle.
//
//   On match:  ::type    = the matching entry
//              ::found   = true
//              ::index   = position of the match
//   On miss:   ::type    = DLookupNotFound
//              ::found   = false
//              ::index   = lookup_npos
//
// Example:
//   struct e1 { static constexpr int key = 10; };
//   struct e2 { static constexpr int key = 20; };
//   using f = find_by_key<20, e1, e2>;
//   // f::type   == e2
//   // f::found  == true
//   // f::index  == 1
template<auto        Needle,
         typename... Entries>
struct find_by_key;

// base case: empty pack - miss
template<auto Needle>
struct find_by_key<Needle>
{
    using type = DLookupNotFound;

    static D_CONSTEXPR_VAR bool        found = false;
    static D_CONSTEXPR_VAR std::size_t index = lookup_npos;
};

// recursive case
template<auto        Needle,
         typename    Head,
         typename... Tail>
struct find_by_key<Needle, Head, Tail...>
{
private:
    static D_CONSTEXPR_VAR bool m_head_matches = (Head::key == Needle);

    using next_t = find_by_key<Needle, Tail...>;

public:
    using type =
        std::conditional_t<m_head_matches, Head, typename next_t::type>;

    static D_CONSTEXPR_VAR bool found = ( (m_head_matches) ||
                                          (next_t::found) );

    static D_CONSTEXPR_VAR std::size_t index =
        m_head_matches
            ? 0
            : ( (next_t::index == lookup_npos)
                  ? lookup_npos
                  : (next_t::index + 1) );
};

// find_by_key_t
//   type: convenience alias for find_by_key<...>::type.
template<auto        Needle,
         typename... Entries>
using find_by_key_t = typename find_by_key<Needle, Entries...>::type;

// contains_key
//   trait: true iff some entry's ::key equals Needle.  Equivalent
// to find_by_key<...>::found, but written standalone so it
// short-circuits via the recursive || without computing ::type.
template<auto        Needle,
         typename... Entries>
struct contains_key;

template<auto Needle>
struct contains_key<Needle> : std::false_type
{};

template<auto        Needle,
         typename    Head,
         typename... Tail>
struct contains_key<Needle, Head, Tail...>
    : std::integral_constant<bool,
        ( (Head::key == Needle) ||
          contains_key<Needle, Tail...>::value )>
{};

// contains_key_v
//   value: convenience alias.
template<auto        Needle,
         typename... Entries>
D_CONSTEXPR_INLINE_VAR bool contains_key_v =
    contains_key<Needle, Entries...>::value;

// key_index_of
//   trait: returns the index of the first entry whose ::key
// equals Needle, or lookup_npos if no such entry exists.
template<auto        Needle,
         typename... Entries>
struct key_index_of;

template<auto Needle>
struct key_index_of<Needle> : std::integral_constant<std::size_t, lookup_npos>
{};

template<auto        Needle,
         typename    Head,
         typename... Tail>
struct key_index_of<Needle, Head, Tail...>
{
private:
    static D_CONSTEXPR_VAR bool m_head_matches = (Head::key == Needle);

    static D_CONSTEXPR_VAR std::size_t m_tail_index =
        key_index_of<Needle, Tail...>::value;

public:
    static D_CONSTEXPR_VAR std::size_t value =
        m_head_matches
            ? 0
            : ( (m_tail_index == lookup_npos)
                  ? lookup_npos
                  : (m_tail_index + 1) );
};

// key_index_of_v
//   value: convenience alias.
template<auto        Needle,
         typename... Entries>
D_CONSTEXPR_INLINE_VAR std::size_t
key_index_of_v = key_index_of<Needle, Entries...>::value;

// keys_of
//   trait: emits a DValuePack containing every entry's ::key
// value, in left-to-right order.  Useful for diagnostics, for
// passing to further metaprograms, or for emitting all keys at
// once.
//
// Example:
//   using ks = keys_of<e1, e2, e3>::type;
//   // ks == DValuePack<e1::key, e2::key, e3::key>
template<typename... Entries>
struct keys_of
{
    using type = DValuePack<Entries::key...>;
};

// keys_of_t
//   type: convenience alias for keys_of<...>::type.
template<typename... Entries>
using keys_of_t = typename keys_of<Entries...>::type;


//==============================================================================
// 6.  TYPE-KEYED LOOKUP
//==============================================================================
//   Convention: each entry exposes a `::key_type` alias whose
// value is the entry's lookup key (a type).  Lookup matches via
// std::is_same between the needle type and entry::key_type.

// find_by_type_key
//   trait: finds the first entry whose ::key_type is the same
// type as Needle.  Result members mirror find_by_key.
//
// Example:
//   struct e1 { using key_type = int;    };
//   struct e2 { using key_type = double; };
//   using f = find_by_type_key<double, e1, e2>;
//   // f::type  == e2
//   // f::found == true
//   // f::index == 1
template<typename    Needle,
         typename... Entries>
struct find_by_type_key;

// base case: empty pack - miss
template<typename Needle>
struct find_by_type_key<Needle>
{
    using type = DLookupNotFound;

    static D_CONSTEXPR_VAR bool        found = false;
    static D_CONSTEXPR_VAR std::size_t index = lookup_npos;
};

// recursive case
template<typename    Needle,
         typename    Head,
         typename... Tail>
struct find_by_type_key<Needle, Head, Tail...>
{
private:
    static D_CONSTEXPR_VAR bool m_head_matches =
        std::is_same<typename Head::key_type, Needle>::value;

    using next_t = find_by_type_key<Needle, Tail...>;

public:
    using type =
        std::conditional_t<m_head_matches, Head, typename next_t::type>;

    static D_CONSTEXPR_VAR bool found = ( (m_head_matches) ||
                                          (next_t::found) );

    static D_CONSTEXPR_VAR std::size_t index =
        m_head_matches
            ? 0
            : ( (next_t::index == lookup_npos)
                  ? lookup_npos
                  : (next_t::index + 1) );
};

// find_by_type_key_t
//   type: convenience alias for find_by_type_key<...>::type.
template<typename    Needle,
         typename... Entries>
using find_by_type_key_t = typename find_by_type_key<Needle, Entries...>::type;

// contains_type_key
//   trait: true iff some entry's ::key_type is the same type
// as Needle.  Short-circuits via the recursive ||.
template<typename    Needle,
         typename... Entries>
struct contains_type_key;

template<typename Needle>
struct contains_type_key<Needle> : std::false_type
{};

template<typename    Needle,
         typename    Head,
         typename... Tail>
struct contains_type_key<Needle, Head, Tail...>
    : std::integral_constant<bool,
        ( std::is_same<typename Head::key_type, Needle>::value ||
          contains_type_key<Needle, Tail...>::value )>
{};

// contains_type_key_v
//   value: convenience alias.
template<typename    Needle,
         typename... Entries>
D_CONSTEXPR_INLINE_VAR bool contains_type_key_v =
    contains_type_key<Needle, Entries...>::value;

// type_key_index_of
//   trait: returns the index of the first entry whose
// ::key_type is the same as Needle, or lookup_npos otherwise.
template<typename    Needle,
         typename... Entries>
struct type_key_index_of;

template<typename Needle>
struct type_key_index_of<Needle>
    : std::integral_constant<std::size_t, lookup_npos>
{};

template<typename    Needle,
         typename    Head,
         typename... Tail>
struct type_key_index_of<Needle, Head, Tail...>
{
private:
    static D_CONSTEXPR_VAR bool m_head_matches =
        std::is_same<typename Head::key_type, Needle>::value;

    static D_CONSTEXPR_VAR std::size_t m_tail_index =
        type_key_index_of<Needle, Tail...>::value;

public:
    static D_CONSTEXPR_VAR std::size_t value =
        m_head_matches
            ? 0
            : ( (m_tail_index == lookup_npos)
                  ? lookup_npos
                  : (m_tail_index + 1) );
};

// type_key_index_of_v
//   value: convenience alias.
template<typename    Needle,
         typename... Entries>
D_CONSTEXPR_INLINE_VAR std::size_t type_key_index_of_v =
    type_key_index_of<Needle, Entries...>::value;

// type_keys_of
//   trait: emits a DTypePack containing every entry's
// ::key_type, in left-to-right order.
//
// Example:
//   using ts = type_keys_of<e1, e2, e3>::type;
//   // ts == DTypePack<e1::key_type, e2::key_type, e3::key_type>
template<typename... Entries>
struct type_keys_of
{
    using type = DTypePack<typename Entries::key_type...>;
};

// type_keys_of_t
//   type: convenience alias for type_keys_of<...>::type.
template<typename... Entries>
using type_keys_of_t = typename type_keys_of<Entries...>::type;


//==============================================================================
// 7.  PREDICATE-DRIVEN LOOKUP
//==============================================================================
// key-convention-agnostic.
//   Unlike the value-keyed (V) and type-keyed (VI) families, these
// impose NO ::key or ::key_type convention on entries.  Matching is
// delegated to a caller-supplied predicate: a template<typename> class
// exposing a `static constexpr bool ::value`.  This is the most
// general locate primitive in this header - the keyed families are
// effectively special cases with a fixed predicate baked in.

// find_by_pred
//   trait: finds the first entry satisfying Predicate, scanning
// left to right.  Result members mirror find_by_key exactly:
//
//   On match:  ::type    = the matching entry
//              ::found   = true
//              ::index   = position of the match
//   On miss:   ::type    = DLookupNotFound
//              ::found   = false
//              ::index   = lookup_npos
//
// Example:
//   template<typename Type> struct is_big
//       : std::integral_constant<bool, (sizeof(Type) >= 4)> {};
//   using f = find_by_pred<is_big, char, short, int>;
//   // f::type  == int
//   // f::found == true
//   // f::index == 2
template<template<typename> typename Predicate,
         typename...                 Entries>
struct find_by_pred;

// base case: empty pack - miss
template<template<typename> typename Predicate>
struct find_by_pred<Predicate>
{
    using type = DLookupNotFound;

    static D_CONSTEXPR_VAR bool        found = false;
    static D_CONSTEXPR_VAR std::size_t index = lookup_npos;
};

// recursive case
template<template<typename> typename Predicate,
         typename                    Head,
         typename...                 Tail>
struct find_by_pred<Predicate, Head, Tail...>
{
private:
    static D_CONSTEXPR_VAR bool m_head_matches = Predicate<Head>::value;

    using next_t = find_by_pred<Predicate, Tail...>;

public:
    using type =
        std::conditional_t<m_head_matches, Head, typename next_t::type>;

    static D_CONSTEXPR_VAR bool found = ( (m_head_matches) ||
                                          (next_t::found) );

    static D_CONSTEXPR_VAR std::size_t index =
        m_head_matches
            ? 0
            : ( (next_t::index == lookup_npos)
                  ? lookup_npos
                  : (next_t::index + 1) );
};

// find_by_pred_t
//   type: convenience alias for find_by_pred<...>::type.
template<template<typename> typename Predicate,
         typename...                 Entries>
using find_by_pred_t = typename find_by_pred<Predicate, Entries...>::type;

// contains_pred
//   trait: true iff some entry satisfies Predicate.  Equivalent to
// find_by_pred<...>::found, but standalone so it short-circuits via
// the recursive || without computing ::type.
template<template<typename> typename Predicate,
         typename...                 Entries>
struct contains_pred;

template<template<typename> typename Predicate>
struct contains_pred<Predicate> : std::false_type
{};

template<template<typename> typename Predicate,
         typename                    Head,
         typename...                 Tail>
struct contains_pred<Predicate, Head, Tail...>
    : std::integral_constant<bool,
        ( Predicate<Head>::value ||
          contains_pred<Predicate, Tail...>::value )>
{};

// contains_pred_v
//   value: convenience alias.
template<template<typename> typename Predicate,
         typename...                 Entries>
D_CONSTEXPR_INLINE_VAR bool contains_pred_v =
    contains_pred<Predicate, Entries...>::value;

// pred_index_of
//   trait: index of the first entry satisfying Predicate, or
// lookup_npos if none does.
template<template<typename> typename Predicate,
         typename...                 Entries>
struct pred_index_of;

template<template<typename> typename Predicate>
struct pred_index_of<Predicate>
    : std::integral_constant<std::size_t, lookup_npos>
{};

template<template<typename> typename Predicate,
         typename                    Head,
         typename...                 Tail>
struct pred_index_of<Predicate, Head, Tail...>
{
private:
    static D_CONSTEXPR_VAR bool m_head_matches = Predicate<Head>::value;

    static D_CONSTEXPR_VAR std::size_t m_tail_index =
        pred_index_of<Predicate, Tail...>::value;

public:
    static D_CONSTEXPR_VAR std::size_t value =
        m_head_matches
            ? 0
            : ( (m_tail_index == lookup_npos)
                  ? lookup_npos
                  : (m_tail_index + 1) );
};

// pred_index_of_v
//   value: convenience alias.
template<template<typename> typename Predicate,
         typename...                 Entries>
D_CONSTEXPR_INLINE_VAR std::size_t pred_index_of_v =
    pred_index_of<Predicate, Entries...>::value;


//==============================================================================
// 8.  SORTED VALUE-KEY LOOKUP
//==============================================================================
// is_key_sorted + binary-search shorthands.
//   Binary search for the value-keyed (::key) and type-keyed
// (::key_type) conventions.  The SEARCH ENGINE itself lives in
// bsearch.hpp (DBsearchBy); the traits here are thin convention
// adapters - they form the engine's two needle predicates from a key
// needle and hand off.  Nothing here re-implements the search.
//
//   Preconditions are convention-specific and checked (in debug) by
// the matching sortedness trait below; define DJINTERP_NO_SORTED_ASSERT
// to compile those checks out where the O(N) scan is itself too costly.

// 8.1    is_key_sorted (value-key precondition predicate)
//------------------------------------------------------------------------------
// is_key_sorted
//   trait: true iff the entries' ::key values are non-decreasing left
// to right (adjacent-pair check, `<=`).  Guards the value-keyed
// binary search and drives find_by_key_auto.  O(N) - cheap, not free.
template<typename... Entries>
struct is_key_sorted;

template<>
struct is_key_sorted<> : std::true_type
{};

template<typename Only>
struct is_key_sorted<Only> : std::true_type
{};

template<typename    A,
         typename    B,
         typename... Rest>
struct is_key_sorted<A, B, Rest...> : std::integral_constant<bool,
                                        ( (A::key <= B::key) &&
                                          is_key_sorted<B, Rest...>::value )>
{};

// is_key_sorted_v
//   value: convenience alias.
template<typename... Entries>
D_CONSTEXPR_INLINE_VAR bool is_key_sorted_v = is_key_sorted<Entries...>::value;

// 8.2    DFindByKeyBsearch (value-key shorthand)
//------------------------------------------------------------------------------
//   Convention: entry::key is an NTTP, ordered by `<`.  Forms the
// engine's Below / Above predicates from Needle and calls
// DBsearchBy.  Same result members and semantics as find_by_key (V.1),
// but O(log N) depth; precondition is_key_sorted_v<Entries...>.

NS_INTERNAL

    // DNttpKeyPreds
    //   helper: bakes an NTTP needle into the engine's predicate shape,
    // comparing entry::key with `<`.
    template<auto Needle>
    struct DNttpKeyPreds
    {
        template<typename Entry>
        struct below : std::integral_constant<bool, (Entry::key < Needle)>
        {};

        template<typename Entry>
        struct above : std::integral_constant<bool, (Needle < Entry::key)>
        {};
    };

NS_END  // internal

template<auto        Needle,
         typename... Entries>
struct DFindByKeyBsearch
{
#ifndef DJINTERP_NO_SORTED_ASSERT
    D_STATIC_ASSERT(is_key_sorted_v<Entries...>,
                    "find_by_key_bsearch requires Entries sorted by ::key.");
#endif  // DJINTERP_NO_SORTED_ASSERT

private:
    using preds = internal::DNttpKeyPreds<Needle>;

public:
    using engine = DBsearchBy<preds::template below,
                              preds::template above,
                              Entries...>;

    using type = typename engine::type;

    static D_CONSTEXPR_VAR bool        found = engine::found;
    static D_CONSTEXPR_VAR std::size_t index = engine::index;
};

// find_by_key_bsearch_t
//   type: convenience alias.
template<auto        Needle,
         typename... Entries>
using find_by_key_bsearch_t =
    typename DFindByKeyBsearch<Needle, Entries...>::type;

// 8.3    DFindByTypeKeyBsearch (type-key shorthand; comparator required)
//------------------------------------------------------------------------------
//   Convention: entry::key_type is a TYPE.  Types have no intrinsic
// order, so the caller MUST supply a strict-weak ordering as a binary
// type comparator Compare<A, B> with `static constexpr bool ::value`
// meaning "A sorts before B".  Entries must be sorted ascending
// under that same Compare.
//
// Example comparator:
//   template<typename A, typename B>
//   struct by_size : std::integral_constant<bool, (sizeof(A) < sizeof(B))> {};

NS_INTERNAL

    // DTypeKeyPreds
    //   helper: bakes a needle TYPE and a comparator into the engine's
    // predicate shape.  below(E) = Compare<E::key_type, needle>;
    // above(E) = Compare<needle, E::key_type>.
    template<typename                              Needle,
             template<typename, typename> typename Compare>
    struct DTypeKeyPreds
    {
        template<typename Entry>
        struct below : std::integral_constant<bool,
                         Compare<typename Entry::key_type, Needle>::value>
        {};

        template<typename Entry>
        struct above : std::integral_constant<bool,
                         Compare<Needle, typename Entry::key_type>::value>
        {};
    };

    // type_keys_sorted
    //   helper: true iff entries' ::key_type are non-decreasing under
    // Compare (no adjacent pair strictly out of order).
    template<template<typename, typename> typename Compare,
             typename...                           Entries>
    struct type_keys_sorted;

    template<template<typename, typename> typename Compare>
    struct type_keys_sorted<Compare> : std::true_type
    {};

    template<template<typename, typename> typename Compare,
             typename                              Only>
    struct type_keys_sorted<Compare, Only> : std::true_type
    {};

    template<template<typename, typename> typename Compare,
             typename                              A,
             typename                              B,
             typename...                           Rest>
    struct type_keys_sorted<Compare, A, B, Rest...>
        : std::integral_constant<bool,
            ( !Compare<typename B::key_type,
                        typename A::key_type>::value &&
              type_keys_sorted<Compare, B, Rest...>::value )>
    {};

NS_END  // internal

template<template<typename, typename> typename Compare,
         typename                              Needle,
         typename...                           Entries>
struct DFindByTypeKeyBsearch
{
#ifndef DJINTERP_NO_SORTED_ASSERT
    D_STATIC_ASSERT((internal::type_keys_sorted<Compare, Entries...>::value),
                    "find_by_type_key_bsearch requires Entries sorted by "
                    "::key_type under Compare.");
#endif  // DJINTERP_NO_SORTED_ASSERT

private:
    using preds = internal::DTypeKeyPreds<Needle, Compare>;

public:
    using engine = DBsearchBy<preds::template below,
                              preds::template above,
                              Entries...>;

    using type = typename engine::type;

    static D_CONSTEXPR_VAR bool        found = engine::found;
    static D_CONSTEXPR_VAR std::size_t index = engine::index;
};

// find_by_type_key_bsearch_t
//   type: convenience alias.
template<template<typename, typename> typename Compare,
         typename                              Needle,
         typename...                           Entries>
using find_by_type_key_bsearch_t =
    typename DFindByTypeKeyBsearch<Compare, Needle, Entries...>::type;

// 8.4    find_by_key_auto (dispatch - read the caveat)
//------------------------------------------------------------------------------
// find_by_key_auto
//   trait: dispatches to DFindByKeyBsearch when is_key_sorted_v
// holds, else to the linear find_by_key (V.1).  Same result members.
//
//   CAVEAT - not a free speedup.  Deciding the branch runs is_key_sorted
// (O(N)) BEFORE searching, so on top of the search you always pay the
// sortedness scan; for small N this is strictly more work than calling
// find_by_key outright.  Prefer DFindByKeyBsearch explicitly when you
// already know the data is sorted; reach for auto only when the caller
// genuinely cannot know and correctness-on-either-input matters more
// than compile cost.
template<auto        Needle,
         typename... Entries>
struct find_by_key_auto
    : std::conditional_t<is_key_sorted_v<Entries...>,
                         DFindByKeyBsearch<Needle, Entries...>,
                         find_by_key<Needle, Entries...>>
{};

// find_by_key_auto_t
//   type: convenience alias.
template<auto        Needle,
         typename... Entries>
using find_by_key_auto_t = typename find_by_key_auto<Needle, Entries...>::type;

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_UTIL_LOOKUP_HPP
