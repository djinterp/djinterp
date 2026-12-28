/*******************************************************************************
* djinterp [re_std]                                             iter_value_t.hpp
*
* iter_value_t, the type of the values that an iterator refers to:
*   iterator_traits<I> has the first word where a program has specialized it for
* the iterator, and indirectly_readable_traits<I> otherwise. References, const
* and volatile are left off the iterator first.
*
* HOW TO USE
* ----------
*   Include this header for re_std::iter_value_t, part of re_std's <iterator>;
* it needs C++11 or later.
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
* path:      /inc/re_std/cpp/iterator/iter_value_t.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_ITERATOR_ITER_VALUE_T_HPP
#define RE_STD_ITERATOR_ITER_VALUE_T_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"    // remove_cvref, void_t
#include "./indirectly_readable_traits.hpp"  // indirectly_readable_traits
#include "./iter_difference_t.hpp"           // has_general_traits
#include "./iterator_traits.hpp"             // iterator_traits


namespace re_std
{

namespace internal
{

    // has_value
    //   trait: whether indirectly_readable_traits knows a type: not here.
    template<typename Iter,
             typename = void>
    struct has_value
        : false_type
    {};

    // has_value<Iter, void_t<...>>
    //   trait: true.
    template<typename Iter>
    struct has_value<
        Iter,
        void_t<typename indirectly_readable_traits<Iter>::value_type> >
        : true_type
    {};

    // value_told
    //   trait: an iterator's value type.
    template<typename Iter,
             bool     IsKnown = ( (has_general_traits<Iter>::value) &&
                                  (has_value<Iter>::value) )>
    struct value_told
        : indirectly_readable_traits<Iter>
    {};

    // value_told<Iter, false>
    //   trait: that of one with iterator_traits of its own, or std's.
    template<typename Iter>
    struct value_told<Iter, false>
        : iterator_traits<Iter>
    {};

}  // internal

// iter_value_t
//   type: the type of the values that an iterator refers to.
template<typename Iter>
using iter_value_t =
    typename internal::value_told<
        typename remove_cvref<Iter>::type>::value_type;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_ITER_VALUE_T_HPP
