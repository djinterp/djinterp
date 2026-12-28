/*******************************************************************************
* djinterp [re_std]                                              elements_of.hpp
*
* elements_of:
*   What is said with co_yield in a generator to give each element of a range,
* or of another generator, instead of the range itself (C++23).
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::elements_of, part of re_std's
* <ranges>; it needs C++20 or later:
*
*     co_yield re_std::ranges::elements_of(left(node));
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
* path:      /inc/re_std/cpp/ranges/elements_of.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_ELEMENTS_OF_HPP
#define RE_STD_RANGES_ELEMENTS_OF_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

// re_std
#include "../cstddef/byte.hpp"      // byte
#include "../memory/allocator.hpp"  // allocator
#include "./range_concepts.hpp"     // range


namespace re_std
{

namespace ranges
{

// elements_of
//   struct: a Range, and the Allocator that a generator is made with which goes
// through it.
template<range    Range,
         typename Allocator = re_std::allocator<byte> >
struct elements_of
{
    // range, allocator
    //   member: the two.
    RE_STD_NO_UNIQUE_ADDRESS Range     range;
    RE_STD_NO_UNIQUE_ADDRESS Allocator allocator = Allocator();
};

template<typename Range,
         typename Allocator = re_std::allocator<byte> >
elements_of(
    Range&&,
    Allocator = Allocator()
) -> elements_of<Range&&, Allocator>;

}  // ranges

using ranges::elements_of;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER


#endif  // RE_STD_RANGES_ELEMENTS_OF_HPP
