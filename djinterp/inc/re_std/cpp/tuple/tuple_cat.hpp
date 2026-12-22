/*******************************************************************************
* djinterp [re_std]                                                tuple_cat.hpp
*
* tuple_cat factory header:
*   Concatenates any number of tuple-like objects into a single tuple
* whose element types are the concatenation of the input element type
* sequences.
*
*     tuple_cat(make_tuple(1, 'a'),
*               make_tuple(3.14, "x"))
*       -> tuple<int, char, double, const char*>
*
*   IMPLEMENTATION:
*   Uses re_std::index_sequence / make_index_sequence from <utility>,
* shared with apply, to_array and make_from_tuple rather than kept
* private to this header.
* The recursive cat reduces the variadic input to two tuples at a
* time and dispatches to a make_from_indices that gathers all
* elements into a single new tuple.
*
*   PORTABILITY:
*   Requires variadic templates and rvalue references (C++11+).
*
* HOW TO USE
* ----------
*   Include this header for re_std::tuple_cat, part of re_std's <tuple>.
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
* path:      /inc/re_std/cpp/tuple/tuple_cat.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.30
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL HELPERS
    ----------------
2.  TUPLE_CAT
    ---------
*/

#ifndef RE_STD_TUPLE_CAT_HPP
#define RE_STD_TUPLE_CAT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if ( RE_STD_LANG_HAS_VARIADIC_TEMPLATES &&                            \
      RE_STD_LANG_HAS_RVALUE_REFERENCES )

// std
#include <cstddef>  // size_t
// re_std
#include "./tuple.hpp"                           // tuple
#include "../utility/integer_sequence.hpp"       // index_sequence
#include "../utility/make_integer_sequence.hpp"  // make_index_sequence
#include "./tuple_size.hpp"                      // tuple_size
#include "./tuple_element.hpp"                   // tuple_element
#include "./tuple_get.hpp"                       // get
#include "../type_traits/decay.hpp"              // decay
#include "../type_traits/remove_reference.hpp"   // remove_reference


namespace re_std
{


//==============================================================================
// 1.  INTERNAL HELPERS
//==============================================================================
// the private index_seq / make_index_seq pair that used to live here has
// been retired in favour of re_std::index_sequence and
// re_std::make_index_sequence from <utility> (completed 2026-08-25).
// The public versions are linear-depth rather than the O(N) recursion
// this header carried, and sharing them means apply, to_array, make_from_tuple
// and tuple_cat all instantiate the SAME specialisations instead of four
// mutually incompatible copies.

namespace internal
{

    /**
     * @brief Makes a fresh tuple of _t's elements, one per index of the pack.
     *
     * @param[in] _t  the tuple-like value, forwarded.
     * @return tuple<tuple_element_t<Is, Tup>...>(get<Is>(_t)...).
     */
    template<typename Tup,
             std::size_t... Is>
    RE_STD_CONSTEXPR
    tuple<typename tuple_element<Is,
              typename remove_reference<Tup>::type>::type...>
    build_indexed_tuple(
        Tup&& _t,
        re_std::index_sequence<Is...>
    )
    {
        return tuple<typename tuple_element<Is,
                  typename remove_reference<Tup>::type>::type...>(
            get<Is>(static_cast<Tup&&>(_t))...);
    }

