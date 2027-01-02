/*******************************************************************************
* re_std [chrono]                                                zone_format.hpp
*
* The formatters of time zones:
*   That of a zoned_time, which is that of its time on a wall with the zone's
* name and offset: {} of one is 2026-12-24 13:02:00 EST. And those of a sys_info
* and a local_info, which say all that is in them; a sys_info has a %z and a %Z
* too.
*
*   IT COMES BY ITSELF where ./time_zones.hpp is included with re_std's <format>
* or with ./chrono_ostream.hpp, whichever is first.
*
* HOW TO USE
* ----------
*   Include ./time_zones.hpp and re_std's <format>, or this header, for the
* formatters of time zones.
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
* path:      /include/re_std/cpp/chrono/zone_format.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT EACH TYPE HAS
    ------------------
2.  VALUES WITHOUT CONVERSIONS
    --------------------------
3.  THE FORMATTER OF A ZONED_TIME
    -----------------------------
4.  WHETHER A STREAM MAY BE WRITTEN TO DIRECTLY
    -------------------------------------------
5.  FORMATTER
    ---------
*/

#ifndef RE_STD_CHRONO_ZONE_FORMAT_HPP
#define RE_STD_CHRONO_ZONE_FORMAT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./chrono_format.hpp"                   // chrono_formatter
#include "./duration_typedefs.hpp"               // seconds
#include "./hh_mm_ss.hpp"                        // hh_mm_ss
#include "./local_info.hpp"                      // local_info
#include "./local_time_format.hpp"               // local_time_format
#include "./sys_info.hpp"                        // sys_info
#include "./time_point.hpp"                      // time_point
#include "./zoned_time.hpp"                      // zoned_time
#include "../format/formatter.hpp"               // formatter, format_is_quick
#include "../type_traits/integral_constant.hpp"  // integral_constant


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  WHAT EACH TYPE HAS
//==============================================================================

    template<typename Duration,
             typename TimeZonePtr>
    struct chrono_parts_of<chrono::zoned_time<Duration, TimeZonePtr> >
        : integral_constant<unsigned,
                            chrono_part::date |
                            chrono_part::time |
                            chrono_part::zone>
    {};

    template<>
    struct chrono_parts_of<chrono::sys_info>
        : integral_constant<unsigned, chrono_part::zone>
    {};

    // it has two of them, and no letter would say which
    template<>
    struct chrono_parts_of<chrono::local_info>
        : integral_constant<unsigned, chrono_part::none>
    {};

    /**
     * @brief Takes apart a sys_info.
     *
     * @param[in,out] _fields  where its parts go.
     * @param[in]     _value   it.
     */
    inline
    void
    chrono_take(
        chrono_fields&          _fields,
        const chrono::sys_info& _value
    )
    {
        _fields.has_offset = true;
        _fields.offset     = _value.offset.count();
        _fields.zone       = _value.abbrev.data();
        _fields.zone_size  = _value.abbrev.size();

        return;
    }

    /**
     * @brief Takes apart a local_info: into nothing that a letter would write.
     */
    inline
    void
    chrono_take(
        chrono_fields&,
        const chrono::local_info&
    )
    {
        return;
    }


//==============================================================================
// 2.  VALUES WITHOUT CONVERSIONS
//==============================================================================

    /**
     * @brief Writes a sys_info: [from,till,offset,save,name].
     *
     * @param[in,out] _writer  what writes it.
     * @param[in]     _value   it.
     */
    template<typename CharT>
    void
    chrono_put_plain(
        chrono_writer<CharT>&   _writer,
        const chrono::sys_info& _value
    )
    {
        const chrono::hh_mm_ss<chrono::seconds> offset(_value.offset);

        _writer.put('[');
        internal::chrono_put_plain(_writer,
                                   _value.begin);
        _writer.put(',');
        internal::chrono_put_plain(_writer,
                                   _value.end);
        _writer.put(',');
        internal::chrono_put_plain(_writer,
                                   offset);
        _writer.put(',');
        _writer.put_signed(_value.save.count(),
                           1);
        _writer.put_text("min,");

        for (std::size_t i = 0; i < _value.abbrev.size(); ++i)
        {
            _writer.put(_value.abbrev[i]);
        }

        _writer.put(']');

        return;
    }

    /**
     * @brief Writes a local_info.
     *
     * @param[in,out] _writer  what writes it.
     * @param[in]     _value   it.
     */
    template<typename CharT>
    void
    chrono_put_plain(
        chrono_writer<CharT>&     _writer,
        const chrono::local_info& _value
    )
    {
        _writer.put('[');

        if (_value.result == chrono::local_info::nonexistent)
        {
            _writer.put_text("nonexistent local time between ");
        }
        else if (_value.result == chrono::local_info::ambiguous)
        {
            _writer.put_text("ambiguous local time between ");
        }

        internal::chrono_put_plain(_writer,
                                   _value.first);

        if (_value.result != chrono::local_info::unique)
        {
            _writer.put_text(" and ");
            internal::chrono_put_plain(_writer,
                                       _value.second);
        }

        _writer.put(']');

        return;
    }

    /**
     * @brief Writes a time in a zone: its date, its time, and the zone's name.
     *
     * @param[in,out] _writer  what writes it.
     * @param[in]     _value   it.
     */
    template<typename CharT,
             typename Duration,
             typename TimeZonePtr>
    void
    chrono_put_plain(
        chrono_writer<CharT>&                            _writer,
        const chrono::zoned_time<Duration, TimeZonePtr>& _value
    )
    {
        typedef typename chrono::zoned_time<Duration, TimeZonePtr>::duration
                    duration;

        const chrono::sys_info info = _value.get_info();

        internal::chrono_put_plain(
            _writer,
            chrono::local_time_format(
                chrono::time_point<chrono::local_t, duration>(
                    _value.get_sys_time().time_since_epoch() + info.offset),
                &info.abbrev,
                &info.offset));

        return;
    }


