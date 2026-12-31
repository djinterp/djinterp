/*******************************************************************************
* re_std [chrono]                                                chrono_hash.hpp
*
* The hashes of <chrono>:
*   So that a duration, a time or a date can be a key of an unordered container.
* Two that are equal have one hash; a duration in seconds and one in minutes are
* two types, and have not.
*
*   C++26, BACK-PORTED to C++11.
*
* HOW TO USE
* ----------
*   Include this header, or <chrono>, for re_std::hash of <chrono>'s types.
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
* path:      /include/re_std/cpp/chrono/chrono_hash.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL: NUMBERS FOR DATES
    ---------------------------
2.  DURATIONS AND TIMES
    -------------------
3.  THE CALENDAR
    ------------
*/

#ifndef RE_STD_CHRONO_HASH_HPP
#define RE_STD_CHRONO_HASH_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./day.hpp"                      // day
#include "./duration.hpp"                 // duration
#include "./month.hpp"                    // month
#include "./month_day.hpp"                // month_day
#include "./month_day_last.hpp"           // month_day_last
#include "./month_weekday.hpp"            // month_weekday
#include "./month_weekday_last.hpp"       // month_weekday_last
#include "./time_point.hpp"               // time_point
#include "./weekday.hpp"                  // weekday and its kin
#include "./year.hpp"                     // year
#include "./year_month.hpp"               // year_month
#include "./year_month_day.hpp"           // year_month_day
#include "./year_month_day_last.hpp"      // year_month_day_last
#include "./year_month_weekday.hpp"       // year_month_weekday
#include "./year_month_weekday_last.hpp"  // year_month_weekday_last
#include "../functional/hash.hpp"         // hash
#include "../type_traits/remove_cv.hpp"   // remove_cv
#include "../utility/declval.hpp"         // declval

// std
#include <cstddef>  // size_t


namespace re_std
{


//==============================================================================
// 1.  INTERNAL: NUMBERS FOR DATES
//==============================================================================

namespace internal
{

    /**
     * @brief A number for the parts of a date: another one for each date there
     *        is.
     *
     * @param[in] _year   the year.
     * @param[in] _month  the month.
     * @param[in] _day    the day, or what stands for it, to 255.
     * @return The number.
     */
    inline
    std::size_t
    chrono_pack(
        const chrono::year&  _year,
        const chrono::month& _month,
        unsigned             _day
    ) noexcept
    {
        return (static_cast<std::size_t>(static_cast<int>(_year)) * 65536) +
               (static_cast<unsigned>(_month) * 256) +
               _day;
    }

    /**
     * @brief A number for the first, second ... of a weekday.
     *
     * @param[in] _weekday  it.
     * @return The number.
     */
    inline
    unsigned
    chrono_place(
        const chrono::weekday_indexed& _weekday
    ) noexcept
    {
        return (_weekday.index() * 16) +
               _weekday.weekday().c_encoding();
    }

    // chrono_number_hash
    //   struct: the hash of a Type by a number of it, a Rep. There is one where
    // a Rep has one.
    template<typename Type,
             typename Rep,
             typename = void>
    struct chrono_number_hash
    {};

    template<typename Rep,
             typename Period,
             typename Number>
    struct chrono_number_hash
        <
            chrono::duration<Rep, Period>,
            Number,
            decltype(static_cast<void>(
                hash<Number>()(declval<const Number&>())))
        >
    {
        /**
         * @brief Makes the hash.
         *
         * @param[in] _value  what of.
         * @return It.
         */
        std::size_t
        operator()(
            const chrono::duration<Rep, Period>& _value
        ) const
        {
            return hash<Number>()(_value.count());
        }
    };