    /**
     * @brief Concatenates two tuples, given an index pack for each: the result
     *        takes _a's elements, then _b's.
     *
     * @param[in] _a  the first tuple, forwarded.
     * @param[in] _b  the second tuple, forwarded.
     * @return the tuple of _a's elements then _b's.
     */
    template<typename A,
             typename B,
             std::size_t... IA,
             std::size_t... IB>
    RE_STD_CONSTEXPR
    tuple<
        typename tuple_element<IA,
            typename remove_reference<A>::type>::type...,
        typename tuple_element<IB,
            typename remove_reference<B>::type>::type...>
    tuple_cat_impl_2(
        A&& _a,
        B&& _b,
        re_std::index_sequence<IA...>,
        re_std::index_sequence<IB...>
    )
    {
        return tuple<
            typename tuple_element<IA,
                typename remove_reference<A>::type>::type...,
            typename tuple_element<IB,
                typename remove_reference<B>::type>::type...>(
            get<IA>(static_cast<A&&>(_a))...,
            get<IB>(static_cast<B&&>(_b))...);
    }

}  // internal


//==============================================================================
// 2.  TUPLE_CAT
//==============================================================================

/**
 * @brief Concatenates no tuples.
 *
 * @return tuple<>().
 */
RE_STD_INLINE RE_STD_CONSTEXPR
tuple<>
tuple_cat() RE_STD_NOEXCEPT
{
    return tuple<>();
}

/**
 * @brief Concatenates one tuple: a fresh tuple of its elements, their types
 *        decayed as the standard says.
 *
 * @param[in] _a  the tuple, forwarded.
 * @return the new tuple.
 */
template<typename A>
RE_STD_CONSTEXPR
auto
tuple_cat(
    A&& _a
) -> decltype(internal::build_indexed_tuple(
                  static_cast<A&&>(_a),
                  re_std::make_index_sequence<
                      tuple_size<typename remove_reference<A>::type>::value
                  >()))
{
    return internal::build_indexed_tuple(
        static_cast<A&&>(_a),
        re_std::make_index_sequence<
            tuple_size<typename remove_reference<A>::type>::value
        >());
}

/**
 * @brief Concatenates two tuples.
 *
 * @param[in] _a  the first tuple, forwarded.
 * @param[in] _b  the second tuple, forwarded.
 * @return the tuple of _a's elements then _b's.
 */
template<typename A,
         typename B>
RE_STD_CONSTEXPR
auto
tuple_cat(
    A&& _a,
    B&& _b
) -> decltype(internal::tuple_cat_impl_2(
                  static_cast<A&&>(_a),
                  static_cast<B&&>(_b),
                  re_std::make_index_sequence<
                      tuple_size<typename remove_reference<A>::type>::value
                  >(),
                  re_std::make_index_sequence<
                      tuple_size<typename remove_reference<B>::type>::value
                  >()))
{
    return internal::tuple_cat_impl_2(
        static_cast<A&&>(_a),
        static_cast<B&&>(_b),
        re_std::make_index_sequence<
            tuple_size<typename remove_reference<A>::type>::value
        >(),
        re_std::make_index_sequence<
            tuple_size<typename remove_reference<B>::type>::value
        >());
}

/**
 * @brief Concatenates three or more tuples, two at a time.
 *
 * @note    A named third parameter, not (a, b, rest...): that shape also
 *          matched two arguments, so the tuple_cat in its own trailing return
 *          type picked it again and recursed to the instantiation limit.
 *          Needing a third argument removes it from two-argument calls, so the
 *          reduction ends on the overload above.
 *
 * @param[in] _a     the first tuple, forwarded.
 * @param[in] _b     the second tuple, forwarded.
 * @param[in] _c     the third tuple, forwarded.
 * @param[in] _rest  the others, forwarded.
 * @return the tuple of every element, in order.
 */
template<typename A,
         typename B,
         typename C,
         typename... Rest>
RE_STD_CONSTEXPR
auto
tuple_cat(
    A&&       _a,
    B&&       _b,
    C&&       _c,
    Rest&&... _rest
) -> decltype(tuple_cat(tuple_cat(static_cast<A&&>(_a),
                                  static_cast<B&&>(_b)),
                        static_cast<C&&>(_c),
                        static_cast<Rest&&>(_rest)...))
{
    return tuple_cat(tuple_cat(static_cast<A&&>(_a),
                               static_cast<B&&>(_b)),
                     static_cast<C&&>(_c),
                     static_cast<Rest&&>(_rest)...);
}

}  // re_std

#endif  // variadic templates && rvalue references


#endif  // RE_STD_TUPLE_CAT_HPP
