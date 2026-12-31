/*******************************************************************************
* re_std [chrono]                                                     choose.hpp
*
* chrono::choose, which of two times is meant:
*   A time on a wall that is there twice is two times of UTC.
*
*   C++20, BACK-PORTED to C++11.
*
* HOW TO USE
* ----------
*   Include ./time_zones.hpp for all of time zones, or this header for
* re_std::chrono::choose, part of re_std's <chrono>.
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
* path:      /include/re_std/cpp/chrono/choose.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_CHRONO_CHOOSE_HPP
#define RE_STD_CHRONO_CHOOSE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER


namespace re_std
{

namespace chrono
{

    // choose
    //   enum: the earlier of the two, or the later.
    enum class choose
    {
        earliest,
        latest
    };

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_CHOOSE_HPP
