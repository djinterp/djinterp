/*******************************************************************************
* re_std [iterator]                                  contiguous_iterator_tag.hpp
*
* contiguous_iterator_tag class header:
* tag for contiguous iterators — random-access PLUS the guarantee that
* logically adjacent elements are physically adjacent in memory
* (i.e. *(it + n) and it[n] refer to the same byte address). Derives
* from random_access_iterator_tag.
*
* introduced in std C++20. re_std back-ports the tag itself, but the
* full set of "this iterator carries the contiguous tag" facilities
* (e.g. iter_concept detection in iterator_traits) only activate on
* C++20+ since the standard library on earlier tiers has no contiguous
* iterator anywhere to detect.
*
* raw pointers automatically receive this tag through the raw-pointer
* specialisation of iterator_traits, on every tier from C++20+. Pre-
* C++20 they get random_access_iterator_tag (which is what std does
* on those tiers as well).
*
* HOW TO USE
* ----------
*   Include this header for re_std::contiguous_iterator_tag, part of re_std's
* <iterator>; it needs C++20 or later.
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
* requires:  C++20 <--> C++26
* path:      /include/re_std/cpp/iterator/contiguous_iterator_tag.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.08
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_ITERATOR_CONTIGUOUS_ITERATOR_TAG_HPP
#define RE_STD_ITERATOR_CONTIGUOUS_ITERATOR_TAG_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    #include "./random_access_iterator_tag.hpp"  // random_access_iterator_tag


namespace re_std
{

// contiguous_iterator_tag
//   struct: tag for contiguous iterators; derived from the random access tag,
// as a contiguous iterator is one.
struct contiguous_iterator_tag : public random_access_iterator_tag
{
};

}  // re_std
#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER


#endif  // RE_STD_ITERATOR_CONTIGUOUS_ITERATOR_TAG_HPP
