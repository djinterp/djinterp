/*******************************************************************************
* djinterp [re_std]                                  contiguous_iterator_tag.hpp
*
* contiguous_iterator_tag:
*   What an iterator says of itself, as its iterator_concept, whose elements lie
* side by side: *(it + n) is where *it is, and n further. C++20's; re_std has it
* at every level, so that its own iterators can say so, and a span or a
* string_view can be made of them. A pointer needs not to say it.
*
* HOW TO USE
* ----------
*   Include this header for re_std::contiguous_iterator_tag, part of re_std's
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
* path:      /inc/re_std/cpp/iterator/contiguous_iterator_tag.hpp
* link(s):   TBA
* author(s): re_std contributors                             created: 2026.05.08
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ITERATOR_CONTIGUOUS_ITERATOR_TAG_HPP
#define RE_STD_ITERATOR_CONTIGUOUS_ITERATOR_TAG_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

// re_std
#include "./random_access_iterator_tag.hpp"  // random_access_iterator_tag


namespace re_std
{

// contiguous_iterator_tag
//   struct: tag for contiguous iterators; derived from the random access tag,
// as a contiguous iterator is one.
struct contiguous_iterator_tag
    : public random_access_iterator_tag
{
};

}  // re_std


#endif  // RE_STD_ITERATOR_CONTIGUOUS_ITERATOR_TAG_HPP
