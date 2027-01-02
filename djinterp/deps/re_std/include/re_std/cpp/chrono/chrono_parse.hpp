/*******************************************************************************
* re_std [chrono]                                               chrono_parse.hpp
*
* chrono::parse and from_stream, a time read from a stream:
*   stream >> parse("%F %T", time). The conversions are those of a format
* string, with a width before their letter: %4Y. A space stands for any number
* of spaces, none included; %n for one, and %t for one or none.
*
*   WHAT WAS READ HAS TO BE ENOUGH and to agree with itself: a wrong weekday
* beside a date fails the stream, as does a %A for a duration, which has none. A
* value that is not read stays what it was.
*
*   A ZONE'S OFFSET, %z, IS TAKEN OFF a time of a clock, which is then one of
* UTC; a local_time stays what the clock on the wall said. A zone's name, %Z, is
* given back and has no other effect.
*
*   IT BRINGS <locale> IN, for the names are those of the stream's locale; so
* the umbrella leaves it out, and a program that reads times includes it by
* itself.
*
*   WHERE IT DIFFERS from the standard: figures of other scripts, which %Od and
* its kin may ask a locale for, are not read. A time that a Duration has no room
* for fails the stream.
*
*   C++20, BACK-PORTED to C++11.
*
* HOW TO USE
* ----------
*   Include this header for re_std::chrono::parse and from_stream, part of
* re_std's <chrono>.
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
* path:      /include/re_std/cpp/chrono/chrono_parse.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  READING BY A FORMAT STRING
    --------------------------
2.  WHAT MAY BE READ
    ----------------
3.  WHAT PARSE GIVES
    ----------------
4.  FROM_STREAM
    -----------
5.  PARSE
    -----
*/

#ifndef RE_STD_CHRONO_PARSE_HPP
#define RE_STD_CHRONO_PARSE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./chrono_format.hpp"                   // chrono_parts_of
#include "./chrono_format_spec.hpp"              // chrono_needs, chrono_takes
#include "./chrono_reading.hpp"                  // chrono_reading, chrono_join
#include "./duration.hpp"                        // duration
#include "./duration_typedefs.hpp"               // minutes
#include "../format/format_locale.hpp"           // format_time_locale
#include "../string/basic_string.hpp"            // basic_string
#include "../type_traits/enable_if.hpp"          // enable_if
#include "../type_traits/integral_constant.hpp"  // integral_constant
#include "../type_traits/is_same.hpp"            // is_same

