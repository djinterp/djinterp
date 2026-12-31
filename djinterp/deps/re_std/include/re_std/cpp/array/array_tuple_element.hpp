/*******************************************************************************
* re_std [array]                                         array_tuple_element.hpp
*
* array tuple_element specialization header:
*   Specialises re_std::tuple_element for array<Type, Size>:
*
*     tuple_element<Index, array<Type, Size>>::type == Type
*
*   Out-of-range indices (Index >= Size) are diagnosed at
* instantiation via static_assert (C++11+); on C++98/03 the
* specialisation simply omits the ::type member, producing a
* substitution failure at the use site.
*
*   CV-QUALIFIED ARRAYS:
*   The primary tuple_element template ships cv-qualified passthrough
* specialisations per LWG 2762 (already in re_std::utility), so
* tuple_element<I, array<Type, Size> const>::type is
*   tuple_element<I, array<Type, Size>>::type const  ==  Type const,
* picked up automatically.
*
* HOW TO USE
* ----------
*   Include this header for re_std::tuple_element, part of re_std's <array>; it
* needs C++11 or later.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The language level config.hpp finds
* chooses what it declares.
*
*
* requires:  C++11 <--> C++26
* path:      /include/re_std/cpp/array/array_tuple_element.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.05.19
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  tuple_element<I, array>
    -----------------------
2.  std::tuple_element (C++17+)
    ---------------------------
*/

#ifndef RE_STD_ARRAY_TUPLE_ELEMENT_HPP
#define RE_STD_ARRAY_TUPLE_ELEMENT_HPP 1

// floor, for now: below C++11 this header is empty rather than an error
// (README rule 5; re_std omits rather than degrades). The owner's ruling:
// compile at every level first; port to C++98 only where something needs it.
#include "../../config.hpp"  // RE_STD_* configuration
#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
#include <utility>  // tuple_element
// re_std
#include "./array.hpp"                 // array
#include "../tuple/tuple_element.hpp"  // tuple_element


namespace re_std
{


//==============================================================================
// 1.  tuple_element<I, array>
//==============================================================================

// tuple_element<Index, array<Type, Size>>
//   trait: yields Type as ::type. Index must be < Size.
template<std::size_t Index,
         typename Type,
         std::size_t Size>
struct tuple_element<Index, array<Type, Size> >
{
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    static_assert(Index < Size,
        "re_std::tuple_element<I, array<T, N>>: I must be less than N");
#endif

    // type
    //   type: Type: every element of an array has the element type.
    typedef Type type;
};

}  // re_std


//==============================================================================
// 2.  std::tuple_element (C++17+)
//==============================================================================

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

namespace std
{

// tuple_element<_, re_std::array>
//   trait: the same type under std's name, for `auto [a, b] = t;`.
template<size_t   Index,
         typename Type,
         size_t   Size>
struct tuple_element<Index, re_std::array<Type, Size> >
    : re_std::tuple_element<Index, re_std::array<Type, Size> >
{};

}  // std

#endif  // C++17

#endif  // floor, for now


#endif  // RE_STD_ARRAY_TUPLE_ELEMENT_HPP
