/*******************************************************************************
* djinterp [re_std]                                         stream_operators.hpp
*
* Complex numbers and streams:
*   operator<< writes (real,imag) and operator>> reads u, (u) or (u,v). The
* streams are std's own, which the runtime owns; the two operators are re_std's.
*
*   THIS HEADER NAMES THE STREAMS AND DOES NOT INCLUDE THEM. It takes their
* declarations from <iosfwd>, so that <complex> costs a program that only
* computes no iostreams, which are most of what std's own <complex> costs to
* compile. A program that writes or reads includes <iostream>, <ostream> or
* <istream>, as it does already for its stream.
*
*   A NUMBER IS WRITTEN AS ONE STRING, as std has it: setw(12) pads the whole
* and not the first parenthesis. std describes that with a basic_ostringstream;
* a small buffer here does the same without <sstream>.
*
*   IN A LOCALE WHOSE DECIMAL POINT IS A COMMA the text is ambiguous, in std
* too: set showpoint, or a locale of your own.
*
* HOW TO USE
* ----------
*   Include this header, and the stream's own, for the operators << and >> of
* re_std::complex, part of re_std's <complex>.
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
* path:      /inc/re_std/cpp/complex/stream_operators.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE TEXT OF A NUMBER
    --------------------
2.  THE OPERATORS
    -------------
*/

#ifndef RE_STD_COMPLEX_STREAM_OPERATORS_HPP
#define RE_STD_COMPLEX_STREAM_OPERATORS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
#include "./complex.hpp"     // complex

// std
#include <cstddef>  // size_t
#include <iosfwd>   // basic_streambuf, basic_ostream, basic_istream


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  THE TEXT OF A NUMBER
//==============================================================================

    // complex_text
    //   class: a stream buffer that keeps what is written to it. It holds a
    // usual number itself and goes to the heap for a longer one.
    template<typename CharT,
             typename Traits>
    class complex_text
        : public std::basic_streambuf<CharT, Traits>
    {
        // buffer
        //   type: the class this one is a kind of.
        typedef std::basic_streambuf<CharT, Traits> buffer;

        // room
        //   constant: the characters held without the heap.
        static const std::size_t room = 128;

        CharT       m_own[room];
        CharT*      m_text;
        std::size_t m_size;

        // not copied: m_text may be the buffer's own
        complex_text(const complex_text&);
        complex_text& operator=(const complex_text&);

    public:
        // int_type
        //   type: a character or the end-of-file value.
        typedef typename Traits::int_type int_type;

        /**
         * @brief Makes an empty text.
         */
        complex_text()
            : m_text(m_own),
              m_size(room)
        {
            this->setp(m_text, m_text + (m_size - 1));
        }

        /**
         * @brief Gives back what a longer text took.
         */
        virtual
        ~complex_text()
        {
            if (m_text != m_own)
            {
                delete[] m_text;
            }
        }

        /**
         * @brief Ends the text and returns it.
         *
         * @return what was written, with a null character after it; good until
         *         the next write.
         */
        const CharT*
        text()
        {
            *this->pptr() = CharT();

            return m_text;
        }

    protected:
        /**
         * @brief Makes room for one more character: twice the room.
         *
         * @param[in] _character  the character that found none.
         * @return the character, or a value that is not end-of-file where there
         *         was none.
         */
        virtual
        int_type
        overflow(
            int_type _character
        )
        {
            const std::size_t used = static_cast<std::size_t>(
                this->pptr() - this->pbase());
            CharT* const longer    = new CharT[m_size * 2];

            Traits::copy(longer, m_text, used);

            if (m_text != m_own)
            {
                delete[] m_text;
            }

            m_text  = longer;
            m_size *= 2;
            this->setp(m_text, m_text + (m_size - 1));
            this->pbump(static_cast<int>(used));

            if (!Traits::eq_int_type(_character, Traits::eof()))
            {
                *this->pptr() = Traits::to_char_type(_character);
                this->pbump(1);
            }

            return Traits::not_eof(_character);
        }
    };

    // complex_text<CharT, Traits>::room
    //   member: its definition, which a use by reference needs before C++17.
    template<typename CharT,
             typename Traits>
    const std::size_t complex_text<CharT, Traits>::room;

}  // internal


//==============================================================================
// 2.  THE OPERATORS
//==============================================================================

/**
 * @brief Writes a number to a stream as (real,imag).
 *
 * @note    The stream's flags, precision and locale write the parts; its width
 *          and fill pad the whole, as one string.
 *
 * @param[in,out] _stream  the stream.
 * @param[in]     _z       the number.
 * @return _stream.
 */
template<typename Type,
         typename CharT,
         typename Traits>
std::basic_ostream<CharT, Traits>&
operator<<(
    std::basic_ostream<CharT, Traits>& _stream,
    const complex<Type>&               _z
)
{
    internal::complex_text<CharT, Traits> buffer;
    std::basic_ostream<CharT, Traits>     text(&buffer);

    text.flags(_stream.flags());
    text.imbue(_stream.getloc());
    text.precision(_stream.precision());
    text << text.widen('(') << _z.real() << text.widen(',') << _z.imag()
         << text.widen(')');

    return _stream << buffer.text();
}

/**
 * @brief Reads a number from a stream: u, (u) or (u,v), with spaces between.
 *
 * @note    Where the text is none of the three, the stream's failbit is set and
 *          _z keeps its value.
 *
 * @param[in,out] _stream  the stream.
 * @param[out]    _z       the number: u, or u + vi.
 * @return _stream.
 */
template<typename Type,
         typename CharT,
         typename Traits>
std::basic_istream<CharT, Traits>&
operator>>(
    std::basic_istream<CharT, Traits>& _stream,
    complex<Type>&                     _z
)
{
    typedef std::basic_istream<CharT, Traits> stream_type;

    CharT mark = CharT();
    Type  real = Type();
    Type  imag = Type();
    bool  read = false;

    if (_stream >> mark)
    {
        if (!Traits::eq(mark, _stream.widen('(')))
        {
            // a real number alone
            _stream.putback(mark);
            read = static_cast<bool>(!(_stream >> real).fail());
        }
        else if (_stream >> real >> mark)
        {
            // the imaginary part, if a comma says that there is one
            if (Traits::eq(mark, _stream.widen(',')))
            {
                if (!(_stream >> imag >> mark))
                {
                    return _stream;
                }
            }

            read = Traits::eq(mark, _stream.widen(')'));

            if (!read)
            {
                _stream.putback(mark);
            }
        }
    }

    if (read)
    {
        _z = complex<Type>(real, imag);
    }
    else
    {
        _stream.setstate(stream_type::failbit);
    }

    return _stream;
}

}  // re_std


#endif  // RE_STD_COMPLEX_STREAM_OPERATORS_HPP