// std
#include <cstddef>   // size_t
#include <ctime>     // tm
#include <istream>   // basic_istream
#include <iterator>  // istreambuf_iterator
#include <locale>    // locale, ctype, numpunct, time_get


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  READING BY A FORMAT STRING
//==============================================================================

    // chrono_reader
    //   class: reads what a format string of chrono::parse says from a stream.
    template<typename CharT,
             typename Traits>
    class chrono_reader
    {
        typedef std::basic_istream<CharT, Traits> stream;
        typedef typename Traits::int_type         int_type;
        typedef basic_string<CharT>               text;

    public:
        /**
         * @brief Makes it read from a stream.
         *
         * @param[in,out] _stream   the stream.
         * @param[in]     _parts    what the value has.
         * @param[in]     _figures  how many figures after the point its seconds
         *                          have.
         */
        chrono_reader(
            stream&  _stream,
            unsigned _parts,
            unsigned _figures
        )
            : numbers(),
              zone(),
              state(std::ios_base::goodbit),
              m_stream(&_stream),
              m_locale(_stream.getloc()),
              m_kinds(&std::use_facet<std::ctype<CharT>>(m_locale)),
              m_is_plain(m_locale == std::locale::classic()),
              m_parts(_parts),
              m_figures(_figures)
        {}

        chrono_reader(const chrono_reader&) = delete;
        chrono_reader& operator=(const chrono_reader&) = delete;

        chrono_reading         numbers;  // the numbers that were read
        text                   zone;     // the name of a zone, if one was read
        std::ios_base::iostate state;    // whether the end was seen

        /**
         * @brief Reads all that a format string says.
         *
         * @param[in] _format  it, to its null character.
         * @return false when the text is another.
         */
        bool
        read(
            const CharT* _format
        )
        {
            while (*_format != CharT())
            {
                if (m_kinds->is(std::ctype_base::space, *_format))
                {
                    m_skip();
                    ++_format;
                }
                else if (*_format != static_cast<CharT>('%'))
                {
                    if (!m_take(*_format))
                    {
                        return false;
                    }

                    ++_format;
                }
                else if (!m_read_conversion(_format))
                {
                    return false;
                }
            }

            return true;
        }

    private:
        stream*                  m_stream;
        std::locale              m_locale;
        const std::ctype<CharT>* m_kinds;
        bool                     m_is_plain;  // whether the locale is C's
        unsigned                 m_parts;
        unsigned                 m_figures;

        /**
         * @brief The next character, which stays where it is.
         *
         * @param[out] _character  it.
         * @return false when there is none.
         */
        bool
        m_peek(
            CharT& _character
        )
        {
            const int_type next = m_stream->rdbuf()->sgetc();

            if (Traits::eq_int_type(next, Traits::eof()))
            {
                state |= std::ios_base::eofbit;

                return false;
            }

            _character = Traits::to_char_type(next);

            return true;
        }

        /**
         * @brief Goes past the next character.
         */
        void
        m_pass()
        {
            m_stream->rdbuf()->sbumpc();

            return;
        }

        /**
         * @brief Goes past any space.
         */
        void
        m_skip()
        {
            CharT next = CharT();

            while ( (m_peek(next)) &&
                    (m_kinds->is(std::ctype_base::space, next)) )
            {
                m_pass();
            }

            return;
        }

        /**
         * @brief Goes past one character that has to be there.
         *
         * @param[in] _character  it.
         * @return false when another is, or none.
         */
        bool
        m_take(
            CharT _character
        )
        {
            CharT next = CharT();

            if ( (!m_peek(next)) ||
                 (next != _character) )
            {
                return false;
            }

            m_pass();

            return true;
        }

        /**
         * @brief Reads one figure.
         *
         * @param[out] _figure  it.
         * @return false when there is none.
         */
        bool
        m_take_figure(
            int& _figure
        )
        {
            CharT next = CharT();

            if (!m_peek(next))
            {
                return false;
            }

            for (int i = 0; i < 10; ++i)
            {
                if (next == static_cast<CharT>('0' + i))
                {
                    _figure = i;
                    m_pass();

                    return true;
                }
            }

            return false;
        }

        /**
         * @brief Reads a number without a sign.
         *
         * @param[in]  _width  the figures it has at most.
         * @param[out] _value  the number.
         * @return false when there is none, or one too large.
         */
        bool
        m_take_number(
            int        _width,
            long long& _value
        )
        {
            int figure = 0;
            int count  = 0;

            _value = 0;

            while ( (count < _width) &&
                    (m_take_figure(figure)) )
            {
                // no part of a time is so large
                if (_value > 99999999)
                {
                    return false;
                }

                _value = (_value * 10) + figure;
                ++count;
            }

            return (count != 0);
        }

        /**
         * @brief Reads a sign, if there is one.
         *
         * @return Whether it was a minus.
         */
        bool
        m_take_minus()
        {
            if (m_take(static_cast<CharT>('-')))
            {
                return true;
            }

            m_take(static_cast<CharT>('+'));

            return false;
        }

        /**
         * @brief Reads a number and keeps it.
         *
         * @param[in] _field     what it is.
         * @param[in] _width     the figures it has at most.
         * @param[in] _has_sign  whether a sign may stand before it.
         * @return false when there is none, or another was read before.
         */
        bool
        m_read_number(
            chrono_field _field,
            int          _width,
            bool         _has_sign = false
        )
        {
            const bool is_negative = ( (_has_sign) &&
                                       (m_take_minus()) );
            long long  value       = 0;

            return ( (m_take_number(_width, value)) &&
                     (numbers.set(_field,
                                  is_negative ? -value : value)) );
        }

        /**
         * @brief Reads one conversion of the format string.
         *
         * @param[in,out] _format  the %; and then what is after the conversion.
         * @return false when the text is another.
         */
        bool
        m_read_conversion(
            const CharT*& _format
        )
        {
            const CharT* at       = _format + 1;
            int          width    = 0;
            char         modifier = '\0';

            for (; ( (*at >= static_cast<CharT>('0')) &&
                     (*at <= static_cast<CharT>('9')) ); ++at)
            {
                if (width < 100000)
                {
                    width = (width * 10) +
                            static_cast<int>(*at - static_cast<CharT>('0'));
                }
            }

            if ( (*at == static_cast<CharT>('E')) ||
                 (*at == static_cast<CharT>('O')) )
            {
                modifier = (*at == static_cast<CharT>('E')) ? 'E' : 'O';
                ++at;
            }

            const char letter = ( (*at > static_cast<CharT>(' ')) &&
                                  (*at < static_cast<CharT>(0x7F)) )
                                    ? static_cast<char>(*at)
                                    : ' ';

            // what is no conversion stands for itself
            if ( (internal::chrono_needs(letter) == chrono_part::unknown)  ||
                 (letter == 'Q')                                           ||
                 (letter == 'q')                                           ||
                 ( (modifier != '\0') &&
                   (!internal::chrono_takes(modifier, letter)) ) )
            {
                ++_format;

                return m_take(static_cast<CharT>('%'));
            }

            _format = at + 1;

            return m_read_letter(letter,
                                 modifier,
                                 width);
        }

        /**
         * @brief Reads one conversion after another.
         *
         * @param[in] _letters  their letters; what is no letter stands for
         *                      itself.
         * @return false when the text is another.
         */
        bool
        m_read_all(
            const char* _letters
        )
        {
            for (; *_letters != '\0'; ++_letters)
            {
                const char letter = *_letters;

                if (letter == ' ')
                {
                    m_skip();
                }
                else if ( ( (letter >= 'a') && (letter <= 'z') )  ||
                          ( (letter >= 'A') && (letter <= 'Z') ) )
                {
                    if (!m_read_letter(letter, '\0', 0))
                    {
                        return false;
                    }
                }
                else if (!m_take(static_cast<CharT>(letter)))
                {
                    return false;
                }
            }

            return true;
        }

        /**
         * @brief Reads one conversion.
         *
         * @param[in] _letter    its letter.
         * @param[in] _modifier  the E or the O before it, or 0.
         * @param[in] _width     its width, or 0.
         * @return false when the text is another.
         */
        bool
        m_read_letter(
            char _letter,
            char _modifier,
            int  _width
        )
        {
            const unsigned needs = internal::chrono_needs(_letter);

            // a duration has no day of the year, but it has days
            if ( (needs != chrono_part::zone)  &&
                 ((m_parts & needs) != needs)  &&
                 ( (_letter != 'j') ||
                   ((m_parts & chrono_part::count) == 0) ) )
            {
                return false;
            }

            const int two = (_width == 0) ? 2 : _width;

            switch (_letter)
            {
                case '%':
                    return m_take(static_cast<CharT>('%'));

                case 'n':
                case 't':
                    return m_read_space(_letter == 'n');

                case 'A':
                case 'a':
                    return m_read_weekday();

                case 'B':
                case 'b':
                case 'h':
                    return m_read_month();

                case 'p':
                    return m_read_half();

                case 'C':
                    return m_read_number(chrono_field::century, two, true);

                case 'Y':
                    return m_read_number(chrono_field::year,
                                         (_width == 0) ? 4 : _width,
                                         true);

                case 'y':
                    return m_read_number(chrono_field::short_year, two);

                case 'm':
                    return m_read_number(chrono_field::month, two);

                case 'd':
                case 'e':
                    return m_read_number(chrono_field::day, two);

                case 'j':
                    return m_read_number(chrono_field::days,
                                         (_width == 0) ? 3 : _width);

                case 'u':
                case 'w':
                    return m_read_weekday_number(_letter == 'u',
                                                 (_width == 0) ? 1 : _width);

                case 'G':
                    return m_read_number(chrono_field::iso_year,
                                         (_width == 0) ? 4 : _width,
                                         true);

                case 'g':
                    return m_read_number(chrono_field::iso_short, two);

                case 'V':
                    return m_read_number(chrono_field::iso_week, two);

                case 'U':
                    return m_read_number(chrono_field::sunday_week, two);

                case 'W':
                    return m_read_number(chrono_field::monday_week, two);

                case 'H':
                    return m_read_number(chrono_field::hour, two);

                case 'I':
                    return m_read_number(chrono_field::short_hour, two);

                case 'M':
                    return m_read_number(chrono_field::minute, two);

                case 'S':
                    return m_read_seconds(_width);

                case 'Z':
                    return m_read_zone();

                case 'z':
                    return m_read_offset(_modifier != '\0');

                case 'D':
                    return m_read_all("m/d/y");

                // the width is that of the year
                case 'F':
                    return ( (m_read_letter('Y', '\0', _width)) &&
                             (m_read_all("-m-d")) );

                case 'R':
                    return m_read_all("H:M");

                case 'T':
                    return m_read_all("H:M:S");

                case 'c':
                case 'r':
                case 'X':
                case 'x':
                    return m_read_form(_letter,
                                       _modifier);

                default:
                    return false;
            }
        }

        /**
         * @brief Reads a space.
         *
         * @param[in] _is_needed  whether there has to be one.
         * @return false when there has to be one and is none.
         */
        bool
        m_read_space(
            bool _is_needed
        )
        {
            CharT next = CharT();

            if ( (m_peek(next)) &&
                 (m_kinds->is(std::ctype_base::space, next)) )
            {
                m_pass();

                return true;
            }

            return !_is_needed;
        }

        /**
         * @brief Reads the number of a weekday.
         *
         * @param[in] _is_iso  whether it is from 1 to 7, and not from 0 to 6.
         * @param[in] _width   the figures it has at most.
         * @return false when there is none, or another was read before.
         */
        bool
        m_read_weekday_number(
            bool _is_iso,
            int  _width
        )
        {
            long long value = 0;

            if (!m_take_number(_width, value))
            {
                return false;
            }

            if (_is_iso)
            {
                if ( (value < 1) ||
                     (value > 7) )
                {
                    return false;
                }

                value %= 7;
            }

            return ( (value <= 6) &&
                     (numbers.set(chrono_field::weekday, value)) );
        }

        /**
         * @brief Reads seconds, and their fraction where the value has one.
         *
         * @param[in] _width  the characters they have at most, or 0.
         * @return false when there are none, or others were read before.
         */
        bool
        m_read_seconds(
            int _width
        )
        {
            // 05.123 has three more than its fraction
            int       left   = (_width != 0)
                                   ? _width
                                   : ((m_figures == 0)
                                          ? 2
                                          : (static_cast<int>(m_figures) + 3));
            const int most   = (_width != 0) ? _width : 2;
            int       figure = 0;
            int       count  = 0;

            long long value = 0;

            while ( (count < most)  &&
                    (value <= 60)   &&
                    (m_take_figure(figure)) )
            {
                value = (value * 10) + figure;
                ++count;
                --left;
            }

            if ( (count == 0)  ||
                 (value > 60)  ||
                 (!numbers.set(chrono_field::second, value)) )
            {
                return false;
            }

            if ( (m_figures == 0)  ||
                 (left == 0)       ||
                 (!m_take(m_point())) )
            {
                return true;
            }

            --left;

            unsigned long long fraction = 0;
            unsigned           figures  = 0;

            while ( (left != 0) &&
                    (m_take_figure(figure)) )
            {
                // those that the value has no room for are cut
                if (figures < m_figures)
                {
                    fraction = (fraction * 10) + static_cast<unsigned>(figure);
                    ++figures;
                }

                --left;
            }

            for (; figures < m_figures; ++figures)
            {
                fraction *= 10;
            }

            numbers.fraction = fraction;

            return true;
        }

        /**
         * @brief What parts a fraction off, in the stream's locale.
         *
         * @return It.
         */
        CharT
        m_point() const
        {
            typedef std::numpunct<CharT> facet;

            return std::use_facet<facet>(m_locale).decimal_point();
        }

        /**
         * @brief Reads a zone's name.
         *
         * @return false when there is none, or another was read before.
         */
        bool
        m_read_zone()
        {
            text  read;
            CharT next = CharT();

            while (m_peek(next))
            {
                const char letter = m_kinds->narrow(next, ' ');

                if ( ( (letter < '0') || (letter > '9') )  &&
                     ( (letter < 'A') || (letter > 'Z') )  &&
                     ( (letter < 'a') || (letter > 'z') )  &&
                     (letter != '_')                       &&
                     (letter != '/')                       &&
                     (letter != '-')                       &&
                     (letter != '+') )
                {
                    break;
                }

                read.push_back(next);
                m_pass();
            }

            if ( (read.empty()) ||
                 ( (!zone.empty()) && (zone.compare(read) != 0) ) )
            {
                return false;
            }

            zone = read;

            return true;
        }

        /**
         * @brief Reads a zone's offset from UTC.
         *
         * @param[in] _has_colon  whether a colon is between its hours and its
         *                        minutes, and one figure is enough for its
         *                        hours.
         * @return false when there is none, or another was read before.
         */
        bool
        m_read_offset(
            bool _has_colon
        )
        {
            const bool is_negative = m_take_minus();
            int        figure      = 0;
            long long  hours       = 0;
            long long  minutes     = 0;

            if (!m_take_figure(figure))
            {
                return false;
            }

            hours = figure;

            if (m_take_figure(figure))
            {
                hours = (hours * 10) + figure;
            }
            else if (!_has_colon)
            {
                return false;
            }

            const bool has_minutes =
                _has_colon ? m_take(static_cast<CharT>(':'))
                           : m_take_figure(figure);

            if (has_minutes)
            {
                if ( (_has_colon) &&
                     (!m_take_figure(figure)) )
                {
                    return false;
                }

                minutes = figure;

                if (!m_take_figure(figure))
                {
                    return false;
                }

                minutes = (minutes * 10) + figure;
            }

            if (minutes > 59)
            {
                return false;
            }

            const long long all = (hours * 60) + minutes;

            return numbers.set(chrono_field::offset,
                               is_negative ? -all : all);
        }

        /**
         * @brief A name in the stream's locale.
         *
         * @param[in] _letter  the conversion that writes it.
         * @param[in] _index   the weekday, the month or the hour it is for.
         * @return It.
         */
        text
        m_name(
            char _letter,
            int  _index
        ) const
        {
            std::tm time = std::tm();

            time.tm_mday = 1;
            time.tm_wday = _index % 7;
            time.tm_mon  = _index % 12;
            time.tm_hour = _index % 24;

            text name;

            internal::format_time_locale<CharT>(&m_locale,
                                                &time,
                                                _letter,
                                                '\0',
                                                name);

            return name;
        }

        /**
         * @brief Reads one of some names, in letters of either case.
         *
         * @param[in] _names  them.
         * @param[in] _count  how many they are, 24 at most.
         * @return Which one it was, or -1.
         */
        int
        m_read_name(
            const text* _names,
            int         _count
        )
        {
            bool        may_be[24] = {};
            int         found      = -1;
            std::size_t size       = 0;
            CharT       next       = CharT();

            for (int i = 0; i < _count; ++i)
            {
                may_be[i] = !_names[i].empty();
            }

            for (std::size_t at = 0; m_peek(next); ++at)
            {
                const CharT letter = m_kinds->tolower(next);
                bool        is_any = false;

                for (int i = 0; i < _count; ++i)
                {
                    may_be[i] = ( (may_be[i])              &&
                                  (at < _names[i].size())  &&
                                  (m_kinds->tolower(_names[i][at]) == letter) );
                    is_any    = ( (is_any) || (may_be[i]) );
                }

                if (!is_any)
                {
                    break;
                }

                m_pass();
                ++size;

                for (int i = 0; i < _count; ++i)
                {
                    if ( (may_be[i]) &&
                         (_names[i].size() == size) )
                    {
                        found = i;

                        break;
                    }
                }
            }

            // what was read has to be all of a name: there is no way back
            return ( (found >= 0) &&
                     (_names[found].size() == size) )
                       ? found
                       : -1;
        }

        /**
         * @brief Reads the name of a weekday, whole or short.
         *
         * @return false when there is none, or another was read before.
         */
        bool
        m_read_weekday()
        {
            text names[14];

            for (int i = 0; i < 7; ++i)
            {
                names[i]     = m_name('A', i);
                names[i + 7] = m_name('a', i);
            }

            const int found = m_read_name(names,
                                          14);

            return ( (found >= 0) &&
                     (numbers.set(chrono_field::weekday, found % 7)) );
        }

        /**
         * @brief Reads the name of a month, whole or short.
         *
         * @return false when there is none, or another was read before.
         */
        bool
        m_read_month()
        {
            text names[24];

            for (int i = 0; i < 12; ++i)
            {
                names[i]      = m_name('B', i);
                names[i + 12] = m_name('b', i);
            }

            const int found = m_read_name(names,
                                          24);

            return ( (found >= 0) &&
                     (numbers.set(chrono_field::month, (found % 12) + 1)) );
        }

        /**
         * @brief Reads the AM or the PM of a time.
         *
         * @return false when there is none, or the other was read before.
         */
        bool
        m_read_half()
        {
            const text names[2] =
            {
                m_name('p', 0),
                m_name('p', 12)
            };
            const int  found    = m_read_name(names,
                                              2);

            return ( (found >= 0) &&
                     (numbers.set(chrono_field::half, found)) );
        }

        /**
         * @brief Reads a date or a time in the form of the stream's locale.
         *
         * @param[in] _letter    c, r, X or x.
         * @param[in] _modifier  the E before it, or 0.
         * @return false when the text is another.
         */
        bool
        m_read_form(
            char _letter,
            char _modifier
        )
        {
            // C's own forms, whose seconds have no fraction
            if (m_is_plain)
            {
                if (_letter == 'x')
                {
                    return m_read_all("m/d/y");
                }

                return ( (m_read_all((_letter == 'c')
                                         ? "a b e H:M:"
                                         : ((_letter == 'r') ? "I:M:"
                                                             : "H:M:")))  &&
                         (m_read_number(chrono_field::second, 2))         &&
                         (m_read_all((_letter == 'c')
                                         ? " Y"
                                         : ((_letter == 'r') ? " p"
                                                             : ""))) );
            }

            typedef std::istreambuf_iterator<CharT, Traits> iterator;
            typedef std::time_get<CharT>                    facet;

            static_assert(is_same<Traits, std::char_traits<CharT>>::value,
                          "re_std::chrono::parse: a stream of other traits");

            std::tm                time = std::tm();
            std::ios_base::iostate said = std::ios_base::goodbit;

            std::use_facet<facet>(m_locale).get(iterator(*m_stream),
                                                iterator(),
                                                *m_stream,
                                                said,
                                                &time,
                                                _letter,
                                                _modifier);
            state |= said & std::ios_base::eofbit;

            if ((said & std::ios_base::failbit) != 0)
            {
                return false;
            }

            const bool has_date = ( (_letter == 'c') || (_letter == 'x') );
            const bool has_time = (_letter != 'x');

            return ( ( (!has_date) ||
                       ( (numbers.set(chrono_field::year,
                                      time.tm_year + 1900LL))  &&
                         (numbers.set(chrono_field::month,
                                      time.tm_mon + 1LL))      &&
                         (numbers.set(chrono_field::day,
                                      time.tm_mday)) ) )                 &&
                     ( (!has_time) ||
                       ( (numbers.set(chrono_field::hour,
                                      time.tm_hour))  &&
                         (numbers.set(chrono_field::minute,
                                      time.tm_min))   &&
                         (numbers.set(chrono_field::second,
                                      time.tm_sec)) ) ) );
        }
    };

    /**
     * @brief Reads a value from a stream. It stays what it was if that fails.
     *
     * @param[in,out] _stream  the stream.
     * @param[in]     _format  the format string.
     * @param[out]    _value   the value.
     * @param[out]    _abbrev  the name of the zone that was read, or null.
     * @param[out]    _offset  how far it is from UTC, or null.
     * @return What the stream's state is to have in addition.
     */
    template<typename CharT,
             typename Traits,
             typename Type,
             typename Text>
    std::ios_base::iostate
    chrono_read(
        std::basic_istream<CharT, Traits>& _stream,
        const CharT*                       _format,
        Type&                              _value,
        Text*                              _abbrev,
        chrono::minutes*                   _offset
    )
    {
        chrono_reader<CharT, Traits> reader(
            _stream,
            static_cast<unsigned>(chrono_parts_of<Type>::value),
            static_cast<unsigned>(chrono_figures<Type>::value));
        Type                         value = _value;

        if ( (reader.read(_format)) &&
             (internal::chrono_join(reader.numbers, value)) )
        {
            _value = value;

            if ( (_abbrev != nullptr) &&
                 (!reader.zone.empty()) )
            {
                _abbrev->assign(reader.zone.data(),
                                reader.zone.size());
            }

            if ( (_offset != nullptr) &&
                 (reader.numbers.has(chrono_field::offset)) )
            {
                *_offset = chrono::minutes(static_cast<chrono::minutes::rep>(
                    reader.numbers.get(chrono_field::offset)));
            }
        }
        else
        {
            reader.state |= std::ios_base::failbit;
        }

        return reader.state;
    }


