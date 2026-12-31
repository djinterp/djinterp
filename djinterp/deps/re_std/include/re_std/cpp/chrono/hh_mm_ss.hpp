/*******************************************************************************
* re_std [chrono]                                                   hh_mm_ss.hpp
*
* chrono::hh_mm_ss, the time of a day:
*   A duration, taken apart into hours, minutes, seconds and what is left of a
* second: hh_mm_ss<milliseconds>(milliseconds(3725500)) is 1 h, 2 min, 5 s and
* 500 ms.
*
*   THE SIGN IS BY ITSELF: is_negative() says whether the duration was less than
* none, and the parts are those of the duration without it.
*
*   WHAT IS LEFT OF A SECOND is counted in its precision: as many figures after
* the point as an exact value needs, or 6 where no number up to 18 is enough. A
* third of a second is cut to 333,333 millionths.
*
*   C++20, BACK-PORTED to C++11, and to constant expressions there.
*
* HOW TO USE
* ----------
*   Include this header for re_std::chrono::hh_mm_ss, part of re_std's <chrono>.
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
* path:      /include/re_std/cpp/chrono/hh_mm_ss.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL: FIGURES AND SIGNS
    ---------------------------
2.  HH_MM_SS
    --------
*/

#ifndef RE_STD_CHRONO_HH_MM_SS_HPP
#define RE_STD_CHRONO_HH_MM_SS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./duration.hpp"                  // duration
#include "./duration_arithmetic.hpp"       // sums and differences
#include "./duration_cast.hpp"             // duration_cast
#include "./duration_compare.hpp"          // whether one is less
#include "./duration_typedefs.hpp"         // hours, minutes, seconds
#include "../cstdint/cstdint.hpp"          // intmax_t
#include "../ratio/ratio.hpp"              // ratio
#include "../type_traits/common_type.hpp"  // common_type


namespace re_std
{

namespace chrono
{


//==============================================================================
// 1.  INTERNAL: FIGURES AND SIGNS
//==============================================================================

namespace internal
{

    /**
     * @brief How many figures after the point the parts of a second need.
     *
     * @param[in] _parts  into how many parts a second is divided.
     * @param[in] _width  the figures so far.
     * @return The figures, or 6 where no number up to 18 is enough.
     */
    RE_STD_CONSTEXPR
    unsigned
    chrono_fraction_width(
        intmax_t _parts,
        unsigned _width = 0
    ) RE_STD_NOEXCEPT
    {
        return (_parts == 1)
                   ? _width
                   : (( (_width >= 18) ||
                        ( ((_parts % 2) != 0) && ((_parts % 5) != 0) ) )
                          ? 6u
                          : internal::chrono_fraction_width(
                                _parts / ((((_parts % 2) == 0) ? 2 : 1) *
                                          (((_parts % 5) == 0) ? 5 : 1)),
                                _width + 1));
    }

    /**
     * @brief A power of ten.
     *
     * @param[in] _exponent  the exponent, to 18.
     * @return 10 to it.
     */
    RE_STD_CONSTEXPR
    intmax_t
    chrono_power_of_ten(
        unsigned _exponent
    ) RE_STD_NOEXCEPT
    {
        return (_exponent == 0)
                   ? 1
                   : (10 * internal::chrono_power_of_ten(_exponent - 1));
    }

    /**
     * @brief A duration without its sign.
     *
     * @param[in] _time  the duration.
     * @return It.
     */
    template<typename Duration>
    RE_STD_CONSTEXPR
    Duration
    chrono_magnitude(
        const Duration& _time
    )
    {
        return (_time < Duration::zero()) ? Duration(-_time)
                                          : _time;
    }

}  // internal


//==============================================================================
// 2.  HH_MM_SS
//==============================================================================

