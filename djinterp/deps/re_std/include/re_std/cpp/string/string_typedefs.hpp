/*******************************************************************************
* re_std [string]                                            string_typedefs.hpp
*
* The strings of the standard's characters:
*   string, wstring, and u16string and u32string from C++11, where char16_t and
* char32_t begin, and u8string from C++20, where char8_t does.
*
* HOW TO USE
* ----------
*   Include this header for re_std::string, re_std::wstring, re_std::u16string,
* re_std::u32string and re_std::u8string, part of re_std's <string>.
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
* path:      /include/re_std/cpp/string/string_typedefs.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef RE_STD_STRING_TYPEDEFS_HPP
#define RE_STD_STRING_TYPEDEFS_HPP 1

// re_std
#include "../../config.hpp"    // RE_STD_* configuration
#include "./basic_string.hpp"  // basic_string


namespace re_std
{

// string
//   type: a string of char.
typedef basic_string<char> string;

// wstring
//   type: a string of wchar_t.
typedef basic_string<wchar_t> wstring;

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

}  // re_std


#endif  // RE_STD_STRING_TYPEDEFS_HPP