//==============================================================================
// 2.  WHAT MAY BE READ
//==============================================================================

    // chrono_is_read
    //   trait: whether from_stream reads a Type: whether chrono_join makes one.
    template<typename Type>
    struct chrono_is_read
    {
    private:
        template<typename Other>
        static
        decltype(internal::chrono_join(*static_cast<chrono_reading*>(nullptr),
                                       *static_cast<Other*>(nullptr)),
                 true_type())
        m_test(int);

        template<typename>
        static
        false_type
        m_test(...);

    public:
        // value
        //   constant: whether it does.
        static constexpr bool value = decltype(m_test<Type>(0))::value;
    };


//==============================================================================
// 3.  WHAT PARSE GIVES
//==============================================================================

    // chrono_parsing
    //   struct: what parse gives: a format string and where to put what is
    // read. A Text of void is a call without a place for the zone's name.
    template<typename CharT,
             typename Type,
             typename Text,
             bool     HasOffset>
    struct chrono_parsing
    {
        const CharT*     format;
        Type*            value;
        Text*            abbrev;
        chrono::minutes* offset;
    };

    /**
     * @brief Reads what parse says from a stream.
     *
     * @param[in,out] _stream   the stream.
     * @param[in]     _parsing  what parse gave.
     * @return _stream.
     */
    template<typename CharT,
             typename Traits,
             typename Type>
    std::basic_istream<CharT, Traits>&
    operator>>(
        std::basic_istream<CharT, Traits>&              _stream,
        const chrono_parsing<CharT, Type, void, false>& _parsing
    )
    {
        from_stream(_stream,
                    _parsing.format,
                    *_parsing.value);

        return _stream;
    }

    /**
     * @brief Reads what parse says from a stream.
     *
     * @param[in,out] _stream   the stream.
     * @param[in]     _parsing  what parse gave.
     * @return _stream.
     */
    template<typename CharT,
             typename Traits,
             typename Type,
             typename Text>
    std::basic_istream<CharT, Traits>&
    operator>>(
        std::basic_istream<CharT, Traits>&              _stream,
        const chrono_parsing<CharT, Type, Text, false>& _parsing
    )
    {
        from_stream(_stream,
                    _parsing.format,
                    *_parsing.value,
                    _parsing.abbrev);

        return _stream;
    }

    /**
     * @brief Reads what parse says from a stream.
     *
     * @param[in,out] _stream   the stream.
     * @param[in]     _parsing  what parse gave.
     * @return _stream.
     */
    template<typename CharT,
             typename Traits,
             typename Type>
    std::basic_istream<CharT, Traits>&
    operator>>(
        std::basic_istream<CharT, Traits>&             _stream,
        const chrono_parsing<CharT, Type, void, true>& _parsing
    )
    {
        from_stream(_stream,
                    _parsing.format,
                    *_parsing.value,
                    static_cast<basic_string<CharT>*>(nullptr),
                    _parsing.offset);

        return _stream;
    }

    /**
     * @brief Reads what parse says from a stream.
     *
     * @param[in,out] _stream   the stream.
     * @param[in]     _parsing  what parse gave.
     * @return _stream.
     */
    template<typename CharT,
             typename Traits,
             typename Type,
             typename Text>
    std::basic_istream<CharT, Traits>&
    operator>>(
        std::basic_istream<CharT, Traits>&             _stream,
        const chrono_parsing<CharT, Type, Text, true>& _parsing
    )
    {
        from_stream(_stream,
                    _parsing.format,
                    *_parsing.value,
                    _parsing.abbrev,
                    _parsing.offset);

        return _stream;
    }

}  // internal

