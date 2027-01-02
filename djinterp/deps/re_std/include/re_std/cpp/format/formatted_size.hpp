/*******************************************************************************
* re_std [format]                                             formatted_size.hpp
*
* How large a text would be:
*   formatted_size counts the characters of what format would give, without a
* string for them.
*
* HOW TO USE
* ----------
*   Include this header, or <format>'s umbrella, for re_std::formatted_size,
* part of re_std's <format>.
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
* path:      /include/re_std/cpp/format/formatted_size.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef RE_STD_FORMAT_FORMATTED_SIZE_HPP
#define RE_STD_FORMAT_FORMATTED_SIZE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./format_context.hpp"    // format_context
#include "./format_string.hpp"     // format_string
#include "./formatter.hpp"         // formatter
#include "./make_format_args.hpp"  // make_format_args
#include "./range_formatter.hpp"   // formatter, of ranges
#include "./tuple_formatter.hpp"   // formatter, of tuples
#include "./format_sink.hpp"       // format_output_sink
#include "./vformat.hpp"           // format_write_into

// std
#include <cstddef>  // size_t


namespace re_std
{

/**
 * @brief Counts the characters that format would write.
 *
 * @param[in] _format  the format string: from C++20 on a constant, or what
 *                     dynamic_format gives.
 * @param[in] _args    the arguments.
 * @return how many there are.
 * @throws format_error if the string is wrong, which it can be here if it was
 *         not checked.
 */
template<typename... Args>
RE_STD_NODISCARD
RE_STD_CONSTEXPR_CPP20
std::size_t
formatted_size(
    format_string<Args...> _format,
    Args&&...              _args
)
{
    internal::format_output_sink<char*, char> sink(nullptr,
                                               0);

    internal::format_write_into<char>(sink,
                                      _format.get(),
                                      re_std::make_format_args(_args...),
                                      nullptr);
    sink.finish();

    return sink.count();
}

/**
 * @brief Counts the characters that format would write.
 *
 * @param[in] _format  the format string: from C++20 on a constant, or what
 *                     dynamic_format gives.
 * @param[in] _args    the arguments.
 * @return how many there are.
 * @throws format_error if the string is wrong, which it can be here if it was
 *         not checked.
 */
template<typename... Args>
RE_STD_NODISCARD
RE_STD_CONSTEXPR_CPP20
std::size_t
formatted_size(
    wformat_string<Args...> _format,
    Args&&...               _args
)
{
    internal::format_output_sink<wchar_t*, wchar_t> sink(nullptr,
                                               0);

    internal::format_write_into<wchar_t>(sink,
                                         _format.get(),
                                         re_std::make_wformat_args(_args...),
                                         nullptr);
    sink.finish();

    return sink.count();
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_FORMAT_FORMATTED_SIZE_HPP
