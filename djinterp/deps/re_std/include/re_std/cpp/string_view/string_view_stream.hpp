/*******************************************************************************
* re_std [string_view]                                    string_view_stream.hpp
*
* string_view stream operator header:
*   operator<< writes a view to a stream, in the stream's width and with its
* fill character, as std's does. The streams are std's own, which the runtime
* owns; the operator is re_std's.
*
*   THIS HEADER NAMES THE STREAMS AND DOES NOT INCLUDE THEM. It takes their
* declarations from <iosfwd>, so that <string_view> costs a program that writes
* nothing no iostreams. A program that writes includes <ostream>, <iostream> or
* <sstream>, as it does already for its stream.
*
*   THE TRAITS MAY DIFFER. std's operator asks that a view and its stream have
* the same character traits; a re_std::string_view has re_std's and std::cout
* has std's, so this one takes both.
*
* HOW TO USE
* ----------
*   Include this header, and the stream's own, for the operator << of
* re_std::basic_string_view, part of re_std's <string_view>.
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
* requires:  C++98 <--> C++26
* path:      /include/re_std/cpp/string_view/string_view_stream.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL: A TEXT IN A FIELD
    ---------------------------
2.  THE OPERATOR
    ------------
*/

#ifndef RE_STD_STRING_VIEW_STREAM_HPP
#define RE_STD_STRING_VIEW_STREAM_HPP 1

// re_std
#include "../../config.hpp"         // RE_STD_* configuration
#include "./basic_string_view.hpp"  // basic_string_view

// std
#include <cstddef>  // size_t
#include <iosfwd>   // basic_ostream


namespace re_std
{


//==============================================================================
// 1.  INTERNAL: A TEXT IN A FIELD
//==============================================================================

namespace internal
{

    /**
     * @brief Writes a character to a stream's buffer again and again.
     *
     * @param[in,out] _stream     the stream.
     * @param[in]     _character  the character.
     * @param[in]     _count      how many of it.
     * @return false when the buffer took no more.
     */
    template<typename CharT,
             typename StreamTraits>
    bool
    sv_fill(
        std::basic_ostream<CharT, StreamTraits>& _stream,
        CharT                                    _character,
        std::size_t                              _count
    )
    {
        for (; _count != 0; --_count)
        {
            if (StreamTraits::eq_int_type(_stream.rdbuf()->sputc(_character),
                                          StreamTraits::eof()))
            {
                return false;
            }
        }

        return true;
    }

    /**
     * @brief Writes a text to a stream's buffer, filled out to the stream's
     *        width.
     *
     * @param[in,out] _stream  the stream.
     * @param[in]     _text    the text.
     * @param[in]     _count   how many characters it has.
     * @return false when the buffer took no more.
     */
    template<typename CharT,
             typename StreamTraits>
    bool
    sv_field(
        std::basic_ostream<CharT, StreamTraits>& _stream,
        const CharT*                             _text,
        std::size_t                              _count
    )
    {
        typedef std::basic_ostream<CharT, StreamTraits> stream;

        const std::size_t width = static_cast<std::size_t>(
            (_stream.width() > 0) ? _stream.width() : 0);
        const std::size_t fill  = (width > _count) ? (width - _count) : 0;
        const bool        first = ( (_stream.flags() & stream::adjustfield) !=
                                    stream::left );

        if ( (first) &&
             (!internal::sv_fill(_stream, _stream.fill(), fill)) )
        {
            return false;
        }

        // a stream counts in a signed type, whose name this header does not
        // need
        if (static_cast<std::size_t>(
                _stream.rdbuf()->sputn(_text, _count)) != _count)
        {
            return false;
        }

        return ( (first) ||
                 (internal::sv_fill(_stream, _stream.fill(), fill)) );
    }

    /**
     * @brief Writes a text to a stream, as the standard's inserters do: behind
     *        a sentry, in the stream's width, which it then sets to 0.
     *
     * @param[in,out] _stream  the stream.
     * @param[in]     _text    the text.
     * @param[in]     _count   how many characters it has.
     * @return _stream.
     */
    template<typename CharT,
             typename StreamTraits>
    std::basic_ostream<CharT, StreamTraits>&
    sv_insert(
        std::basic_ostream<CharT, StreamTraits>& _stream,
        const CharT*                             _text,
        std::size_t                              _count
    )
    {
        typedef std::basic_ostream<CharT, StreamTraits> stream;

        typename stream::sentry ready(_stream);

        if (!ready)
        {
            return _stream;
        }

        bool written = false;

        #if RE_STD_HAS_EXCEPTIONS
            try
            {
                written = internal::sv_field(_stream, _text, _count);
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

                return _stream;
            }
        #else
            written = internal::sv_field(_stream, _text, _count);
        #endif

        _stream.width(0);

        if (!written)
        {
            _stream.setstate(stream::badbit);
        }

        return _stream;
    }

}  // internal


//==============================================================================
// 2.  THE OPERATOR
//==============================================================================

/**
 * @brief Writes the characters a view views to a stream.
 *
 * @note    The stream's traits need not be the view's: a std stream has std's.
 *
 * @param[in,out] _stream  the stream.
 * @param[in]     _view    the view.
 * @return _stream.
 */
template<typename CharT,
         typename StreamTraits,
         typename Traits>
std::basic_ostream<CharT, StreamTraits>&
operator<<(
    std::basic_ostream<CharT, StreamTraits>& _stream,
    basic_string_view<CharT, Traits>         _view
)
{
    return internal::sv_insert(_stream,
                               _view.data(),
                               _view.size());
}

}  // re_std


#endif  // RE_STD_STRING_VIEW_STREAM_HPP
