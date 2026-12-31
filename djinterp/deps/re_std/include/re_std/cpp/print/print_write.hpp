/*******************************************************************************
* re_std [print]                                                 print_write.hpp
*
* How <print> writes:
*   a text is made whole and then given to the C library in one call, so that
* what two threads print does not mix. Up to 256 characters are made with no
* memory asked for.
*
*   ON WINDOWS a console takes bytes in its code page, which is seldom UTF-8. So
* a text of UTF-8 that is for a console goes to it as UTF-16, by WriteConsoleW,
* and one that is for a file or a pipe goes there as it is.
*
* HOW TO USE
* ----------
*   Nothing here is for a program to include: it is what the rest of <print> is
* made of.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   RE_STD_HAS_NATIVE_CONSOLE: whether a console is written to by the calls of
* Windows. 1 on Windows and 0 elsewhere; a program that may not call them, as
* one for its store may not, defines it as 0.
*
*
* requires:  C++11 <--> C++26
* path:      /include/re_std/cpp/print/print_write.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FROM UTF-8 TO UTF-16
    --------------------
2.  THE CONSOLE OF WINDOWS
    ----------------------
3.  WRITING A TEXT
    --------------
*/

#ifndef RE_STD_PRINT_WRITE_HPP
#define RE_STD_PRINT_WRITE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER


// RE_STD_HAS_NATIVE_CONSOLE
//   constant: 1 where a terminal shows Unicode only by a call of the system's.
#ifndef RE_STD_HAS_NATIVE_CONSOLE
    #if ( defined(_WIN32) &&                                                   \
          !defined(__CYGWIN__) )
        #define RE_STD_HAS_NATIVE_CONSOLE 1
    #else
        #define RE_STD_HAS_NATIVE_CONSOLE 0
    #endif
#endif  // RE_STD_HAS_NATIVE_CONSOLE

#include "../cstdint/cstdint.hpp"       // uint_least32_t
#include "../format/format_context.hpp"  // format_args
#include "../format/format_sink.hpp"    // format_string_sink
#include "../format/format_unicode.hpp"  // format_decode
#include "../format/vformat.hpp"        // format_write_into
#include "../string_view/string_view_typedefs.hpp"  // string_view
#include "../system_error/errc.hpp"              // errc
#include "../system_error/error_code.hpp"        // error_code
#include "../system_error/generic_category.hpp"  // generic_category
#include "../system_error/system_category.hpp"   // system_category
#include "../system_error/system_error.hpp"      // system_error
#include "../type_traits/integral_constant.hpp"  // integral_constant

// std
#include <cerrno>   // errno
#include <cstddef>  // size_t, ptrdiff_t
#include <cstdio>   // FILE, fflush, fwrite
#include <cstdlib>  // abort

#if RE_STD_HAS_NATIVE_CONSOLE
    #include <io.h>  // _get_osfhandle

    // GetConsoleMode, WriteConsoleW, GetLastError
    //   function: the system's, as windows.h declares them. That header is not
    // included for them: it brings a thousand macros into every program.
    extern "C"
    {
        __declspec(dllimport) int __stdcall GetConsoleMode(void*,
                                                           unsigned long*);
        __declspec(dllimport) int __stdcall WriteConsoleW(void*,
                                                          const void*,
                                                          unsigned long,
                                                          unsigned long*,
                                                          void*);
        __declspec(dllimport) unsigned long __stdcall GetLastError(void);
    }
#endif

namespace re_std
{
namespace internal
{


//==============================================================================
// 1.  FROM UTF-8 TO UTF-16
//==============================================================================

    /**
     * @brief Makes UTF-16 of the UTF-8 a text begins with, as much as there is
     *        room for.
     *
     * @note    What is no character becomes U+FFFD, as the standard recommends.
     *
     * @param[in,out] _at     the text; and then what is left of it.
     * @param[in]     _end    its end.
     * @param[out]    _room   where to; a type of 16 bits or more.
     * @param[in]     _count  how many units there is room for; 2 at least.
     * @return how many units were written.
     */
    template<typename Unit>
    std::size_t
    print_widen(
        const char*& _at,
        const char*  _end,
        Unit*        _room,
        std::size_t  _count
    )
    {
        std::size_t size = 0;

        // a character is of two units at most
        while ( (_at != _end) &&
                ((_count - size) >= 2) )
        {
            const format_point point =
                internal::format_decode(_at,
                                        _end,
                                        integral_constant<int, 1>());
            const uint_least32_t code = point.valid ? point.code : 0xFFFDu;

            if (code < 0x10000u)
            {
                _room[size] = static_cast<Unit>(code);
                ++size;
            }
            else
            {
                _room[size]     = static_cast<Unit>(0xD7C0u + (code >> 10));
                _room[size + 1] = static_cast<Unit>(0xDC00u + (code & 0x3FFu));
                size           += 2;
            }

            _at += point.units;
        }

        return size;
    }


//==============================================================================
// 2.  THE CONSOLE OF WINDOWS
//==============================================================================

#if RE_STD_HAS_NATIVE_CONSOLE

