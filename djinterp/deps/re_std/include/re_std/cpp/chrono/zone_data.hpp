/*******************************************************************************
* re_std [chrono]                                                  zone_data.hpp
*
* A zone file, read:
*   The changes of a zone's clocks, as RFC 9636 has them in a file: when each
* was, how far from UTC the clocks were from then on, what that was called, and
* whether it was daylight saving; and at the end the rule for all that are to
* come.
*
*   EVERY VERSION IS READ, 1 to 4, with all changes up to 2037 in it or only
* those that the rule does not give. Of a file with leap seconds, one of a
* folder right/, the times are taken without them.
*
*   HOW MUCH IS SAVED the file does not say, only that something is. It is taken
* for what the clocks are ahead of the standard time before it and after it;
* where the two differ, for the hour that it nearly always is. Of all spans of
* tzdata 2026f, five are taken wrongly.
*
*   A FILE THAT IS NONE, or is cut off, is refused whole.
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
* path:      /include/re_std/cpp/chrono/zone_data.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT A ZONE DOES FOR A WHILE
    ----------------------------
2.  THE FILE
    --------
*/

#ifndef RE_STD_CHRONO_ZONE_DATA_HPP
#define RE_STD_CHRONO_ZONE_DATA_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./sys_info.hpp"                 // sys_info
#include "./system_clock.hpp"             // sys_seconds
#include "./zone_rule.hpp"                // zone_rule
#include "../string/string_typedefs.hpp"  // string
#include "../vector/vector.hpp"           // vector

// std
#include <cstddef>  // size_t


namespace re_std
{

namespace chrono
{

namespace internal
{


//==============================================================================
// 1.  WHAT A ZONE DOES FOR A WHILE
//==============================================================================

    // zone_least, zone_greatest
    //   constant: the first and the last time of a zone: the start of
    // -32767-01-01 and of 32767-12-31. What was before is as after the one, and
    // what will be later as before the other.
    enum zone_limits
        : long long
    {
        zone_least    = -1096193779200LL,
        zone_greatest = 971890876800LL
    };

    // zone_range
    //   struct: what a zone does from begin up to end; all in seconds.
    struct zone_range
    {
        long long   begin;
        long long   end;
        long long   offset;  // how far it is from UTC
        long long   save;    // how much of that is for daylight saving
        const char* name;    // what it is called; the zone_data has it
        std::size_t size;    // the characters of that
    };

    // zone_place
    //   struct: what a time on a wall is in a zone, as a local_info has it.
    struct zone_place
    {
        int        result;  // 0, 1 or 2: unique, nonexistent, ambiguous
        zone_range first;
        zone_range second;
    };

    /**
     * @brief Makes a sys_info of what a zone does.
     *
     * @param[in] _range  that.
     * @return It.
     */
    inline
    sys_info
    zone_info_of(
        const zone_range& _range
    )
    {
        return sys_info
        {
            sys_seconds(seconds(_range.begin)),
            sys_seconds(seconds(_range.end)),
            seconds(_range.offset),
            minutes(static_cast<minutes::rep>(_range.save / 60)),
            string(_range.name, _range.size)
        };
    }


//==============================================================================
// 2.  THE FILE
//==============================================================================

    // zone_data
    //   class: all that a zone file says.
    class zone_data
    {
    public:
        /**
         * @brief Makes that of UTC, which needs no file.
         */
        zone_data()
            : m_changes(),
              m_spans(1,
                          zone_span()),
              m_names("UTC",
                          4),
              m_rule(),
              m_last(zone_least)
        {}

        /**
         * @brief Reads a file.
         *
         * @param[in] _file  all its bytes.
         * @return false when it is no zone file.
         */
        bool
        read(
            const string& _file
        )
        {
            const char*       at     = _file.data();
            const char* const end    = at + _file.size();
            zone_counts       counts = {};

            if (!m_read_counts(at, end, counts))
            {
                return false;
            }

            // from version 2 on the numbers of 4 bytes are only for old
            // programs, and those of 8 come after them
            const bool is_long = (_file[4] != '\0');
            const int  width   = is_long ? 8 : 4;

            if (is_long)
            {
                if (end - at < m_size_of(counts, 4))
                {
                    return false;
                }

                at += m_size_of(counts, 4);

                if (!m_read_counts(at, end, counts))
                {
                    return false;
                }
            }

            if ( (end - at < m_size_of(counts, width))  ||
                 (counts.types == 0)                    ||
                 (!m_read_changes(at, counts, width)) )
            {
                return false;
            }

            if (is_long)
            {
                m_read_rule(at + m_size_of(counts, width),
                            end);
            }

            m_find_saves();

            return true;
        }

