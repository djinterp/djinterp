/*******************************************************************************
* re_std [iterator]                               bidirectional_iterator_tag.hpp
*
* bidirectional_iterator_tag class header:
* tag for bidirectional iterators — multi-pass, both-direction
* iteration via - as well as ++. Derives from forward_iterator_tag.
*
* HOW TO USE
* ----------
*   Include this header for re_std::bidirectional_iterator_tag, part of re_std's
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
* path:      /include/re_std/cpp/iterator/bidirectional_iterator_tag.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.08
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_ITERATOR_BIDIRECTIONAL_ITERATOR_TAG_HPP
#define RE_STD_ITERATOR_BIDIRECTIONAL_ITERATOR_TAG_HPP 1

// re_std
#include "../../config.hpp"            // RE_STD_* configuration
#include "./forward_iterator_tag.hpp"  // forward_iterator_tag


namespace re_std
{

// bidirectional_iterator_tag
//   struct: tag for bidirectional iterators; derived from the forward tag, as a
// bidirectional iterator is one.
struct bidirectional_iterator_tag : public forward_iterator_tag
{
};

}  // re_std


#endif  // RE_STD_ITERATOR_BIDIRECTIONAL_ITERATOR_TAG_HPP
