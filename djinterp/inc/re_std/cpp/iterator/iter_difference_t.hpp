/*******************************************************************************
* djinterp [re_std]                                        iter_difference_t.hpp
*
* iter_difference_t, an iterator's difference type:
*   iterator_traits<I> has the first word where a program has specialized it for
* the iterator, and incrementable_traits<I> otherwise. References, const and
* volatile are left off the iterator first.
*
* HOW TO USE
* ----------
*   Include this header for re_std::iter_difference_t, part of re_std's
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
* path:      /inc/re_std/cpp/iterator/iter_difference_t.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_ITERATOR_ITER_DIFFERENCE_T_HPP
#define RE_STD_ITERATOR_ITER_DIFFERENCE_T_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // is_base_of, remove_cvref, void_t
#include "./incrementable_traits.hpp"      // incrementable_traits
#include "./iterator_traits.hpp"           // iterator_traits


namespace re_std
{

namespace internal
{

    // has_general_traits
    //   trait: whether iterator_traits<Iter> is the general template, and no
    // specialization of a program's or for a pointer.
    template<typename Iter>
    struct has_general_traits
        : is_base_of<iter_traits_impl<Iter>, iterator_traits<Iter> >
    {};

    // has_difference
    //   trait: whether incrementable_traits knows a type: not here.
    template<typename Iter,
             typename = void>
    struct has_difference
        : false_type
    {};

    // has_difference<Iter, void_t<...>>
    //   trait: true.
    template<typename Iter>
    struct has_difference<
        Iter,
        void_t<typename incrementable_traits<Iter>::difference_type> >
        : true_type
    {};

    // iter_difference
    //   trait: an iterator's difference type.
    template<typename Iter,
             bool     IsKnown = ( (has_general_traits<Iter>::value) &&
                                  (has_difference<Iter>::value) )>
    struct iter_difference
        : incrementable_traits<Iter>
    {};

    // iter_difference<Iter, false>
    //   trait: that of one with iterator_traits of its own, or std's.
    template<typename Iter>
    struct iter_difference<Iter, false>
        : iterator_traits<Iter>
    {};

}  // internal

// iter_difference_t
//   type: the difference type of an iterator, or of anything that can be
// counted along.
template<typename Iter>
using iter_difference_t =
    typename internal::iter_difference<
        typename remove_cvref<Iter>::type>::difference_type;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_ITER_DIFFERENCE_T_HPP
