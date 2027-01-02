/*******************************************************************************
* re_std [chrono]                                         chrono_format_spec.hpp
*
* The options of a time in a format string:
*   Fill, alignment and width, as <format>'s own types have them; a precision
* for a duration that is a floating-point number; an L; and then conversions,
* each a % and a letter, with other characters between them: {:>12%H:%M}.
*
*   WHAT A CONVERSION NEEDS is asked as the options are read, against what the
* type has: a %H for a month is an error there, and with a format string that is
* checked it is one as the program compiles.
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
* path:      /include/re_std/cpp/chrono/chrono_format_spec.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT A VALUE HAS
    ----------------
2.  THE OPTIONS
    -----------
*/

#ifndef RE_STD_CHRONO_FORMAT_SPEC_HPP
#define RE_STD_CHRONO_FORMAT_SPEC_HPP 1

// re_std
#include "../../config.hpp"                    // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../format/format_error.hpp"          // format_throw
#include "../format/format_parse_context.hpp"  // basic_format_parse_context
#include "../format/format_spec.hpp"           // format_spec


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  WHAT A VALUE HAS
//==============================================================================

    // chrono_part
    //   struct: what a type has that a conversion can write, as bits.
    struct chrono_part
    {
        enum : unsigned
        {
            none    = 0,
            year    = 1,
            month   = 2,
            day     = 4,
            weekday = 8,
            date    = 31,   // these four, and which day of which year it is
            time    = 32,   // a time of a day
            count   = 64,   // the number of a duration
            zone    = 128,  // a zone's name, and how far from UTC it is
            unknown = 256   // what nothing has
        };
    };

    /**
     * @brief What a conversion needs.
     *
     * @param[in] _letter  its letter.
     * @return The parts; unknown for a letter that is no conversion.
     */
    inline
    RE_STD_CONSTEXPR_CPP20
    unsigned
    chrono_needs(
        char _letter
    ) RE_STD_NOEXCEPT
    {
        switch (_letter)
        {
            case '%':
            case 'n':
            case 't':
                return chrono_part::none;

            case 'C':
            case 'Y':
            case 'y':
                return chrono_part::year;

            case 'B':
            case 'b':
            case 'h':
            case 'm':
                return chrono_part::month;

            case 'd':
            case 'e':
                return chrono_part::day;

            case 'A':
            case 'a':
            case 'u':
            case 'w':
                return chrono_part::weekday;

            case 'D':
            case 'F':
            case 'G':
            case 'U':
            case 'V':
            case 'W':
            case 'g':
            case 'j':
            case 'x':
                return chrono_part::date;

            case 'H':
            case 'I':
            case 'M':
            case 'R':
            case 'S':
            case 'T':
            case 'X':
            case 'p':
            case 'r':
                return chrono_part::time;

            case 'c':
                return chrono_part::date | chrono_part::time;

            case 'Q':
            case 'q':
                return chrono_part::count;

            case 'Z':
            case 'z':
                return chrono_part::zone;

            default:
                return chrono_part::unknown;
        }
    }

    /**
     * @brief Whether an E or an O may stand before a conversion.
     *
     * @param[in] _modifier  the E or the O.
     * @param[in] _letter    the letter of the conversion.
     * @return Whether it may.
     */
    inline
    RE_STD_CONSTEXPR_CPP20
    bool
    chrono_takes(
        char _modifier,
        char _letter
    ) RE_STD_NOEXCEPT
    {
        const char* at = (_modifier == 'E') ? "cCxXyYz"
                                            : "deHImMSuUVwWyz";

        while ( (*at != '\0') &&
                (*at != _letter) )
        {
            ++at;
        }

        return (*at != '\0');
    }


