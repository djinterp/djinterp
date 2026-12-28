/*******************************************************************************
* djinterp [re_std]                                              known_views.hpp
*
* The views that re_std has outside <ranges>:
*   Its span, its string_view and, from C++26 on, optional are views, and derive
* from nothing that says so. They are named here and not included, so that
* ranges knows them whichever headers a program brings, and in whichever order.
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
* path:      /inc/re_std/cpp/ranges/known_views.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_KNOWN_VIEWS_HPP
#define RE_STD_RANGES_KNOWN_VIEWS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../type_traits/type_traits.hpp"  // true_type, false_type


namespace re_std
{

template<typename Type,
         std::size_t Extent>
class span;  // in span/span.hpp

template<typename CharT,
         typename Traits>
class basic_string_view;  // in string_view/basic_string_view.hpp

template<typename Type>
class optional;  // in optional/optional.hpp

namespace internal
{

    // is_known_view
    //   trait: whether a type is one of the three.
    template<typename Type>
    struct is_known_view
        : false_type
    {};

    // is_known_view<span<Type, Extent>>
    //   trait: a pointer, and a size at most.
    template<typename Type,
             std::size_t Extent>
    struct is_known_view<span<Type, Extent> >
        : true_type
    {};

    // is_known_view<basic_string_view<CharT, Traits>>
    //   trait: a pointer and a size.
    template<typename CharT,
             typename Traits>
    struct is_known_view<basic_string_view<CharT, Traits> >
        : true_type
    {};

    // is_known_view<optional<Type>>
    //   trait: a range of one element or none, which is copied with it.
    template<typename Type>
    struct is_known_view<optional<Type> >
        : true_type
    {};

    // is_known_borrowed
    //   trait: whether a type is one of the three, and its iterators outlive
    // it.
    template<typename Type>
    struct is_known_borrowed
        : is_known_view<Type>
    {};

    // is_known_borrowed<optional<Type>>
    //   trait: those of an optional are gone with it, except where it is one of
    // a reference.
    template<typename Type>
    struct is_known_borrowed<optional<Type> >
        : is_lvalue_reference<Type>
    {};

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_KNOWN_VIEWS_HPP