namespace chrono
{


//==============================================================================
// 4.  FROM_STREAM
//==============================================================================

    /**
     * @brief Reads a time, a duration or a part of a date from a stream.
     *
     * @param[in,out] _stream  the stream. It fails where the text is not what
     *                         the format string says, where the parts of it
     *                         contradict each other, and where they are not
     *                         enough.
     * @param[in]     _format  the format string.
     * @param[out]    _value   the value; it stays what it was if the stream
     *                         fails.
     * @param[out]    _abbrev  the name of the zone, if a %Z was read; or null.
     * @param[out]    _offset  how far the zone is from UTC, if a %z was read;
     *                         or null.
     * @return _stream.
     */
    template<typename CharT,
             typename Traits,
             typename Type,
             typename Text = basic_string<CharT>>
    typename enable_if
    <
        (re_std::internal::chrono_is_read<Type>::value),
        std::basic_istream<CharT, Traits>&
    >::type
    from_stream(
        std::basic_istream<CharT, Traits>& _stream,
        const CharT*                       _format,
        Type&                              _value,
        Text*                              _abbrev = nullptr,
        minutes*                           _offset = nullptr
    )
    {
        typename std::basic_istream<CharT, Traits>::sentry ready(_stream,
                                                                 true);

        if (!ready)
        {
            return _stream;
        }

        std::ios_base::iostate state = std::ios_base::goodbit;

    #if RE_STD_HAS_EXCEPTIONS
        try
        {
            state = re_std::internal::chrono_read(_stream,
                                                  _format,
                                                  _value,
                                                  _abbrev,
                                                  _offset);
        }
        catch (...)
        {
            // the buffer threw: the stream is bad, and says so by the buffer's
            // own exception if it is to throw
            try
            {
                _stream.setstate(std::ios_base::badbit);
            }
            catch (...)
            {
            }

            if ((_stream.exceptions() & std::ios_base::badbit) != 0)
            {
                throw;
            }

            return _stream;
        }
    #else
        state = re_std::internal::chrono_read(_stream,
                                              _format,
                                              _value,
                                              _abbrev,
                                              _offset);
    #endif

        _stream.setstate(state);

        return _stream;
    }


//==============================================================================
// 5.  PARSE
//==============================================================================

