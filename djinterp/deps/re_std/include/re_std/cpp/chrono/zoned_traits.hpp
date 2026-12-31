/*******************************************************************************
* re_std [chrono]                                               zoned_traits.hpp
*
* chrono::zoned_traits, what a zoned_time asks of its pointer to a zone:
*   Which zone it has when none is given, and how it finds one by a name. A
* program that has zones of its own, and pointers to them of a type of its own,
* specialises it; a zoned_time does without what a specialisation lacks.
*
*   C++20, BACK-PORTED to C++11.
*
* HOW TO USE
* ----------
*   Include ./time_zones.hpp for all of time zones, or this header for
* re_std::chrono::zoned_traits, part of re_std's <chrono>.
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
* path:      /include/re_std/cpp/chrono/zoned_traits.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_CHRONO_ZONED_TRAITS_HPP
#define RE_STD_CHRONO_ZONED_TRAITS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./tzdb_list.hpp"                          // locate_zone
#include "../string_view/string_view_typedefs.hpp"  // string_view


namespace re_std
{

namespace chrono
{

    // zoned_traits
    //   struct: what a zoned_time asks of a TimeZonePtr. This one has nothing.
    template<typename TimeZonePtr>
    struct zoned_traits
    {};

    // zoned_traits<const time_zone*>
    //   struct: that of a pointer to a zone of a tzdb.
    template<>
    struct zoned_traits<const time_zone*>
    {
        /**
         * @brief The zone where none is given.
         *
         * @return UTC.
         */
        static
        const time_zone*
        default_zone()
        {
            return chrono::locate_zone("UTC");
        }

        /**
         * @brief Finds a zone by its name.
         *
         * @param[in] _name  the name.
         * @return It.
         */
        static
        const time_zone*
        locate_zone(
            string_view _name
        )
        {
            return chrono::locate_zone(_name);
        }
    };

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_ZONED_TRAITS_HPP
