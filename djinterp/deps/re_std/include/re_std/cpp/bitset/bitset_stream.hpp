/*******************************************************************************
* re_std [bitset]                                              bitset_stream.hpp
*
* Bitsets and streams:
*   operator<< writes a bitset as its to_string() is, and operator>> reads one.
* The streams are std's own; this header names them, from <iosfwd>, and does not
* include them, so a program that writes one includes <iostream> or <sstream> as
* it does already for its stream.
*
* HOW TO USE
* ----------
*   Include this header, and the stream's own, for the operators << and >> of
* re_std::bitset, part of re_std's <bitset>.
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
* path:      /include/re_std/cpp/bitset/bitset_stream.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef RE_STD_BITSET_STREAM_HPP
#define RE_STD_BITSET_STREAM_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./bitset.hpp"                 // bitset
#include "../string/string_stream.hpp"  // operator<<, string_read_threw

// std
#include <cstddef>  // size_t
#include <iosfwd>   // basic_istream, basic_ostream


namespace re_std
{

/**
 * @brief Writes a bitset to a stream: its characters, in the stream's width.
 *
 * @param[in,out] _stream  the stream.
 * @param[in]     _bits    the bitset.
 * @return _stream.
 */
template<typename CharT,
         typename StreamTraits,
         std::size_t N>
std::basic_ostream<CharT, StreamTraits>&
operator<<(
    std::basic_ostream<CharT, StreamTraits>& _stream,
    const bitset<N>&                         _bits
)
{
    return (_stream << _bits.template to_string<CharT>(_stream.widen('0'),
                                                       _stream.widen('1')));
}

/**
 * @brief Reads a bitset from a stream: past the spaces, up to N characters that
 *        are a zero or a one.
 *
 * @param[in,out] _stream  the stream; it fails where there is no such
 *                         character.
 * @param[out]    _bits    the bitset; every bit clear where it fails.
 * @return _stream.
 */
template<typename CharT,
         typename StreamTraits,
         std::size_t N>
std::basic_istream<CharT, StreamTraits>&
operator>>(
    std::basic_istream<CharT, StreamTraits>& _stream,
    bitset<N>&                               _bits
)
{
    typedef std::basic_istream<CharT, StreamTraits> stream;
    typedef typename stream::int_type int_type;

    typename stream::sentry ready(_stream);

    if (!ready)
    {
        return _stream;
    }

    const CharT              zero  = _stream.widen('0');
    const CharT              one   = _stream.widen('1');
    typename stream::iostate state = stream::goodbit;
    basic_string<CharT>      text;

    #if RE_STD_HAS_EXCEPTIONS
        try
    #endif
    {
        while (text.size() < N)
        {
            const int_type at = _stream.rdbuf()->sgetc();

            if (StreamTraits::eq_int_type(at, StreamTraits::eof()))
            {
                state |= stream::eofbit;

                break;
            }

            const CharT character = StreamTraits::to_char_type(at);

            if ( (!StreamTraits::eq(character, zero)) &&
                 (!StreamTraits::eq(character, one)) )
            {
                break;
            }

            text.push_back(character);
            _stream.rdbuf()->sbumpc();
        }
    }
    #if RE_STD_HAS_EXCEPTIONS
        catch (...)
        {
            internal::string_read_threw(_stream);
        }
    #endif

    _bits = bitset<N>(text,
                      0,
                      N,
                      zero,
                      one);

    if ( (N != 0) &&
         (text.empty()) )
    {
        state |= stream::failbit;
    }

    if (state != stream::goodbit)
    {
        _stream.setstate(state);
    }

    return _stream;
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_BITSET_STREAM_HPP
