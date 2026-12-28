/*******************************************************************************
* djinterp [re_std]                               indirectly_readable_traits.hpp
*
* indirectly_readable_traits:
*   The type of the value that something refers to: a pointer's is what it
* points to, an array's its element, and a class may name its value_type or its
* element_type; one that names two different ones has none. const and volatile
* are left off. A program may specialize the trait for a type of its own.
*
*   iter_value_t.hpp is what an iterator's is.
*
* HOW TO USE
* ----------
*   Include this header for re_std::indirectly_readable_traits, part of re_std's
* <iterator>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/iterator/indirectly_readable_traits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_ITERATOR_INDIRECTLY_READABLE_TRAITS_HPP
#define RE_STD_ITERATOR_INDIRECTLY_READABLE_TRAITS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <iterator>  // indirectly_readable_traits, for what a program told std
// re_std
#include "../type_traits/type_traits.hpp"  // is_array, is_object, is_same,
                                           // remove_cv, remove_extent, void_t


namespace re_std
{

namespace internal
{

    // value_if_object
    //   trait: Type as a value type, where it is an object's: not here.
    template<typename Type,
             bool     IsObject = is_object<Type>::value>
    struct value_if_object
    {};

    // value_if_object<Type, true>
    //   trait: without const and volatile.
    template<typename Type>
    struct value_if_object<Type, true>
    {
        // value_type
        //   type: Type without const and volatile.
        typedef typename remove_cv<Type>::type value_type;
    };

    // names_value_type
    //   trait: whether a class names its value_type: not here.
    template<typename Type,
             typename = void>
    struct names_value_type
        : false_type
    {};

    // names_value_type<Type, void_t<...>>
    //   trait: true.
    template<typename Type>
    struct names_value_type<Type, void_t<typename Type::value_type> >
        : true_type
    {};

    // names_element_type
    //   trait: whether a class names its element_type: not here.
    template<typename Type,
             typename = void>
    struct names_element_type
        : false_type
    {};

    // names_element_type<Type, void_t<...>>
    //   trait: true.
    template<typename Type>
    struct names_element_type<Type, void_t<typename Type::element_type> >
        : true_type
    {};

    // value_told_std
    //   trait: the value type of a type that names none: what a program told
    // std's trait of it, if there is that.
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    template<typename Type>
    struct value_told_std
        : std::indirectly_readable_traits<Type>
    {};
#else
    template<typename Type>
    struct value_told_std
    {};
#endif

    // value_named
    //   trait: the value type that a class names, by either name: none here.
    template<typename Type,
             bool     HasValue   = names_value_type<Type>::value,
             bool     HasElement = names_element_type<Type>::value>
    struct value_named
        : value_told_std<Type>
    {};

    // value_named<Type, true, false>
    //   trait: its value_type.
    template<typename Type>
    struct value_named<Type, true, false>
        : value_if_object<typename Type::value_type>
    {};

    // value_named<Type, false, true>
    //   trait: its element_type.
    template<typename Type>
    struct value_named<Type, false, true>
        : value_if_object<typename Type::element_type>
    {};

    // value_if_same
    //   trait: none, of two types that differ.
    template<typename Value,
             typename Element,
             bool     IsSame>
    struct value_if_same
    {};

    // value_if_same<Value, Element, true>
    //   trait: the one that both are.
    template<typename Value,
             typename Element>
    struct value_if_same<Value, Element, true>
        : value_if_object<Value>
    {};

    // value_named<Type, true, true>
    //   trait: the one type that both names stand for, const and volatile
    // aside.
    template<typename Type>
    struct value_named<Type, true, true>
        : value_if_same<
              typename Type::value_type,
              typename Type::element_type,
              is_same<
                  typename remove_cv<typename Type::value_type>::type,
                  typename remove_cv<typename Type::element_type>::type
              >::value>
    {};

    // value_or_element
    //   trait: that of a class or, below, of an array.
    template<typename Type,
             bool     IsArray = is_array<Type>::value>
    struct value_or_element
        : value_named<Type>
    {};

    // value_or_element<Type, true>
    //   trait: the array's element.
    template<typename Type>
    struct value_or_element<Type, true>
    {
        // value_type
        //   type: the element, without const and volatile.
        typedef typename remove_cv<
            typename remove_extent<Type>::type>::type value_type;
    };

}  // internal

// indirectly_readable_traits
//   trait: the value_type of what a type refers to, if it has one.
template<typename Type>
struct indirectly_readable_traits
    : internal::value_or_element<Type>
{};

// indirectly_readable_traits<Type*>
//   trait: a pointer's.
template<typename Type>
struct indirectly_readable_traits<Type*>
    : internal::value_if_object<Type>
{};

// indirectly_readable_traits<const Type>
//   trait: Type's.
template<typename Type>
struct indirectly_readable_traits<const Type>
    : indirectly_readable_traits<Type>
{};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_INDIRECTLY_READABLE_TRAITS_HPP
