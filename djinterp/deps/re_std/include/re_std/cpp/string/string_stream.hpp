/*******************************************************************************
* re_std [string]                                              string_stream.hpp
*
* Strings and streams:
*   operator<< writes a string, operator>> reads a word, and getline a line. The
* streams are std's own, which the runtime owns; the operators are re_std's.
*
*   THIS HEADER NAMES THE STREAMS AND DOES NOT INCLUDE THEM. It takes their
* declarations from <iosfwd>, so that <string> costs a program that reads and
* writes nothing no iostreams. A program that does includes <iostream>,
* <fstream> or <sstream>, as it does already for its stream.
*
*   THE TRAITS MAY DIFFER. std's operators ask that a string and its stream have
* the same character traits; a re_std::string has re_std's and std::cin has
* std's, so these take both.
*
*   A WORD ENDS AT WHAT THE STREAM CALLS A SPACE, which is its locale's to say.
* This header has no <locale> to ask, and lets the stream read the word itself,
* into an array, as often as it takes.
*
* HOW TO USE
* ----------
*   Include this header, and the stream's own, for the operators << and >> and
* the getline of re_std::basic_string, part of re_std's <string>.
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
* path:      /include/re_std/cpp/string/string_stream.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL: READING
    -----------------
2.  THE OPERATORS
    -------------
3.  GETLINE
    -------
*/

#ifndef RE_STD_STRING_STREAM_HPP
#define RE_STD_STRING_STREAM_HPP 1

// re_std
#include "../../config.hpp"                       // RE_STD_* configuration
#include "./basic_string.hpp"                     // basic_string
#include "../string_view/string_view_stream.hpp"  // sv_insert

// std
#include <cstddef>  // size_t
#include <iosfwd>   // basic_istream, basic_ostream


namespace re_std
{


//==============================================================================
// 1.  INTERNAL: READING
//==============================================================================

namespace internal
{

    // string_reading
    //   class: puts back, however a reading ends, what it changes of a stream.
    template<typename Stream>
    class string_reading
    {
        // flags
        //   type: the stream's flags.
        typedef typename Stream::fmtflags flags;

        // not copied: it puts back once
        string_reading(const string_reading&);
        string_reading& operator=(const string_reading&);

        Stream& m_stream;
        flags   m_flags;

    public:
        /**
         * @brief Keeps what a stream has, and stops it from skipping spaces.
         *
         * @param[in,out] _stream  the stream.
         */
        explicit
        string_reading(
            Stream& _stream
        )
            : m_stream(_stream),
              m_flags(_stream.flags())
        {
            _stream.unsetf(Stream::skipws);
        }

        /**
         * @brief Puts it back, with a width of 0.
         */
        ~string_reading()
        {
            m_stream.flags(m_flags);
            m_stream.width(0);
        }
    };

    /**
     * @brief Appends to a string what a stream's own reading of a word into an
     *        array gives, one array after another.
     *
     * @param[in,out] _stream  the stream, past the spaces.
     * @param[in,out] _text    the string; empty.
     * @param[in]     _most    the most characters to read.
     * @return the stream's state after it.
     */
    template<typename Stream,
             typename String>
    typename Stream::iostate
    string_read_word(
        Stream&     _stream,
        String&     _text,
        std::size_t _most
    )
    {
        typedef typename Stream::char_type char_type;

        const std::size_t        room = 128;
        const char_type          none = char_type();
        char_type                piece[room];
        typename Stream::iostate state = Stream::goodbit;

        while (_most != 0)
        {
            const std::size_t count = (_most < (room - 1)) ? _most : (room - 1);

            // the array is ended by a null, and a null may be read into it too:
            // what is behind the last null was not written, and is not one
            for (std::size_t i = 0; i < room; ++i)
            {
                piece[i] = static_cast<char_type>(1);
            }

            _stream.width(static_cast<int>(count + 1));
            _stream >> piece;

            std::size_t size = room;

            while ( (size != 0) &&
                    (piece[size - 1] != none) )
            {
                --size;
            }

            size = (size == 0) ? 0 : (size - 1);
            _text.append(piece,
                         static_cast<typename String::size_type>(size));
            _most -= size;
            state  = _stream.rdstate();

            if ( (size < count) ||
                 (state != Stream::goodbit) )
            {
                break;
            }
        }

        // a word that ends where an array did is followed by an empty one,
        // which the stream calls a failure
        if (!_text.empty())
        {
            state &= ~Stream::failbit;
        }

        return state;
    }

