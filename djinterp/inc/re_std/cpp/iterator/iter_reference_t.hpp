/*******************************************************************************
* djinterp [re_std]                                         iter_reference_t.hpp
*
* iter_reference_t and iter_common_reference_t:
*   What an iterator's * gives; and the reference that both that and the
* iterator's value can be taken by, for an algorithm that compares elements with
* values it has set aside.
*
* HOW TO USE
* ----------
*   Include this header for re_std::iter_reference_t and
* re_std::iter_common_reference_t, part of re_std's <iterator>; it needs C++11
* or later.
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
* path:      /inc/re_std/cpp/iterator/iter_reference_t.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_ITERATOR_ITER_REFERENCE_T_HPP
#define RE_STD_ITERATOR_ITER_REFERENCE_T_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/common_reference.hpp"  // common_reference
#include "../type_traits/enable_if.hpp"         // enable_if
#include "../type_traits/is_void.hpp"           // is_void
#include "../utility/declval.hpp"               // declval
#include "./iter_value_t.hpp"                   // iter_value_t


namespace re_std
{

namespace internal
{

    // iter_reference
    //   trait: what an iterator's * gives, if that is not void.
    template<typename Iter,
             typename Reference = decltype(*re_std::declval<Iter&>())>
    struct iter_reference
        : enable_if<!is_void<Reference>::value, Reference>
    {};

}  // internal

// iter_reference_t
//   type: what an iterator's * gives.
template<typename Iter>
using iter_reference_t = typename internal::iter_reference<Iter>::type;

// iter_common_reference_t
//   type: the common reference of that and of a reference to its value.
template<typename Iter>
using iter_common_reference_t =
    typename common_reference<iter_reference_t<Iter>,
                              iter_value_t<Iter>&>::type;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_ITER_REFERENCE_T_HPP
