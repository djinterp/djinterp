/*******************************************************************************
* re_std [iterator]                                         default_sentinel.hpp
*
* default_sentinel support header:
*   default_sentinel_t and default_sentinel.
*
*   An empty type that means "the end is wherever the iterator says it is".
* Iterators that already know their own bound - counted_iterator knows its
* remaining count, an istream iterator knows the stream failed - compare
* against it instead of against a second iterator, which is what lets a range
* have a sentinel that is not the same type as its iterator.
*
*   CATALOGUE NOTE: this symbol was not on the <iterator> data sheet before
* 2026-08-13. It is a real part of the C++20 header and counted_iterator
* cannot be specified without it, so it is added here rather than left as a
* silent dependency.
*
*   STD IS C++20; re_std IS C++98 - it is an empty struct and a constant.
*
* HOW TO USE
* ----------
*   Include this header for re_std::default_sentinel and
* re_std::default_sentinel_t, part of re_std's <iterator>.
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
* path:      /include/re_std/cpp/iterator/default_sentinel.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_ITERATOR_DEFAULT_SENTINEL_HPP
#define RE_STD_ITERATOR_DEFAULT_SENTINEL_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


namespace re_std
{

// default_sentinel_t
//   struct: the "ask the iterator" sentinel type.
struct default_sentinel_t {};

// default_sentinel
//   constant: the default_sentinel_t instance. const gives it each unit's
// own copy where RE_STD_INLINE_VAR and RE_STD_CONSTEXPR are empty (C++98),
// as constexpr does from C++11, so two units that include this header link.
RE_STD_INLINE_VAR RE_STD_CONSTEXPR const default_sentinel_t default_sentinel =
    default_sentinel_t();

}


#endif  // RE_STD_ITERATOR_DEFAULT_SENTINEL_HPP
