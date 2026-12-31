/*******************************************************************************
* re_std [string]                                                 string_pmr.hpp
*
* strings that ask a memory_resource:
*   pmr::basic_string<CharT, Traits> is basic_string<CharT, Traits> with a
* polymorphic_allocator, and so of one type wherever its memory comes from;
* pmr::string and the others are those of one character type.
*
* HOW TO USE
* ----------
*   Include this header for re_std::pmr::basic_string, re_std::pmr::string and
* the others, part of re_std's <string>; their allocator is in re_std's
* <memory_resource>. std has them from C++17. Below C++11 there are the names
* that have no parameter.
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
* path:      /include/re_std/cpp/string/string_pmr.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_STRING_PMR_HPP
#define RE_STD_STRING_PMR_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#include "../memory_resource/polymorphic_allocator_fwd.hpp"  // of a type
#include "./basic_string.hpp"                                // basic_string


namespace re_std
{

namespace pmr
{

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// basic_string
//   type: a string of a character type.
template<typename CharT,
         typename Traits = char_traits<CharT> >
using basic_string =
    re_std::basic_string<CharT, Traits, polymorphic_allocator<CharT> >;

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

// string
//   type: a string of char.
typedef re_std::basic_string<char,
                             char_traits<char>,
                             polymorphic_allocator<char> > string;

// wstring
//   type: a string of wchar_t.
typedef re_std::basic_string<wchar_t,
                             char_traits<wchar_t>,
                             polymorphic_allocator<wchar_t> > wstring;

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// u16string
//   type: a string of char16_t.
typedef basic_string<char16_t> u16string;

// u32string
//   type: a string of char32_t.
typedef basic_string<char32_t> u32string;

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

// u8string
//   type: a string of char8_t.
typedef basic_string<char8_t> u8string;

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

}  // namespace pmr

}  // re_std


#endif  // RE_STD_STRING_PMR_HPP
