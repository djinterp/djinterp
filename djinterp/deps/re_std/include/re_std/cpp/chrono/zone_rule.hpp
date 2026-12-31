/*******************************************************************************
* re_std [chrono]                                                  zone_rule.hpp
*
* The rule that a time zone follows from now on:
*   A zone file has the changes of the past one by one, and at its end a line
* for all that are to come, in the form of POSIX's variable TZ:
* EST5EDT,M3.2.0,M11.1.0 is five hours behind UTC, and four from 02:00 on the
* second Sunday of March to 02:00 on the first of November.
*
*   WHAT IT MAY SAY is what RFC 9636 says: a name in < > may have figures and
* signs, and a time may be before the day or up to a week after it.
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
* path:      /include/re_std/cpp/chrono/zone_rule.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  READING ITS PARTS
    -----------------
2.  THE RULE
    --------
*/

#ifndef RE_STD_CHRONO_ZONE_RULE_HPP
#define RE_STD_CHRONO_ZONE_RULE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./civil_days.hpp"               // civil_to_days, civil_weekday ...
#include "../string/string_typedefs.hpp"  // string


namespace re_std
{

namespace chrono
{

namespace internal
{


//==============================================================================
// 1.  READING ITS PARTS
//==============================================================================

    // zone_day
    //   struct: a day of every year, and the time on it.
    struct zone_day
    {
        char      kind;   // M: a weekday of a month; J: a day, 29 February not
                          // counted; 0: a day, from 0
        int       month;  // of an M, from 1
        int       week;   // of an M: which one, and 5 for the last
        int       day;    // the weekday, 0 a Sunday, or the day of the year
        long long time;   // the seconds from the day's beginning
    };

    /**
     * @brief Reads a number.
     *
     * @param[in,out] _at     the text; and then what is left of it.
     * @param[in]     _end    its end.
     * @param[in]     _most   the greatest that it may be.
     * @param[out]    _value  the number.
     * @return false when there is none, or a greater one.
     */
    inline
    bool
    zone_read_number(
        const char*& _at,
        const char*  _end,
        int          _most,
        int&         _value
    )
    {
        const char* const begin = _at;

        _value = 0;

        for (; ( (_at != _end)  &&
                 (*_at >= '0')  &&
                 (*_at <= '9') ); ++_at)
        {
            _value = (_value * 10) + (*_at - '0');

            if (_value > _most)
            {
                return false;
            }
        }

        return (_at != begin);
    }

    /**
     * @brief Reads a time: 2, -1:30 or 167:00:00.
     *
     * @param[in,out] _at       the text; and then what is left of it.
     * @param[in]     _end      its end.
     * @param[out]    _seconds  the time.
     * @return false when there is none.
     */
    inline
    bool
    zone_read_time(
        const char*& _at,
        const char*  _end,
        long long&   _seconds
    )
    {
        const bool is_negative = ( (_at != _end) &&
                                   (*_at == '-') );
        int        part        = 0;
        long long  unit        = 3600;

        if ( (_at != _end) &&
             ( (*_at == '-') || (*_at == '+') ) )
        {
            ++_at;
        }

        if (!internal::zone_read_number(_at, _end, 167, part))
        {
            return false;
        }

        _seconds = part * unit;

        while ( (_at != _end)  &&
                (*_at == ':')  &&
                (unit != 1) )
        {
            ++_at;
            unit /= 60;

            if (!internal::zone_read_number(_at, _end, 59, part))
            {
                return false;
            }

            _seconds += part * unit;
        }

        if (is_negative)
        {
            _seconds = -_seconds;
        }

        return true;
    }

    /**
     * @brief Reads a name: EST, or <-03>.
     *
     * @param[in,out] _at    the text; and then what is left of it.
     * @param[in]     _end   its end.
     * @param[out]    _name  the name.
     * @return false when there is none.
     */
    inline
    bool
    zone_read_name(
        const char*& _at,
        const char*  _end,
        string&      _name
    )
    {
        const bool  is_quoted = ( (_at != _end) &&
                                  (*_at == '<') );
        const char* begin     = is_quoted ? (_at + 1) : _at;

        _at = begin;

        while ( (_at != _end) &&
                ( is_quoted ? (*_at != '>')
                            : ( ( (*_at >= 'A') && (*_at <= 'Z') ) ||
                                ( (*_at >= 'a') && (*_at <= 'z') ) ) ) )
        {
            ++_at;
        }

        _name.assign(begin,
                     static_cast<std::size_t>(_at - begin));

        if (is_quoted)
        {
            if (_at == _end)
            {
                return false;
            }

            ++_at;
        }

        return !_name.empty();
    }