    /**
     * @brief Says how to read a value: stream >> parse(format, value).
     *
     * @param[in]  _format  the format string.
     * @param[out] _value   the value.
     * @return What >> takes. It points to all that was given here.
     */
    template<typename CharT,
             typename Type>
    re_std::internal::chrono_parsing<CharT, Type, void, false>
    parse(
        const CharT* _format,
        Type&        _value
    )
    {
        return re_std::internal::chrono_parsing<CharT, Type, void, false>
        {
            _format,
            &_value,
            nullptr,
            nullptr
        };
    }

    /**
     * @brief Says how to read a value: stream >> parse(format, value).
     *
     * @param[in]  _format  the format string.
     * @param[out] _value   the value.
     * @param[out] _abbrev  the zone's name, a string.
     * @return What >> takes. It points to all that was given here.
     */
    template<typename CharT,
             typename Type,
             typename Text>
    re_std::internal::chrono_parsing<CharT, Type, Text, false>
    parse(
        const CharT* _format,
        Type&        _value,
        Text&        _abbrev
    )
    {
        return re_std::internal::chrono_parsing<CharT, Type, Text, false>
        {
            _format,
            &_value,
            &_abbrev,
            nullptr
        };
    }

    /**
     * @brief Says how to read a value: stream >> parse(format, value).
     *
     * @param[in]  _format  the format string.
     * @param[out] _value   the value.
     * @param[out] _offset  how far the zone is from UTC.
     * @return What >> takes. It points to all that was given here.
     */
    template<typename CharT,
             typename Type>
    re_std::internal::chrono_parsing<CharT, Type, void, true>
    parse(
        const CharT* _format,
        Type&        _value,
        minutes&     _offset
    )
    {
        return re_std::internal::chrono_parsing<CharT, Type, void, true>
        {
            _format,
            &_value,
            nullptr,
            &_offset
        };
    }

