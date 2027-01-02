/*******************************************************************************
* re_std [ranges]                                              range_value_t.hpp
*
* range_value_t alias template header:
*   Yields the value type of a range — equivalent to the value_type
* of iterator_traits<iterator_t<R>>, and where that has none, as an iterator of
* C++20 that can be read once may, to the one that the iterator names. Used
* wherever an algorithm needs the element type of a range without going through
* the iterator type explicitly.
*
*   PORTABILITY:
*   Requires alias templates. Available C++11+ only.
*
* HOW TO USE
* ----------
*   Include this header for re_std::range_value_t, part of re_std's <ranges>.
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
* path:      /include/re_std/cpp/ranges/range_value_t.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  RANGE_VALUE_T
    -------------
*/

#ifndef RE_STD_RANGES_RANGE_VALUE_T_HPP
#define RE_STD_RANGES_RANGE_VALUE_T_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if ( RE_STD_LANG_HAS_ALIAS_TEMPLATES && \
      RE_STD_LANG_IS_CPP11_OR_HIGHER )

#include "../iterator/iter_concept.hpp"     // has_iterator_category
#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "../type_traits/remove_cv.hpp"     // remove_cv
#include "../type_traits/void_t.hpp"        // void_t
#include "./iterator_t.hpp"                 // iterator_t


namespace re_std
{

namespace internal
{

    // range_value
    //   trait: the value type of an iterator: none here.
    template<typename Iter,
             bool     HasTraits,
             typename = void>
    struct range_value
    {};

    // range_value<Iter, true, void>
    //   trait: the one that iterator_traits has.
    template<typename Iter>
    struct range_value<Iter, true, void>
    {
        // type
        //   type: iterator_traits<Iter>::value_type.
        typedef typename iterator_traits<Iter>::value_type type;
    };

    // range_value<Iter, false, void_t<...> >
    //   trait: the one that the iterator names itself.
    template<typename Iter>
    struct range_value<Iter, false, void_t<typename Iter::value_type> >
    {
        // type
        //   type: Iter::value_type, without const.
        typedef typename remove_cv<typename Iter::value_type>::type type;
    };

}  // internal


//==============================================================================
// 1.  RANGE_VALUE_T
//==============================================================================

// range_value_t
//   alias: the value type of Range, as std's iter_value_t gives it for the
// range's iterator.
template<typename Range>
using range_value_t =
    typename internal::range_value
    <
        iterator_t<Range>,
        internal::has_iterator_category
        <
            iterator_traits<iterator_t<Range> >
        >::value
    >::type;

}  // re_std

#endif  // alias templates + C++11


#endif  // RE_STD_RANGES_RANGE_VALUE_T_HPP
