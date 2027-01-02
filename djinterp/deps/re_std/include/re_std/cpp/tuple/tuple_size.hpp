/*******************************************************************************
* re_std [tuple]                                                  tuple_size.hpp
*
* tuple_size trait header:
*   Yields the number of elements in a tuple-like type as a
* compile-time `std::size_t`. Forward-declares the primary template
* and provides the partial specialization for `tuple<Types...>` plus
* cv-qualified variants (a defect report - LWG 2762 - clarified that
* tuple_size of cv-qualified tuple-likes should match the unqualified).
*
*     tuple_size<tuple<>>::value                 -> 0
*     tuple_size<tuple<int>>::value              -> 1
*     tuple_size<tuple<int, char>>::value        -> 2
*     tuple_size<const tuple<int, char>>::value  -> 2  (LWG 2762)
*
*   PORTABILITY:
*   Requires variadic templates (C++11+). The trait may be specialized
* by user code for any tuple-like type that supports structured
* bindings.
*
* HOW TO USE
* ----------
*   Include this header for re_std::tuple_size and re_std::tuple_size_v, part of
* re_std's <tuple>.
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
* path:      /include/re_std/cpp/tuple/tuple_size.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.30
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TUPLE_SIZE
    ----------
2.  TUPLE_SIZE_V (C++17+ variable template)
    ---------------------------------------
4.  STD::TUPLE_SIZE (C++17+)
    ------------------------
*/

#ifndef RE_STD_TUPLE_SIZE_HPP
#define RE_STD_TUPLE_SIZE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

// gate: requires variadic templates
#if RE_STD_LANG_HAS_VARIADIC_TEMPLATES

// std
#include <cstddef>  // size_t
#include <utility>  // tuple_size
// re_std
#include "../type_traits/integral_constant.hpp"  // integral_constant
#include "../type_traits/void_t.hpp"             // void_t


namespace re_std
{

// forward declarations
template<typename... Types>
class tuple;  // tuple.hpp's; specializations name it


//==============================================================================
// 1.  TUPLE_SIZE
//==============================================================================

// tuple_size
//   trait: primary template, undefined. User specializations are
// permitted for any tuple-like type.
template<typename Tuple>
struct tuple_size;

// tuple_size<tuple<Types...>>
//   trait: yields sizeof...(Types) for the re_std::tuple specialization.
template<typename... Types>
struct tuple_size<tuple<Types...> >
    : integral_constant<std::size_t, sizeof...(Types)>
{};

namespace internal
{

    // tuple_size_of
    //   trait: the size of a Tuple, for what is const or volatile: here it has
    // none.
    template<typename Tuple,
             typename = void>
    struct tuple_size_of
    {};

    // tuple_size_of<Tuple, void_t<size> >
    //   trait: it has one.
    template<typename Tuple>
    struct tuple_size_of
    <
        Tuple,
        void_t<decltype(tuple_size<Tuple>::value)>
    >
        : integral_constant<std::size_t, tuple_size<Tuple>::value>
    {};

}  // internal

// cv-qualified passthrough specializations (LWG 2762); what has no size has
// none const either, and no error where a template only asks (LWG 2770).

// tuple_size<const Tuple>
//   trait: a const tuple's size is the tuple's.
template<typename Tuple>
struct tuple_size<const Tuple>
    : internal::tuple_size_of<Tuple>
{};

// tuple_size<volatile Tuple>
//   trait: a volatile tuple's size is the tuple's.
template<typename Tuple>
struct tuple_size<volatile Tuple>
    : internal::tuple_size_of<Tuple>
{};

// tuple_size<const volatile Tuple>
//   trait: a const volatile tuple's size is the tuple's.
template<typename Tuple>
struct tuple_size<const volatile Tuple>
    : internal::tuple_size_of<Tuple>
{};


//==============================================================================
// 2.  TUPLE_SIZE_V (C++17+ variable template)
//==============================================================================

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

    // tuple_size_v
    //   variable: convenience for tuple_size<Tuple>::value.
    template<typename Tuple>
    RE_STD_CONSTEXPR std::size_t tuple_size_v = tuple_size<Tuple>::value;

#endif

}  // re_std


//==============================================================================
// 4.  STD::TUPLE_SIZE (C++17+)
//==============================================================================

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

namespace std
{

// tuple_size<re_std::tuple>
//   trait: the same count under std's name, which is where the language looks
// for it: `auto [a, b] = t;`.
template<typename... Types>
struct tuple_size<re_std::tuple<Types...> >
    : re_std::tuple_size<re_std::tuple<Types...> >
{};

}  // std

#endif  // C++17

#endif  // RE_STD_LANG_HAS_VARIADIC_TEMPLATES


#endif  // RE_STD_TUPLE_SIZE_HPP
