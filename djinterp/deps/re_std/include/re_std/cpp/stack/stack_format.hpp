/*******************************************************************************
* re_std [stack]                                                stack_format.hpp
*
* The formatter of a stack:
*   its elements from the bottom to the top, as a range is written, and with the
* same options.
*
* HOW TO USE
* ----------
*   The umbrellas ./stack and ../format/format include this one where both are
* there, whichever comes first.
*
*   re_std::format("{}", stack);        // [1, 2, 3], where 3 is the top
*   re_std::format("{:n:#x}", stack);   // 0x1, 0x2, 0x3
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
* path:      /include/re_std/cpp/stack/stack_format.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef RE_STD_STACK_FORMAT_HPP
#define RE_STD_STACK_FORMAT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./stack.hpp"                      // stack
#include "../format/adaptor_formatter.hpp"  // adaptor_formatter
#include "../format/formatter.hpp"          // formatter


namespace re_std
{

// formatter<stack<Type, Container>, CharT>
//   struct: that of a stack whose container can be written.
template<typename Type,
         typename Container,
         typename CharT>
struct formatter<stack<Type, Container>, CharT>
    : internal::adaptor_formatter<stack<Type, Container>, CharT>
{
};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_STACK_FORMAT_HPP