    // hh_mm_ss
    //   class: a duration, in hours, minutes, seconds and what is left.
    template<typename Duration>
    class hh_mm_ss
    {
    public:
        static_assert(internal::is_duration<Duration>::value,
                      "re_std::chrono::hh_mm_ss: its parameter is no duration");

        // fractional_width
        //   constant: how many figures after the point a second needs to be
        // exact, or 6 where no number up to 18 is enough.
        static RE_STD_CONSTEXPR unsigned fractional_width =
            internal::chrono_fraction_width(Duration::period::den);

        // precision
        //   type: the duration that has that many figures.
        typedef duration<
                    typename common_type<typename Duration::rep,
                                         chrono::seconds::rep>::type,
                    ratio<1, internal::chrono_power_of_ten(fractional_width)> >
                precision;

        /**
         * @brief Makes it of no time.
         */
        RE_STD_CONSTEXPR
        hh_mm_ss() RE_STD_NOEXCEPT
            : hh_mm_ss(Duration::zero())
        {}

        /**
         * @brief Takes a duration apart.
         *
         * @param[in] _time  the duration.
         */
        RE_STD_CONSTEXPR explicit
        hh_mm_ss(
            Duration _time
        )
            : m_is_negative(_time < Duration::zero()),
              m_hours(duration_cast<chrono::hours>(
                  internal::chrono_magnitude(_time))),
              m_minutes(duration_cast<chrono::minutes>(
                  internal::chrono_magnitude(_time) - m_hours)),
              m_seconds(duration_cast<chrono::seconds>(
                  internal::chrono_magnitude(_time) - m_hours - m_minutes)),
              m_rest(duration_cast<precision>(
                  internal::chrono_magnitude(_time) -
                  m_hours - m_minutes - m_seconds))
        {}

        /**
         * @brief Whether the duration is less than none; the other parts do not
         *        say so.
         *
         * @return Whether it is.
         */
        RE_STD_CONSTEXPR
        bool
        is_negative() const RE_STD_NOEXCEPT
        {
            return m_is_negative;
        }

        /**
         * @brief The whole hours.
         *
         * @return They: more than 23, for more than a day.
         */
        RE_STD_CONSTEXPR
        chrono::hours
        hours() const RE_STD_NOEXCEPT
        {
            return m_hours;
        }

        /**
         * @brief The minutes after them.
         *
         * @return They, from 0 to 59.
         */
        RE_STD_CONSTEXPR
        chrono::minutes
        minutes() const RE_STD_NOEXCEPT
        {
            return m_minutes;
        }

        /**
         * @brief The seconds after them.
         *
         * @return They, from 0 to 59.
         */
        RE_STD_CONSTEXPR
        chrono::seconds
        seconds() const RE_STD_NOEXCEPT
        {
            return m_seconds;
        }

        /**
         * @brief What is left after them.
         *
         * @return It: less than a second.
         */
        RE_STD_CONSTEXPR
        precision
        subseconds() const RE_STD_NOEXCEPT
        {
            return m_rest;
        }

        /**
         * @brief The duration again.
         *
         * @return It.
         */
        RE_STD_CONSTEXPR explicit
        operator precision() const RE_STD_NOEXCEPT
        {
            return to_duration();
        }

        /**
         * @brief The duration again.
         *
         * @return It.
         */
        RE_STD_CONSTEXPR
        precision
        to_duration() const RE_STD_NOEXCEPT
        {
            return m_is_negative
                       ? -(m_hours + m_minutes + m_seconds + m_rest)
                       :  (m_hours + m_minutes + m_seconds + m_rest);
        }

    private:
        bool            m_is_negative;
        chrono::hours   m_hours;
        chrono::minutes m_minutes;
        chrono::seconds m_seconds;
        precision       m_rest;
    };

    #if !RE_STD_LANG_HAS_INLINE_VARIABLES

        template<typename Duration>
        RE_STD_CONSTEXPR unsigned hh_mm_ss<Duration>::fractional_width;

    #endif

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_HH_MM_SS_HPP