    template<typename Clock,
             typename Duration,
             typename Number>
    struct chrono_number_hash
        <
            chrono::time_point<Clock, Duration>,
            Number,
            decltype(static_cast<void>(
                hash<Number>()(declval<const Number&>())))
        >
    {
        /**
         * @brief Makes the hash.
         *
         * @param[in] _value  what of.
         * @return It.
         */
        std::size_t
        operator()(
            const chrono::time_point<Clock, Duration>& _value
        ) const
        {
            return hash<Number>()(_value.time_since_epoch().count());
        }
    };

}  // internal


//==============================================================================
// 2.  DURATIONS AND TIMES
//==============================================================================

// hash<chrono::duration<Rep, Period>>
// hash<chrono::time_point<Clock, Duration>>
//   struct: that of a duration, and that of a time: those of their numbers.
template<typename Rep,
         typename Period>
struct hash<chrono::duration<Rep, Period> >
    : internal::chrono_number_hash<chrono::duration<Rep, Period>,
                                   typename remove_cv<Rep>::type>
{};

template<typename Clock,
         typename Duration>
struct hash<chrono::time_point<Clock, Duration> >
    : internal::chrono_number_hash<chrono::time_point<Clock, Duration>,
                                   typename Duration::rep>
{};


//==============================================================================
// 3.  THE CALENDAR
//==============================================================================

// hash<chrono::day>
//   struct: that of a day.
template<>
struct hash<chrono::day>
{
    /**
     * @brief Makes the hash.
     *
     * @param[in] _value  what of.
     * @return It.
     */
    std::size_t
    operator()(
        const chrono::day& _value
    ) const noexcept
    {
        return static_cast<std::size_t>(static_cast<unsigned>(_value));
    }
};

// hash<chrono::month>
//   struct: that of a month.
template<>
struct hash<chrono::month>
{
    /**
     * @brief Makes the hash.
     *
     * @param[in] _value  what of.
     * @return It.
     */
    std::size_t
    operator()(
        const chrono::month& _value
    ) const noexcept
    {
        return static_cast<std::size_t>(static_cast<unsigned>(_value));
    }
};

// hash<chrono::year>
//   struct: that of a year.
template<>
struct hash<chrono::year>
{
    /**
     * @brief Makes the hash.
     *
     * @param[in] _value  what of.
     * @return It.
     */
    std::size_t
    operator()(
        const chrono::year& _value
    ) const noexcept
    {
        return static_cast<std::size_t>(static_cast<int>(_value));
    }
};

// hash<chrono::weekday>
//   struct: that of a weekday.
template<>
struct hash<chrono::weekday>
{
    /**
     * @brief Makes the hash.
     *
     * @param[in] _value  what of.
     * @return It.
     */
    std::size_t
    operator()(
        const chrono::weekday& _value
    ) const noexcept
    {
        return static_cast<std::size_t>(_value.c_encoding());
    }
};

// hash<chrono::weekday_indexed>
//   struct: that of the first, second ... of a weekday.
template<>
struct hash<chrono::weekday_indexed>
{
    /**
     * @brief Makes the hash.
     *
     * @param[in] _value  what of.
     * @return It.
     */
    std::size_t
    operator()(
        const chrono::weekday_indexed& _value
    ) const noexcept
    {
        return internal::chrono_place(_value);
    }
};

// hash<chrono::weekday_last>
//   struct: that of the last of a weekday.
template<>
struct hash<chrono::weekday_last>
{
    /**
     * @brief Makes the hash.
     *
     * @param[in] _value  what of.
     * @return It.
     */
    std::size_t
    operator()(
        const chrono::weekday_last& _value
    ) const noexcept
    {
        return static_cast<std::size_t>(_value.weekday().c_encoding());
    }
};

// hash<chrono::month_day>
//   struct: that of a day of a month.
template<>
struct hash<chrono::month_day>
{
    /**
     * @brief Makes the hash.
     *
     * @param[in] _value  what of.
     * @return It.
     */
    std::size_t
    operator()(
        const chrono::month_day& _value
    ) const noexcept
    {
        return internal::chrono_pack(chrono::year(0),
                                     _value.month(),
                                     static_cast<unsigned>(_value.day()));
    }
};

// hash<chrono::month_day_last>
//   struct: that of the last day of a month.
template<>
struct hash<chrono::month_day_last>
{
    /**
     * @brief Makes the hash.
     *
     * @param[in] _value  what of.
     * @return It.
     */
    std::size_t
    operator()(
        const chrono::month_day_last& _value
    ) const noexcept
    {
        return internal::chrono_pack(chrono::year(0),
                                     _value.month(),
                                     0);
    }
};

// hash<chrono::month_weekday>
//   struct: that of a weekday of a month.
template<>
struct hash<chrono::month_weekday>
{
    /**
     * @brief Makes the hash.
     *
     * @param[in] _value  what of.
     * @return It.
     */
    std::size_t
    operator()(
        const chrono::month_weekday& _value
    ) const noexcept
    {
        return internal::chrono_pack(
            chrono::year(0),
            _value.month(),
            internal::chrono_place(_value.weekday_indexed()));
    }
};

// hash<chrono::month_weekday_last>
//   struct: that of the last of a weekday in a month.
template<>
struct hash<chrono::month_weekday_last>
{
    /**
     * @brief Makes the hash.
     *
     * @param[in] _value  what of.
     * @return It.
     */
    std::size_t
    operator()(
        const chrono::month_weekday_last& _value
    ) const noexcept
    {
        return internal::chrono_pack(
            chrono::year(0),
            _value.month(),
            _value.weekday_last().weekday().c_encoding());
    }
};

// hash<chrono::year_month>
//   struct: that of a month of a year.
template<>
struct hash<chrono::year_month>
{
    /**
     * @brief Makes the hash.
     *
     * @param[in] _value  what of.
     * @return It.
     */
    std::size_t
    operator()(
        const chrono::year_month& _value
    ) const noexcept
    {
        return internal::chrono_pack(_value.year(),
                                     _value.month(),
                                     0);
    }
};

// hash<chrono::year_month_day>
//   struct: that of a date.
template<>
struct hash<chrono::year_month_day>
{
    /**
     * @brief Makes the hash.
     *
     * @param[in] _value  what of.
     * @return It.
     */
    std::size_t
    operator()(
        const chrono::year_month_day& _value
    ) const noexcept
    {
        return internal::chrono_pack(_value.year(),
                                     _value.month(),
                                     static_cast<unsigned>(_value.day()));
    }
};

// hash<chrono::year_month_day_last>
//   struct: that of the last day of a month of a year.
template<>
struct hash<chrono::year_month_day_last>
{
    /**
     * @brief Makes the hash.
     *
     * @param[in] _value  what of.
     * @return It.
     */
    std::size_t
    operator()(
        const chrono::year_month_day_last& _value
    ) const noexcept
    {
        return internal::chrono_pack(_value.year(),
                                     _value.month(),
                                     0);
    }
};

// hash<chrono::year_month_weekday>
//   struct: that of a weekday of a month of a year.
template<>
struct hash<chrono::year_month_weekday>
{
    /**
     * @brief Makes the hash.
     *
     * @param[in] _value  what of.
     * @return It.
     */
    std::size_t
    operator()(
        const chrono::year_month_weekday& _value
    ) const noexcept
    {
        return internal::chrono_pack(
            _value.year(),
            _value.month(),
            internal::chrono_place(_value.weekday_indexed()));
    }
};

// hash<chrono::year_month_weekday_last>
//   struct: that of the last of a weekday in a month of a year.
template<>
struct hash<chrono::year_month_weekday_last>
{
    /**
     * @brief Makes the hash.
     *
     * @param[in] _value  what of.
     * @return It.
     */
    std::size_t
    operator()(
        const chrono::year_month_weekday_last& _value
    ) const noexcept
    {
        return internal::chrono_pack(
            _value.year(),
            _value.month(),
            _value.weekday_last().weekday().c_encoding());
    }
};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_HASH_HPP