        /**
         * @brief What the zone does at a time.
         *
         * @param[in] _time  the time, in seconds since 1970, of UTC.
         * @return That.
         */
        zone_range
        at(
            long long _time
        ) const
        {
            const long long   least    = zone_least;
            const long long   greatest = zone_greatest;
            const long long   time     =
                (_time < least) ? least
                                : ((_time > greatest) ? greatest : _time);
            const std::size_t count    = m_changes.size();
            std::size_t       first    = 0;
            std::size_t       last     = count;

            // the first change after it
            while (first != last)
            {
                const std::size_t middle = first + ((last - first) / 2);

                if (m_changes[middle] <= time)
                {
                    first = middle + 1;
                }
                else
                {
                    last = middle;
                }
            }

            const zone_span& span  = m_spans[first];
            zone_range       range =
            {
                (first == 0) ? least : m_changes[first - 1],
                (first == count) ? greatest : m_changes[first],
                span.offset,
                span.save,
                m_names.data() + span.name,
                m_length(span.name)
            };

            if ( (first == count) &&
                 (m_rule.has_change) )
            {
                m_follow_rule(time,
                              range);
            }

            return range;
        }

        /**
         * @brief What a time on a wall is in the zone.
         *
         * @param[in] _time  the time, in seconds since 1970, of that wall.
         * @return That: whether it is there once, not at all or twice, and what
         *         the zone does then.
         */
        zone_place
        find(
            long long _time
        ) const
        {
            // no zone is more than a day and two hours from UTC, and a time
            // beyond the first year or the last is as those are
            const long long most  = 26 * 3600;
            const long long least = zone_least - most;
            const long long last  = zone_greatest + most;
            const long long wall  =
                (_time < least) ? least
                                : ((_time > last) ? last : _time);
            zone_range      range = at(wall - most);
            zone_place      place =
            {
                1,
                range,
                range
            };

            for (;;)
            {
                const long long time = wall - range.offset;

                if (time < range.begin)
                {
                    // not yet here, and no longer in the one before
                    place.second = range;

                    break;
                }

                if ( (time < range.end) ||
                     (range.end >= zone_greatest) )
                {
                    place.result = 0;
                    place.first  = range;
                    place.second = range;

                    if (range.end >= zone_greatest)
                    {
                        break;
                    }

                    // there again after the next change, if that sets the
                    // clocks back
                    const zone_range next = at(range.end);

                    if (wall - next.offset >= next.begin)
                    {
                        place.result = 2;
                        place.second = next;
                    }

                    break;
                }

                place.first = range;
                range       = at(range.end);
            }

            return place;
        }

    private:
        // zone_span
        //   struct: what the zone does between two changes.
        struct zone_span
        {
            long long   offset;
            long long   save;
            std::size_t name;       // where in m_names its name begins
            bool        is_saving;
        };

        // zone_counts
        //   struct: how many of each a file has.
        struct zone_counts
        {
            long long utc;       // of the marks of times that are UTC
            long long standard;  // of the marks of times that are standard time
            long long leaps;     // of leap seconds
            long long times;     // of changes
            long long types;     // of what the zone does
            long long letters;   // of its names, all together
        };

        vector<long long> m_changes;  // when the clocks were changed
        vector<zone_span> m_spans;    // till the first, and from each on
        string            m_names;    // all names, a null after each
        zone_rule         m_rule;     // that of the time to come
        long long         m_last;     // from when on it holds

        /**
         * @brief Reads a number that has its first byte first.
         *
         * @param[in] _at     the first of its bytes.
         * @param[in] _width  how many it has.
         * @return The number, which may be less than 0.
         */
        static
        long long
        m_number(
            const char* _at,
            int         _width
        ) noexcept
        {
            const bool         is_negative =
                ((static_cast<unsigned char>(*_at) & 0x80u) != 0);
            unsigned long long value       = is_negative ? ~0ull : 0ull;

            for (int i = 0; i < _width; ++i)
            {
                value = (value << 8) | static_cast<unsigned char>(_at[i]);
            }

            return static_cast<long long>(value);
        }

        /**
         * @brief Reads what is before the data.
         *
         * @param[in,out] _at      the file; and then the data.
         * @param[in]     _end     its end.
         * @param[out]    _counts  how many of each there are.
         * @return false when it is no zone file.
         */
        static
        bool
        m_read_counts(
            const char*& _at,
            const char*  _end,
            zone_counts& _counts
        )
        {
            if ( (_end - _at < 44)  ||
                 (_at[0] != 'T')    ||
                 (_at[1] != 'Z')    ||
                 (_at[2] != 'i')    ||
                 (_at[3] != 'f') )
            {
                return false;
            }

            long long counts[6] = {};

            for (int i = 0; i < 6; ++i)
            {
                counts[i] = m_number(_at + 20 + (i * 4),
                                     4);

                // no zone has a thousandth of that
                if ( (counts[i] < 0) ||
                     (counts[i] > 1000000) )
                {
                    return false;
                }
            }

            _counts.utc      = counts[0];
            _counts.standard = counts[1];
            _counts.leaps    = counts[2];
            _counts.times    = counts[3];
            _counts.types    = counts[4];
            _counts.letters  = counts[5];
            _at             += 44;

            return true;
        }

