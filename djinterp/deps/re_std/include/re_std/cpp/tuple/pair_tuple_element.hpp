/*******************************************************************************
* re_std [tuple]                                          pair_tuple_element.hpp
*
* tuple_element<I, pair> specialisation header:
*   Specialises re_std::tuple_element so that:
*     tuple_element<0, pair<T1, T2> >::type -> T1
*     tuple_element<1, pair<T1, T2> >::type -> T2
*
*   The cv-qualified pass-through specialisations are inherited from
* tuple_element's primary partial specs in tuple/tuple_element.hpp,
* so tuple_element<0, const pair<int, char>>::type resolves to
* `const int`.
*
*   Indices outside {0, 1} are SFINAE-rejected (no matching partial
* specialisation), matching the std behaviour where the trait is
* ill-formed (no `type` member) for out-of-range indices.
*
*   PORTABILITY:
*   Same gate as tuple_element (C++11+ variadic templates).
*
* HOW TO USE
* ----------
*   Include this header for re_std::tuple_element, part of re_std's <tuple>.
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
* path:      /include/re_std/cpp/tuple/pair_tuple_element.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.17
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TUPLE_ELEMENT<I, PAIR>
    ----------------------
*/

#ifndef RE_STD_TUPLE_PAIR_TUPLE_ELEMENT_HPP
#define RE_STD_TUPLE_PAIR_TUPLE_ELEMENT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_HAS_VARIADIC_TEMPLATES

// std
#include <cstddef>  // size_t
// re_std
#include "../utility/pair.hpp"  // pair
#include "tuple_element.hpp"    // tuple_element


namespace re_std
{


//==============================================================================
// 1.  TUPLE_ELEMENT<I, PAIR>
//==============================================================================

// tuple_element<0, pair<T1, T2> >
//   trait: element 0 of a pair: T1.
template<typename T1,
         typename T2>
struct tuple_element<0, pair<T1, T2> >
{
    // type
    //   type: T1.
    typedef T1 type;
};

// tuple_element<1, pair<T1, T2> >
//   trait: element 1 of a pair: T2.
template<typename T1,
         typename T2>
struct tuple_element<1, pair<T1, T2> >
{
    // type
    //   type: T2.
    typedef T2 type;
};

}  // re_std

#endif  // RE_STD_LANG_HAS_VARIADIC_TEMPLATES


#endif  // RE_STD_TUPLE_PAIR_TUPLE_ELEMENT_HPP
