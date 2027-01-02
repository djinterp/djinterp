/*******************************************************************************
* re_std [chrono]                                                  zone_hash.hpp
*
* The hashes of a zoned_time and of a leap_second:
*   So that they can be keys of an unordered container.
*
*   C++26, BACK-PORTED to C++11.
*
* HOW TO USE
* ----------
*   Include ./time_zones.hpp for all of time zones, or this header for
* re_std::hash of these.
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
* path:      /include/re_std/cpp/chrono/zone_hash.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_CHRONO_ZONE_HASH_HPP
#define RE_STD_CHRONO_ZONE_HASH_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./chrono_hash.hpp"       // hash, of a time_point
#include "./leap_second.hpp"       // leap_second
#include "./system_clock.hpp"      // system_clock
#include "./time_point.hpp"        // time_point
#include "./zoned_time.hpp"        // zoned_time
#include "../functional/hash.hpp"  // hash

// std
#include <cstddef>  // size_t


namespace re_std
{

// hash<chrono::zoned_time<Duration, TimeZonePtr>>
//   struct: that of a time in a zone.
template<typename Duration,
         typename TimeZonePtr>
struct hash<chrono::zoned_time<Duration, TimeZonePtr> >
{
    /**
     * @brief Makes the hash.
     *
     * @param[in] _value  what of.
     * @return It.
     */
    std::size_t
    operator()(
        const chrono::zoned_time<Duration, TimeZonePtr>& _value
    ) const
    {
        typedef typename chrono::zoned_time<Duration, TimeZonePtr>::duration
                    duration;
        typedef chrono::time_point<chrono::system_clock, duration> time;

        const std::size_t first  = hash<time>()(_value.get_sys_time());
        const std::size_t second = hash<TimeZonePtr>()(_value.get_time_zone());

        return (first ^ (second + 0x9E3779B9u + (first << 6) + (first >> 2)));
    }
};

// hash<chrono::leap_second>
//   struct: that of a leap second.
template<>
struct hash<chrono::leap_second>
{
    /**
     * @brief Makes the hash.
     *
     * @param[in] _value  what of.
     * @return It.
     */
    std::size_t
    operator()(
        const chrono::leap_second& _value
    ) const
    {
        return hash<chrono::sys_seconds>()(_value.date()) ^
               static_cast<std::size_t>(_value.value().count() + 1);
    }
};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_ZONE_HASH_HPP
