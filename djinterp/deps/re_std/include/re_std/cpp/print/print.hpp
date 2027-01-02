/*******************************************************************************
* re_std [print]                                                       print.hpp
*
* Text made of values, printed:
*   print("{} is {:.2f}", name, value) writes what format would give to stdout,
* and print(file, ...) to a file of the C library. It ends no line; println
* does.
*
*   THE TEXT GOES OUT IN ONE PIECE, whatever other threads print, and through
* the C library's own buffer, so it keeps its place among what printf writes.
* std::cout keeps it too, as long as it is synchronised with stdout.
*
*   ON A CONSOLE OF WINDOWS Unicode is shown as it is, whatever the code page.
*
* HOW TO USE
* ----------
*   Include this header, or <print>'s umbrella, and call:
*
*   re_std::print("{:>8}|{:#x}|", "right", 255);  // "   right|0xff|"
*   re_std::print(stderr, "no such file: {}", name);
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
* path:      /include/re_std/cpp/print/print.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_PRINT_HPP
#define RE_STD_PRINT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./print_write.hpp"             // print_formatted
#include "../format/format_string.hpp"     // format_string
#include "../format/format_unicode.hpp"    // format_is_unicode
#include "../format/make_format_args.hpp"  // make_format_args

// std
#include <cstdio>  // FILE, stdout


namespace re_std
{

/**
 * @brief Writes arguments to a file.
 *
 * @param[in] _stream  the file.
 * @param[in] _format  the format string: from C++20 on a constant, or what
 *                     dynamic_format gives.
 * @param[in] _args    the arguments.
 * @throws format_error if the string is wrong, which it can be here if it was
 *         not checked.
 * @throws system_error if the text could not be written.
 */
template<typename... Args>
void
print(
    std::FILE*             _stream,
    format_string<Args...> _format,
    Args&&...              _args
)
{
    internal::print_formatted(_stream,
                              _format.get(),
                              re_std::make_format_args(_args...),
                              internal::format_is_unicode<char>::value,
                              false);

    return;
}

/**
 * @brief Writes arguments to stdout.
 *
 * @param[in] _format  the format string: from C++20 on a constant, or what
 *                     dynamic_format gives.
 * @param[in] _args    the arguments.
 * @throws format_error if the string is wrong, which it can be here if it was
 *         not checked.
 * @throws system_error if the text could not be written.
 */
template<typename... Args>
void
print(
    format_string<Args...> _format,
    Args&&...              _args
)
{
    internal::print_formatted(stdout,
                              _format.get(),
                              re_std::make_format_args(_args...),
                              internal::format_is_unicode<char>::value,
                              false);

    return;
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_PRINT_HPP
