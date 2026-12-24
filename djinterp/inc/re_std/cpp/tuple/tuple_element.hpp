/*******************************************************************************
* djinterp [re_std]                                            tuple_element.hpp
*
* tuple_element trait header:
*   Yields the type of the I-th element of a tuple-like type. Per
* [tuple.helper]:
*   - tuple_element<I, tuple<T0, T1, ...>>::type -> Ti
*   - tuple_element<I, const tuple<...>>::type   -> const Ti  (LWG 2762)
*
*     tuple_element<0, tuple<int, char> >::type        -> int
*     tuple_element<1, tuple<int, char> >::type        -> char
*     tuple_element<0, const tuple<int, char> >::type  -> const int
*
*   IMPLEMENTATION NOTE:
*   The recursive partial-specialization approach used here yields a
* compile-time error (no member `type`) if I is out of range. This
* matches the standard's "Mandates" clause.
*
*   PORTABILITY:
*   Requires variadic templates (C++11+).
*
* HOW TO USE
* ----------
*   Include this header for re_std::tuple_element and re_std::tuple_element_t,
* part of re_std's <tuple>.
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
* path:      /inc/re_std/cpp/tuple/tuple_element.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.30
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TUPLE_ELEMENT
    -------------
2.  TUPLE_ELEMENT_T (C++14+ alias)
    ------------------------------
4.  STD::TUPLE_ELEMENT (C++17+)
    ---------------------------
*/

#ifndef RE_STD_TUPLE_ELEMENT_HPP
#define RE_STD_TUPLE_ELEMENT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

// gate: requires variadic templates
#if RE_STD_LANG_HAS_VARIADIC_TEMPLATES

// std
#include <cstddef>  // size_t
#include <utility>  // tuple_element
// re_std
#include "../type_traits/add_const.hpp"     // add_const
#include "../type_traits/add_volatile.hpp"  // add_volatile
#include "../type_traits/add_cv.hpp"        // add_cv


namespace re_std
{

// forward declarations
template<typename... Types>
class tuple;  // tuple.hpp's; specializations name it


//==============================================================================
// 1.  TUPLE_ELEMENT
//==============================================================================

// tuple_element
//   trait: primary template, undefined.
template<std::size_t I,
         typename Tuple>
struct tuple_element;

// tuple_element<0, tuple<Head, Tail...>>
//   trait: head case yields the head type.
template<typename Head,
         typename... Tail>
struct tuple_element<0, tuple<Head, Tail...> >
{
    // type
    //   type: Head.
    typedef Head type;
};

// tuple_element<I, tuple<Head, Tail...>>
//   trait: recursive case strips one element and decrements the index.
template<std::size_t I,
         typename Head,
         typename... Tail>
struct tuple_element<I, tuple<Head, Tail...> >
    : tuple_element<I - 1, tuple<Tail...> >
{};

// cv-qualified passthrough specializations (LWG 2762): the resulting
// element type carries the tuple's cv-qualification.

// tuple_element<I, const Tuple>
//   trait: an element of a const tuple is const.
template<std::size_t I,
         typename Tuple>
struct tuple_element<I, const Tuple>
{
    // type
    //   type: the element's type, made const.
    typedef typename add_const<
                typename tuple_element<I, Tuple>::type
            >::type type;
};

// tuple_element<I, volatile Tuple>
//   trait: an element of a volatile tuple is volatile.
template<std::size_t I,
         typename Tuple>
struct tuple_element<I, volatile Tuple>
{
    // type
    //   type: the element's type, made volatile.
    typedef typename add_volatile<
                typename tuple_element<I, Tuple>::type
            >::type type;
};

// tuple_element<I, const volatile Tuple>
//   trait: an element of a const volatile tuple is const volatile.
template<std::size_t I,
         typename Tuple>
struct tuple_element<I, const volatile Tuple>
{
    // type
    //   type: the element's type, made const volatile.
    typedef typename add_cv<
                typename tuple_element<I, Tuple>::type
            >::type type;
};


//==============================================================================
// 2.  TUPLE_ELEMENT_T (C++14+ alias)
//==============================================================================

#if RE_STD_LANG_HAS_ALIAS_TEMPLATES

    // tuple_element_t
    //   alias: convenience alias for tuple_element<I, Tuple>::type.
    template<std::size_t I,
             typename Tuple>
    using tuple_element_t = typename tuple_element<I, Tuple>::type;

#endif

}  // re_std


//==============================================================================
// 4.  STD::TUPLE_ELEMENT (C++17+)
//==============================================================================

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

namespace std
{

// tuple_element<_, re_std::tuple>
//   trait: the same type under std's name, for `auto [a, b] = t;`.
template<size_t I,
         typename... Types>
struct tuple_element<I, re_std::tuple<Types...> >
    : re_std::tuple_element<I, re_std::tuple<Types...> >
{};

}  // std

#endif  // C++17

#endif  // RE_STD_LANG_HAS_VARIADIC_TEMPLATES


#endif  // RE_STD_TUPLE_ELEMENT_HPP
