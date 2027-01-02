/*******************************************************************************
* re_std [chrono]                                          leap_second_table.hpp
*
* The leap seconds that utc_clock counts:
*   One entry for each second that was put in since 1970: the start of the day
* after it, in seconds since 1970 without leap seconds, and 1. A second that is
* left out would be -1; there has been none.
*
*   THE LIST IS TRUE till 2027-06-28. A second announced later is not in it:
* scripts/gen_chrono_leap_seconds.py writes this header again, from a
* newer time zone database.
*
*   WRITTEN BY scripts/gen_chrono_leap_seconds.py. Change that, not this.
*
* HOW TO USE
* ----------
*   A header of re_std's <chrono> includes this one; a program has no need to.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /include/re_std/cpp/chrono/leap_second_table.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_CHRONO_LEAP_SECOND_TABLE_HPP
#define RE_STD_CHRONO_LEAP_SECOND_TABLE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER


namespace re_std
{

namespace chrono
{

namespace internal
{

    // leap_second_entry
    //   struct: a leap second.
    struct leap_second_entry
    {
        long long date;   // the start of the day after it
        int       value;  // 1, or -1 for one that was left out
    };

    // leap_second_table
    //   struct: all of them, the first one first.
    struct leap_second_table
    {
        // count
        //   constant: how many they are.
        enum : int
        {
            count = 27
        };

        /**
         * @brief One of them.
         *
         * @param[in] _index  which one, from 0.
         * @return It.
         */
        static
        leap_second_entry
        entry(
            int _index
        ) RE_STD_NOEXCEPT
        {
            static const leap_second_entry entries[count] =
            {
                { 78796800LL, 1 },  // 1972-06-30
                { 94694400LL, 1 },  // 1972-12-31
                { 126230400LL, 1 },  // 1973-12-31
                { 157766400LL, 1 },  // 1974-12-31
                { 189302400LL, 1 },  // 1975-12-31
                { 220924800LL, 1 },  // 1976-12-31
                { 252460800LL, 1 },  // 1977-12-31
                { 283996800LL, 1 },  // 1978-12-31
                { 315532800LL, 1 },  // 1979-12-31
                { 362793600LL, 1 },  // 1981-06-30
                { 394329600LL, 1 },  // 1982-06-30
                { 425865600LL, 1 },  // 1983-06-30
                { 489024000LL, 1 },  // 1985-06-30
                { 567993600LL, 1 },  // 1987-12-31
                { 631152000LL, 1 },  // 1989-12-31
                { 662688000LL, 1 },  // 1990-12-31
                { 709948800LL, 1 },  // 1992-06-30
                { 741484800LL, 1 },  // 1993-06-30
                { 773020800LL, 1 },  // 1994-06-30
                { 820454400LL, 1 },  // 1995-12-31
                { 867715200LL, 1 },  // 1997-06-30
                { 915148800LL, 1 },  // 1998-12-31
                { 1136073600LL, 1 },  // 2005-12-31
                { 1230768000LL, 1 },  // 2008-12-31
                { 1341100800LL, 1 },  // 2012-06-30
                { 1435708800LL, 1 },  // 2015-06-30
                { 1483228800LL, 1 }   // 2016-12-31
            };

            return entries[_index];
        }
    };

}  // internal

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_LEAP_SECOND_TABLE_HPP
