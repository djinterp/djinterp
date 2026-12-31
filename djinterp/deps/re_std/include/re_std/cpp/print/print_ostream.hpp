/*******************************************************************************
* re_std [print]                                               print_ostream.hpp
*
* Print to a std::ostream:
*   print(stream, "{}", value) and println write to a stream what they write to
* a file, with the stream's own locale for the option L. What cannot be written
* sets badbit, as an inserter does; what a formatter throws goes on, and leaves
* the stream as it was. A stream's width does not matter to them.
*
*   THE UMBRELLA LEAVES IT OUT, for it brings <locale> in. In std these are in
* <ostream>.
*
*   ON WINDOWS std::cout, std::cerr and std::clog show Unicode on a console as
* print to stdout does. That needs <iostream> there.
*
* HOW TO USE
* ----------
*   Include this header beside <print>'s umbrella:
*
*   std::ofstream file("report.txt");
*   re_std::println(file, "{:<20}{:>8.2f}", name, value);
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
* path:      /include/re_std/cpp/print/print_ostream.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL: WRITING TO A STREAM
    -----------------------------
2.  VPRINT_UNICODE AND VPRINT_NONUNICODE
    ------------------------------------
3.  PRINT AND PRINTLN
    -----------------
*/

#ifndef RE_STD_PRINT_OSTREAM_HPP
#define RE_STD_PRINT_OSTREAM_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./print_write.hpp"             // print_text
#include "../format/format_context.hpp"    // format_args
#include "../format/format_locale.hpp"     // format_keep_locale
#include "../format/format_sink.hpp"       // format_string_sink
#include "../format/format_string.hpp"     // format_string
#include "../format/format_unicode.hpp"    // format_is_unicode
#include "../format/make_format_args.hpp"  // make_format_args
#include "../format/vformat.hpp"           // format_write_into
#include "../string_view/string_view_typedefs.hpp"  // string_view

// std
#include <cstddef>  // size_t
#include <iosfwd>   // ostream
#include <locale>   // locale

#if RE_STD_HAS_NATIVE_CONSOLE
    #include <cstdio>    // FILE, stdout, stderr
    #include <iostream>  // cout, cerr, clog
#endif


namespace re_std
{


//==============================================================================
// 1.  INTERNAL: WRITING TO A STREAM
//==============================================================================

namespace internal
{

    /**
     * @brief Finds the file behind a stream that is not of std's.
     *
     * @return nullptr.
     */
    template<typename Traits>
    std::FILE*
    print_file_of(
        const std::basic_streambuf<char, Traits>*
    ) noexcept
    {
        return nullptr;
    }

#if RE_STD_HAS_NATIVE_CONSOLE

    /**
     * @brief Finds the file behind a buffer that is one of std's own four
     *        streams'.
     *
     * @param[in] _buffer  the buffer.
     * @return stdout, stderr or nullptr.
     */
    inline
    std::FILE*
    print_file_of(
        const std::streambuf* _buffer
    )
    {
        if (_buffer == std::cout.rdbuf())
        {
            return stdout;
        }

        return ( (_buffer == std::cerr.rdbuf()) ||
                 (_buffer == std::clog.rdbuf()) )
                   ? stderr
                   : nullptr;
    }

#endif  // RE_STD_HAS_NATIVE_CONSOLE

    /**
     * @brief Writes a text to a stream, or to the console behind it.
     *
     * @param[in] _stream      the stream.
     * @param[in] _text        the text.
     * @param[in] _is_unicode  whether the text is UTF-8.
     * @return false when not all of it was written.
     */
    template<typename Traits>
    bool
    print_put(
        std::basic_ostream<char, Traits>& _stream,
        string_view                       _text,
        bool                              _is_unicode
    )
    {
        #if RE_STD_HAS_NATIVE_CONSOLE
            std::FILE* const file = internal::print_file_of(_stream.rdbuf());

            if ( (_is_unicode)      &&
                 (file != nullptr)  &&
                 (internal::print_console(file) != nullptr) )
            {
                _stream.flush();

                return !internal::print_text(file,
                                             _text,
                                             true);
            }
        #else
            static_cast<void>(_is_unicode);
        #endif

        // a stream counts in a signed type, whose name this header does not
        // need
        return static_cast<std::size_t>(
                   _stream.rdbuf()->sputn(_text.data(), _text.size())) ==
               _text.size();
    }

