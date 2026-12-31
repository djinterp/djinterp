/*******************************************************************************
* re_std [chrono]                                        chrono_format_write.hpp
*
* Writes a time by its conversions:
*   A chrono_writer has the numbers of a time and writes them, one conversion
* after another; and chrono_put_plain writes a value as a stream does, for a
* field without conversions.
*
*   THE NAMES ARE THOSE OF C'S LOCALE, English ones, unless the field has an L.
* Then a std::locale is asked, if the call was given one, and else the locale
* that setlocale has set.
*
* HOW TO USE
* ----------
*   A header of re_std's <chrono> includes this one; a program has no need to.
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
* path:      /include/re_std/cpp/chrono/chrono_format_write.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  C'S LOCALE
    ----------
2.  THE WRITER
    ----------
3.  VALUES WITHOUT CONVERSIONS
    --------------------------
*/

#ifndef RE_STD_CHRONO_FORMAT_WRITE_HPP
#define RE_STD_CHRONO_FORMAT_WRITE_HPP 1

// re_std
#include "../../config.hpp"                    // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./chrono_fields.hpp"                 // chrono_fields, chrono_take
#include "./civil_days.hpp"                    // civil_from_days, civil_to_days
#include "../format/format_error.hpp"          // format_throw
#include "../format/format_punctuation.hpp"    // format_locale, format_ask
#include "../format/format_sink.hpp"           // format_sink
#include "../ratio/ratio.hpp"                  // ratio
#include "../ratio/ratio_greater_equal.hpp"      // ratio_greater_equal
#include "../string/basic_string.hpp"          // basic_string
#include "../type_traits/integral_constant.hpp"  // integral_constant
#include "../type_traits/is_constant_evaluated.hpp"  // is_constant_evaluated

// std
#include <cstddef>  // size_t
#include <ctime>    // strftime, tm
#include <cwchar>   // wcsftime


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  C'S LOCALE
//==============================================================================

    /**
     * @brief Has C's locale write a time.
     *
     * @param[out] _room    where to.
     * @param[in]  _count   the characters there is room for.
     * @param[in]  _format  what to write.
     * @param[in]  _time    the time.
     * @return The characters written, or 0.
     */
    inline
    std::size_t
    chrono_call_c(
        char*          _room,
        std::size_t    _count,
        const char*    _format,
        const std::tm& _time
    )
    {
        return std::strftime(_room,
                             _count,
                             _format,
                             &_time);
    }

    /**
     * @brief Has C's locale write a time.
     *
     * @param[out] _room    where to.
     * @param[in]  _count   the characters there is room for.
     * @param[in]  _format  what to write.
     * @param[in]  _time    the time.
     * @return The characters written, or 0.
     */
    inline
    std::size_t
    chrono_call_c(
        wchar_t*       _room,
        std::size_t    _count,
        const wchar_t* _format,
        const std::tm& _time
    )
    {
        return std::wcsftime(_room,
                             _count,
                             _format,
                             &_time);
    }

    /**
     * @brief Gives a time the name of its zone, where a tm has room for it.
     *        Without it a locale whose %c has a %Z writes the zone that the
     *        program runs in.
     *
     * @param[in,out] _time    the time.
     * @param[in]     _zone    the name.
     * @param[in]     _offset  how far from UTC the zone is, in seconds.
     */
    template<typename Time>
    auto
    chrono_set_zone(
        Time&       _time,
        const char* _zone,
        long long   _offset,
        int
    ) -> decltype(_time.tm_zone = const_cast<char*>(_zone), void())
    {
        _time.tm_zone   = const_cast<char*>(_zone);
        _time.tm_gmtoff = static_cast<long>(_offset);

        return;
    }

    /**
     * @brief Does nothing: a tm has no room for it.
     */
    template<typename Time>
    void
    chrono_set_zone(
        Time&,
        const char*,
        long long,
        long
    )
    {
        return;
    }

    /**
     * @brief Has C's locale write a conversion.
     *
     * @param[in]  _time      the time.
     * @param[in]  _letter    the letter of the conversion.
     * @param[in]  _modifier  the E or the O before it, or 0.
     * @param[out] _text      what it wrote.
     * @return Whether it wrote it.
     */
    template<typename CharT>
    bool
    chrono_ask_c(
        const std::tm&       _time,
        char                 _letter,
        char                 _modifier,
        basic_string<CharT>& _text
    )
    {
        // the run-time library of old Windows knows neither E and O nor h
        #if ( defined(__MINGW32__) && !defined(_UCRT) )
            _modifier = '\0';
        #endif

        const char letter = (_letter == 'h') ? 'b' : _letter;

        // the space tells a text that is empty from one that there was no room
        // for
        CharT format[5] =
        {
            ' ',
            '%',
            static_cast<CharT>((_modifier != '\0') ? _modifier : letter),
            static_cast<CharT>((_modifier != '\0') ? letter : '\0'),
            '\0'
        };
        CharT             room[256];
        const std::size_t size = internal::chrono_call_c(room,
                                                         256,
                                                         format,
                                                         _time);

        if (size == 0)
        {
            return false;
        }

        _text.assign(room + 1,
                     size - 1);

        return true;
    }