    /**
     * @brief Reads a day and its time: M3.2.0, J60 or 59/2.
     *
     * @param[in,out] _at   the text; and then what is left of it.
     * @param[in]     _end  its end.
     * @param[out]    _day  the day.
     * @return false when there is none.
     */
    inline
    bool
    zone_read_day(
        const char*& _at,
        const char*  _end,
        zone_day&    _day
    )
    {
        _day.kind  = '\0';
        _day.month = 1;
        _day.week  = 1;
        _day.time  = 7200;

        if ( (_at != _end) &&
             ( (*_at == 'M') || (*_at == 'J') ) )
        {
            _day.kind = *_at;
            ++_at;
        }

        if (_day.kind == 'M')
        {
            if ( (!internal::zone_read_number(_at, _end, 12, _day.month))  ||
                 (_day.month == 0)                                         ||
                 (_at == _end)                                             ||
                 (*_at++ != '.')                                           ||
                 (!internal::zone_read_number(_at, _end, 5, _day.week))    ||
                 (_day.week == 0)                                          ||
                 (_at == _end)                                             ||
                 (*_at++ != '.')                                           ||
                 (!internal::zone_read_number(_at, _end, 6, _day.day)) )
            {
                return false;
            }
        }
        else if ( (!internal::zone_read_number(_at, _end, 365, _day.day)) ||
                  ( (_day.kind == 'J') && (_day.day == 0) ) )
        {
            return false;
        }

        if ( (_at == _end) ||
             (*_at != '/') )
        {
            return true;
        }

        ++_at;

        return internal::zone_read_time(_at,
                                        _end,
                                        _day.time);
    }


//==============================================================================
// 2.  THE RULE
//==============================================================================

    // zone_rule
    //   class: what clocks are set to, and when they are changed, every year.
    class zone_rule
    {
    public:
        /**
         * @brief Makes a rule that there is none of.
         */
        zone_rule()
            : offset(0),
              name(),
              has_change(false),
              changed_offset(0),
              changed_name(),
              m_start(),
              m_stop()
        {}

        /**
         * @brief Reads a rule.
         *
         * @param[in] _at   its text.
         * @param[in] _end  the end of that.
         * @return false when it is none.
         */
        bool
        read(
            const char* _at,
            const char* _end
        )
        {
            // POSIX counts to the west, and this to the east
            if ( (!internal::zone_read_name(_at, _end, name)) ||
                 (!internal::zone_read_time(_at, _end, offset)) )
            {
                return false;
            }

            offset     = -offset;
            has_change = false;

            if (_at == _end)
            {
                return true;
            }

            if (!internal::zone_read_name(_at, _end, changed_name))
            {
                return false;
            }

            changed_offset = offset + 3600;

            if ( (_at != _end) &&
                 (*_at != ',') )
            {
                if (!internal::zone_read_time(_at, _end, changed_offset))
                {
                    return false;
                }

                changed_offset = -changed_offset;
            }

            if ( (_at == _end)                                   ||
                 (*_at++ != ',')                                 ||
                 (!internal::zone_read_day(_at, _end, m_start))  ||
                 (_at == _end)                                   ||
                 (*_at++ != ',')                                 ||
                 (!internal::zone_read_day(_at, _end, m_stop))   ||
                 (_at != _end) )
            {
                return false;
            }

            // a change that ends as the next one starts is there all the year
            if ( (stop(2001) == start(2002)) &&
                 (stop(2003) == start(2004)) )
            {
                offset = changed_offset;
                name   = changed_name;

                return true;
            }

            has_change = true;

            return true;
        }

        /**
         * @brief When the clocks are changed in a year.
         *
         * @param[in] _year  the year.
         * @return The time, in seconds since 1970, of UTC.
         */
        long long
        start(
            long long _year
        ) const
        {
            return m_when(m_start,
                          _year,
                          offset);
        }

        /**
         * @brief When the clocks are changed back in a year.
         *
         * @param[in] _year  the year.
         * @return The time, in seconds since 1970, of UTC.
         */
        long long
        stop(
            long long _year
        ) const
        {
            return m_when(m_stop,
                          _year,
                          changed_offset);
        }

        long long offset;          // how far the zone is from UTC, in seconds
        string    name;            // what it is called
        bool      has_change;      // whether the clocks are changed in a year
        long long changed_offset;  // how far it is from UTC then
        string    changed_name;    // what it is called then

    private:
        zone_day m_start;
        zone_day m_stop;

        /**
         * @brief The time on a day of a year.
         *
         * @param[in] _day     the day, and the time on it.
         * @param[in] _year    the year.
         * @param[in] _offset  how far the clocks are from UTC till then.
         * @return It, in seconds since 1970, of UTC.
         */
        static
        long long
        m_when(
            const zone_day& _day,
            long long       _year,
            long long       _offset
        )
        {
            const bool      is_leap = internal::civil_is_leap(_year);
            const long long january = internal::civil_to_days(_year, 1, 1);
            long long       day     = january + _day.day;

            if (_day.kind == 'J')
            {
                day += ( (is_leap) && (_day.day > 59) ) ? 0 : -1;
            }
            else if (_day.kind == 'M')
            {
                const unsigned  month = static_cast<unsigned>(_day.month);
                const long long first = internal::civil_to_days(_year,
                                                                month,
                                                                1);

                day = first + ((_day.week - 1) * 7) +
                      ((_day.day + 7 -
                        static_cast<int>(internal::civil_weekday(first))) % 7);

                // the fifth of a weekday may be its fourth
                if (day >= first + internal::civil_month_days(month, is_leap))
                {
                    day -= 7;
                }
            }

            return (day * 86400) + _day.time - _offset;
        }
    };

}  // internal

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_ZONE_RULE_HPP