        /**
         * @brief The bytes of the data.
         *
         * @param[in] _counts  how many of each there are.
         * @param[in] _width   the bytes of a time.
         * @return The bytes.
         */
        static
        std::ptrdiff_t
        m_size_of(
            const zone_counts& _counts,
            int                _width
        ) noexcept
        {
            return static_cast<std::ptrdiff_t>(
                (_counts.times * (_width + 1))   +
                (_counts.types * 6)              +
                _counts.letters                  +
                (_counts.leaps * (_width + 4))   +
                _counts.standard                 +
                _counts.utc);
        }

        /**
         * @brief The characters of a name.
         *
         * @param[in] _name  where in m_names it begins.
         * @return The characters.
         */
        std::size_t
        m_length(
            std::size_t _name
        ) const noexcept
        {
            std::size_t size = 0;

            while (m_names[_name + size] != '\0')
            {
                ++size;
            }

            return size;
        }

        /**
         * @brief Reads one of the things that the zone does.
         *
         * @param[in]  _types   the first of them.
         * @param[in]  _counts  how many there are.
         * @param[in]  _index   which one, from 0.
         * @param[out] _span    it.
         * @return false when there is none such.
         */
        static
        bool
        m_read_span(
            const char*        _types,
            const zone_counts& _counts,
            long long          _index,
            zone_span&         _span
        )
        {
            if (_index >= _counts.types)
            {
                return false;
            }

            const char* const at = _types + (_index * 6);

            _span.offset    = m_number(at, 4);
            _span.save      = 0;
            _span.is_saving = (at[4] != 0);
            _span.name      = static_cast<unsigned char>(at[5]);

            return ( (static_cast<long long>(_span.name) < _counts.letters)  &&
                     (_span.offset > -100000)                                &&
                     (_span.offset < 100000) );
        }

        /**
         * @brief Reads the changes.
         *
         * @param[in] _at      the data.
         * @param[in] _counts  how many of each there are.
         * @param[in] _width   the bytes of a time.
         * @return false when something in them cannot be.
         */
        bool
        m_read_changes(
            const char*        _at,
            const zone_counts& _counts,
            int                _width
        )
        {
            const char* const kinds   = _at + (_counts.times * _width);
            const char* const types   = kinds + _counts.times;
            const char* const letters = types + (_counts.types * 6);
            const char* const leaps   = letters + _counts.letters;
            zone_span         span    = zone_span();

            m_last = zone_least;
            m_changes.clear();
            m_spans.clear();
            m_names.assign(letters,
                           static_cast<std::size_t>(_counts.letters));

            // a name ends with a null, and what is before the first change is
            // the first of the types
            if ( (m_names.empty())         ||
                 (m_names.back() != '\0')  ||
                 (!m_read_span(types, _counts, 0, span)) )
            {
                return false;
            }

            m_spans.push_back(span);

            long long leap = 0;

            for (long long i = 0; i < _counts.times; ++i)
            {
                const long long counted = m_number(_at + (i * _width),
                                                   _width);

                // those after the last year there is are for no one
                if (counted >= zone_greatest)
                {
                    break;
                }

                // the leap seconds that a file of right/ has counted till then
                while ( (leap < _counts.leaps) &&
                        (m_number(leaps + (leap * (_width + 4)), _width) <=
                             counted) )
                {
                    ++leap;
                }

                const long long time =
                    ( (leap == 0) || (counted <= zone_least) )
                        ? counted
                        : (counted - m_number(leaps + (leap * (_width + 4)) - 4,
                                              4));

                if (!m_read_span(types,
                                 _counts,
                                 static_cast<unsigned char>(kinds[i]),
                                 span))
                {
                    return false;
                }

                if (time <= zone_least)
                {
                    m_spans.back() = span;

                    continue;
                }

                if (time < m_last)
                {
                    return false;
                }

                // what changes nothing may still be the last one, from which
                // the rule holds
                m_last = time;

                if (!m_is_same(span, m_spans.back()))
                {
                    m_changes.push_back(time);
                    m_spans.push_back(span);
                }
            }

            return true;
        }

