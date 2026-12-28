/*******************************************************************************
* djinterp [re_std]                                           range_concepts.hpp
*
* The concepts of ranges:
*   range, borrowed_range, sized_range, approximately_sized_range, view;
* output_, input_, forward_, bidirectional_, random_access_ and
* contiguous_range; common_range, viewable_range and constant_range, as std has
* them, in ranges::.
*   The class templates of these names in re_std::, range<T>::value and so on,
* are there from C++11, each in a header of its own.
*
* HOW TO USE
* ----------
*   Include this header for the concepts of re_std's <ranges>; they need
* C++20.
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
* requires:  C++20 <--> C++26
* path:      /inc/re_std/cpp/ranges/range_concepts.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT EVERY RANGE HAS
    --------------------
2.  BY THEIR ITERATORS
    ------------------
*/

#ifndef RE_STD_RANGES_RANGE_CONCEPTS_HPP
#define RE_STD_RANGES_RANGE_CONCEPTS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

// re_std
#include "../concepts/constructible_from.hpp"  // constructible_from
#include "../concepts/movable.hpp"             // movable
#include "../concepts/same_as.hpp"             // same_as
#include "../iterator/iterator_concepts.hpp"   // input_iterator and its kin
#include "../type_traits/type_traits.hpp"      // is_..., remove_cvref_t
#include "./enable_borrowed_range.hpp"         // enable_borrowed_range
#include "./enable_view.hpp"                   // enable_view
#include "./iterator_t.hpp"                    // iterator_t
#include "./range_reference_t.hpp"             // range_reference_t
#include "./range_traits.hpp"                  // is_initializer_list
#include "./ranges_access.hpp"                 // ranges::begin, end, size
#include "./sentinel_t.hpp"                    // sentinel_t


namespace re_std
{

namespace ranges
{


//==============================================================================
// 1.  WHAT EVERY RANGE HAS
//==============================================================================

    // range
    //   concept: what has a begin and an end.
    template<typename Type>
    concept range = requires(Type& _range)
    {
        ranges::begin(_range);
        ranges::end(_range);
    };

    // borrowed_range
    //   concept: a range whose iterators are good for longer than the call that
    // it is given to.
    template<typename Type>
    concept borrowed_range =
        ( range<Type> &&
          ( (is_lvalue_reference<Type>::value) ||
            (enable_borrowed_range<remove_cvref_t<Type> >) ) );

    // sized_range
    //   concept: a range that says at once how many elements it has.
    template<typename Type>
    concept sized_range =
        range<Type>                             &&
        requires(Type& _range) { ranges::size(_range); };

    // approximately_sized_range
    //   concept: a range that says at once about how many it has.
    template<typename Type>
    concept approximately_sized_range =
        range<Type>                             &&
        requires(Type& _range) { ranges::reserve_hint(_range); };

    // view
    //   concept: a range that is moved in no time, and says that it is one.
    template<typename Type>
    concept view =
        range<Type>                             &&
        movable<Type>                           &&
        enable_view<Type>;


//==============================================================================
// 2.  BY THEIR ITERATORS
//==============================================================================

    // output_range
    //   concept: a range whose elements a Value is written to.
    template<typename Type,
             typename Value>
    concept output_range =
        range<Type>                             &&
        output_iterator<iterator_t<Type>, Value>;

    // input_range
    //   concept: a range whose elements are read.
    template<typename Type>
    concept input_range =
        range<Type>                             &&
        input_iterator<iterator_t<Type> >;

    // forward_range
    //   concept: one that is gone through as often as one likes.
    template<typename Type>
    concept forward_range =
        input_range<Type>                       &&
        forward_iterator<iterator_t<Type> >;

    // bidirectional_range
    //   concept: one that is gone through backwards too.
    template<typename Type>
    concept bidirectional_range =
        forward_range<Type>                     &&
        bidirectional_iterator<iterator_t<Type> >;

    // random_access_range
    //   concept: one whose every element is a step away.
    template<typename Type>
    concept random_access_range =
        bidirectional_range<Type>               &&
        random_access_iterator<iterator_t<Type> >;

    // contiguous_range
    //   concept: one whose elements are in one piece.
    template<typename Type>
    concept contiguous_range =
        random_access_range<Type>               &&
        contiguous_iterator<iterator_t<Type> >  &&
        requires(Type& _range)
        {
            { ranges::data(_range) } ->
                same_as<add_pointer_t<range_reference_t<Type> > >;
        };

    // common_range
    //   concept: one whose begin and end are of one type.
    template<typename Type>
    concept common_range =
        range<Type>                             &&
        same_as<iterator_t<Type>, sentinel_t<Type> >;

    // viewable_range
    //   concept: what views::all makes a view of: a view that is copied, or
    // moved where it is an rvalue; and any other range that stays where it is,
    // or that can be moved into the view.
    template<typename Type>
    concept viewable_range =
        range<Type>                             &&
        ( ( view<remove_cvref_t<Type> > &&
            constructible_from<remove_cvref_t<Type>, Type> ) ||
          ( !view<remove_cvref_t<Type> > &&
            ( (is_lvalue_reference<Type>::value) ||
              ( movable<remove_reference_t<Type> > &&
                (!re_std::internal::is_initializer_list<
                      remove_cvref_t<Type> >::value) ) ) ) );

    // constant_range
    //   concept: one whose elements are not changed through its iterators.
    template<typename Type>
    concept constant_range =
        input_range<Type>                       &&
        (re_std::internal::is_constant_iterator<iterator_t<Type> >::value);

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER


#endif  // RE_STD_RANGES_RANGE_CONCEPTS_HPP
