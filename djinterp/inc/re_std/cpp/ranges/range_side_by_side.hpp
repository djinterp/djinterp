/*******************************************************************************
* djinterp [re_std]                                       range_side_by_side.hpp
*
* Whether the elements of a range lie side by side:
*   What a span and a string_view are made of. From C++20 on that is a
* contiguous_range that knows its size; below, where the iterators of std's
* containers say nothing of it, also one whose members data and size do.
*
* HOW TO USE
* ----------
*   Internal to re_std: include re_std's <span> or <string_view> instead.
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
* path:      /inc/re_std/cpp/ranges/range_side_by_side.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_RANGE_SIDE_BY_SIDE_HPP
#define RE_STD_RANGES_RANGE_SIDE_BY_SIDE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // conditional, enable_if, is_...
#include "../utility/declval.hpp"          // declval
#include "./range_checks.hpp"              // is_range and its kin


namespace re_std
{

namespace internal
{

    // tells_its_place
    //   trait: whether a Range says by its members data and size where its
    // elements lie. Asked below C++20, where the iterators of std's containers
    // do not say that they lie side by side.
    template<typename Range,
             typename = void>
    struct tells_its_place
        : false_type
    {};

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER

    // tells_its_place<Range, void_t<...>>
    //   trait: where data gives a pointer to what the iterators give.
    template<typename Range>
    struct tells_its_place<
        Range,
        void_t<decltype(re_std::declval<Range&>().size()),
               decltype(re_std::declval<Range&>().data())> >
        : conjunction<
              is_random_access_range<Range>,
              is_pointer<decltype(re_std::declval<Range&>().data())>,
              is_same<
                  typename remove_pointer<decltype(
                      re_std::declval<Range&>().data())>::type,
                  typename remove_reference<decltype(
                      *re_std::declval<Range&>().begin())>::type> >
    {};

#endif

    // is_side_by_side
    //   trait: whether the elements of a Range lie side by side, and it knows
    // how many they are.
    template<typename Range>
    struct is_side_by_side
        : disjunction<
              conjunction<is_contiguous_range<Range>, is_sized_range<Range> >,
              tells_its_place<Range> >
    {};

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_RANGE_SIDE_BY_SIDE_HPP