    /**
     * @brief Writes arguments to a stream by a format string, with its locale.
     *
     * @param[in] _stream      the stream.
     * @param[in] _format      the format string.
     * @param[in] _args        the arguments.
     * @param[in] _is_unicode  whether it is UTF-8.
     * @param[in] _is_line     whether the text is to end a line.
     * @throws format_error if the string is wrong, or no string for these
     *         arguments.
     */
    template<typename Traits>
    void
    print_inserted(
        std::basic_ostream<char, Traits>& _stream,
        string_view                       _format,
        format_args                       _args,
        bool                              _is_unicode,
        bool                              _is_line
    )
    {
        typedef std::basic_ostream<char, Traits> stream;

        typename stream::sentry ready(_stream);

        if (!ready)
        {
            return;
        }

        // what a formatter throws goes on as it is, and leaves the stream as it
        // was
        const std::locale         kept = _stream.getloc();
        const format_locale<char> locale =
            internal::format_keep_locale<char>(kept);
        format_string_sink<char>  text;
        bool                      done = false;

        internal::format_write_into<char>(text,
                                          _format,
                                          _args,
                                          &locale);

        if (_is_line)
        {
            text.put('\n');
        }

        #if RE_STD_HAS_EXCEPTIONS
            try
            {
                done = internal::print_put(_stream,
                                           text.view(),
                                           _is_unicode);
            }
            catch (...)
            {
                // the buffer threw: the stream is bad, and says so by the
                // buffer's own exception if it is to throw
                try
                {
                    _stream.setstate(stream::badbit);
                }
                catch (...)
                {}

                if ((_stream.exceptions() & stream::badbit) != 0)
                {
                    throw;
                }

                return;
            }
        #else
            done = internal::print_put(_stream,
                                       text.view(),
                                       _is_unicode);
        #endif

        if (!done)
        {
            _stream.setstate(stream::badbit);
        }

        return;
    }

}  // internal


//==============================================================================
// 2.  VPRINT_UNICODE AND VPRINT_NONUNICODE
//==============================================================================

/**
 * @brief Writes arguments to a stream by a format string; the text is UTF-8.
 *
 * @param[in] _stream  the stream.
 * @param[in] _format  the format string.
 * @param[in] _args    the arguments, from make_format_args.
 * @throws format_error if the string is wrong, or no string for these
 *         arguments.
 */
template<typename Traits>
void
vprint_unicode(
    std::basic_ostream<char, Traits>& _stream,
    string_view                       _format,
    format_args                       _args
)
{
    internal::print_inserted(_stream,
                             _format,
                             _args,
                             true,
                             false);

    return;
}

/**
 * @brief Writes arguments to a stream by a format string; the text is of any
 *        encoding.
 *
 * @param[in] _stream  the stream.
 * @param[in] _format  the format string.
 * @param[in] _args    the arguments, from make_format_args.
 * @throws format_error if the string is wrong, or no string for these
 *         arguments.
 */
template<typename Traits>
void
vprint_nonunicode(
    std::basic_ostream<char, Traits>& _stream,
    string_view                       _format,
    format_args                       _args
)
{
    internal::print_inserted(_stream,
                             _format,
                             _args,
                             false,
                             false);

    return;
}


//==============================================================================
// 3.  PRINT AND PRINTLN
//==============================================================================

/**
 * @brief Writes arguments to a stream.
 *
 * @param[in] _stream  the stream.
 * @param[in] _format  the format string: from C++20 on a constant, or what
 *                     dynamic_format gives.
 * @param[in] _args    the arguments.
 * @throws format_error if the string is wrong, which it can be here if it was
 *         not checked.
 */
template<typename... Args>
void
print(
    std::ostream&          _stream,
    format_string<Args...> _format,
    Args&&...              _args
)
{
    internal::print_inserted(_stream,
                             _format.get(),
                             re_std::make_format_args(_args...),
                             internal::format_is_unicode<char>::value,
                             false);

    return;
}

/**
 * @brief Writes arguments to a stream, and ends the line.
 *
 * @param[in] _stream  the stream.
 * @param[in] _format  the format string: from C++20 on a constant, or what
 *                     dynamic_format gives.
 * @param[in] _args    the arguments.
 * @throws format_error if the string is wrong, which it can be here if it was
 *         not checked.
 */
template<typename... Args>
void
println(
    std::ostream&          _stream,
    format_string<Args...> _format,
    Args&&...              _args
)
{
    internal::print_inserted(_stream,
                             _format.get(),
                             re_std::make_format_args(_args...),
                             internal::format_is_unicode<char>::value,
                             true);

    return;
}

/**
 * @brief Ends a line in a stream (C++26).
 *
 * @param[in] _stream  the stream.
 */
template<typename Traits>
void
println(
    std::basic_ostream<char, Traits>& _stream
)
{
    internal::print_inserted(_stream,
                             string_view(),
                             format_args(),
                             false,
                             true);

    return;
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_PRINT_OSTREAM_HPP
