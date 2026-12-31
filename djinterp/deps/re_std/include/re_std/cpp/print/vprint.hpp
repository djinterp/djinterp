/*******************************************************************************
* re_std [print]                                                      vprint.hpp
*
* Print with arguments that are kept already:
*   vprint_unicode and vprint_nonunicode take a format string of any kind and
* the arguments as make_format_args keeps them. print and println call one of
* them: the first where the compiler writes its literals in UTF-8. The two
* differ on a console of Windows alone, which the first writes to in UTF-16.
*
*   THE BUFFERED ONES ARE THE SAME HERE. In C++26 they make the text before they
* lock the file, and those without the word write into the file as they go.
* These never do: a text goes out whole or, if a formatter throws, not at all.
*
* HOW TO USE
* ----------
*   Include this header, or <print>'s umbrella, for re_std::vprint_unicode, part
* of re_std's <print>.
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
* path:      /include/re_std/cpp/print/vprint.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VPRINT_UNICODE
    --------------
2.  VPRINT_NONUNICODE
    -----------------
*/

#ifndef RE_STD_PRINT_VPRINT_HPP
#define RE_STD_PRINT_VPRINT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./print_write.hpp"             // print_formatted
#include "../format/format_context.hpp"  // format_args
#include "../string_view/string_view_typedefs.hpp"  // string_view

// std
#include <cstdio>  // FILE, stdout


namespace re_std
{


//==============================================================================
// 1.  VPRINT_UNICODE
//==============================================================================

/**
 * @brief Writes arguments to a file by a format string; the text is UTF-8.
 *
 * @note    The text is made before the file is locked, as
 *          vprint_unicode_buffered's is.
 *
 * @param[in] _stream  the file.
 * @param[in] _format  the format string.
 * @param[in] _args    the arguments, from make_format_args.
 * @throws format_error if the string is wrong, or no string for these
 *         arguments.
 * @throws system_error if the text could not be written.
 */
inline
void
vprint_unicode(
    std::FILE*  _stream,
    string_view _format,
    format_args _args
)
{
    internal::print_formatted(_stream,
                              _format,
                              _args,
                              true,
                              false);

    return;
}

/**
 * @brief Writes arguments to stdout by a format string; the text is UTF-8.
 *
 * @param[in] _format  the format string.
 * @param[in] _args    the arguments, from make_format_args.
 * @throws format_error if the string is wrong, or no string for these
 *         arguments.
 * @throws system_error if the text could not be written.
 */
inline
void
vprint_unicode(
    string_view _format,
    format_args _args
)
{
    re_std::vprint_unicode(stdout,
                           _format,
                           _args);

    return;
}

/**
 * @brief Writes arguments to a file by a format string; the text is UTF-8.
 *
 * @param[in] _stream  the file.
 * @param[in] _format  the format string.
 * @param[in] _args    the arguments, from make_format_args.
 * @throws format_error if the string is wrong, or no string for these
 *         arguments.
 * @throws system_error if the text could not be written.
 */
inline
void
vprint_unicode_buffered(
    std::FILE*  _stream,
    string_view _format,
    format_args _args
)
{
    internal::print_formatted(_stream,
                              _format,
                              _args,
                              true,
                              false);

    return;
}

/**
 * @brief Writes arguments to stdout by a format string; the text is UTF-8.
 *
 * @param[in] _format  the format string.
 * @param[in] _args    the arguments, from make_format_args.
 * @throws format_error if the string is wrong, or no string for these
 *         arguments.
 * @throws system_error if the text could not be written.
 */
inline
void
vprint_unicode_buffered(
    string_view _format,
    format_args _args
)
{
    re_std::vprint_unicode_buffered(stdout,
                                    _format,
                                    _args);

    return;
}


//==============================================================================
// 2.  VPRINT_NONUNICODE
//==============================================================================

/**
 * @brief Writes arguments to a file by a format string; the text is of any
 *        encoding.
 *
 * @note    The text is made before the file is locked, as
 *          vprint_nonunicode_buffered's is.
 *
 * @param[in] _stream  the file.
 * @param[in] _format  the format string.
 * @param[in] _args    the arguments, from make_format_args.
 * @throws format_error if the string is wrong, or no string for these
 *         arguments.
 * @throws system_error if the text could not be written.
 */
inline
void
vprint_nonunicode(
    std::FILE*  _stream,
    string_view _format,
    format_args _args
)
{
    internal::print_formatted(_stream,
                              _format,
                              _args,
                              false,
                              false);

    return;
}

/**
 * @brief Writes arguments to stdout by a format string; the text is of any
 *        encoding.
 *
 * @param[in] _format  the format string.
 * @param[in] _args    the arguments, from make_format_args.
 * @throws format_error if the string is wrong, or no string for these
 *         arguments.
 * @throws system_error if the text could not be written.
 */
inline
void
vprint_nonunicode(
    string_view _format,
    format_args _args
)
{
    re_std::vprint_nonunicode(stdout,
                              _format,
                              _args);

    return;
}

/**
 * @brief Writes arguments to a file by a format string; the text is of any
 *        encoding.
 *
 * @param[in] _stream  the file.
 * @param[in] _format  the format string.
 * @param[in] _args    the arguments, from make_format_args.
 * @throws format_error if the string is wrong, or no string for these
 *         arguments.
 * @throws system_error if the text could not be written.
 */
inline
void
vprint_nonunicode_buffered(
    std::FILE*  _stream,
    string_view _format,
    format_args _args
)
{
    internal::print_formatted(_stream,
                              _format,
                              _args,
                              false,
                              false);

    return;
}

/**
 * @brief Writes arguments to stdout by a format string; the text is of any
 *        encoding.
 *
 * @param[in] _format  the format string.
 * @param[in] _args    the arguments, from make_format_args.
 * @throws format_error if the string is wrong, or no string for these
 *         arguments.
 * @throws system_error if the text could not be written.
 */
inline
void
vprint_nonunicode_buffered(
    string_view _format,
    format_args _args
)
{
    re_std::vprint_nonunicode_buffered(stdout,
                                       _format,
                                       _args);

    return;
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_PRINT_VPRINT_HPP
