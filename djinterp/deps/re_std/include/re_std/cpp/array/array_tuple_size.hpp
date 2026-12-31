/*******************************************************************************
* re_std [array]                                            array_tuple_size.hpp
*
* array tuple_size specialization header:
*   Specialises re_std::tuple_size for array<Type, Size>:
*
*     tuple_size<array<Type, Size>>::value == Size
*
*   Together with array_tuple_element.hpp and array_get.hpp this
* makes array<Type, Size> a tuple-like type — usable with
* structured bindings (C++17+) and the apply / make_from_tuple
* machinery in <tuple>.
*
*   CV-QUALIFIED ARRAYS:
*   The primary tuple_size template ships cv-qualified passthrough
* specialisations per LWG 2762 (already in re_std::utility). They
* automatically forward cv-qualified array<...> to the unqualified
* specialisation here — no extra work needed.
*
* HOW TO USE
* ----------
*   Include this header for re_std::tuple_size, part of re_std's <array>; it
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
* path:      /include/re_std/cpp/array/array_tuple_size.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.05.19
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  tuple_size<array>
    -----------------
2.  std::tuple_size (C++17+)
    ------------------------
*/

#ifndef RE_STD_ARRAY_TUPLE_SIZE_HPP
#define RE_STD_ARRAY_TUPLE_SIZE_HPP 1

// floor, for now: below C++11 this header is empty rather than an error
// (README rule 5; re_std omits rather than degrades). The owner's ruling:
// compile at every level first; port to C++98 only where something needs it.
#include "../../config.hpp"  // RE_STD_* configuration
#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
#include <utility>  // tuple_size
// re_std
#include "./array.hpp"              // array
#include "../tuple/tuple_size.hpp"  // tuple_size


namespace re_std
{


//==============================================================================
// 1.  tuple_size<array>
//==============================================================================

// tuple_size<array<Type, Size>>
//   trait: yields Size as a std::size_t integral_constant.
template<typename Type,
         std::size_t Size>
struct tuple_size<array<Type, Size> >
    : re_std::integral_constant<std::size_t, Size>
{};

}  // re_std


//==============================================================================
// 2.  std::tuple_size (C++17+)
//==============================================================================

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

namespace std
{

// tuple_size<re_std::array>
//   trait: the same count under std's name, which is where the language looks
// for it: `auto [a, b] = t;`.
template<typename Type,
         size_t Size>
struct tuple_size<re_std::array<Type, Size> >
    : re_std::tuple_size<re_std::array<Type, Size> >
{};

}  // std

#endif  // C++17

#endif  // floor, for now


#endif  // RE_STD_ARRAY_TUPLE_SIZE_HPP
