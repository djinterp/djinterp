/*******************************************************************************
* djinterp [re_std]                                            variant_match.hpp
*
* Which alternative is meant:
*   By a type, where it is there once; and by a value, as std has it since
* C++20 (P0608): the one that overload resolution would call among those that
* take the value without narrowing. A variant<bool, std::string> of "abc" holds
* the string, and a variant<float, long> of an int the long.
*
* HOW TO USE
* ----------
*   Internal to re_std: include re_std's <variant> instead.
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
* path:      /inc/re_std/cpp/variant/variant_match.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_VARIANT_MATCH_HPP
#define RE_STD_VARIANT_MATCH_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../type_traits/type_traits.hpp"  // integral_constant, is_same
#include "../utility/declval.hpp"          // declval
#include "../utility/numbered_types.hpp"   // type_at, place_of_type


namespace re_std
{

namespace internal
{

    // variant_place
    //   trait: the number of the alternative that is Type, where one is and no
    // more: here there is none, and the number is how many Types there are.
    template<typename    Enable,
             typename    Type,
             typename... Types>
    struct variant_place
        : integral_constant<std::size_t, sizeof...(Types)>
    {};

    // variant_place<void_t<...>, Type, Types...>
    //   trait: there is one.
    template<typename    Type,
             typename... Types>
    struct variant_place<void_t<place_of_type<Type, Types...> >,
                         Type,
                         Types...>
        : place_of_type<Type, Types...>
    {};

    // variant_index_of
    //   trait: that number.
    template<typename    Type,
             typename... Types>
    struct variant_index_of
        : variant_place<void, Type, Types...>
    {};

    // variant_has_once
    //   trait: whether there is one.
    template<typename    Type,
             typename... Types>
    struct variant_has_once
        : integral_constant<bool,
                            (variant_index_of<Type, Types...>::value <
                             sizeof...(Types))>
    {};

    // array_of_one
    //   struct: an array of one, which a value makes in braces only where that
    // does not narrow it.
    template<typename Type>
    struct array_of_one
    {
        Type element[1];
    };

    // is_not_narrowed
    //   trait: whether a Given makes a Type in braces. Asked of a number: of
    // anything else the call alone says whether it is made of a Given.
    template<typename Type,
             typename Given,
             bool     IsNumber = is_arithmetic<Type>::value,
             typename = void>
    struct is_not_narrowed
        : integral_constant<bool, !IsNumber>
    {};

    // is_not_narrowed<Type, Given, true, void_t<...>>
    //   trait: true.
    template<typename Type,
             typename Given>
    struct is_not_narrowed<
        Type,
        Given,
        true,
        void_t<decltype(array_of_one<Type>{{ re_std::declval<Given>() }})> >
        : true_type
    {};

    // variant_overload
    //   struct: the function for alternative Index, which takes a Type: where a
    // Given would be narrowed there is none that a call can find.
    template<std::size_t Index,
             typename    Type,
             typename    Given,
             bool        IsOne = is_not_narrowed<Type, Given>::value>
    struct variant_overload
    {
        static void pick();
    };

    // variant_overload<Index, Type, Given, true>
    //   struct: the function, whose result says which it is.
    template<std::size_t Index,
             typename    Type,
             typename    Given>
    struct variant_overload<Index, Type, Given, true>
    {
        static integral_constant<std::size_t, Index> pick(Type);
    };

    // variant_types
    //   struct: the alternatives in one type.
    template<typename... Types>
    struct variant_types
    {};

    // variant_overloads
    //   struct: the functions of Count alternatives from First on: those of
    // one half and of the other, so that none is named more often than a
    // number that is halved until it is one.
    template<typename    Given,
             std::size_t First,
             std::size_t Count,
             typename    Types>
    struct variant_overloads
        : variant_overloads<Given, First, (Count / 2), Types>,
          variant_overloads<Given,
                            (First + (Count / 2)),
                            (Count - (Count / 2)),
                            Types>
    {
        using variant_overloads<Given, First, (Count / 2), Types>::pick;
        using variant_overloads<Given,
                                (First + (Count / 2)),
                                (Count - (Count / 2)),
                                Types>::pick;
    };

    // variant_overloads<Given, First, 0, Types>
    //   struct: that of none, as a variant of no types is asked where its types
    // are to be deduced: one that no value finds.
    template<typename    Given,
             std::size_t First,
             typename    Types>
    struct variant_overloads<Given, First, 0, Types>
    {
        static void pick();
    };

    // variant_overloads<Given, First, 1, variant_types<Types...>>
    //   struct: that of one.
    template<typename    Given,
             std::size_t First,
             typename... Types>
    struct variant_overloads<Given, First, 1, variant_types<Types...> >
        : variant_overload<First,
                           typename type_at<First, Types...>::type,
                           Given>
    {};

    // variant_match_if
    //   trait: the number of the alternative that a Given makes; how many there
    // are where it makes none, or two equally well.
    template<typename    Enable,
             typename    Given,
             typename... Types>
    struct variant_match_if
        : integral_constant<std::size_t, sizeof...(Types)>
    {};

    // variant_match_if<void_t<...>, Given, Types...>
    //   trait: what the call says.
    template<typename    Given,
             typename... Types>
    struct variant_match_if<
        void_t<decltype(variant_overloads<
            Given, 0, sizeof...(Types), variant_types<Types...> >::pick(
            re_std::declval<Given>()))>,
        Given,
        Types...>
        : decltype(variant_overloads<
            Given, 0, sizeof...(Types), variant_types<Types...> >::pick(
              re_std::declval<Given>()))
    {};

    // variant_match
    //   trait: the same.
    template<typename    Given,
             typename... Types>
    struct variant_match
        : variant_match_if<void, Given, Types...>
    {};

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_VARIANT_MATCH_HPP
