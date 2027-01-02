/*******************************************************************************
* re_std [chrono]                                                       tzdb.hpp
*
* chrono::tzdb, a database of time zones:
*   All the zones, all other names of them, and the leap seconds, each in its
* order; and which zone is the computer's own.
*
*   C++20, BACK-PORTED to C++11.
*
* HOW TO USE
* ----------
*   Include ./time_zones.hpp for all of time zones, or this header for
* re_std::chrono::tzdb, part of re_std's <chrono>.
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
* path:      /include/re_std/cpp/chrono/tzdb.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_CHRONO_TZDB_HPP
#define RE_STD_CHRONO_TZDB_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./leap_second.hpp"                        // leap_second
#include "./time_zone.hpp"                          // time_zone, zone_throw
#include "./time_zone_link.hpp"                     // time_zone_link
#include "./zone_files.hpp"                         // zone_ask_computer
#include "../string/string_typedefs.hpp"            // string
#include "../string_view/string_view_typedefs.hpp"  // string_view
#include "../vector/vector.hpp"                     // vector

// std
#include <cstddef>  // size_t


namespace re_std
{

namespace chrono
{

namespace internal
{

    /**
     * @brief Finds what has a name among some that are in the order of theirs.
     *
     * @param[in] _all   them.
     * @param[in] _name  the name.
     * @return It, or null.
     */
    template<typename Type>
    const Type*
    zone_find(
        const vector<Type>& _all,
        string_view         _name
    )
    {
        std::size_t first = 0;
        std::size_t last  = _all.size();

        while (first != last)
        {
            const std::size_t middle = first + ((last - first) / 2);

            if (_all[middle].name().compare(_name) < 0)
            {
                first = middle + 1;
            }
            else
            {
                last = middle;
            }
        }

        return ( (first != _all.size()) &&
                 (_all[first].name().compare(_name) == 0) )
                   ? &_all[first]
                   : nullptr;
    }

}  // internal

    // tzdb
    //   struct: a database of time zones.
    struct tzdb
    {
        string                 version;       // 2026f
        vector<time_zone>      zones;         // by their names
        vector<time_zone_link> links;         // by their names
        vector<leap_second>    leap_seconds;  // by their dates

        /**
         * @brief Finds a zone by its name, or by another name of it.
         *
         * @param[in] _name  the name.
         * @return The zone; never null.
         * @throws runtime_error when there is no such zone.
         */
        const time_zone*
        locate_zone(
            string_view _name
        ) const
        {
            const time_zone* const zone = m_find(_name);

            if (zone == nullptr)
            {
                // the zones of a system without any are UTC alone
                internal::zone_throw(
                    (zones.size() > 1)
                        ? "chrono: no time zone has the name "
                        : "chrono: no time zones were found (TZDIR) for ",
                    _name);
            }

            return zone;
        }

        /**
         * @brief Finds the computer's own zone.
         *
         * @return It: the one that TZ names, or that the system is set to; and
         *         UTC where neither says.
         */
        const time_zone*
        current_zone() const
        {
            vector<string> names;

            internal::zone_ask_computer(names);

            for (std::size_t i = 0; i < names.size(); ++i)
            {
                const time_zone* const zone = m_find(names[i]);

                if (zone != nullptr)
                {
                    return zone;
                }
            }

            const time_zone* const zone = m_find_same();

            return (zone != nullptr) ? zone
                                     : locate_zone("UTC");
        }

    private:
        /**
         * @brief Finds a zone.
         *
         * @param[in] _name  its name, or another one of it.
         * @return It, or null.
         */
        const time_zone*
        m_find(
            string_view _name
        ) const
        {
            const time_zone* const zone = internal::zone_find(zones,
                                                              _name);

            if (zone != nullptr)
            {
                return zone;
            }

            const time_zone_link* const link = internal::zone_find(links,
                                                                   _name);

            return (link == nullptr)
                       ? nullptr
                       : internal::zone_find(zones,
                                             link->target());
        }

        /**
         * @brief Finds a zone whose file is a copy of the computer's own.
         *
         * @return It, or null.
         */
        const time_zone*
        m_find_same() const
        {
            string own;

            // a container is often given the file, and no name
            if ( (!internal::zone_is_file(m_path("/etc/localtime"))) ||
                 (!internal::zone_file(m_path("/etc/localtime"))
                       .read(1048576, own)) )
            {
                return nullptr;
            }

            const internal::zone_path folder = internal::zone_find_folder();
            const std::size_t         count  = folder.empty() ? 0
                                                              : zones.size();

            for (std::size_t i = 0; i < count; ++i)
            {
                string bytes;

                if ( (internal::zone_file(
                          internal::zone_join(folder, zones[i].name()))
                          .read(1048576, bytes)) &&
                     (bytes.compare(own) == 0) )
                {
                    return &zones[i];
                }
            }

            return nullptr;
        }

        /**
         * @brief Makes a path of characters.
         *
         * @param[in] _text  the characters.
         * @return The path.
         */
        static
        internal::zone_path
        m_path(
            string_view _text
        )
        {
            return internal::zone_path(_text.begin(),
                                       _text.end());
        }
    };

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_TZDB_HPP