//==============================================================================
// 2.  THE OPTIONS
//==============================================================================

    // chrono_format_spec
    //   struct: the options of a time.
    template<typename CharT>
    struct chrono_format_spec
    {
        internal::format_spec<CharT> common;     // fill, width ...
        const CharT*                         begin;      // the conversions
        const CharT*                         end;        // their end
        bool                                 has_count;  // has it a %Q

        /**
         * @brief Makes the options of a field that has none.
         */
        constexpr
        chrono_format_spec() noexcept
            : common(),
              begin(nullptr),
              end(nullptr),
              has_count(false)
        {}
    };

    /**
     * @brief Reads one conversion.
     *
     * @param[in,out] _at     the character after the %; and then the letter.
     * @param[in]     _end    the end of the format string.
     * @param[in]     _parts  what the value has.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_parse_conversion(
        const CharT*& _at,
        const CharT*  _end,
        unsigned      _parts
    )
    {
        char modifier = '\0';

        if ( (_at != _end) &&
             ( (*_at == 'E') || (*_at == 'O') ) )
        {
            modifier = static_cast<char>(*_at);
            ++_at;
        }

        if ( (_at == _end) ||
             (*_at == '}') )
        {
            internal::format_throw("format: a % with no letter after it");
        }

        // what is no letter of ASCII is that of no conversion
        const char letter = ( (*_at > ' ') &&
                              (*_at < 0x7F) )
                                ? static_cast<char>(*_at)
                                : ' ';
        const unsigned needs = internal::chrono_needs(letter);

        if (needs == chrono_part::unknown)
        {
            internal::format_throw("format: a % before no conversion");
        }

        if ( (modifier != '\0') &&
             (!internal::chrono_takes(modifier, letter)) )
        {
            internal::format_throw(
                "format: an E or an O before a conversion that has none");
        }

        // a duration has no date, but it has days
        if ( ((_parts & needs) != needs)  &&
             ( (letter != 'j') ||
               ((_parts & chrono_part::count) == 0) ) )
        {
            internal::format_throw(
                "format: a conversion of what the value has not");
        }

        return;
    }

    /**
     * @brief Reads the options of a time.
     *
     * @param[in,out] _context      what is left of the format string.
     * @param[out]    _spec         the options.
     * @param[in]     _parts        what the value has.
     * @param[in]     _is_floating  whether it is a duration that is a
     *                              floating-point number.
     * @return Their end.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    const CharT*
    chrono_parse_spec(
        basic_format_parse_context<CharT>& _context,
        chrono_format_spec<CharT>&         _spec,
        unsigned                           _parts,
        bool                               _is_floating
    )
    {
        const CharT*       at  = _context.begin();
        const CharT* const end = _context.end();

        if ( (at == end) ||
             (*at == '}') )
        {
            return at;
        }

        internal::format_parse_align(at,
                                             end,
                                             _spec.common);
        internal::format_parse_width(_context,
                                             at,
                                             end,
                                             _spec.common);

        if ( (at != end) &&
             (*at == '.') )
        {
            ++at;

            if ( (!_is_floating)  ||
                 (at == end)      ||
                 ( (*at != '{') &&
                   ( (*at < '0') || (*at > '9') ) ) )
            {
                internal::format_throw(
                    "format: a precision for what has none, or none given");
            }

            internal::format_parse_count(_context,
                                                 at,
                                                 end,
                                                 _spec.common.precision,
                                                 _spec.common.precision_id);
        }

        if ( (at != end) &&
             (*at == 'L') )
        {
            _spec.common.localized = true;
            ++at;
        }

        _spec.begin = at;

        if ( (at != end)   &&
             (*at != '}')  &&
             (*at != '%') )
        {
            internal::format_throw(
                "format: conversions of a time that do not begin with a %");
        }

        for (; ( (at != end) && (*at != '}') ); ++at)
        {
            if (*at == '{')
            {
                internal::format_throw("format: a { among conversions");
            }

            if (*at != '%')
            {
                continue;
            }

            ++at;
            internal::chrono_parse_conversion(at,
                                              end,
                                              _parts);
            _spec.has_count = ( (_spec.has_count) || (*at == 'Q') );
        }

        _spec.end = at;

        return at;
    }

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_FORMAT_SPEC_HPP