    /**
     * @brief Reads characters up to one that ends them, or to the end of the
     *        stream.
     *
     * @param[in,out] _stream  the stream.
     * @param[in,out] _text    the string; empty.
     * @param[in]     _end     the character that ends them; it is read, and not
     *                         kept.
     * @return what the stream is to be told.
     */
    template<typename Stream,
             typename String>
    typename Stream::iostate
    string_read_line(
        Stream&                    _stream,
        String&                    _text,
        typename Stream::char_type _end
    )
    {
        typedef typename Stream::traits_type traits;
        typedef typename Stream::int_type    int_type;

        const int_type  over  = traits::eof();
        const int_type  end   = traits::to_int_type(_end);
        const typename String::size_type most = _text.max_size();
        int_type        at    = _stream.rdbuf()->sgetc();

        for (;;)
        {
            if (traits::eq_int_type(at, over))
            {
                return (_text.empty()) ? (Stream::eofbit | Stream::failbit)
                                       : (Stream::eofbit);
            }

            if (traits::eq_int_type(at, end))
            {
                _stream.rdbuf()->sbumpc();

                return Stream::goodbit;
            }

            if (_text.size() == most)
            {
                return Stream::failbit;
            }

            _text.push_back(traits::to_char_type(at));
            at = _stream.rdbuf()->snextc();
        }
    }