    /**
     * @brief Finds the console that a file writes to.
     *
     * @param[in] _stream  the file.
     * @return its handle, or nullptr where the file is another thing: on a
     *         disk, a pipe, or nothing.
     */
    inline
    void*
    print_console(
        std::FILE* _stream
    ) noexcept
    {
        const int file = ::_fileno(_stream);

        if (file < 0)
        {
            return nullptr;
        }

        const std::ptrdiff_t handle = static_cast<std::ptrdiff_t>(
            ::_get_osfhandle(file));
        unsigned long        mode   = 0;

        // -1 is the handle of no file, and what has no mode is no console
        if ( (handle == -1) ||
             (::GetConsoleMode(reinterpret_cast<void*>(handle), &mode) == 0) )
        {
            return nullptr;
        }

        return reinterpret_cast<void*>(handle);
    }

    /**
     * @brief Writes a text to a console, whatever its code page.
     *
     * @param[in] _console  its handle.
     * @param[in] _text     the text.
     * @return the error of the system, or none.
     */
    inline
    error_code
    print_to_console(
        void*       _console,
        string_view _text
    ) noexcept
    {
        const char*       at  = _text.data();
        const char* const end = at + _text.size();
        wchar_t           room[512];

        while (at != end)
        {
            const std::size_t size = internal::print_widen(at,
                                                           end,
                                                           room,
                                                           512);

            // a console may take fewer than it is offered
            for (std::size_t done = 0; done != size;)
            {
                unsigned long taken = 0;

                if ( (::WriteConsoleW(_console,
                                      room + done,
                                      static_cast<unsigned long>(size - done),
                                      &taken,
                                      nullptr) == 0) ||
                     (taken == 0) )
                {
                    const int failed = static_cast<int>(::GetLastError());

                    // one that took nothing and says nothing has failed too
                    return (failed != 0)
                               ? error_code(failed,
                                            system_category())
                               : error_code(static_cast<int>(errc::io_error),
                                            generic_category());
                }

                done += taken;
            }
        }

        return error_code();
    }

#endif  // RE_STD_HAS_NATIVE_CONSOLE


//==============================================================================
// 3.  WRITING A TEXT
//==============================================================================

    /**
     * @brief Writes a text to a file, all of it at once, so that no other
     *        thread writes into it.
     *
     * @param[in] _stream      the file.
     * @param[in] _text        the text.
     * @param[in] _is_unicode  whether the text is UTF-8, which a console of
     *                         Windows is given as UTF-16.
     * @return why it could not be written, or no error.
     */
    inline
    error_code
    print_text(
        std::FILE*  _stream,
        string_view _text,
        bool        _is_unicode
    ) noexcept
    {
        // a call of the C library says why it failed in errno, and nowhere that
        // it did not
        const int before = errno;
        bool      done   = true;

        errno = 0;

        #if RE_STD_HAS_NATIVE_CONSOLE
            void* const console =
                (_is_unicode) ? internal::print_console(_stream) : nullptr;

            if (console != nullptr)
            {
                // what the file still holds comes before
                if (std::fflush(_stream) == 0)
                {
                    errno = before;

                    return internal::print_to_console(console,
                                                      _text);
                }

                done = false;
            }
        #else
            static_cast<void>(_is_unicode);
        #endif

        done = ( (done) &&
                 (std::fwrite(_text.data(), 1, _text.size(), _stream) ==
                  _text.size()) );

        const int failed =
            (errno != 0) ? errno : static_cast<int>(errc::io_error);

        errno = before;

        return done ? error_code() : error_code(failed,
                                                generic_category());
    }

    /**
     * @brief Throws a system_error.
     *
     * @warning With exceptions off it aborts the program.
     *
     * @param[in] _error  why.
     */
    [[noreturn]] inline
    void
    print_throw(
        const error_code& _error
    )
    {
        #if RE_STD_HAS_EXCEPTIONS
            throw system_error(_error,
                               "print");
        #else
            static_cast<void>(_error);
            std::abort();
        #endif
    }

    /**
     * @brief Writes arguments to a file by a format string.
     *
     * @param[in] _stream      the file.
     * @param[in] _format      the format string.
     * @param[in] _args        the arguments.
     * @param[in] _is_unicode  whether it is UTF-8.
     * @param[in] _is_line     whether the text is to end a line.
     * @throws format_error if the string is wrong, or no string for these
     *         arguments.
     * @throws system_error if the text could not be written.
     */
    inline
    void
    print_formatted(
        std::FILE*  _stream,
        string_view _format,
        format_args _args,
        bool        _is_unicode,
        bool        _is_line
    )
    {
        // the text is made before any of it is written: an exception on the way
        // leaves the file as it was, and a formatter that prints does not print
        // into it
        format_string_sink<char> text;

        internal::format_write_into<char>(text,
                                          _format,
                                          _args,
                                          nullptr);

        if (_is_line)
        {
            text.put('\n');
        }

        const error_code error = internal::print_text(_stream,
                                                      text.view(),
                                                      _is_unicode);

        if (error)
        {
            internal::print_throw(error);
        }

        return;
    }

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_PRINT_WRITE_HPP