    /**
     * @brief Says how to read a value: stream >> parse(format, value).
     *
     * @param[in]  _format  the format string.
     * @param[out] _value   the value.
     * @param[out] _abbrev  the zone's name, a string.
     * @param[out] _offset  how far the zone is from UTC.
     * @return What >> takes. It points to all that was given here.
     */
    template<typename CharT,
             typename Type,
             typename Text>
    re_std::internal::chrono_parsing<CharT, Type, Text, true>
    parse(
        const CharT* _format,
        Type&        _value,
        Text&        _abbrev,
        minutes&     _offset
    )
    {
        return re_std::internal::chrono_parsing<CharT, Type, Text, true>
        {
            _format,
            &_value,
            &_abbrev,
            &_offset
        };
    }

    /**
     * @brief Says how to read a value: stream >> parse(format, value).
     *
     * @param[in]  _format  the format string: a re_std::string, a std::string.
     * @param[out] _value   the value.
     * @return What >> takes. It points to all that was given here.
     */
    template<typename String,
             typename Type>
    re_std::internal::chrono_parsing<
        typename String::value_type,
        Type,
        void,
        false>
    parse(
        const String& _format,
        Type&         _value
    )
    {
        typedef typename String::value_type char_type;

        return re_std::internal::chrono_parsing<char_type, Type, void, false>
        {
            _format.c_str(),
            &_value,
            nullptr,
            nullptr
        };
    }

