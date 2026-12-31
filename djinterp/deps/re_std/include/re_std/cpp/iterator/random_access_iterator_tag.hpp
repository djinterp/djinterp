/*******************************************************************************
* re_std [iterator]                               random_access_iterator_tag.hpp
*
* random_access_iterator_tag class header:
* tag for random-access iterators — O(1) jump, [], +/-/+=/-=, full
* relational ordering. Derives from bidirectional_iterator_tag.
*
* raw pointers carry this tag (via the iterator_traits raw-pointer
* specialisation).
*
* HOW TO USE
* ----------
*   Include this header for re_std::random_access_iterator_tag, part of re_std's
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
* path:      /include/re_std/cpp/iterator/random_access_iterator_tag.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.08
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_ITERATOR_RANDOM_ACCESS_ITERATOR_TAG_HPP
#define RE_STD_ITERATOR_RANDOM_ACCESS_ITERATOR_TAG_HPP 1

// re_std
#include "../../config.hpp"                  // RE_STD_* configuration
#include "./bidirectional_iterator_tag.hpp"  // bidirectional_iterator_tag


namespace re_std
{

// random_access_iterator_tag
//   struct: tag for random access iterators; derived from the bidirectional
// tag, as a random access iterator is one.
struct random_access_iterator_tag : public bidirectional_iterator_tag
{
};

}  // re_std


#endif  // RE_STD_ITERATOR_RANDOM_ACCESS_ITERATOR_TAG_HPP
