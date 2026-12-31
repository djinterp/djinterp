/*******************************************************************************
* re_std [chrono]                                                 zoned_time.hpp
*
* chrono::zoned_time, a time in a time zone:
*   A time of UTC, and a pointer to the zone that it is to be read in:
* zoned_time<seconds>("America/New_York", now). get_local_time says what a wall
* there shows.
*
*   IT IS MADE of a zone or the name of one, and of a time: of a time of UTC, of
* a time on a wall there, or of another zoned_time, whose time it then has in
* its own zone.
*
*   A TIME ON A WALL THAT IS NOT THERE, or is there twice, throws; with a choose
* it does not.
*
*   C++20, BACK-PORTED to C++11.
*
* HOW TO USE
* ----------
*   Include ./time_zones.hpp for all of time zones, or this header for
* re_std::chrono::zoned_time and zoned_seconds, part of re_std's <chrono>.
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
* path:      /include/re_std/cpp/chrono/zoned_time.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_CHRONO_ZONED_TIME_HPP
#define RE_STD_CHRONO_ZONED_TIME_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./choose.hpp"                             // choose
#include "./duration.hpp"                           // duration
#include "./duration_typedefs.hpp"                  // seconds
#include "./local_time.hpp"                         // local_t
#include "./sys_info.hpp"                           // sys_info
#include "./system_clock.hpp"                       // system_clock
#include "./time_point.hpp"                         // time_point
#include "./time_point_compare.hpp"                 // whether two are the same
#include "./time_zone.hpp"                          // time_zone
#include "./zoned_traits.hpp"                       // zoned_traits
#include "../string_view/string_view_typedefs.hpp"  // string_view
#include "../type_traits/common_type.hpp"           // common_type
#include "../type_traits/conditional.hpp"           // conditional
#include "../type_traits/enable_if.hpp"             // enable_if
#include "../type_traits/is_constructible.hpp"      // is_constructible
#include "../type_traits/is_convertible.hpp"        // is_convertible
#include "../type_traits/remove_cvref.hpp"          // remove_cvref
#include "../utility/declval.hpp"                   // declval
#include "../utility/move.hpp"                      // move


namespace re_std
{

namespace chrono
{

namespace internal
{

    // zone_pointer_for
    //   type: the pointer to a zone that a zoned_time has which is made of a
    // Type: of a name, one into the tzdb, and of a pointer, that.
    template<typename Type>
    using zone_pointer_for =
        typename conditional
        <
            is_convertible<Type, string_view>::value,
            const time_zone*,
            typename remove_cvref<Type>::type
        >::type;

}  // internal

    // zoned_time
    //   class: a time, to the precision of a Duration but at least in seconds,
    // and a zone.
    template<typename Duration,
             typename TimeZonePtr = const time_zone*>
    class zoned_time
    {
        static_assert(internal::is_duration<Duration>::value,
                      "re_std::chrono::zoned_time: it takes a duration");

    public:
        // duration
        //   type: the precision that the time is kept to.
        typedef typename common_type<Duration, seconds>::type duration;

        /**
         * @brief The start of 1970 in the default zone.
         */
        template<typename Traits = zoned_traits<TimeZonePtr>,
                 typename = decltype(Traits::default_zone())>
        zoned_time()
            : m_zone(Traits::default_zone()),
              m_time()
        {}

        zoned_time(const zoned_time&) = default;
        zoned_time& operator=(const zoned_time&) = default;

        /**
         * @brief Destroys it.
         */
        ~zoned_time() = default;

        /**
         * @brief A time in the default zone.
         *
         * @param[in] _time  the time, of UTC.
         */
        template<typename Traits = zoned_traits<TimeZonePtr>,
                 typename = decltype(Traits::default_zone())>
        zoned_time(
            const time_point<system_clock, Duration>& _time
        )
            : m_zone(Traits::default_zone()),
              m_time(_time)
        {}

        /**
         * @brief The start of 1970 in a zone.
         *
         * @param[in] _zone  the zone.
         */
        explicit
        zoned_time(
            TimeZonePtr _zone
        )
            : m_zone(re_std::move(_zone)),
              m_time()
        {}

        /**
         * @brief The start of 1970 in a zone.
         *
         * @param[in] _name  the name of the zone.
         */
        template<typename Traits = zoned_traits<TimeZonePtr>,
                 typename Found = decltype(Traits::locate_zone(string_view())),
                 typename = typename enable_if<
                     is_constructible<TimeZonePtr, Found>::value>::type>
        explicit
        zoned_time(
            string_view _name
        )
            : zoned_time(Traits::locate_zone(_name))
        {}

        /**
         * @brief The time of another one, to another precision.
         *
         * @param[in] _other  it.
         */
        template<typename Duration2,
                 typename = typename enable_if<is_convertible<
                     time_point<system_clock, Duration2>,
                     time_point<system_clock, Duration> >::value>::type>
        zoned_time(
            const zoned_time<Duration2, TimeZonePtr>& _other
        )
            : m_zone(_other.get_time_zone()),
              m_time(_other.get_sys_time())
        {}

        /**
         * @brief A time of UTC in a zone.
         *
         * @param[in] _zone  the zone.
         * @param[in] _time  the time, of UTC.
         */
        zoned_time(
            TimeZonePtr                               _zone,
            const time_point<system_clock, Duration>& _time
        )
            : m_zone(re_std::move(_zone)),
              m_time(_time)
        {}

        /**
         * @brief A time of UTC in a zone.
         *
         * @param[in] _name  the name of the zone.
         * @param[in] _time  the time, of UTC.
         */
        template<typename Traits = zoned_traits<TimeZonePtr>,
                 typename Found = decltype(Traits::locate_zone(string_view())),
                 typename = typename enable_if<
                     is_constructible<TimeZonePtr, Found>::value>::type>
        zoned_time(
            string_view                               _name,
            const time_point<system_clock, Duration>& _time
        )
            : zoned_time(Traits::locate_zone(_name),
                         _time)
        {}

        /**
         * @brief A time on a wall in a zone.
         *
         * @param[in] _zone  the zone.
         * @param[in] _time  the time, on a wall there.
         * @throws nonexistent_local_time where the clocks skip the time.
         * @throws ambiguous_local_time where it is there twice.
         */
        template<typename Pointer = TimeZonePtr,
                 typename = decltype(declval<const Pointer&>()->to_sys(
                     declval<const time_point<local_t, Duration>&>()))>
        zoned_time(
            TimeZonePtr                          _zone,
            const time_point<local_t, Duration>& _time
        )
            : m_zone(re_std::move(_zone)),
              m_time(m_zone->to_sys(_time))
        {}

        /**
         * @brief A time on a wall in a zone.
         *
         * @param[in] _name  the name of the zone.
         * @param[in] _time  the time, on a wall there.
         * @throws nonexistent_local_time where the clocks skip the time.
         * @throws ambiguous_local_time where it is there twice.
         */
        template<typename Traits = zoned_traits<TimeZonePtr>,
                 typename Found = decltype(Traits::locate_zone(string_view())),
                 typename = typename enable_if<
                     is_constructible<TimeZonePtr, Found>::value>::type>
        zoned_time(
            string_view                          _name,
            const time_point<local_t, Duration>& _time
        )
            : zoned_time(Traits::locate_zone(_name),
                         _time)
        {}

        /**
         * @brief A time on a wall in a zone, one way or the other.
         *
         * @param[in] _zone   the zone.
         * @param[in] _time   the time, on a wall there.
         * @param[in] _which  which one, where that time is there twice.
         */
        template<typename Pointer = TimeZonePtr,
                 typename = decltype(declval<const Pointer&>()->to_sys(
                     declval<const time_point<local_t, Duration>&>(),
                     choose::earliest))>
        zoned_time(
            TimeZonePtr                          _zone,
            const time_point<local_t, Duration>& _time,
            choose                               _which
        )
            : m_zone(re_std::move(_zone)),
              m_time(m_zone->to_sys(_time, _which))
        {}

        /**
         * @brief A time on a wall in a zone, one way or the other.
         *
         * @param[in] _name   the name of the zone.
         * @param[in] _time   the time, on a wall there.
         * @param[in] _which  which one, where that time is there twice.
         */
        template<typename Traits = zoned_traits<TimeZonePtr>,
                 typename Found = decltype(Traits::locate_zone(string_view())),
                 typename = typename enable_if<
                     is_constructible<TimeZonePtr, Found>::value>::type>
        zoned_time(
            string_view                          _name,
            const time_point<local_t, Duration>& _time,
            choose                               _which
        )
            : zoned_time(Traits::locate_zone(_name),
                         _time,
                         _which)
        {}

        /**
         * @brief The time of another one, in another zone.
         *
         * @param[in] _zone   the zone.
         * @param[in] _other  it.
         */
        template<typename Duration2,
                 typename TimeZonePtr2,
                 typename = typename enable_if<is_convertible<
                     time_point<system_clock, Duration2>,
                     time_point<system_clock, Duration> >::value>::type>
        zoned_time(
            TimeZonePtr                                _zone,
            const zoned_time<Duration2, TimeZonePtr2>& _other
        )
            : m_zone(re_std::move(_zone)),
              m_time(_other.get_sys_time())
        {}

        /**
         * @brief The time of another one, in another zone.
         *
         * @param[in] _zone   the zone.
         * @param[in] _other  it.
         */
        template<typename Duration2,
                 typename TimeZonePtr2,
                 typename = typename enable_if<is_convertible<
                     time_point<system_clock, Duration2>,
                     time_point<system_clock, Duration> >::value>::type>
        zoned_time(
            TimeZonePtr                                _zone,
            const zoned_time<Duration2, TimeZonePtr2>& _other,
            choose
        )
            : zoned_time(re_std::move(_zone),
                         _other)
        {}

        /**
         * @brief The time of another one, in another zone.
         *
         * @param[in] _name   the name of the zone.
         * @param[in] _other  it.
         */
        template<typename Duration2,
                 typename TimeZonePtr2,
                 typename Traits = zoned_traits<TimeZonePtr>,
                 typename Found = decltype(Traits::locate_zone(string_view())),
                 typename = typename enable_if<
                     is_constructible<TimeZonePtr, Found>::value>::type,
                 typename = typename enable_if<is_convertible<
                     time_point<system_clock, Duration2>,
                     time_point<system_clock, Duration> >::value>::type>
        zoned_time(
            string_view                                _name,
            const zoned_time<Duration2, TimeZonePtr2>& _other
        )
            : zoned_time(Traits::locate_zone(_name),
                         _other)
        {}

        /**
         * @brief The time of another one, in another zone.
         *
         * @param[in] _name   the name of the zone.
         * @param[in] _other  it.
         */
        template<typename Duration2,
                 typename TimeZonePtr2,
                 typename Traits = zoned_traits<TimeZonePtr>,
                 typename Found = decltype(Traits::locate_zone(string_view())),
                 typename = typename enable_if<
                     is_constructible<TimeZonePtr, Found>::value>::type,
                 typename = typename enable_if<is_convertible<
                     time_point<system_clock, Duration2>,
                     time_point<system_clock, Duration> >::value>::type>
        zoned_time(
            string_view                                _name,
            const zoned_time<Duration2, TimeZonePtr2>& _other,
            choose
        )
            : zoned_time(Traits::locate_zone(_name),
                         _other)
        {}

        /**
         * @brief Sets the time, and stays in the zone.
         *
         * @param[in] _time  the time, of UTC.
         * @return This one.
         */
        zoned_time&
        operator=(
            const time_point<system_clock, Duration>& _time
        )
        {
            m_time = _time;

            return *this;
        }

        /**
         * @brief Sets the time, and stays in the zone.
         *
         * @param[in] _time  the time, on a wall there.
         * @return This one.
         * @throws nonexistent_local_time where the clocks skip the time.
         * @throws ambiguous_local_time where it is there twice.
         */
        zoned_time&
        operator=(
            const time_point<local_t, Duration>& _time
        )
        {
            m_time = m_zone->to_sys(_time);

            return *this;
        }

        /**
         * @brief The time of UTC.
         *
         * @return It.
         */
        operator time_point<system_clock, duration>() const
        {
            return m_time;
        }

        /**
         * @brief The time on a wall in the zone.
         *
         * @return It.
         */
        explicit
        operator time_point<local_t, duration>() const
        {
            return get_local_time();
        }

        /**
         * @brief The zone.
         *
         * @return A pointer to it.
         */
        TimeZonePtr
        get_time_zone() const
        {
            return m_zone;
        }

        /**
         * @brief The time on a wall in the zone.
         *
         * @return It.
         */
        time_point<local_t, duration>
        get_local_time() const
        {
            return m_zone->to_local(m_time);
        }

        /**
         * @brief The time of UTC.
         *
         * @return It.
         */
        time_point<system_clock, duration>
        get_sys_time() const
        {
            return m_time;
        }

        /**
         * @brief What the zone does at the time.
         *
         * @return That.
         */
        sys_info
        get_info() const
        {
            return m_zone->get_info(m_time);
        }

    private:
        TimeZonePtr                        m_zone;
        time_point<system_clock, duration> m_time;
    };

    #if RE_STD_LANG_IS_CPP17_OR_HIGHER

        // which zoned_time is meant where its parameters are left out
        zoned_time()
            -> zoned_time<seconds>;

        template<typename Duration>
        zoned_time(time_point<system_clock, Duration>)
            -> zoned_time<typename common_type<Duration, seconds>::type>;

        template<typename TimeZonePtrOrName>
        zoned_time(TimeZonePtrOrName&&)
            -> zoned_time<seconds,
                          internal::zone_pointer_for<TimeZonePtrOrName>>;

        template<typename TimeZonePtrOrName,
                 typename Duration>
        zoned_time(TimeZonePtrOrName&&,
                   time_point<system_clock, Duration>)
            -> zoned_time<typename common_type<Duration, seconds>::type,
                          internal::zone_pointer_for<TimeZonePtrOrName>>;

        template<typename TimeZonePtrOrName,
                 typename Duration>
        zoned_time(TimeZonePtrOrName&&,
                   time_point<local_t, Duration>,
                   choose = choose::earliest)
            -> zoned_time<typename common_type<Duration, seconds>::type,
                          internal::zone_pointer_for<TimeZonePtrOrName>>;

        template<typename Duration,
                 typename TimeZonePtrOrName,
                 typename TimeZonePtr2>
        zoned_time(TimeZonePtrOrName&&,
                   zoned_time<Duration, TimeZonePtr2>,
                   choose = choose::earliest)
            -> zoned_time<typename common_type<Duration, seconds>::type,
                          internal::zone_pointer_for<TimeZonePtrOrName>>;

    #endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

    // zoned_seconds
    //   type: a time in a zone, in seconds.
    typedef zoned_time<seconds> zoned_seconds;

    /**
     * @brief Whether two have the same time in the same zone.
     *
     * @param[in] _lhs  the left one.
     * @param[in] _rhs  the right one.
     * @return Whether they have.
     */
    template<typename Duration1,
             typename Duration2,
             typename TimeZonePtr>
    bool
    operator==(
        const zoned_time<Duration1, TimeZonePtr>& _lhs,
        const zoned_time<Duration2, TimeZonePtr>& _rhs
    )
    {
        return ( (_lhs.get_time_zone() == _rhs.get_time_zone()) &&
                 (_lhs.get_sys_time() == _rhs.get_sys_time()) );
    }

    /**
     * @brief Whether two differ in their time or in their zone.
     *
     * @param[in] _lhs  the left one.
     * @param[in] _rhs  the right one.
     * @return Whether they do.
     */
    template<typename Duration1,
             typename Duration2,
             typename TimeZonePtr>
    bool
    operator!=(
        const zoned_time<Duration1, TimeZonePtr>& _lhs,
        const zoned_time<Duration2, TimeZonePtr>& _rhs
    )
    {
        return !(_lhs == _rhs);
    }

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_ZONED_TIME_HPP