        /**
         * @brief Whether the zone does the same in two spans.
         *
         * @param[in] _left   the one.
         * @param[in] _right  the other.
         * @return Whether it does.
         */
        bool
        m_is_same(
            const zone_span& _left,
            const zone_span& _right
        ) const noexcept
        {
            if ( (_left.offset != _right.offset) ||
                 (_left.is_saving != _right.is_saving) )
            {
                return false;
            }

            std::size_t i = 0;

            while ( (m_names[_left.name + i] == m_names[_right.name + i]) &&
                    (m_names[_left.name + i] != '\0') )
            {
                ++i;
            }

            return (m_names[_left.name + i] == m_names[_right.name + i]);
        }

        /**
         * @brief Reads the rule at the end. Without one the zone goes on as it
         *        is.
         *
         * @param[in] _at   what is after the data: a line of its own.
         * @param[in] _end  the end of the file.
         */
        void
        m_read_rule(
            const char* _at,
            const char* _end
        )
        {
            if ( (_at == _end) ||
                 (*_at != '\n') )
            {
                return;
            }

            const char* const begin = _at + 1;
            const char*       end   = begin;

            while ( (end != _end) &&
                    (*end != '\n') )
            {
                ++end;
            }

            if ( (end == _end) ||
                 (!m_rule.read(begin, end)) )
            {
                m_rule = zone_rule();
            }

            return;
        }

        /**
         * @brief Finds how much each span saves.
         */
        void
        m_find_saves()
        {
            const std::size_t count = m_spans.size();
            std::size_t       first = 0;

            while (first != count)
            {
                if (!m_spans[first].is_saving)
                {
                    ++first;

                    continue;
                }

                // several in a row, as in the double summer time of a war, have
                // one standard time before them and one after
                std::size_t last = first;

                while ( (last != count) &&
                        (m_spans[last].is_saving) )
                {
                    ++last;
                }

                for (std::size_t i = first; i < last; ++i)
                {
                    const long long offset = m_spans[i].offset;
                    long long       before = 0;
                    long long       after  = 0;

                    if (first != 0)
                    {
                        before = offset - m_spans[first - 1].offset;
                    }

                    if (last != count)
                    {
                        after = offset - m_spans[last].offset;
                    }
                    else if (m_rule.has_change)
                    {
                        after = offset - m_rule.offset;
                    }

                    m_spans[i].save = m_choose_save(before,
                                                    after);
                }

                first = last;
            }

            return;
        }

        /**
         * @brief Which of two savings it is, where the standard time was set
         *        anew in between.
         *
         * @param[in] _before  how far the clocks are ahead of the standard time
         *                     before.
         * @param[in] _after   how far they are ahead of that after.
         * @return The one that is more likely; never 0.
         */
        static
        long long
        m_choose_save(
            long long _before,
            long long _after
        ) noexcept
        {
            if ( (_before == _after) &&
                 (_before != 0) )
            {
                return _before;
            }

            if ( (_before == 3600)  ||
                 (_after == 3600)   ||
                 ( (_before == 0) && (_after == 0) ) )
            {
                return 3600;
            }

            return (_before != 0) ? _before : _after;
        }

        /**
         * @brief What the zone does after its last change.
         *
         * @param[in]     _time   when.
         * @param[in,out] _range  what it did from that on; and then what it
         *                        does at the time.
         */
        void
        m_follow_rule(
            long long   _time,
            zone_range& _range
        ) const
        {
            // the year of the clocks, and those around it: a rule may put a
            // change some days before its year or after it
            const long long time = (_time < m_last) ? m_last : _time;
            const long long year =
                internal::civil_from_days(
                    internal::civil_divide(time + m_rule.offset, 86400)).year;

            for (long long i = year - 2; ; ++i)
            {
                const long long start    = m_rule.start(i);
                const long long stop     = m_rule.stop(i);
                const bool      is_north = (start < stop);

                for (int half = 0; half < 2; ++half)
                {
                    const bool      is_start = ((half == 0) == is_north);
                    const long long change   = is_start ? start : stop;

                    // the file has those till then itself
                    if (change <= m_last)
                    {
                        continue;
                    }

                    if (change > _time)
                    {
                        if (change < _range.end)
                        {
                            _range.end = change;
                        }

                        return;
                    }

                    const string& name = is_start ? m_rule.changed_name
                                                  : m_rule.name;

                    _range.begin  = change;
                    _range.offset = is_start ? m_rule.changed_offset
                                             : m_rule.offset;
                    _range.save   = _range.offset - m_rule.offset;
                    _range.name   = name.data();
                    _range.size   = name.size();
                }
            }

            return;
        }
    };

}  // internal

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_ZONE_DATA_HPP
