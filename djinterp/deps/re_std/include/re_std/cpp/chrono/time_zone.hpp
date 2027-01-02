/*******************************************************************************
* re_std [chrono]                                                  time_zone.hpp
*
* chrono::time_zone, a zone and all that its clocks ever did:
*   What a tzdb has one of for each zone. It has a name and tells a time of UTC
* from the time on a wall there; what it knows it reads from its file, when it
* is first asked.
*
*   A PROGRAM MAKES NONE: it gets a pointer to one from locate_zone or
* current_zone, which stays good as long as its tzdb.
*
*   A ZONE WHOSE FILE IS GONE OR BROKEN throws a runtime_error when it is asked.
*
*   C++20, BACK-PORTED to C++11.
*
* HOW TO USE
* ----------
*   Include ./time_zones.hpp for all of time zones, or this header for
* re_std::chrono::time_zone, part of re_std's <chrono>.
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
* path:      /include/re_std/cpp/chrono/time_zone.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_CHRONO_TIME_ZONE_HPP
#define RE_STD_CHRONO_TIME_ZONE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./ambiguous_local_time.hpp"               // ambiguous_local_time
#include "./calendar_order.hpp"                     // calendar_ordered
#include "./choose.hpp"                             // choose
#include "./duration.hpp"                           // duration
#include "./floor.hpp"                              // floor
#include "./local_info.hpp"                         // local_info
#include "./local_time.hpp"                         // local_t
#include "./nonexistent_local_time.hpp"             // nonexistent_local_time
#include "./sys_info.hpp"                           // sys_info
#include "./system_clock.hpp"                       // system_clock
#include "./time_point.hpp"                         // time_point
#include "./time_point_arithmetic.hpp"              // sums and differences
#include "./zone_data.hpp"                          // zone_data
#include "./zone_files.hpp"                         // zone_file, zone_join
#include "./zone_pointer.hpp"                       // zone_load, zone_replace
#include "../memory/unique_ptr.hpp"                 // unique_ptr
#include "../stdexception/runtime_error.hpp"        // runtime_error
#include "../string/string_typedefs.hpp"            // string
#include "../string_view/string_view_typedefs.hpp"  // string_view
#include "../type_traits/common_type.hpp"           // common_type
#include "../utility/move.hpp"                      // move

#if !RE_STD_HAS_EXCEPTIONS
    // std
    #include <cstdlib>  // abort
#endif


namespace re_std
{

namespace chrono
{

namespace internal
{

    /**
     * @brief Throws a runtime_error.
     *
     * @warning With exceptions off it aborts the program.
     *
     * @param[in] _what  what is wrong.
     * @param[in] _name  with which zone.
     */
    [[noreturn]] inline
    void
    zone_throw(
        const char* _what,
        string_view _name
    )
    {
        string text(_what);

        text.append(_name.data(),
                    _name.size());

        #if RE_STD_HAS_EXCEPTIONS
            throw runtime_error(text.c_str());
        #else
            std::abort();
        #endif
    }

    /**
     * @brief Throws what says that a time on a wall is not there, or is there
     *        twice.
     *
     * @warning With exceptions off it aborts the program.
     *
     * @param[in] _time  the time.
     * @param[in] _info  what it is in the zone.
     */
    template<typename Duration>
    [[noreturn]]
    void
    zone_refuse(
        const time_point<local_t, Duration>& _time,
        const local_info&                    _info
    )
    {
        #if RE_STD_HAS_EXCEPTIONS
            if (_info.result == local_info::nonexistent)
            {
                throw nonexistent_local_time(_time,
                                             _info);
            }

            throw ambiguous_local_time(_time,
                                       _info);
        #else
            static_cast<void>(_time);
            static_cast<void>(_info);
            std::abort();
        #endif
    }

}  // internal

    // time_zone
    //   class: a time zone.
    class time_zone
        : public internal::calendar_ordered<time_zone>
    {
    public:
        /**
         * @brief Makes a zone. A tzdb does it, and not a program.
         *
         * @param[in] _name    its name.
         * @param[in] _folder  the folder that its file is in, which the tzdb
         *                     keeps; null for UTC, which needs none.
         */
        time_zone(
            const string&              _name,
            const internal::zone_path* _folder
        )
            : m_name(_name),
              m_folder(_folder),
              m_data(nullptr)
        {}

        /**
         * @brief Takes over another zone.
         *
         * @param[in,out] _other  it; it has no name then.
         */
        time_zone(
            time_zone&& _other
        ) RE_STD_NOEXCEPT
            : m_name(re_std::move(_other.m_name)),
              m_folder(_other.m_folder),
              m_data(_other.m_data)
        {
            _other.m_data = nullptr;
        }

        /**
         * @brief Takes over another zone.
         *
         * @param[in,out] _other  it; it has what this one had then.
         * @return This zone.
         */
        time_zone&
        operator=(
            time_zone&& _other
        ) RE_STD_NOEXCEPT
        {
            internal::zone_data* const data = m_data;

            m_name.swap(_other.m_name);
            m_folder      = _other.m_folder;
            m_data        = _other.m_data;
            _other.m_data = data;

            return *this;
        }

        time_zone(const time_zone&) = delete;
        time_zone& operator=(const time_zone&) = delete;

        /**
         * @brief Forgets what it has read.
         */
        ~time_zone()
        {
            delete m_data;
        }

        /**
         * @brief The name.
         *
         * @return It: America/New_York.
         */
        string_view
        name() const RE_STD_NOEXCEPT
        {
            return string_view(m_name.data(),
                               m_name.size());
        }

        /**
         * @brief What the zone does at a time.
         *
         * @param[in] _time  the time.
         * @return That, and from when to when.
         */
        template<typename Duration>
        sys_info
        get_info(
            const time_point<system_clock, Duration>& _time
        ) const
        {
            return internal::zone_info_of(
                m_load().at(m_seconds(_time.time_since_epoch())));
        }

        /**
         * @brief What a time on a wall is in the zone.
         *
         * @param[in] _time  the time.
         * @return Whether it is there once, not at all or twice, and what the
         *         zone does then.
         */
        template<typename Duration>
        local_info
        get_info(
            const time_point<local_t, Duration>& _time
        ) const
        {
            const internal::zone_place place =
                m_load().find(m_seconds(_time.time_since_epoch()));

            return m_info_of(place);
        }

        /**
         * @brief The time of UTC at a time on a wall.
         *
         * @param[in] _time  the time.
         * @return It.
         * @throws nonexistent_local_time where the clocks skip it.
         * @throws ambiguous_local_time where it is there twice.
         */
        template<typename Duration>
        time_point<system_clock,
                   typename common_type<Duration, seconds>::type>
        to_sys(
            const time_point<local_t, Duration>& _time
        ) const
        {
            typedef typename common_type<Duration, seconds>::type common;

            const internal::zone_place place =
                m_load().find(m_seconds(_time.time_since_epoch()));

            if (place.result != local_info::unique)
            {
                internal::zone_refuse(_time,
                                      m_info_of(place));
            }

            return time_point<system_clock, common>(
                common(_time.time_since_epoch()) -
                common(seconds(place.first.offset)));
        }

        /**
         * @brief The time of UTC at a time on a wall, one way or the other.
         *
         * @param[in] _time   the time.
         * @param[in] _which  which one, where it is there twice.
         * @return It; for one that the clocks skip, the time at which they do.
         */
        template<typename Duration>
        time_point<system_clock,
                   typename common_type<Duration, seconds>::type>
        to_sys(
            const time_point<local_t, Duration>& _time,
            choose                               _which
        ) const
        {
            typedef typename common_type<Duration, seconds>::type common;

            const internal::zone_place place =
                m_load().find(m_seconds(_time.time_since_epoch()));

            // a time that is skipped is the one at which it is
            if (place.result == local_info::nonexistent)
            {
                return time_point<system_clock, common>(
                    common(seconds(place.first.end)));
            }

            const bool      is_twice = (place.result == local_info::ambiguous);
            const bool      is_late  = ( (is_twice) &&
                                         (_which == choose::latest) );
            const long long offset   = is_late ? place.second.offset
                                               : place.first.offset;

            return time_point<system_clock, common>(
                common(_time.time_since_epoch()) - common(seconds(offset)));
        }

        /**
         * @brief The time on a wall at a time of UTC.
         *
         * @param[in] _time  the time.
         * @return It.
         */
        template<typename Duration>
        time_point<local_t,
                   typename common_type<Duration, seconds>::type>
        to_local(
            const time_point<system_clock, Duration>& _time
        ) const
        {
            typedef typename common_type<Duration, seconds>::type common;

            const seconds offset(
                m_load().at(m_seconds(_time.time_since_epoch())).offset);

            return time_point<local_t, common>(
                common(_time.time_since_epoch()) + common(offset));
        }

    private:
        string                       m_name;
        const internal::zone_path*   m_folder;
        mutable internal::zone_data* m_data;  // null till the zone is asked

        /**
         * @brief The seconds since 1970 at a time, rounded down.
         *
         * @param[in] _time  the time since then.
         * @return The seconds.
         */
        template<typename Duration>
        static
        long long
        m_seconds(
            const Duration& _time
        )
        {
            return static_cast<long long>(
                chrono::floor<duration<long long> >(_time).count());
        }

        /**
         * @brief Makes a local_info.
         *
         * @param[in] _place  what a time is in the zone.
         * @return It.
         */
        static
        local_info
        m_info_of(
            const internal::zone_place& _place
        )
        {
            local_info info =
            {
                _place.result,
                internal::zone_info_of(_place.first),
                sys_info()
            };

            if (_place.result != local_info::unique)
            {
                info.second = internal::zone_info_of(_place.second);
            }

            return info;
        }

        /**
         * @brief What the zone has read, or reads now.
         *
         * @return That.
         */
        const internal::zone_data&
        m_load() const
        {
            const internal::zone_data* data = internal::zone_load(m_data);

            if (data != nullptr)
            {
                return *data;
            }

            unique_ptr<internal::zone_data> read(new internal::zone_data());

            if (m_folder != nullptr)
            {
                internal::zone_file file(internal::zone_join(*m_folder,
                                                             m_name));
                string              bytes;

                // the greatest zone file there is has 4 thousand bytes
                if ( (!file.read(1048576, bytes)) ||
                     (!read->read(bytes)) )
                {
                    internal::zone_throw("chrono: no whole zone file for ",
                                         name());
                }
            }

            // another thread may have read it in the meantime
            if (internal::zone_replace<internal::zone_data>(m_data,
                                                            nullptr,
                                                            read.get()))
            {
                return *read.release();
            }

            return *internal::zone_load(m_data);
        }
    };

    /**
     * @brief Whether two zones have the same name.
     *
     * @param[in] _lhs  the left one.
     * @param[in] _rhs  the right one.
     * @return Whether they are.
     */
    inline
    bool
    operator==(
        const time_zone& _lhs,
        const time_zone& _rhs
    ) RE_STD_NOEXCEPT
    {
        return (_lhs.name().compare(_rhs.name()) == 0);
    }

    /**
     * @brief Whether one of two zones is before the other by its name.
     *
     * @param[in] _lhs  the left one.
     * @param[in] _rhs  the right one.
     * @return Whether the left one is before the right one.
     */
    inline
    bool
    operator<(
        const time_zone& _lhs,
        const time_zone& _rhs
    ) RE_STD_NOEXCEPT
    {
        return (_lhs.name().compare(_rhs.name()) < 0);
    }

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_TIME_ZONE_HPP
