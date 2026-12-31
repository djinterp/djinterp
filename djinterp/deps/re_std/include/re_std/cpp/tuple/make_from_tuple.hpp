/*******************************************************************************
* re_std [tuple]                                             make_from_tuple.hpp
*
* make_from_tuple function header:
*   Constructs an object of type T using the elements of a tuple-like
* object as constructor arguments. C++17 standard library function,
* shimmed to C++11+.
*
*     struct point { point(int, int, int); };
*     auto p = make_from_tuple<point>(make_tuple(1, 2, 3));
*     // equivalent to: point p(1, 2, 3);
*
*   PORTABILITY:
*   Requires variadic templates and rvalue references (C++11+).
*
* HOW TO USE
* ----------
*   Include this header for re_std::make_from_tuple, part of re_std's <tuple>.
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
* path:      /include/re_std/cpp/tuple/make_from_tuple.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.30
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MAKE_FROM_TUPLE
    ---------------
*/

#ifndef RE_STD_TUPLE_MAKE_FROM_TUPLE_HPP
#define RE_STD_TUPLE_MAKE_FROM_TUPLE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if ( RE_STD_LANG_HAS_VARIADIC_TEMPLATES &&                            \
      RE_STD_LANG_HAS_RVALUE_REFERENCES )

// std
#include <cstddef>  // size_t
// re_std
#include "../type_traits/enable_if.hpp"          // enable_if
#include "../type_traits/is_constructible.hpp"   // is_constructible
#include "../type_traits/is_nothrow_constructible.hpp"  // the trait
#include "../type_traits/negation.hpp"           // negation
#include "../type_traits/remove_cvref.hpp"       // remove_cvref
#include "../utility/declval.hpp"                // declval
#include "../utility/forward.hpp"                // forward
#include "../utility/integer_sequence.hpp"       // index_sequence
#include "../utility/make_integer_sequence.hpp"  // make_index_sequence
#include "../utility/pair_param.hpp"             // internal::member_dangles
#include "./tuple.hpp"                           // tuple
#include "./tuple_get.hpp"                       // tuple_pieces, by get
#include "./tuple_param.hpp"                     // internal::tuple_all
#include "./tuple_storage.hpp"                   // internal::tuple_pieces


namespace re_std
{


//==============================================================================
// 1.  MAKE_FROM_TUPLE
//==============================================================================

namespace internal
{

    // makes_from_tuple
    //   trait: whether a Type can be made of the elements of a Tuple&&.
    template<typename Type,
             typename Tuple,
             typename Indices = make_index_sequence<
                 tuple_pieces<typename remove_cvref<Tuple>::type>::size> >
    struct makes_from_tuple;

    template<typename       Type,
             typename       Tuple,
             std::size_t... At>
    struct makes_from_tuple<Type, Tuple, index_sequence<At...> >
        : is_constructible<
              Type,
              decltype(tuple_pieces<typename remove_cvref<Tuple>::type>::
                           template part<At>(re_std::declval<Tuple>()))...>
    {
        // nothrow
        //   constant: whether that throws nothing.
        static const bool nothrow =
            is_nothrow_constructible<
                Type,
                decltype(tuple_pieces<typename remove_cvref<Tuple>::type>::
                             template part<At>(
                                 re_std::declval<Tuple>()))...>::value;

        // dangles
        //   constant: whether the only element would be made into something
        // else for a Type that is a reference, and be gone at once.
        static const bool dangles =
            ( (sizeof...(At) == 1) &&
              (!tuple_all<
                    negation<
                        member_dangles<
                            Type,
                            decltype(tuple_pieces<
                                typename remove_cvref<Tuple>::type>::
                                    template part<At>(
                                        re_std::declval<Tuple>()))> >...
                >::value) );
    };

    /**
     * @brief Makes a Type of nothing: the tuple has no elements.
     *
     * @return the object.
     */
    template<typename Type,
             typename Tuple>
    RE_STD_CONSTEXPR
    Type
    make_from_tuple_impl(
        Tuple&&,
        index_sequence<>
    )
    {
        return Type();
    }

    /**
     * @brief Makes a Type of the elements of a tuple.
     *
     * @param[in,out] _t  the tuple, forwarded.
     * @return the object.
     */
    template<typename       Type,
             typename       Tuple,
             std::size_t... At>
    RE_STD_CONSTEXPR
    Type
    make_from_tuple_impl(
        Tuple&& _t,
        index_sequence<At...>
    )
    {
        return Type(tuple_pieces<typename remove_cvref<Tuple>::type>::
            template part<At>(re_std::forward<Tuple>(_t))...);
    }

}  // internal

/**
 * @brief Makes a Type of the elements of a tuple, or of what stands for one, as
 *        constructor arguments (C++17). It is there only where they make one.
 *
 * @note    noexcept where making it throws nothing, which std leaves open.
 *
 * @param[in,out] _t  the tuple, forwarded; its elements go as it does.
 * @return the object.
 */
template<typename Type,
         typename Tuple,
         typename enable_if<
             internal::makes_from_tuple<Type, Tuple>::value,
             int>::type = 0>
RE_STD_NODISCARD RE_STD_CONSTEXPR
Type
make_from_tuple(
    Tuple&& _t
) noexcept(internal::makes_from_tuple<Type, Tuple>::nothrow)
{
    RE_STD_STATIC_ASSERT(
        (!internal::makes_from_tuple<Type, Tuple>::dangles),
        "re_std::make_from_tuple: the reference would be to what is gone");

    return internal::make_from_tuple_impl<Type>(
        re_std::forward<Tuple>(_t),
        make_index_sequence<
            internal::tuple_pieces<
                typename remove_cvref<Tuple>::type>::size>());
}

}  // re_std

#endif  // variadic templates && rvalue references


#endif  // RE_STD_TUPLE_MAKE_FROM_TUPLE_HPP
