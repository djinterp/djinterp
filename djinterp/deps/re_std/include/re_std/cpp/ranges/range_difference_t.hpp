/*******************************************************************************
* re_std [ranges]                                         range_difference_t.hpp
*
* range_difference_t alias template header:
*   Yields the difference type of a range — the signed integer type
* used to express distances between iterators of that range.
* Equivalent to iterator_traits<iterator_t<R>>::difference_type, and where that
* has none, as an iterator of C++20 that can be read once may, to the one that
* the iterator names.
*
*   PORTABILITY:
*   Requires alias templates. Available C++11+ only.
*
* HOW TO USE
* ----------
*   Include this header for re_std::range_difference_t, part of re_std's
* <ranges>.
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
* path:      /include/re_std/cpp/ranges/range_difference_t.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  RANGE_DIFFERENCE_T
    ------------------
*/

#ifndef RE_STD_RANGES_RANGE_DIFFERENCE_T_HPP
#define RE_STD_RANGES_RANGE_DIFFERENCE_T_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if ( RE_STD_LANG_HAS_ALIAS_TEMPLATES && \
      RE_STD_LANG_IS_CPP11_OR_HIGHER )

#include "../iterator/iter_concept.hpp"     // has_iterator_category
#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "./iterator_t.hpp"                 // iterator_t


namespace re_std
{

namespace internal
{

    // range_difference
    //   trait: the difference type of an iterator: the one that it names
    // itself, where it has no iterator_traits.
    template<typename Iter,
             bool HasTraits>
    struct range_difference
    {
        // type
        //   type: Iter::difference_type.
        typedef typename Iter::difference_type type;
    };

    // range_difference<Iter, true>
    //   trait: the one that iterator_traits has.
    template<typename Iter>
    struct range_difference<Iter, true>
    {
        // type
        //   type: iterator_traits<Iter>::difference_type.
        typedef typename iterator_traits<Iter>::difference_type type;
    };

}  // internal


//==============================================================================
// 1.  RANGE_DIFFERENCE_T
//==============================================================================

// range_difference_t
//   alias: the signed integer difference type of Range, as std's
// iter_difference_t gives it for the range's iterator.
template<typename Range>
using range_difference_t =
    typename internal::range_difference
    <
        iterator_t<Range>,
        internal::has_iterator_category
        <
            iterator_traits<iterator_t<Range> >
        >::value
    >::type;

}  // re_std

#endif  // alias templates + C++11


#endif  // RE_STD_RANGES_RANGE_DIFFERENCE_T_HPP
