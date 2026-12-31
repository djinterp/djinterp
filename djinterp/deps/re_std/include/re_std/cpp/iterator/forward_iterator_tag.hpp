/*******************************************************************************
* re_std [iterator]                                     forward_iterator_tag.hpp
*
* forward_iterator_tag class header:
* tag for forward iterators — multi-pass, single-direction iteration.
* Derives from input_iterator_tag, so any algorithm taking input
* iterators by tag dispatch will also accept forward iterators.
*
* HOW TO USE
* ----------
*   Include this header for re_std::forward_iterator_tag, part of re_std's
* <iterator>.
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
* requires:  C++98 <--> C++26
* path:      /include/re_std/cpp/iterator/forward_iterator_tag.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.08
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_ITERATOR_FORWARD_ITERATOR_TAG_HPP
#define RE_STD_ITERATOR_FORWARD_ITERATOR_TAG_HPP 1

// re_std
#include "../../config.hpp"          // RE_STD_* configuration
#include "./input_iterator_tag.hpp"  // input_iterator_tag


namespace re_std
{

// forward_iterator_tag
//   struct: tag for forward iterators; derived from the input tag, as a forward
// iterator is one.
struct forward_iterator_tag : public input_iterator_tag
{
};

}  // re_std


#endif  // RE_STD_ITERATOR_FORWARD_ITERATOR_TAG_HPP
