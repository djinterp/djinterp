/*******************************************************************************
* re_std [print]                                                     println.hpp
*
* A line made of values, printed:
*   println("{} is {:.2f}", name, value) writes what print would, and ends the
* line. Text and end go out in one piece, so that the lines of two threads do
* not mix.
*
*   println() ends a line and writes nothing else.
*
* HOW TO USE
* ----------
*   Include this header, or <print>'s umbrella, and call:
*
*   re_std::println("{} of {}", done, all);
*   re_std::println(stderr);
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
* path:      /include/re_std/cpp/print/println.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_PRINT_PRINTLN_HPP
#define RE_STD_PRINT_PRINTLN_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./print_write.hpp"             // print_formatted
#include "../format/format_string.hpp"     // format_string
#include "../format/format_unicode.hpp"    // format_is_unicode
#include "../format/make_format_args.hpp"  // make_format_args
#include "../format/format_context.hpp"    // format_args
#include "../string_view/string_view_typedefs.hpp"  // string_view

// std
#include <cstdio>  // FILE, stdout


namespace re_std
{

/**
 * @brief Writes arguments to a file, and ends the line.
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
println(
    std::FILE*             _stream,
    format_string<Args...> _format,
    Args&&...              _args
)
{
    internal::print_formatted(_stream,
                              _format.get(),
                              re_std::make_format_args(_args...),
                              internal::format_is_unicode<char>::value,
                              true);

    return;
}

/**
 * @brief Writes arguments to stdout, and ends the line.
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
println(
    format_string<Args...> _format,
    Args&&...              _args
)
{
    internal::print_formatted(stdout,
                              _format.get(),
                              re_std::make_format_args(_args...),
                              internal::format_is_unicode<char>::value,
                              true);

    return;
}

/**
 * @brief Ends a line in a file (C++26).
 *
 * @param[in] _stream  the file.
 * @throws system_error if it could not be written.
 */
inline
void
println(
    std::FILE* _stream
)
{
    internal::print_formatted(_stream,
                              string_view(),
                              format_args(),
                              false,
                              true);

    return;
}

/**
 * @brief Ends a line in stdout (C++26).
 *
 * @throws system_error if it could not be written.
 */
inline
void
println()
{
    re_std::println(stdout);

    return;
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_PRINT_PRINTLN_HPP