//==============================================================================
// 2.  THE WRITER
//==============================================================================

    // chrono_writer
    //   class: writes the parts of a time to a sink.
    template<typename CharT>
    class chrono_writer
    {
    public:
        /**
         * @brief Makes it write to a sink.
         *
         * @param[in,out] _sink       where to write.
         * @param[in]     _localized  whether a locale is asked.
         * @param[in]     _locale     the locale; null for C's.
         */
        RE_STD_CONSTEXPR_CPP20
        chrono_writer(
            format_sink<CharT>&         _sink,
            bool                        _localized,
            const format_locale<CharT>* _locale
        ) noexcept
            : fields(),
              count(nullptr),
              count_size(0),
              m_sink(&_sink),
              m_localized(_localized),
              m_locale(_locale)
        {}

        chrono_fields fields;      // the numbers
        const CharT*  count;       // the number of a duration, written
        std::size_t   count_size;  // its characters

        /**
         * @brief Writes a character.
         *
         * @param[in] _character  it, one of ASCII.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        put(
            char _character
        )
        {
            m_sink->put(static_cast<CharT>(_character));

            return;
        }

        /**
         * @brief Writes a text.
         *
         * @param[in] _text  it, of ASCII, to its null character.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        put_text(
            const char* _text
        )
        {
            for (; *_text != '\0'; ++_text)
            {
                put(*_text);
            }

            return;
        }

        /**
         * @brief Writes a number.
         *
         * @param[in] _value  the number.
         * @param[in] _width  the figures it has at least.
         * @param[in] _fill   what stands before it if it has fewer.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        put_number(
            unsigned long long _value,
            unsigned           _width = 1,
            char               _fill  = '0'
        )
        {
            char     figures[20] = {};
            unsigned size        = 0;

            do
            {
                figures[19 - size] = static_cast<char>('0' + (_value % 10));
                _value            /= 10;
                ++size;
            }
            while (_value != 0);

            for (unsigned i = size; i < _width; ++i)
            {
                put(_fill);
            }

            m_sink->write_ascii(figures + (20 - size),
                                size);

            return;
        }

        /**
         * @brief Writes a number that may be less than 0.
         *
         * @param[in] _value  the number.
         * @param[in] _width  the figures it has at least, without its sign.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        put_signed(
            long long _value,
            unsigned  _width
        )
        {
            if (_value < 0)
            {
                put('-');
            }

            put_number(static_cast<unsigned long long>((_value < 0) ? -_value
                                                                    : _value),
                       _width);

            return;
        }

        /**
         * @brief Writes one conversion after another.
         *
         * @param[in] _letters  their letters; what is no letter is written as
         *                      it is.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        put_all(
            const char* _letters
        )
        {
            for (; *_letters != '\0'; ++_letters)
            {
                if ( ( (*_letters >= 'a') && (*_letters <= 'z') )  ||
                     ( (*_letters >= 'A') && (*_letters <= 'Z') ) )
                {
                    put_conversion(*_letters);
                }
                else
                {
                    put(*_letters);
                }
            }

            return;
        }

        /**
         * @brief Writes one conversion.
         *
         * @param[in] _letter    its letter.
         * @param[in] _modifier  the E or the O before it, if there is one.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        put_conversion(
            char _letter,
            char _modifier = '\0'
        )
        {
            if ( (m_localized)                     &&
                 (!is_constant_evaluated())        &&
                 (m_is_local(_letter, _modifier))  &&
                 (m_put_local(_letter, _modifier)) )
            {
                return;
            }

            switch (_letter)
            {
                case 'n':
                    put('\n');
                    break;

                case 't':
                    put('\t');
                    break;

                case 'A':
                case 'a':
                    m_put_weekday(_letter == 'A');
                    break;

                case 'B':
                case 'b':
                case 'h':
                    m_put_month(_letter == 'B');
                    break;

                case 'C':
                    put_signed(chrono::internal::civil_divide(fields.year, 100),
                               2);
                    break;

                case 'Y':
                    put_signed(fields.year,
                               4);
                    break;

                case 'y':
                    m_put_last(fields.year);
                    break;

                case 'm':
                    put_number(fields.month,
                               2);
                    break;

                case 'd':
                    put_number(fields.day,
                               2);
                    break;

                case 'e':
                    put_number(fields.day,
                               2,
                               ' ');
                    break;

                case 'u':
                    put_number((fields.weekday == 0) ? 7 : fields.weekday);
                    break;

                case 'w':
                    put_number(fields.weekday);
                    break;

                case 'G':
                case 'V':
                case 'g':
                    m_put_iso(_letter);
                    break;

                case 'U':
                    put_number(internal::chrono_week(fields, fields.weekday),
                               2);
                    break;

                case 'W':
                    put_number(internal::chrono_week(fields,
                                                     (fields.weekday + 6) % 7),
                               2);
                    break;

                case 'j':
                    m_put_days();
                    break;

                case 'H':
                    put_number(fields.hours,
                               2);
                    break;

                case 'I':
                    put_number(((fields.hours + 11) % 12) + 1,
                               2);
                    break;

                case 'M':
                    put_number(fields.minutes,
                               2);
                    break;

                case 'S':
                    m_put_seconds();
                    break;

                case 'p':
                    put_text(((fields.hours % 24) < 12) ? "AM" : "PM");
                    break;

                case 'Q':
                    m_sink->write(count,
                                  count_size);
                    break;

                case 'q':
                    put_unit();
                    break;

                case 'Z':
                    m_put_zone();
                    break;

                case 'z':
                    m_put_offset(_modifier != '\0');
                    break;

                case 'D':
                case 'x':
                    put_all("m/d/y");
                    break;

                case 'F':
                    put_all("Y-m-d");
                    break;

                case 'R':
                    put_all("H:M");
                    break;

                case 'T':
                    put_all("H:M:S");
                    break;

                // C's own forms, whose seconds have no fraction
                case 'X':
                    put_all("H:M:");
                    put_number(fields.seconds,
                               2);
                    break;

                case 'r':
                    put_all("I:M:");
                    put_number(fields.seconds,
                               2);
                    put_all(" p");
                    break;

                case 'c':
                    put_all("a b e X Y");
                    break;

                default:
                    put(_letter);
                    break;
            }

            return;
        }

        /**
         * @brief Writes the unit of a duration.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        put_unit()
        {
            const char* const unit = m_unit();

            if (unit != nullptr)
            {
                put_text(unit);

                return;
            }

            put('[');
            put_number(static_cast<unsigned long long>(fields.numerator));

            if (fields.denominator != 1)
            {
                put('/');
                put_number(static_cast<unsigned long long>(fields.denominator));
            }

            put_text("]s");

            return;
        }

        /**
         * @brief Writes what a format string has between a field's options and
         *        its end.
         *
         * @param[in] _at   the first conversion.
         * @param[in] _end  their end.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        put_specs(
            const CharT* _at,
            const CharT* _end
        )
        {
            bool is_first = true;

            for (; _at != _end; ++_at)
            {
                if (*_at != '%')
                {
                    m_sink->put(*_at);

                    continue;
                }

                char modifier = '\0';

                ++_at;

                if ( (*_at == 'E') ||
                     (*_at == 'O') )
                {
                    modifier = static_cast<char>(*_at);
                    ++_at;
                }

                // the sign of a duration stands before its first part
                if ( (is_first) &&
                     (fields.is_negative) )
                {
                    put('-');
                }

                is_first = false;
                put_conversion(static_cast<char>(*_at),
                               modifier);
            }

            return;
        }

    private:
        format_sink<CharT>*         m_sink;
        bool                        m_localized;
        const format_locale<CharT>* m_locale;

        /**
         * @brief Writes the last two figures of a year.
         *
         * @param[in] _year  the year.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        m_put_last(
            long long _year
        )
        {
            const long long last = ((_year < 0) ? -_year : _year) % 100;

            put_number(static_cast<unsigned long long>(last),
                       2);

            return;
        }

        /**
         * @brief Writes a part of the ISO week.
         *
         * @param[in] _letter  V for the week, G for its year, g for the last
         *                     two of that.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        m_put_iso(
            char _letter
        )
        {
            const chrono_iso_week week = internal::chrono_iso_week_of(fields);

            if (_letter == 'V')
            {
                put_number(static_cast<unsigned long long>(week.week),
                           2);
            }
            else if (_letter == 'G')
            {
                put_signed(week.year,
                           4);
            }
            else
            {
                m_put_last(week.year);
            }

            return;
        }

        /**
         * @brief Writes the name of the weekday.
         *
         * @param[in] _is_full  whether the whole of it.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        m_put_weekday(
            bool _is_full
        )
        {
            const char* name = nullptr;

            switch (fields.weekday)
            {
                case 0: name = "Sunday";    break;
                case 1: name = "Monday";    break;
                case 2: name = "Tuesday";   break;
                case 3: name = "Wednesday"; break;
                case 4: name = "Thursday";  break;
                case 5: name = "Friday";    break;
                case 6: name = "Saturday";  break;

                default:
                    format_throw("format: the name of a weekday that is none");
            }

            m_put_name(name,
                       _is_full);

            return;
        }

        /**
         * @brief Writes the name of the month.
         *
         * @param[in] _is_full  whether the whole of it.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        m_put_month(
            bool _is_full
        )
        {
            const char* name = nullptr;

            switch (fields.month)
            {
                case 1:  name = "January";   break;
                case 2:  name = "February";  break;
                case 3:  name = "March";     break;
                case 4:  name = "April";     break;
                case 5:  name = "May";       break;
                case 6:  name = "June";      break;
                case 7:  name = "July";      break;
                case 8:  name = "August";    break;
                case 9:  name = "September"; break;
                case 10: name = "October";   break;
                case 11: name = "November";  break;
                case 12: name = "December";  break;

                default:
                    format_throw("format: the name of a month that is none");
            }

            m_put_name(name,
                       _is_full);

            return;
        }

        /**
         * @brief Writes a name.
         *
         * @param[in] _name     it.
         * @param[in] _is_full  whether the whole of it, or its first three
         *                      letters.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        m_put_name(
            const char* _name,
            bool        _is_full
        )
        {
            for (int i = 0; ( (_name[i] != '\0') &&
                              ( (_is_full) || (i < 3) ) ); ++i)
            {
                put(_name[i]);
            }

            return;
        }

        /**
         * @brief Writes the days: of the year, or of a duration.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        m_put_days()
        {
            // a duration has no year
            if (fields.month == 0)
            {
                put_number(fields.hours / 24);
            }
            else
            {
                put_number(internal::chrono_day_of_year(fields) + 1,
                           3);
            }

            return;
        }

        /**
         * @brief Writes the seconds and their fraction.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        m_put_seconds()
        {
            put_number(fields.seconds,
                       2);

            if (fields.rest_width == 0)
            {
                return;
            }

            if (m_localized)
            {
                const format_punctuation<CharT> said = format_ask(m_locale);

                m_sink->write(said.point.data(),
                              said.point.size());
            }
            else
            {
                put('.');
            }

            put_number(fields.rest,
                       fields.rest_width);

            return;
        }

        /**
         * @brief Writes a zone's name.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        m_put_zone()
        {
            if (fields.zone == nullptr)
            {
                format_throw("format: the name of a zone that is not given");
            }

            m_sink->write_ascii(fields.zone,
                                fields.zone_size);

            return;
        }

        /**
         * @brief Writes a zone's offset from UTC.
         *
         * @param[in] _has_colon  whether a colon stands between its hours and
         *                        its minutes.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        m_put_offset(
            bool _has_colon
        )
        {
            if (!fields.has_offset)
            {
                format_throw("format: the offset of a zone that is not given");
            }

            const long long          minutes = fields.offset / 60;
            const unsigned long long whole   =
                static_cast<unsigned long long>((minutes < 0) ? -minutes
                                                              : minutes);

            put((minutes < 0) ? '-' : '+');
            put_number(whole / 60,
                       2);

            if (_has_colon)
            {
                put(':');
            }

            put_number(whole % 60,
                       2);

            return;
        }

        /**
         * @brief The unit of a duration, if it has a name.
         *
         * @return The unit, or null.
         */
        RE_STD_CONSTEXPR_CPP20
        const char*
        m_unit() const noexcept
        {
            if (fields.numerator == 1)
            {
                switch (fields.denominator)
                {
                    case 1:                   return "s";
                    case 10:                  return "ds";
                    case 100:                 return "cs";
                    case 1000:                return "ms";
                    case 1000000:             return "us";
                    case 1000000000:          return "ns";
                    case 1000000000000:       return "ps";
                    case 1000000000000000:    return "fs";
                    case 1000000000000000000: return "as";
                    default:                  return nullptr;
                }
            }

            if (fields.denominator != 1)
            {
                return nullptr;
            }

            switch (fields.numerator)
            {
                case 60:                  return "min";
                case 3600:                return "h";
                case 86400:               return "d";
                case 10:                  return "das";
                case 100:                 return "hs";
                case 1000:                return "ks";
                case 1000000:             return "Ms";
                case 1000000000:          return "Gs";
                case 1000000000000:       return "Ts";
                case 1000000000000000:    return "Ps";
                case 1000000000000000000: return "Es";
                default:                  return nullptr;
            }
        }

        /**
         * @brief Whether a locale has a say in a conversion.
         *
         * @param[in] _letter    its letter.
         * @param[in] _modifier  the E or the O before it, or 0.
         * @return Whether it has.
         */
        static RE_STD_CONSTEXPR_CPP20
        bool
        m_is_local(
            char _letter,
            char _modifier
        ) noexcept
        {
            switch (_letter)
            {
                case 'A':
                case 'B':
                case 'X':
                case 'a':
                case 'b':
                case 'c':
                case 'h':
                case 'p':
                case 'r':
                case 'x':
                    return true;

                // m_put_seconds asks for the point, and a zone has no locale
                case 'S':
                case 'z':
                    return false;

                default:
                    return (_modifier != '\0');
            }
        }

        /**
         * @brief Has a locale write a conversion.
         *
         * @param[in] _letter    its letter.
         * @param[in] _modifier  the E or the O before it, or 0.
         * @return Whether it did.
         */
        bool
        m_put_local(
            char _letter,
            char _modifier
        )
        {
            // a name of what there is none of is for m_put_weekday or
            // m_put_month
            if ( (fields.weekday > 6)  ||
                 (fields.month > 12)   ||
                 ( (fields.month == 0) &&
                   ( (_letter == 'B')  ||
                     (_letter == 'b')  ||
                     (_letter == 'h') ) ) )
            {
                return false;
            }

            std::tm time = std::tm();

            time.tm_sec  = static_cast<int>(fields.seconds);
            time.tm_min  = static_cast<int>(fields.minutes);
            time.tm_hour = static_cast<int>(fields.hours % 24);
            time.tm_mday = static_cast<int>(fields.day);
            time.tm_mon  = static_cast<int>(fields.month) - 1;
            time.tm_year = fields.year - 1900;
            time.tm_wday = static_cast<int>(fields.weekday);
            time.tm_yday = static_cast<int>(
                               internal::chrono_day_of_year(fields));
            internal::chrono_set_zone(time,
                                      (fields.zone != nullptr) ? fields.zone
                                                               : "",
                                      fields.offset,
                                      0);

            basic_string<CharT> text;

            if (m_locale != nullptr)
            {
                m_locale->write_time(m_locale->object,
                                     &time,
                                     _letter,
                                     _modifier,
                                     text);
            }
            else if (!internal::chrono_ask_c(time,
                                             _letter,
                                             _modifier,
                                             text))
            {
                return false;
            }

            m_sink->write(text.data(),
                          text.size());

            return true;
        }
    };


