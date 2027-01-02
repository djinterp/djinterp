/*******************************************************************************
* re_std [chrono]                                             time_zone_link.hpp
*
* chrono::time_zone_link, another name of a time zone:
*   US/Eastern is one of America/New_York: an old one, as a rule, or that of a
* place whose clocks do what another one's do.
*
*   C++20, BACK-PORTED to C++11.
*
* HOW TO USE
* ----------
*   Include ./time_zones.hpp for all of time zones, or this header for
* re_std::chrono::time_zone_link, part of re_std's <chrono>.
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
* path:      /include/re_std/cpp/chrono/time_zone_link.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_CHRONO_TIME_ZONE_LINK_HPP
#define RE_STD_CHRONO_TIME_ZONE_LINK_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./calendar_order.hpp"                     // calendar_ordered
#include "../string/string_typedefs.hpp"            // string
#include "../string_view/string_view_typedefs.hpp"  // string_view


namespace re_std
{

namespace chrono
{

    // time_zone_link
    //   class: another name of a time zone.
    class time_zone_link
        : public internal::calendar_ordered<time_zone_link>
    {
    public:
        /**
         * @brief Makes one. A tzdb does it, and not a program.
         *
         * @param[in] _name    the name.
         * @param[in] _target  that of the zone.
         */
        time_zone_link(
            const string& _name,
            const string& _target
        )
            : m_name(_name),
              m_target(_target)
        {}

        time_zone_link(time_zone_link&&) = default;
        time_zone_link& operator=(time_zone_link&&) = default;

        time_zone_link(const time_zone_link&) = delete;
        time_zone_link& operator=(const time_zone_link&) = delete;

        /**
         * @brief Destroys it.
         */
        ~time_zone_link() = default;

        /**
         * @brief The name.
         *
         * @return It: US/Eastern.
         */
        string_view
        name() const RE_STD_NOEXCEPT
        {
            return string_view(m_name.data(),
                               m_name.size());
        }

        /**
         * @brief The name of the zone.
         *
         * @return It: America/New_York.
         */
        string_view
        target() const RE_STD_NOEXCEPT
        {
            return string_view(m_target.data(),
                               m_target.size());
        }

    private:
        string m_name;
        string m_target;
    };

    /**
     * @brief Whether two of them have the same name.
     *
     * @param[in] _lhs  the left one.
     * @param[in] _rhs  the right one.
     * @return Whether they are.
     */
    inline
    bool
    operator==(
        const time_zone_link& _lhs,
        const time_zone_link& _rhs
    ) RE_STD_NOEXCEPT
    {
        return (_lhs.name().compare(_rhs.name()) == 0);
    }

    /**
     * @brief Whether one of two of them is before the other.
     *
     * @param[in] _lhs  the left one.
     * @param[in] _rhs  the right one.
     * @return Whether the left one is before the right one.
     */
    inline
    bool
    operator<(
        const time_zone_link& _lhs,
        const time_zone_link& _rhs
    ) RE_STD_NOEXCEPT
    {
        return (_lhs.name().compare(_rhs.name()) < 0);
    }

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_TIME_ZONE_LINK_HPP
