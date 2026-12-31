/*******************************************************************************
* re_std [format]                                                format_scan.hpp
*
* How a format string is read:
*   text, with {{ and }} for a brace, and fields: {}, {0}, {:options} and
* {0:options}. It is read the same way to check it, as the program compiles, and
* to write by it.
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
* path:      /include/re_std/cpp/format/format_scan.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef RE_STD_FORMAT_SCAN_HPP
#define RE_STD_FORMAT_SCAN_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./format_error.hpp"          // format_throw
#include "./format_parse_context.hpp"  // basic_format_parse_context
#include "./format_spec.hpp"           // format_parse_id

// std
#include <cstddef>  // size_t


namespace re_std
{
namespace internal
{

    /**
     * @brief Goes through a format string, and has every text and every field
     *        of it taken.
     *
     * @param[in,out] _context  the string.
     * @param[in,out] _taker    takes them: text(first, last) the texts, and
     *                          field(id) the options of an argument, which it
     *                          reads from the context.
     * @throws format_error if the string is wrong.
     */
    template<typename CharT,
             typename Taker>
    RE_STD_CONSTEXPR_CPP20
    void
    format_scan(
        basic_format_parse_context<CharT>& _context,
        Taker&                             _taker
    )
    {
        const CharT*       at   = _context.begin();
        const CharT*       text = at;
        const CharT* const end  = _context.end();

        while (at != end)
        {
            const CharT brace = *at;

            if ( (brace != '{') &&
                 (brace != '}') )
            {
                ++at;
                continue;
            }

            ++at;

            // two of them are one in the text, which is the first of them
            if ( (at != end) &&
                 (*at == brace) )
            {
                _taker.text(text,
                            at);
                ++at;
                text = at;
                continue;
            }

            if ( (brace == '}') ||
                 (at == end) )
            {
                internal::format_throw("format: a brace without its other");
            }

            _taker.text(text,
                        at - 1);

            const int id = internal::format_parse_id(_context,
                                                     at,
                                                     end);

            if ( (at != end) &&
                 (*at == ':') )
            {
                ++at;
            }
            else if ( (at == end) ||
                      (*at != '}') )
            {
                internal::format_throw("format: a brace without its other");
            }

            _context.advance_to(at);
            _taker.field(static_cast<std::size_t>(id));
            at = _context.begin();

            if ( (at == end) ||
                 (*at != '}') )
            {
                internal::format_throw("format: a brace without its other");
            }

            ++at;
            text = at;
        }

        _taker.text(text,
                    end);

        return;
    }

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_FORMAT_SCAN_HPP