//==============================================================================
// 3.  THE FORMATTER OF A ZONED_TIME
//==============================================================================

    // chrono_formatter<chrono::zoned_time<Duration, TimeZonePtr>, CharT>
    //   class: that of a local time, which is given the zone's name and offset.
    template<typename Duration,
             typename TimeZonePtr,
             typename CharT>
    class chrono_formatter<chrono::zoned_time<Duration, TimeZonePtr>, CharT>
        : private chrono_formatter
          <
              chrono::internal::local_time_format_t
              <
                  typename chrono::zoned_time<Duration, TimeZonePtr>::duration
              >,
              CharT
          >
    {
        typedef typename chrono::zoned_time<Duration, TimeZonePtr>::duration
                    duration;
        typedef chrono_formatter
                <
                    chrono::internal::local_time_format_t<duration>,
                    CharT
                >
                    base;

    public:
        using base::parse;

        /**
         * @brief Writes a time in a zone.
         *
         * @param[in]     _value    it.
         * @param[in,out] _context  where to, and the arguments.
         * @return Where the text ends.
         */
        template<typename Context>
        typename Context::iterator
        format(
            const chrono::zoned_time<Duration, TimeZonePtr>& _value,
            Context&                                         _context
        ) const
        {
            const chrono::sys_info info = _value.get_info();

            return base::format(
                chrono::local_time_format(
                    chrono::time_point<chrono::local_t, duration>(
                        _value.get_sys_time().time_since_epoch() + info.offset),
                    &info.abbrev,
                    &info.offset),
                _context);
        }
    };


//==============================================================================
// 4.  WHETHER A STREAM MAY BE WRITTEN TO DIRECTLY
//==============================================================================

    // format_is_quick
    //   trait: that they may be: a zone waits for no lock.
    template<typename      Duration,
             format_family Family,
             format_family Wide>
    struct format_is_quick<chrono::zoned_time<Duration,
                                              const chrono::time_zone*>,
                           Family,
                           Wide>
        : true_type
    {};

    template<format_family Family,
             format_family Wide>
    struct format_is_quick<chrono::sys_info,
                           Family,
                           Wide>
        : true_type
    {};

    template<format_family Family,
             format_family Wide>
    struct format_is_quick<chrono::local_info,
                           Family,
                           Wide>
        : true_type
    {};

}  // internal


//==============================================================================
// 5.  FORMATTER
//==============================================================================

// formatter<chrono::zoned_time<Duration, TimeZonePtr>, CharT>
//   struct: that of a time in a zone.
template<typename Duration,
         typename TimeZonePtr,
         typename CharT>
struct formatter<chrono::zoned_time<Duration, TimeZonePtr>, CharT>
    : internal::chrono_formatter
      <
          chrono::zoned_time<Duration, TimeZonePtr>,
          CharT
      >
{};

// formatter<chrono::sys_info, CharT>
//   struct: that of what a zone does for a while.
template<typename CharT>
struct formatter<chrono::sys_info, CharT>
    : internal::chrono_formatter
      <
          chrono::sys_info,
          CharT
      >
{};

// formatter<chrono::local_info, CharT>
//   struct: that of what a time on a wall is in a zone.
template<typename CharT>
struct formatter<chrono::local_info, CharT>
    : internal::chrono_formatter
      <
          chrono::local_info,
          CharT
      >
{};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_ZONE_FORMAT_HPP
