/*******************************************************************************
* djinterp [meta]                                               pack_element.hpp
*
* The type at an index of a typename pack, without std::tuple.
*   Direct positional access into a typename parameter pack, without routing
* through std::tuple. This is the primitive that pack-walking utilities (binary
* search, sorted lookup, get-like access) build on, so the "recurse over the
* index, peel one head per step" pattern lives in exactly one place.
*   Factored into its own leaf header so consumers that need only positional
* access - most notably bsearch.hpp - depend on this rather than dragging in the
* whole of type_traits.hpp for one alias. Mirrors the role lookup_sentinels.hpp
* plays for the lookup family: a tiny, dependency-light component shared by two
* or more modules. Nothing else belongs here.
*   Relationship to DTupleTypeAt (dtuple.hpp): DTupleTypeAt is the tuple-facing
* accessor - it normalizes its input via to_tuple_t (accepting either a pack or
* a single std::tuple) and additionally exposes a runtime `value(tuple)` getter.
* pack_element is the leaner pack-facing core: no tuple normalization, no
* runtime getter, just the type at an index. DTupleTypeAt may be expressed in
* terms of pack_element; pack_element never depends on DTupleTypeAt.
*
* HOW TO USE
* ----------
*   Include it and name pack_element_t<I, Ts...>.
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
* path:      /inc/djinterp/cpp/meta/pack_element.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.04
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_META_PACK_ELEMENT_HPP
#define DJINTERP_META_PACK_ELEMENT_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
// djinterp
#include "../djinterp.hpp"  // framework root


NS_DJINTERP

// pack_element
//   trait: the Index-th type in the pack (0-based).  Out-of-range Index is a
// hard error (the recursion runs off the end of the pack and fails to match the
// base case) - callers that may pass an invalid index should guard it (see
// pack_element_or in bsearch.hpp, or precede the access with a bounds check).
template<std::size_t Index,
         typename    Head,
         typename... Tail>
struct pack_element
{
    using type = typename pack_element<Index - 1, Tail...>::type;
};

// pack_element<0, ...>
//   trait: base case - index 0 yields the current head.
template<typename    Head,
         typename... Tail>
struct pack_element<0, Head, Tail...>
{
    using type = Head;
};

// pack_element_t
//   type: convenience alias for pack_element<...>::type.
template<std::size_t Index,
         typename... Pack>
using pack_element_t = typename pack_element<Index, Pack...>::type;

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_META_PACK_ELEMENT_HPP
