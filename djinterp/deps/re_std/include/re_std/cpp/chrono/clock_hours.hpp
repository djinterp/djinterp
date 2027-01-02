/*******************************************************************************
* re_std [chrono]                                                clock_hours.hpp
*
* chrono::is_am, is_pm, make12 and make24:
*   From the 24 hours of a day to the 12 of a clock face, and back.
*
*   C++20, BACK-PORTED to C++11, and to constant expressions there.
*
* HOW TO USE
* ----------
*   Include this header for re_std::chrono::is_am, is_pm, make12 and make24,
* part of re_std's <chrono>.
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
* path:      /include/re_std/cpp/chrono/clock_hours.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_CHRONO_CLOCK_HOURS_HPP
#define RE_STD_CHRONO_CLOCK_HOURS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./duration.hpp"           // duration
#include "./duration_typedefs.hpp"  // hours


namespace re_std
{

namespace chrono
{

    /**
     * @brief Whether an hour of a day is before noon.
     *
     * @param[in] _hour  the hour.
     * @return Whether it is from 0 to 11.
     */
    RE_STD_CONSTEXPR
    bool
    is_am(
        const hours& _hour
    ) RE_STD_NOEXCEPT
    {
        return ( (_hour.count() >= 0) && (_hour.count() < 12) );
    }

    /**
     * @brief Whether an hour of a day is after noon.
     *
     * @param[in] _hour  the hour.
     * @return Whether it is from 12 to 23.
     */
    RE_STD_CONSTEXPR
    bool
    is_pm(
        const hours& _hour
    ) RE_STD_NOEXCEPT
    {
        return ( (_hour.count() >= 12) && (_hour.count() < 24) );
    }

    /**
     * @brief An hour of a day, as a clock face has it.
     *
     * @param[in] _hour  the hour, from 0 to 23.
     * @return The hour, from 1 to 12.
     */
    RE_STD_CONSTEXPR
    hours
    make12(
        const hours& _hour
    ) RE_STD_NOEXCEPT
    {
        return hours(((_hour.count() % 12) == 0) ? 12
                                                 : (_hour.count() % 12));
    }

    /**
     * @brief An hour of a clock face, as a day has it.
     *
     * @param[in] _hour   the hour, from 1 to 12.
     * @param[in] _is_pm  whether it is after noon.
     * @return The hour, from 0 to 23.
     */
    RE_STD_CONSTEXPR
    hours
    make24(
        const hours& _hour,
        bool         _is_pm
    ) RE_STD_NOEXCEPT
    {
        return hours(((_hour.count() == 12) ? 0 : _hour.count()) +
                     (_is_pm ? 12 : 0));
    }

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_CLOCK_HOURS_HPP