    /**
     * @brief Tells a stream that its buffer threw: it is bad, and the buffer's
     *        own exception goes on if the stream is to throw. Called where that
     *        exception is caught.
     *
     * @param[in,out] _stream  the stream.
     */
    template<typename Stream>
    inline
    void
    string_read_threw(
        Stream& _stream
    )
    {
        #if RE_STD_HAS_EXCEPTIONS
            try
            {
                _stream.setstate(Stream::badbit);
            }
            catch (...)
            {}

            if ((_stream.exceptions() & Stream::badbit) != 0)
            {
                throw;
            }
        #else
            static_cast<void>(_stream);
        #endif
    }

}  // internal


//==============================================================================
// 2.  THE OPERATORS
//==============================================================================

/**
 * @brief Writes a string to a stream, in the stream's width.
 *
 * @param[in,out] _stream  the stream.
 * @param[in]     _text    the string.
 * @return _stream.
 */
template<typename CharT,
         typename StreamTraits,
         typename Traits,
         typename Allocator>
std::basic_ostream<CharT, StreamTraits>&
operator<<(
    std::basic_ostream<CharT, StreamTraits>&      _stream,
    const basic_string<CharT, Traits, Allocator>& _text
)
{
    return internal::sv_insert(_stream,
                               _text.data(),
                               _text.size());
}

/**
 * @brief Reads a word from a stream: past the spaces, up to the next space, the
 *        stream's width, or its end.
 *
 * @param[in,out] _stream  the stream; it fails where there is no word.
 * @param[out]    _text    the word.
 * @return _stream.
 */
template<typename CharT,
         typename StreamTraits,
         typename Traits,
         typename Allocator>
std::basic_istream<CharT, StreamTraits>&
operator>>(
    std::basic_istream<CharT, StreamTraits>& _stream,
    basic_string<CharT, Traits, Allocator>&  _text
)
{
    typedef std::basic_istream<CharT, StreamTraits> stream;

    typename stream::sentry ready(_stream);

    if (!ready)
    {
        return _stream;
    }

    _text.erase();

    const typename stream::iostate throws = _stream.exceptions();
    const std::size_t              most   = (_stream.width() > 0)
        ? static_cast<std::size_t>(_stream.width())
        : static_cast<std::size_t>(_text.max_size());
    typename stream::iostate       state  = stream::goodbit;

    // the end of the word is not to throw before the string has it; what the
    // buffer throws goes through
    _stream.exceptions(throws & stream::badbit);

    #if RE_STD_HAS_EXCEPTIONS
        try
        {
            internal::string_reading<stream> kept(_stream);

            state = internal::string_read_word(_stream, _text, most);
        }
        catch (...)
        {
            internal::string_read_threw(_stream);

            return _stream;
        }
    #else
        {
            internal::string_reading<stream> kept(_stream);

            state = internal::string_read_word(_stream, _text, most);
        }
    #endif

    // what the stream is to throw for, it throws for here
    _stream.clear(state);
    _stream.exceptions(throws);

    return _stream;
}


//==============================================================================
// 3.  GETLINE
//==============================================================================

/**
 * @brief Reads a line from a stream: up to a character that ends it, which is
 *        read and not kept, or to the end of the stream.
 *
 * @param[in,out] _stream  the stream; it fails where there was nothing left.
 * @param[out]    _text    the line.
 * @param[in]     _end     the character.
 * @return _stream.
 */
template<typename CharT,
         typename StreamTraits,
         typename Traits,
         typename Allocator>
std::basic_istream<CharT, StreamTraits>&
getline(
    std::basic_istream<CharT, StreamTraits>& _stream,
    basic_string<CharT, Traits, Allocator>&  _text,
    CharT                                    _end
)
{
    typedef std::basic_istream<CharT, StreamTraits> stream;

    typename stream::sentry ready(_stream,
                                  true);

    if (!ready)
    {
        return _stream;
    }

    typename stream::iostate state = stream::goodbit;

    _text.erase();

    #if RE_STD_HAS_EXCEPTIONS
        try
        {
            state = internal::string_read_line(_stream, _text, _end);
        }
        catch (...)
        {
            internal::string_read_threw(_stream);

            return _stream;
        }
    #else
        state = internal::string_read_line(_stream, _text, _end);
    #endif

    if (state != stream::goodbit)
    {
        _stream.setstate(state);
    }

    return _stream;
}

/**
 * @brief Reads a line from a stream: up to the end of the line.
 *
 * @param[in,out] _stream  the stream; it fails where there was nothing left.
 * @param[out]    _text    the line, without its end.
 * @return _stream.
 */
template<typename CharT,
         typename StreamTraits,
         typename Traits,
         typename Allocator>
std::basic_istream<CharT, StreamTraits>&
getline(
    std::basic_istream<CharT, StreamTraits>& _stream,
    basic_string<CharT, Traits, Allocator>&  _text
)
{
    return re_std::getline(_stream,
                           _text,
                           _stream.widen('\n'));
}

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

/**
 * @brief Reads a line from a stream that goes away.
 *
 * @param[in,out] _stream  the stream.
 * @param[out]    _text    the line.
 * @param[in]     _end     the character that ends it.
 * @return _stream.
 */
template<typename CharT,
         typename StreamTraits,
         typename Traits,
         typename Allocator>
std::basic_istream<CharT, StreamTraits>&
getline(
    std::basic_istream<CharT, StreamTraits>&& _stream,
    basic_string<CharT, Traits, Allocator>&   _text,
    CharT                                     _end
)
{
    return re_std::getline(_stream,
                           _text,
                           _end);
}

/**
 * @brief Reads a line from a stream that goes away.
 *
 * @param[in,out] _stream  the stream.
 * @param[out]    _text    the line, without its end.
 * @return _stream.
 */
template<typename CharT,
         typename StreamTraits,
         typename Traits,
         typename Allocator>
std::basic_istream<CharT, StreamTraits>&
getline(
    std::basic_istream<CharT, StreamTraits>&& _stream,
    basic_string<CharT, Traits, Allocator>&   _text
)
{
    return re_std::getline(_stream,
                           _text);
}

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // re_std


#endif  // RE_STD_STRING_STREAM_HPP