//==============================================================================
// 3.  VALUES WITHOUT CONVERSIONS
//==============================================================================

    // chrono_is_date
    //   trait: whether times to the precision of a Duration are dates.
    template<typename Duration>
    struct chrono_is_date
        : integral_constant
          <
              bool,
              (!chrono::treat_as_floating_point
                   <typename Duration::rep>::value) &&
              (ratio_greater_equal<typename Duration::period,
                                   ratio<86400> >::value)
          >
    {};

    /**
     * @brief Writes a day as << does.
     *
     * @param[in,out] _writer  what writes it.
     * @param[in]     _value   it.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_put_plain(
        chrono_writer<CharT>& _writer,
        const chrono::day&    _value
    )
    {
        internal::chrono_take(_writer.fields,
                              _value);
        _writer.put_conversion('d');

        if (!_value.ok())
        {
            _writer.put_text(" is not a valid day");
        }

        return;
    }

    /**
     * @brief Writes a month as << does.
     *
     * @param[in,out] _writer  what writes it.
     * @param[in]     _value   it.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_put_plain(
        chrono_writer<CharT>& _writer,
        const chrono::month&  _value
    )
    {
        internal::chrono_take(_writer.fields,
                              _value);

        if (!_value.ok())
        {
            _writer.put_number(static_cast<unsigned>(_value));
            _writer.put_text(" is not a valid month");
        }
        else
        {
            _writer.put_conversion('b');
        }

        return;
    }

    /**
     * @brief Writes a year as << does.
     *
     * @param[in,out] _writer  what writes it.
     * @param[in]     _value   it.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_put_plain(
        chrono_writer<CharT>& _writer,
        const chrono::year&   _value
    )
    {
        internal::chrono_take(_writer.fields,
                              _value);
        _writer.put_conversion('Y');

        if (!_value.ok())
        {
            _writer.put_text(" is not a valid year");
        }

        return;
    }

    /**
     * @brief Writes a weekday as << does.
     *
     * @param[in,out] _writer  what writes it.
     * @param[in]     _value   it.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_put_plain(
        chrono_writer<CharT>&  _writer,
        const chrono::weekday& _value
    )
    {
        internal::chrono_take(_writer.fields,
                              _value);

        if (!_value.ok())
        {
            _writer.put_number(_value.c_encoding());
            _writer.put_text(" is not a valid weekday");
        }
        else
        {
            _writer.put_conversion('a');
        }

        return;
    }

    /**
     * @brief Writes a weekday_indexed as << does.
     *
     * @param[in,out] _writer  what writes it.
     * @param[in]     _value   it.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_put_plain(
        chrono_writer<CharT>&          _writer,
        const chrono::weekday_indexed& _value
    )
    {
        internal::chrono_put_plain(_writer,
                                   _value.weekday());
        _writer.put('[');
        _writer.put_number(_value.index());

        if ( (_value.index() < 1) ||
             (_value.index() > 5) )
        {
            _writer.put_text(" is not a valid index");
        }

        _writer.put(']');

        return;
    }

    /**
     * @brief Writes a weekday_last as << does.
     *
     * @param[in,out] _writer  what writes it.
     * @param[in]     _value   it.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_put_plain(
        chrono_writer<CharT>&       _writer,
        const chrono::weekday_last& _value
    )
    {
        internal::chrono_put_plain(_writer,
                                   _value.weekday());
        _writer.put_text("[last]");

        return;
    }

    /**
     * @brief Writes a month_day as << does.
     *
     * @param[in,out] _writer  what writes it.
     * @param[in]     _value   it.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_put_plain(
        chrono_writer<CharT>&    _writer,
        const chrono::month_day& _value
    )
    {
        internal::chrono_put_plain(_writer,
                                   _value.month());
        _writer.put('/');
        internal::chrono_put_plain(_writer,
                                   _value.day());

        return;
    }

    /**
     * @brief Writes a month_day_last as << does.
     *
     * @param[in,out] _writer  what writes it.
     * @param[in]     _value   it.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_put_plain(
        chrono_writer<CharT>&         _writer,
        const chrono::month_day_last& _value
    )
    {
        internal::chrono_put_plain(_writer,
                                   _value.month());
        _writer.put_text("/last");

        return;
    }

    /**
     * @brief Writes a month_weekday as << does.
     *
     * @param[in,out] _writer  what writes it.
     * @param[in]     _value   it.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_put_plain(
        chrono_writer<CharT>&        _writer,
        const chrono::month_weekday& _value
    )
    {
        internal::chrono_put_plain(_writer,
                                   _value.month());
        _writer.put('/');
        internal::chrono_put_plain(_writer,
                                   _value.weekday_indexed());

        return;
    }

    /**
     * @brief Writes a month_weekday_last as << does.
     *
     * @param[in,out] _writer  what writes it.
     * @param[in]     _value   it.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_put_plain(
        chrono_writer<CharT>&             _writer,
        const chrono::month_weekday_last& _value
    )
    {
        internal::chrono_put_plain(_writer,
                                   _value.month());
        _writer.put('/');
        internal::chrono_put_plain(_writer,
                                   _value.weekday_last());

        return;
    }

    /**
     * @brief Writes a year_month as << does.
     *
     * @param[in,out] _writer  what writes it.
     * @param[in]     _value   it.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_put_plain(
        chrono_writer<CharT>&     _writer,
        const chrono::year_month& _value
    )
    {
        internal::chrono_put_plain(_writer,
                                   _value.year());
        _writer.put('/');
        internal::chrono_put_plain(_writer,
                                   _value.month());

        return;
    }

    /**
     * @brief Writes a year_month_day as << does.
     *
     * @param[in,out] _writer  what writes it.
     * @param[in]     _value   it.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_put_plain(
        chrono_writer<CharT>&         _writer,
        const chrono::year_month_day& _value
    )
    {
        internal::chrono_take(_writer.fields,
                              _value);
        _writer.put_conversion('F');

        if (!_value.ok())
        {
            _writer.put_text(" is not a valid date");
        }

        return;
    }

    /**
     * @brief Writes a year_month_day_last as << does.
     *
     * @param[in,out] _writer  what writes it.
     * @param[in]     _value   it.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_put_plain(
        chrono_writer<CharT>&              _writer,
        const chrono::year_month_day_last& _value
    )
    {
        internal::chrono_put_plain(_writer,
                                   _value.year());
        _writer.put('/');
        internal::chrono_put_plain(_writer,
                                   _value.month_day_last());

        return;
    }

    /**
     * @brief Writes a year_month_weekday as << does.
     *
     * @param[in,out] _writer  what writes it.
     * @param[in]     _value   it.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_put_plain(
        chrono_writer<CharT>&             _writer,
        const chrono::year_month_weekday& _value
    )
    {
        internal::chrono_put_plain(_writer,
                                   _value.year());
        _writer.put('/');
        internal::chrono_put_plain(_writer,
                                   _value.month());
        _writer.put('/');
        internal::chrono_put_plain(_writer,
                                   _value.weekday_indexed());

        return;
    }

    /**
     * @brief Writes a year_month_weekday_last as << does.
     *
     * @param[in,out] _writer  what writes it.
     * @param[in]     _value   it.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_put_plain(
        chrono_writer<CharT>&                  _writer,
        const chrono::year_month_weekday_last& _value
    )
    {
        internal::chrono_put_plain(_writer,
                                   _value.year());
        _writer.put('/');
        internal::chrono_put_plain(_writer,
                                   _value.month());
        _writer.put('/');
        internal::chrono_put_plain(_writer,
                                   _value.weekday_last());

        return;
    }

    /**
     * @brief Writes a hh_mm_ss as << does.
     *
     * @param[in,out] _writer  what writes it.
     * @param[in]     _value   it.
     */
    template<typename CharT,
             typename Duration>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_put_plain(
        chrono_writer<CharT>&     _writer,
        const chrono::hh_mm_ss<Duration>& _value
    )
    {
        internal::chrono_take(_writer.fields,
                              _value);

        if (_writer.fields.is_negative)
        {
            _writer.put('-');
        }

        _writer.put_conversion('T');

        return;
    }

    /**
     * @brief Writes a local_time_format_t as << does.
     *
     * @param[in,out] _writer  what writes it.
     * @param[in]     _value   it.
     */
    template<typename CharT,
             typename Duration>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_put_plain(
        chrono_writer<CharT>&                _writer,
        const chrono::internal::local_time_format_t<Duration>& _value
    )
    {
        internal::chrono_take(_writer.fields,
                              _value);
        _writer.put_all("F T Z");

        return;
    }

    /**
     * @brief Writes a time_point as << does.
     *
     * @param[in,out] _writer  what writes it.
     * @param[in]     _value   it.
     */
    template<typename CharT,
             typename Duration>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_put_plain(
        chrono_writer<CharT>&                     _writer,
        const chrono::time_point<chrono::system_clock, Duration>& _value
    )
    {
        internal::chrono_take(_writer.fields,
                              _value);

        // one that counts days, or more at once, is a date
        _writer.put_all(internal::chrono_is_date<Duration>::value ? "F"
                                                                  : "F T");

        return;
    }

    /**
     * @brief Writes a time_point as << does.
     *
     * @param[in,out] _writer  what writes it.
     * @param[in]     _value   it.
     */
    template<typename CharT,
             typename Duration>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_put_plain(
        chrono_writer<CharT>&                _writer,
        const chrono::time_point<chrono::local_t, Duration>& _value
    )
    {
        internal::chrono_take(_writer.fields,
                              _value);

        // one that counts days, or more at once, is a date
        _writer.put_all(internal::chrono_is_date<Duration>::value ? "F"
                                                                  : "F T");

        return;
    }

    /**
     * @brief Writes a time_point as << does.
     *
     * @param[in,out] _writer  what writes it.
     * @param[in]     _value   it.
     */
    template<typename CharT,
             typename Duration>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_put_plain(
        chrono_writer<CharT>&                  _writer,
        const chrono::time_point<chrono::utc_clock, Duration>& _value
    )
    {
        internal::chrono_take(_writer.fields,
                              _value);
        _writer.put_all("F T");

        return;
    }

    /**
     * @brief Writes a time_point as << does.
     *
     * @param[in,out] _writer  what writes it.
     * @param[in]     _value   it.
     */
    template<typename CharT,
             typename Duration>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_put_plain(
        chrono_writer<CharT>&                  _writer,
        const chrono::time_point<chrono::tai_clock, Duration>& _value
    )
    {
        internal::chrono_take(_writer.fields,
                              _value);
        _writer.put_all("F T");

        return;
    }

    /**
     * @brief Writes a time_point as << does.
     *
     * @param[in,out] _writer  what writes it.
     * @param[in]     _value   it.
     */
    template<typename CharT,
             typename Duration>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_put_plain(
        chrono_writer<CharT>&                  _writer,
        const chrono::time_point<chrono::gps_clock, Duration>& _value
    )
    {
        internal::chrono_take(_writer.fields,
                              _value);
        _writer.put_all("F T");

        return;
    }

    /**
     * @brief Writes a time_point as << does.
     *
     * @param[in,out] _writer  what writes it.
     * @param[in]     _value   it.
     */
    template<typename CharT,
             typename Duration>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_put_plain(
        chrono_writer<CharT>&                   _writer,
        const chrono::time_point<chrono::file_clock, Duration>& _value
    )
    {
        internal::chrono_take(_writer.fields,
                              _value);
        _writer.put_all("F T");

        return;
    }

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_FORMAT_WRITE_HPP
