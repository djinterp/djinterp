/*******************************************************************************
* djinterp [re_std]                                           numbered_types.hpp
*
* A list of types under their numbers:
*   The type that has a number, and the number of a type that is there once,
* each in one step however long the list is: overload resolution finds the base
* of that number, or of that type, among bases made once for the whole list.
*
* HOW TO USE
* ----------
*   Internal to re_std: include re_std's <tuple> or <variant> instead.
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
* path:      /inc/re_std/cpp/utility/numbered_types.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_UTILITY_NUMBERED_TYPES_HPP
#define RE_STD_UTILITY_NUMBERED_TYPES_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../type_traits/integral_constant.hpp"  // integral_constant
#include "../type_traits/type_identity.hpp"      // type_identity
#include "./make_integer_sequence.hpp"           // make_index_sequence


namespace re_std
{

namespace internal
{

    // numbered_type
    //   struct: a type of a list, under its number.
    template<std::size_t At,
             typename    Type>
    struct numbered_type
    {};

    // numbered_types
    //   struct: all of the list, whose numbers are Indices.
    template<typename    Indices,
             typename... Types>
    struct numbered_types;

    // numbered_types<index_sequence<At...>, Types...>
    //   struct: one base for each.
    template<std::size_t... At,
             typename...    Types>
    struct numbered_types<index_sequence<At...>, Types...>
        : numbered_type<At, Types>...
    {};

    /**
     * @brief Declared only, for decltype: the type that has a number, found as
     *        the base that takes the pointer.
     *
     * @return the type, in a type_identity.
     */
    template<std::size_t At,
             typename    Type>
    type_identity<Type>
    type_numbered(
        const numbered_type<At, Type>*
    );

    /**
     * @brief Declared only, for decltype: the number under which a list has a
     *        type once.
     *
     * @return the number, as a type.
     */
    template<typename    Type,
             std::size_t At>
    integral_constant<std::size_t, At>
    number_of_type(
        const numbered_type<At, Type>*
    );

    // type_at_if
    //   trait: the type that has the number At, where there is one: here there
    // is none.
    template<bool        IsThere,
             std::size_t At,
             typename... Types>
    struct type_at_if
    {};

    // type_at_if<true, At, Types...>
    //   trait: there is.
    template<std::size_t At,
             typename... Types>
    struct type_at_if<true, At, Types...>
        : decltype(internal::type_numbered<At>(
              static_cast<
                  const numbered_types<make_index_sequence<sizeof...(Types)>,
                                       Types...>*>(nullptr)))
    {};

    // type_at
    //   trait: the type of a list that has the number At; without a type where
    // the list is not as long.
    template<std::size_t At,
             typename... Types>
    struct type_at
        : type_at_if<(At < sizeof...(Types)), At, Types...>
    {};

    // place_of_type
    //   type: the number of the one of Types that is Type; there is no such
    // type where none is, or more than one.
    template<typename    Type,
             typename... Types>
    using place_of_type = decltype(internal::number_of_type<Type>(
        static_cast<
            const numbered_types<make_index_sequence<sizeof...(Types)>,
                                 Types...>*>(nullptr)));

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_UTILITY_NUMBERED_TYPES_HPP
