/*******************************************************************************
* re_std [format]                                                     format.hpp
*
* Text made of values:
*   format("{} is {:.2f}", name, value) gives a string where each {} is an
* argument, written by the options after its colon. The arguments may be any
* type that re_std::formatter is there for: the language's own, strings, ranges,
* pairs and tuples of those, and a program's types that it is specialised for.
*
*   THE FORMAT STRING IS CHECKED AS THE PROGRAM COMPILES from C++20 on, so that
* a mistake in it stops the compiler. From C++11 to C++17 it is checked as it is
* read, and a mistake throws a format_error.
*
* HOW TO USE
* ----------
*   Include this header, or <format>'s umbrella, and call:
*
*   re_std::format("{:>8}|{:08.3f}|{:#x}", "right", 3.14159, 255);
*   // "   right|0003.142|0xff"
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
* path:      /include/re_std/cpp/format/format.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef RE_STD_FORMAT_HPP
#define RE_STD_FORMAT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./format_context.hpp"    // format_context
#include "./format_string.hpp"     // format_string
#include "./formatter.hpp"         // formatter
#include "./make_format_args.hpp"  // make_format_args
#include "./range_formatter.hpp"   // formatter, of ranges
#include "./tuple_formatter.hpp"   // formatter, of tuples
#include "./vformat.hpp"           // vformat
#include "../string/string_typedefs.hpp"  // string, wstring


namespace re_std
{

/**
 * @brief Writes arguments into a string.
 *
 * @param[in] _format  the format string: from C++20 on a constant, or what
 *                     dynamic_format gives.
 * @param[in] _args    the arguments.
 * @return the string.
 * @throws format_error if the string is wrong, which it can be here if it was
 *         not checked.
 */
template<typename... Args>
RE_STD_NODISCARD
RE_STD_CONSTEXPR_CPP20
string
format(
    format_string<Args...> _format,
    Args&&...              _args
)
{
    return re_std::vformat(_format.get(),
                           re_std::make_format_args(_args...));
}

/**
 * @brief Writes arguments into a string.
 *
 * @param[in] _format  the format string: from C++20 on a constant, or what
 *                     dynamic_format gives.
 * @param[in] _args    the arguments.
 * @return the string.
 * @throws format_error if the string is wrong, which it can be here if it was
 *         not checked.
 */
template<typename... Args>
RE_STD_NODISCARD
RE_STD_CONSTEXPR_CPP20
wstring
format(
    wformat_string<Args...> _format,
    Args&&...               _args
)
{
    return re_std::vformat(_format.get(),
                           re_std::make_wformat_args(_args...));
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_FORMAT_HPP
