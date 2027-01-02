/*******************************************************************************
* re_std [chrono]                                     nonexistent_local_time.hpp
*
* chrono::nonexistent_local_time, a time that the clocks skip:
*   What zoned_time and time_zone::to_sys throw of a time on a wall that is not
* there: 02:30 of the night when 02:00 is followed by 03:00.
*
*   C++20, BACK-PORTED to C++11.
*
* HOW TO USE
* ----------
*   Include ./time_zones.hpp for all of time zones, or this header for
* re_std::chrono::nonexistent_local_time, part of re_std's <chrono>.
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
* path:      /include/re_std/cpp/chrono/nonexistent_local_time.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_CHRONO_NONEXISTENT_LOCAL_TIME_HPP
#define RE_STD_CHRONO_NONEXISTENT_LOCAL_TIME_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./chrono_format_write.hpp"                // chrono_writer
#include "./duration_arithmetic.hpp"                // sums
#include "./local_info.hpp"                         // local_info
#include "./local_time.hpp"                         // local_t
#include "./system_clock.hpp"                       // system_clock
#include "./time_point.hpp"                         // time_point
#include "./time_point_arithmetic.hpp"              // sums
#include "../format/format_sink.hpp"                // format_string_sink
#include "../stdexception/runtime_error.hpp"        // runtime_error
#include "../string/string_typedefs.hpp"            // string
#include "../string_view/string_view_typedefs.hpp"  // string_view


namespace re_std
{

namespace chrono
{

namespace internal
{

    /**
     * @brief The message.
     *
     * @param[in] _time  the time.
     * @param[in] _info  what it is in the zone.
     * @return It, in the words of the standard.
     */
    template<typename Duration>
    string
    zone_say_nonexistent(
        const time_point<local_t, Duration>& _time,
        const local_info&                    _info
    )
    {
        re_std::internal::format_string_sink<char> text;
        re_std::internal::chrono_writer<char>      writer(text,
                                                          false,
                                                          nullptr);

        const local_seconds before(_info.first.end.time_since_epoch() +
                                   _info.first.offset);
        const local_seconds after(_info.second.begin.time_since_epoch() +
                                  _info.second.offset);

        re_std::internal::chrono_put_plain(writer,
                                           _time);
        writer.put_text(" is in a gap between\n");
        re_std::internal::chrono_put_plain(writer,
                                           before);
        writer.put(' ');
        text.write(_info.first.abbrev.data(),
                   _info.first.abbrev.size());
        writer.put_text(" and\n");
        re_std::internal::chrono_put_plain(writer,
                                           after);
        writer.put(' ');
        text.write(_info.second.abbrev.data(),
                   _info.second.abbrev.size());
        writer.put_text(" which are both equivalent to\n");
        re_std::internal::chrono_put_plain(writer,
                                           _info.first.end);
        writer.put_text(" UTC");

        const string_view whole = text.view();

        return string(whole.data(),
                      whole.size());
    }

}  // internal

    // nonexistent_local_time
    //   class: a time on a wall that is not there in its zone.
    class nonexistent_local_time
        : public runtime_error
    {
    public:
        /**
         * @brief Makes one.
         *
         * @param[in] _time  the time.
         * @param[in] _info  what it is in the zone.
         */
        template<typename Duration>
        nonexistent_local_time(
            const time_point<local_t, Duration>& _time,
            const local_info&                    _info
        )
            : runtime_error(internal::zone_say_nonexistent(
                                _time, _info).c_str())
        {}
    };

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_NONEXISTENT_LOCAL_TIME_HPP
