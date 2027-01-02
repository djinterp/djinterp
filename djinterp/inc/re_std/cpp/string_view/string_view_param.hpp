/*******************************************************************************
* djinterp [re_std]                                        string_view_param.hpp
*
* What a string_view is made of besides a pointer and a string:
*   Two iterators, or a range, whose letters lie side by side.
*
* HOW TO USE
* ----------
*   Internal to re_std: include re_std's <string_view> instead.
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
* path:      /inc/re_std/cpp/string_view/string_view_param.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_STRING_VIEW_PARAM_HPP
#define RE_STD_STRING_VIEW_PARAM_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../iterator/iter_value_t.hpp"      // iter_value_t
#include "../iterator/iterator_checks.hpp"   // is_contiguous_iterator
#include "../ranges/range_side_by_side.hpp"  // is_side_by_side
#include "../ranges/range_value_t.hpp"       // range_value_t
#include "../type_traits/type_traits.hpp"    // conditional, enable_if, is_...
#include "../utility/declval.hpp"            // declval


namespace re_std
{

namespace internal
{

    // sv_takes_ends
    //   trait: whether a view of CharT is made of an Iter and an End: of what
    // points to such letters, which lie side by side, and an end whose distance
    // is known, and that is no number.
    template<typename Iter,
             typename End,
             typename CharT,
             bool     IsAsked = is_contiguous_iterator<Iter>::value>
    struct sv_takes_ends
        : false_type
    {};

    // sv_takes_ends<Iter, End, CharT, true>
    //   trait: of what does.
    template<typename Iter,
             typename End,
             typename CharT>
    struct sv_takes_ends<Iter, End, CharT, true>
        : conjunction<is_sized_sentinel_for<End, Iter>,
                      is_same<iter_value_t<Iter>, CharT>,
                      negation<is_convertible<End, std::size_t> > >
    {};

    // sv_converts
    //   trait: whether a Type has a conversion to a View, which is asked by its
    // name: then that is what makes one of it.
    template<typename Type,
             typename View,
             typename = void>
    struct sv_converts
        : false_type
    {};

    // sv_converts<Type, View, void_t<...>>
    //   trait: true.
    template<typename Type,
             typename View>
    struct sv_converts<
        Type,
        View,
        void_t<decltype(re_std::declval<Type&>().operator View())> >
        : true_type
    {};

    // sv_converts_if
    //   trait: the same of a class, as nothing else has a conversion of its
    // own.
    template<typename Type,
             typename View>
    struct sv_converts_if
        : conjunction<is_class<Type>, sv_converts<Type, View> >
    {};

    // sv_takes_range
    //   trait: whether a View, of CharT, is made of a Range: of letters that
    // lie side by side, and that is neither a view of the same type nor
    // converts to one, nor to a pointer to letters that end with a null.
    template<typename Range,
             typename CharT,
             typename View,
             bool     IsAsked =
                 ( (!is_same<typename remove_cvref<Range>::type,
                             View>::value) &&
                   (is_side_by_side<Range>::value) )>
    struct sv_takes_range
        : false_type
    {};

    // sv_takes_range<Range, CharT, View, true>
    //   trait: of what are.
    template<typename Range,
             typename CharT,
             typename View>
    struct sv_takes_range<Range, CharT, View, true>
        : conjunction<
              is_same<ranges::range_value_t<Range>, CharT>,
              negation<is_convertible<Range, const CharT*> >,
              negation<sv_converts_if<typename remove_cvref<Range>::type,
                                      View> > >
    {};

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_STRING_VIEW_PARAM_HPP
