/*******************************************************************************
* re_std [format]                                              format_escape.hpp
*
* The type ? of strings and characters, which shows what is in them:
*   a text is written between quotes, with \t, \n, \r, \" and \\ for those
* characters, \u{...} for one that would not be seen or would change the one
* before it, and \x{...} for code units that are no character.
*
* HOW TO USE
* ----------
*   A header of re_std's <format> includes this one; a program has no need to.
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
* path:      /include/re_std/cpp/format/format_escape.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef RE_STD_FORMAT_ESCAPE_HPP
#define RE_STD_FORMAT_ESCAPE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./format_sink.hpp"            // format_sink
#include "./format_unicode.hpp"         // format_decode, format_character
#include "../charconv/to_chars.hpp"     // to_chars
#include "../cstdint/cstdint.hpp"       // uint_least32_t

// std
#include <cstddef>  // size_t


namespace re_std
{
namespace internal
{

    /**
     * @brief Writes a number as an escape sequence, such as \u{1f}.
     *
     * @param[in,out] _sink    where to write.
     * @param[in]     _letter  u or x.
     * @param[in]     _code    the number.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    format_escape_code(
        format_sink<CharT>& _sink,
        char                _letter,
        uint_least32_t      _code
    )
    {
        char             text[12] = {'\\', _letter, '{'};
        to_chars_result  written  = re_std::to_chars(text + 3,
                                                     text + 11,
                                                     _code,
                                                     16);

        *written.ptr = '}';
        _sink.write_ascii(text,
                          static_cast<std::size_t>((written.ptr + 1) - text));

        return;
    }

    /**
     * @brief Writes a text as a literal of C++ would have it, between quotes.
     *
     * @param[in,out] _sink   where to write.
     * @param[in]     _at     the text.
     * @param[in]     _end    its end.
     * @param[in]     _quote  the quote: '"', or '\'' for a character.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    format_escape(
        format_sink<CharT>& _sink,
        const CharT*        _at,
        const CharT*        _end,
        CharT               _quote
    )
    {
        // whether the character before was written as it is, so that one that
        // extends it has something to stand on
        bool stands = false;

        _sink.put(_quote);

        while (_at != _end)
        {
            const format_point point = internal::format_decode(_at,
                                                               _end);
            const CharT        first = *_at;
            char               short_form = '\0';

            switch (point.code)
            {
                case '\t': short_form = 't'; break;
                case '\n': short_form = 'n'; break;
                case '\r': short_form = 'r'; break;
                default:   break;
            }

            if ( (point.valid) &&
                 ( (first == '\\') ||
                   (first == _quote) ) )
            {
                short_form = static_cast<char>(first);
            }

            if (!point.valid)
            {
                for (int i = 0; i < point.units; ++i)
                {
                    internal::format_escape_code(
                        _sink,
                        'x',
                        internal::format_unit(_at[i]));
                }

                stands = false;
            }
            else if (short_form != '\0')
            {
                _sink.put(static_cast<CharT>('\\'));
                _sink.put(static_cast<CharT>(short_form));
                stands = false;
            }
            else
            {
                // what is not Unicode is known where it is ASCII, and only
                // there
                const bool is_known =
                    ( (point.code >= 0x7Fu) &&
                      ( (format_is_unicode<CharT>::value) ||
                        (point.code == 0x7Fu) ) );
                const uint_least32_t entry =
                    (is_known) ? internal::format_character(point.code) : 0u;
                const bool hidden =
                    ( (point.code < 0x20u) ||
                      ( (is_known) &&
                        (internal::format_is_hidden(entry)) ) );

                if ( (hidden) ||
                     ( (!stands) &&
                       (internal::format_is_extending(entry)) ) )
                {
                    internal::format_escape_code(_sink,
                                                 'u',
                                                 point.code);
                    stands = false;
                }
                else
                {
                    _sink.write(_at,
                                static_cast<std::size_t>(point.units));
                    stands = true;
                }
            }

            _at += point.units;
        }

        _sink.put(_quote);

        return;
    }

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_FORMAT_ESCAPE_HPP
