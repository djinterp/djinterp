/*******************************************************************************
* djinterp [re_std]                                             range_traits.hpp
*
* Two traits that the concepts of ranges ask:
*   Whether a type is an initializer_list, and whether an iterator gives nothing
* that can be changed.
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
* path:      /inc/re_std/cpp/ranges/range_traits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_RANGE_TRAITS_HPP
#define RE_STD_RANGES_RANGE_TRAITS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <initializer_list>  // initializer_list
// re_std
#include "../iterator/basic_const_iterator.hpp"  // iter_const_reference_t
#include "../iterator/iter_reference_t.hpp"      // iter_reference_t
#include "../type_traits/type_traits.hpp"        // false_type, is_same, void_t


namespace re_std
{

namespace internal
{

    // is_initializer_list
    //   trait: whether a type is a std::initializer_list: not here.
    template<typename Type>
    struct is_initializer_list
        : false_type
    {};

    // is_initializer_list<std::initializer_list<Item>>
    //   trait: true.
    template<typename Item>
    struct is_initializer_list<std::initializer_list<Item> >
        : true_type
    {};

    // is_constant_iterator
    //   trait: whether an iterator gives nothing that is changed through it:
    // where what it gives is what a const_iterator of it would.
    template<typename Iter,
             typename = void>
    struct is_constant_iterator
        : false_type
    {};

    // is_constant_iterator<Iter, void_t<...>>
    //   trait: compares the two.
    template<typename Iter>
    struct is_constant_iterator<Iter, void_t<iter_const_reference_t<Iter> > >
        : is_same<iter_const_reference_t<Iter>, iter_reference_t<Iter> >
    {};

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_RANGE_TRAITS_HPP
