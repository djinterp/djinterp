/*******************************************************************************
* djinterp [re_std]                                             ranges_least.hpp
*
* is_kept_in_place:
*   How ranges::min, max and minmax remember the element that they are to
* give.
*
* HOW TO USE
* ----------
*   Internal to re_std: include re_std's <algorithm> instead.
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
* path:      /inc/re_std/cpp/algorithm/ranges_least.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_LEAST_HPP
#define RE_STD_ALGORITHM_RANGES_LEAST_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../iterator/iterator_checks.hpp"   // is_sized_sentinel_for
#include "../iterator/iter_reference_t.hpp"  // iter_reference_t
#include "../type_traits/type_traits.hpp"    // conditional, enable_if, is_...


namespace re_std
{

namespace internal
{

    // is_kept_in_place
    //   trait: whether an algorithm that looks for an element does better to
    // remember where it is than to copy it: its iterator can go back to it, and
    // what it gives is there already.
    template<typename Iter>
    struct is_kept_in_place
        : conjunction<is_forward_iterator<Iter>,
                      is_reference<iter_reference_t<Iter> > >
    {};

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_LEAST_HPP
