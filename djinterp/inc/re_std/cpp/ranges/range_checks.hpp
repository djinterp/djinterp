/*******************************************************************************
* djinterp [re_std]                                             range_checks.hpp
*
* What re_std's ranges ask of a type, at every level:
*   A trait for each concept of <ranges>: from C++20 on it asks the concept, and
* below it asks the same in the ways that C++11 has.
*
* HOW TO USE
* ----------
*   Internal to re_std: include re_std's <ranges> instead.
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
* path:      /inc/re_std/cpp/ranges/range_checks.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_RANGE_CHECKS_HPP
#define RE_STD_RANGES_RANGE_CHECKS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../concepts/concept_traits.hpp"   // is_movable
#include "../iterator/iterator_checks.hpp"  // is_input_iterator and its kin
#include "../type_traits/type_traits.hpp"   // conjunction, is_..., void_t
#include "../utility/declval.hpp"           // declval
#include "./enable_borrowed_range.hpp"      // is_borrowing
#include "./enable_view.hpp"                // is_view_enabled
#include "./iterator_t.hpp"                 // iterator_t
#include "./range_reference_t.hpp"          // range_reference_t
#include "./range_size_t.hpp"               // range_size_t
#include "./range_traits.hpp"               // is_initializer_list
#include "./ranges_access.hpp"              // ranges::data, reserve_hint
#include "./sentinel_t.hpp"                 // sentinel_t

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // re_std
    #include "./range_concepts.hpp"  // the concepts
#endif


namespace re_std
{

namespace internal
{

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    // is_range
    //   trait: whether a type is a range.
    template<typename Type>
    struct is_range
        : integral_constant<bool, ranges::range<Type> >
    {};

    // is_borrowed_range
    //   trait: whether a type is a range whose iterators outlive the call.
    template<typename Type>
    struct is_borrowed_range
        : integral_constant<bool, ranges::borrowed_range<Type> >
    {};

    // is_sized_range
    //   trait: whether a type is a range that says at once how many elements it
    // has.
    template<typename Type>
    struct is_sized_range
        : integral_constant<bool, ranges::sized_range<Type> >
    {};

    // is_approximately_sized_range
    //   trait: whether a type is one that says about how many.
    template<typename Type>
    struct is_approximately_sized_range
        : integral_constant<bool, ranges::approximately_sized_range<Type> >
    {};

    // is_view
    //   trait: whether a type is a view.
    template<typename Type>
    struct is_view
        : integral_constant<bool, ranges::view<Type> >
    {};

    // is_input_range
    //   trait: whether a type is a range that is read.
    template<typename Type>
    struct is_input_range
        : integral_constant<bool, ranges::input_range<Type> >
    {};

    // is_forward_range
    //   trait: whether a type is one that is read more than once.
    template<typename Type>
    struct is_forward_range
        : integral_constant<bool, ranges::forward_range<Type> >
    {};

    // is_bidirectional_range
    //   trait: whether a type is one that is read backwards.
    template<typename Type>
    struct is_bidirectional_range
        : integral_constant<bool, ranges::bidirectional_range<Type> >
    {};

    // is_random_access_range
    //   trait: whether a type is one whose every element is a step away.
    template<typename Type>
    struct is_random_access_range
        : integral_constant<bool, ranges::random_access_range<Type> >
    {};

    // is_contiguous_range
    //   trait: whether a type is one whose elements are in one piece.
    template<typename Type>
    struct is_contiguous_range
        : integral_constant<bool, ranges::contiguous_range<Type> >
    {};

    // is_common_range
    //   trait: whether a type is a range whose begin and end are of one type.
    template<typename Type>
    struct is_common_range
        : integral_constant<bool, ranges::common_range<Type> >
    {};

    // is_viewable_range
    //   trait: whether a type is what views::all makes a view of.
    template<typename Type>
    struct is_viewable_range
        : integral_constant<bool, ranges::viewable_range<Type> >
    {};

    // is_constant_range
    //   trait: whether a type is a range that gives nothing to change.
    template<typename Type>
    struct is_constant_range
        : integral_constant<bool, ranges::constant_range<Type> >
    {};

    // is_output_range
    //   trait: whether a Value is written to a range's elements.
    template<typename Type,
             typename Value>
    struct is_output_range
        : integral_constant<bool, ranges::output_range<Type, Value> >
    {};

#else

    // is_range
    //   trait: whether a type is a range: not here.
    template<typename Type,
             typename = void>
    struct is_range
        : false_type
    {};

    // is_range<Type, void_t<...>>
    //   trait: true.
    template<typename Type>
    struct is_range<Type,
                    void_t<ranges::iterator_t<Type>,
                           ranges::sentinel_t<Type> > >
        : true_type
    {};

    // is_borrowed_range
    //   trait: whether a type is a range whose iterators outlive the call.
    template<typename Type>
    struct is_borrowed_range
        : conjunction<
              is_range<Type>,
              disjunction<
                  is_lvalue_reference<Type>,
                  is_borrowing<typename remove_cvref<Type>::type> > >
    {};

    // is_sized_range
    //   trait: whether a type is a range that says at once how many elements it
    // has: not here.
    template<typename Type,
             typename = void>
    struct is_sized_range
        : false_type
    {};

    // is_sized_range<Type, void_t<...>>
    //   trait: true, for a range.
    template<typename Type>
    struct is_sized_range<Type, void_t<ranges::range_size_t<Type> > >
        : is_range<Type>
    {};

    // is_approximately_sized_range
    //   trait: whether a type is one that says about how many: not here.
    template<typename Type,
             typename = void>
    struct is_approximately_sized_range
        : false_type
    {};

    // is_approximately_sized_range<Type, void_t<...>>
    //   trait: true, for a range.
    template<typename Type>
    struct is_approximately_sized_range<
        Type,
        void_t<decltype(ranges::reserve_hint(re_std::declval<Type&>()))> >
        : is_range<Type>
    {};

    // is_view
    //   trait: whether a type is a view.
    template<typename Type>
    struct is_view
        : conjunction<is_range<Type>,
                      is_movable<Type>,
                      is_view_enabled<Type> >
    {};

    // range_iterator_is
    //   trait: whether a Trait says yes of a range's iterator: no, where Type
    // is no range.
    template<template<typename> class Trait,
             typename                 Type,
             bool                     IsRange = is_range<Type>::value>
    struct range_iterator_is
        : false_type
    {};

    // range_iterator_is<Trait, Type, true>
    //   trait: asks.
    template<template<typename> class Trait,
             typename                 Type>
    struct range_iterator_is<Trait, Type, true>
        : integral_constant<bool, Trait<ranges::iterator_t<Type> >::value>
    {};

    // is_input_range
    //   trait: whether a type is a range that is read.
    template<typename Type>
    struct is_input_range
        : range_iterator_is<is_input_iterator, Type>
    {};

    // is_forward_range
    //   trait: whether a type is one that is read more than once.
    template<typename Type>
    struct is_forward_range
        : range_iterator_is<is_forward_iterator, Type>
    {};

    // is_bidirectional_range
    //   trait: whether a type is one that is read backwards.
    template<typename Type>
    struct is_bidirectional_range
        : range_iterator_is<is_bidirectional_iterator, Type>
    {};

    // is_random_access_range
    //   trait: whether a type is one whose every element is a step away.
    template<typename Type>
    struct is_random_access_range
        : range_iterator_is<is_random_access_iterator, Type>
    {};

    // points_to_elements
    //   trait: whether ranges::data gives a pointer to what a range's iterators
    // give references to: not here.
    template<typename Type,
             typename = void>
    struct points_to_elements
        : false_type
    {};

    // points_to_elements<Type, void_t<...>>
    //   trait: compares the two.
    template<typename Type>
    struct points_to_elements<
        Type,
        void_t<decltype(ranges::data(re_std::declval<Type&>()))> >
        : is_same<decltype(ranges::data(re_std::declval<Type&>())),
                  typename add_pointer<
                      ranges::range_reference_t<Type> >::type>
    {};

    // is_contiguous_range
    //   trait: whether a type is one whose elements are in one piece. Below
    // C++20 an iterator that is no pointer does not say so; the range's data
    // does.
    template<typename Type>
    struct is_contiguous_range
        : conjunction<is_random_access_range<Type>,
                      points_to_elements<Type> >
    {};

    // is_common_range
    //   trait: whether a type is a range whose begin and end are of one type:
    // not here.
    template<typename Type,
             typename = void>
    struct is_common_range
        : false_type
    {};

    // is_common_range<Type, void_t<...>>
    //   trait: compares the two.
    template<typename Type>
    struct is_common_range<Type,
                           void_t<ranges::iterator_t<Type>,
                                  ranges::sentinel_t<Type> > >
        : is_same<ranges::iterator_t<Type>, ranges::sentinel_t<Type> >
    {};

    // is_moved_into_view
    //   trait: whether a range that is no view can be a view's: where it stays,
    // or is moved.
    template<typename Type>
    struct is_moved_into_view
        : disjunction<
              is_lvalue_reference<Type>,
              conjunction<
                  is_movable<typename remove_reference<Type>::type>,
                  negation<is_initializer_list<
                      typename remove_cvref<Type>::type> > > >
    {};

    // is_viewable_range
    //   trait: whether a type is what views::all makes a view of.
    template<typename Type>
    struct is_viewable_range
        : conjunction<
              is_range<Type>,
              typename conditional<
                  is_view<typename remove_cvref<Type>::type>::value,
                  is_constructible<typename remove_cvref<Type>::type, Type>,
                  is_moved_into_view<Type> >::type>
    {};

    // is_constant_of_one
    //   trait: is_constant_iterator, asked with one argument.
    template<typename Iter>
    struct is_constant_of_one
        : is_constant_iterator<Iter>
    {};

    // is_constant_range
    //   trait: whether a type is a range that gives nothing to change.
    template<typename Type>
    struct is_constant_range
        : conjunction<is_input_range<Type>,
                      range_iterator_is<is_constant_of_one, Type> >
    {};

    // is_output_range
    //   trait: whether a Value is written to a range's elements.
    template<typename Type,
             typename Value,
             bool     IsRange = is_range<Type>::value>
    struct is_output_range
        : false_type
    {};

    // is_output_range<Type, Value, true>
    //   trait: asks.
    template<typename Type,
             typename Value>
    struct is_output_range<Type, Value, true>
        : integral_constant<
              bool,
              is_output_iterator<ranges::iterator_t<Type>, Value>::value>
    {};

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

    // is_simple_view
    //   trait: whether a view's iterators are the same where it is const: then
    // one that is made of it needs no others for the two.
    template<typename View,
             bool     IsBoth = ( (is_view<View>::value) &&
                                 (is_range<const View>::value) )>
    struct is_simple_view
        : false_type
    {};

    // is_simple_view<View, true>
    //   trait: compares them.
    template<typename View>
    struct is_simple_view<View, true>
        : conjunction<is_same<ranges::iterator_t<View>,
                              ranges::iterator_t<const View> >,
                      is_same<ranges::sentinel_t<View>,
                              ranges::sentinel_t<const View> > >
    {};

    // maybe_const
    //   type: a const Type, or a Type.
    template<bool     IsConst,
             typename Type>
    using maybe_const = typename conditional<IsConst, const Type, Type>::type;

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_RANGE_CHECKS_HPP