    /**
     * @brief Says how to read a value: stream >> parse(format, value).
     *
     * @param[in]  _format  the format string: a re_std::string, a std::string.
     * @param[out] _value   the value.
     * @param[out] _abbrev  the zone's name, a string.
     * @return What >> takes. It points to all that was given here.
     */
    template<typename String,
             typename Type,
             typename Text>
    re_std::internal::chrono_parsing<
        typename String::value_type,
        Type,
        Text,
        false>
    parse(
        const String& _format,
        Type&         _value,
        Text&         _abbrev
    )
    {
        typedef typename String::value_type char_type;

        return re_std::internal::chrono_parsing<char_type, Type, Text, false>
        {
            _format.c_str(),
            &_value,
            &_abbrev,
            nullptr
        };
    }

    /**
     * @brief Says how to read a value: stream >> parse(format, value).
     *
     * @param[in]  _format  the format string: a re_std::string, a std::string.
     * @param[out] _value   the value.
     * @param[out] _offset  how far the zone is from UTC.
     * @return What >> takes. It points to all that was given here.
     */
    template<typename String,
             typename Type>
    re_std::internal::chrono_parsing<
        typename String::value_type,
        Type,
        void,
        true>
    parse(
        const String& _format,
        Type&         _value,
        minutes&      _offset
    )
    {
        typedef typename String::value_type char_type;

        return re_std::internal::chrono_parsing<char_type, Type, void, true>
        {
            _format.c_str(),
            &_value,
            nullptr,
            &_offset
        };
    }

    /**
     * @brief Says how to read a value: stream >> parse(format, value).
     *
     * @param[in]  _format  the format string: a re_std::string, a std::string.
     * @param[out] _value   the value.
     * @param[out] _abbrev  the zone's name, a string.
     * @param[out] _offset  how far the zone is from UTC.
     * @return What >> takes. It points to all that was given here.
     */
    template<typename String,
             typename Type,
             typename Text>
    re_std::internal::chrono_parsing<
        typename String::value_type,
        Type,
        Text,
        true>
    parse(
        const String& _format,
        Type&         _value,
        Text&         _abbrev,
        minutes&      _offset
    )
    {
        typedef typename String::value_type char_type;

        return re_std::internal::chrono_parsing<char_type, Type, Text, true>
        {
            _format.c_str(),
            &_value,
            &_abbrev,
            &_offset
        };
    }

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_PARSE_HPP
