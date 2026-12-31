/*******************************************************************************
* re_std [tuple]                                                   tuple_cat.hpp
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
*   For each element of the result it is found out first from which tuple it
* comes and which number it has there. Then all are made at once, each of the
* element it comes from and of nothing in between.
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
* path:      /include/re_std/cpp/tuple/tuple_cat.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.30
*                                                            revised: 2026.12.26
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
#include "../type_traits/enable_if.hpp"          // enable_if
#include "../type_traits/remove_cvref.hpp"       // remove_cvref
#include "../utility/integer_sequence.hpp"       // index_sequence
#include "../utility/make_integer_sequence.hpp"  // make_index_sequence
#include "./tuple.hpp"                           // tuple
#include "./tuple_get.hpp"                       // tuple_pieces, by get
#include "./tuple_param.hpp"                     // tuple_types, tuple_all
#include "./tuple_storage.hpp"                   // tuple_access, tuple_pieces


namespace re_std
{


//==============================================================================
// 1.  INTERNAL HELPERS
//==============================================================================

namespace internal
{

    // tuple_cat_plan
    //   trait: the result's type, and for each of its elements the number of
    // the tuple that it comes from and its own number there. Types, From and At
    // are those that the tuples before have given; Next is the number of the
    // first of the Tuples that are left.
    template<typename    Types,
             typename    From,
             typename    At,
             std::size_t Next,
             typename... Tuples>
    struct tuple_cat_plan;

    // tuple_cat_plan<..., Next>
    //   trait: none is left.
    template<typename...    Types,
             std::size_t... From,
             std::size_t... At,
             std::size_t    Next>
    struct tuple_cat_plan
    <
        tuple_types<Types...>,
        index_sequence<From...>,
        index_sequence<At...>,
        Next
    >
    {
        // type, from, at
        //   type: the result, the tuples' numbers and the elements'.
        typedef tuple<Types...>         type;
        typedef index_sequence<From...> from;
        typedef index_sequence<At...>   at;
    };

    // tuple_cat_step
    //   trait: tuple_cat_plan, where the types and numbers of the elements of
    // the next tuple are known.
    template<typename    Types,
             typename    From,
             typename    At,
             std::size_t Next,
             typename    Added,
             typename    AddedAt,
             typename... Tuples>
    struct tuple_cat_step;

    template<typename...    Types,
             std::size_t... From,
             std::size_t... At,
             std::size_t    Next,
             typename...    Added,
             std::size_t... AddedAt,
             typename...    Tuples>
    struct tuple_cat_step
    <
        tuple_types<Types...>,
        index_sequence<From...>,
        index_sequence<At...>,
        Next,
        tuple_types<Added...>,
        index_sequence<AddedAt...>,
        Tuples...
    >
        : tuple_cat_plan<tuple_types<Types..., Added...>,
                         index_sequence<From..., (AddedAt * 0 + Next)...>,
                         index_sequence<At..., AddedAt...>,
                         Next + 1,
                         Tuples...>
    {};

    // tuple_cat_plan<..., Next, Tuple, Tuples...>
    //   trait: a Tuple is next, whose elements have the types that they have
    // where it is not const.
    template<typename...    Types,
             std::size_t... From,
             std::size_t... At,
             std::size_t    Next,
             typename       Tuple,
             typename...    Tuples>
    struct tuple_cat_plan
    <
        tuple_types<Types...>,
        index_sequence<From...>,
        index_sequence<At...>,
        Next,
        Tuple,
        Tuples...
    >
        : tuple_cat_step<
              tuple_types<Types...>,
              index_sequence<From...>,
              index_sequence<At...>,
              Next,
              typename tuple_pieces<typename remove_cvref<Tuple>::type>::types,
              make_index_sequence<
                  tuple_pieces<typename remove_cvref<Tuple>::type>::size>,
              Tuples...>
    {};

    /**
     * @brief Makes the result where there is no element.
     *
     * @return the empty tuple.
     */
    template<typename    Result,
             typename... Tuples>
    RE_STD_CONSTEXPR
    Result
    tuple_cat_of(
        const tuple<Tuples...>&,
        index_sequence<>,
        index_sequence<>
    )
    {
        return Result();
    }

    /**
     * @brief Makes the result.
     *
     * @param[in] _given  the tuples, as references.
     * @return the result.
     */
    template<typename       Result,
             typename...    Tuples,
             std::size_t... From,
             std::size_t... At>
    RE_STD_CONSTEXPR
    Result
    tuple_cat_of(
        const tuple<Tuples...>& _given,
        index_sequence<From...>,
        index_sequence<At...>
    )
    {
        return Result(
            tuple_pieces<
                typename remove_cvref<
                    typename tuple_element<From, tuple<Tuples...> >::type
                >::type>::template part<At>(
                    static_cast<
                        typename tuple_element<From, tuple<Tuples...> >::type>(
                            tuple_access::element<From>(_given)))...);
    }

}  // internal


//==============================================================================
// 2.  TUPLE_CAT
//==============================================================================

/**
 * @brief Joins tuples, or what stands for them, into one that has all their
 *        elements, each copied, or moved where its tuple is given away.
 *
 * @param[in,out] _tuples  the tuples, forwarded.
 * @return the tuple of all the elements, in order.
 */
template<typename... Tuples,
         typename enable_if<
             internal::tuple_all<
                 internal::tuple_pieces<
                     typename remove_cvref<Tuples>::type>...>::value,
             int>::type = 0>
RE_STD_NODISCARD RE_STD_CONSTEXPR
typename internal::tuple_cat_plan<
    internal::tuple_types<>,
    index_sequence<>,
    index_sequence<>,
    0,
    Tuples...>::type
tuple_cat(
    Tuples&&... _tuples
)
{
    typedef internal::tuple_cat_plan<
        internal::tuple_types<>,
        index_sequence<>,
        index_sequence<>,
        0,
        Tuples...> plan;

    return internal::tuple_cat_of<typename plan::type>(
        tuple<Tuples&&...>(static_cast<Tuples&&>(_tuples)...),
        typename plan::from(),
        typename plan::at());
}

}  // re_std

#endif  // variadic templates && rvalue references


#endif  // RE_STD_TUPLE_CAT_HPP
