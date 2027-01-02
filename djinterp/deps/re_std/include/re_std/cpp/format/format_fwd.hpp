/*******************************************************************************
* re_std [format]                                                 format_fwd.hpp
*
* What the headers of <format> know of each other:
*   the declarations of formatter, of the arguments and of the contexts, for the
* headers that name them before they are there.
*
* HOW TO USE
* ----------
*   A header of re_std's <format> includes this one; a program has no need to.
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
* path:      /include/re_std/cpp/format/format_fwd.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef RE_STD_FORMAT_FWD_HPP
#define RE_STD_FORMAT_FWD_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t


namespace re_std
{

// formatter
//   class: how a value is written; formatter.hpp's.
template<typename Type,
         typename CharT = char>
struct formatter;

// basic_format_arg
//   class: an argument, whatever its type; format_arg.hpp's.
template<typename Context>
class basic_format_arg;

// basic_format_args
//   class: the arguments of a call; format_args.hpp's.
template<typename Context>
class basic_format_args;

// basic_format_context
//   class: where a formatter writes, and what it may ask; format_context.hpp's.
template<typename Out,
         typename CharT>
class basic_format_context;

// basic_format_parse_context
//   class: what a formatter reads its options from; format_parse_context.hpp's.
template<typename CharT>
class basic_format_parse_context;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_FORMAT_FWD_HPP
