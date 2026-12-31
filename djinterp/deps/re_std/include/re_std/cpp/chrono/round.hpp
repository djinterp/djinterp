/*******************************************************************************
* re_std [chrono]                                                      round.hpp
*
* chrono::round for durations and time_points:
*   Converts to a coarser precision, rounding to the NEAREST
* representable value.
*
*   TIES GO TO THE EVEN VALUE, NOT AWAY FROM ZERO:
*   round<seconds>(milliseconds(1500)) is 2s, and
* round<seconds>(milliseconds(2500)) is also 2s. This is banker's
* rounding, and it is what [time.duration.cast] specifies. The reason is
* statistical: always rounding halves up biases a long series of
* roundings upward, and for timestamp aggregation that bias accumulates
* into a visible drift. Ties-to-even has no such bias.
*
*   It does surprise people who expect the arithmetic they were taught,
* so it is worth stating rather than leaving to be discovered in a
* failing test.
*
*   FLOATING-POINT REPRESENTATIONS ARE EXCLUDED:
*   The target's rep must not be floating point - the standard
* constrains it, and the constraint is meaningful: the tie test compares
* two distances for exact equality, which is not a question a
* floating-point count can answer reliably. The exclusion is SFINAE, so
* round<duration<double> > simply does not match rather than compiling
* into something unreliable.
*
*   IMPLEMENTED ON TOP OF floor, because the lower neighbour and the
* upper neighbour are floor's result and floor's result plus one tick.
*
*   BACK-PORT: C++17 in std, C++11 here. The C++11 form runs through
* internal helpers, since the natural body wants local variables.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <chrono> at once: it
* includes each header of its folder, chrono/.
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
* path:      /include/re_std/cpp/chrono/round.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_CHRONO_ROUND_HPP
#define RE_STD_CHRONO_ROUND_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./duration.hpp"                 // duration, rep
#include "./duration_arithmetic.hpp"      // duration_arithmetic
#include "./duration_compare.hpp"         // duration_compare
#include "./floor.hpp"                    // floor
#include "./time_point.hpp"               // time_point, duration, rep
#include "./treat_as_floating_point.hpp"  // treat_as_floating_point
#include "../type_traits/enable_if.hpp"   // enable_if


namespace re_std
{

namespace chrono
{

namespace internal
{

    /**
     * @brief Settles an exact tie toward the even tick count.
     *
     * @param[in] _lower  the lower neighbour.
     * @param[in] _upper  the upper neighbour.
     * @return the one with the even count.
     */
    template<typename To>
    RE_STD_CONSTEXPR
    To
    round_tie(
        const To& _lower,
        const To& _upper
    )
    {
        return ((_lower.count() & 1) == 0) ? _lower : _upper;
    }

    /**
     * @brief Chooses the nearer neighbour, leaving an exact tie to round_tie.
     *
     * @param[in] _lower  the lower neighbour.
     * @param[in] _upper  the upper neighbour.
     * @param[in] _below  the distance to the lower.
     * @param[in] _above  the distance to the upper.
     * @return the nearer neighbour.
     */
    template<typename To,
             typename Diff>
    RE_STD_CONSTEXPR
    To
    round_pick(
        const To&   _lower,
        const To&   _upper,
        const Diff& _below,
        const Diff& _above
    )
    {
        return (_below == _above) ? round_tie(_lower, _upper)
                                  : ((_below < _above) ? _lower : _upper);
    }

    /**
     * @brief Measures the distances to the lower neighbour and the next one up,
     *        and picks; apart, so floor runs once.
     *
     * @param[in] _lower  the lower neighbour, floor<To>(_d).
     * @param[in] _d      the true value.
     * @return the nearer neighbour, ties to even.
     */
    template<typename To,
             typename Rep,
             typename Period>
    RE_STD_CONSTEXPR
    To
    round_from_floor(
        const To&                    _lower,
        const duration<Rep, Period>& _d
    )
    {
        return round_pick(_lower,
                          To(_lower.count() + 1),
                          _d - _lower,
                          To(_lower.count() + 1) - _d);
    }

}  // internal

    /**
     * @brief Coarsens a duration to the nearest To, ties to even.
     *
     * @note    Not for a floating-point To, which needs no rounding.
     *
     * @param[in] _d  the duration.
     * @return the nearest To.
     */
    template<typename To,
             typename Rep,
             typename Period>
    RE_STD_CONSTEXPR
    typename enable_if<
        internal::is_duration<To>::value  &&
        !treat_as_floating_point<typename To::rep>::value,
        To>::type
    round(
        const duration<Rep, Period>& _d
    )
    {
        return internal::round_from_floor(floor<To>(_d),
                                          _d);
    }

    /**
     * @brief Coarsens a time point to the nearest point in duration To, ties to
     *        even.
     *
     * @param[in] _t  the time point.
     * @return the nearest point.
     */
    template<typename To,
             typename Clock,
             typename Duration>
    RE_STD_CONSTEXPR
    typename enable_if<
        internal::is_duration<To>::value  &&
        !treat_as_floating_point<typename To::rep>::value,
        time_point<Clock, To> >::type
    round(
        const time_point<Clock, Duration>& _t
    )
    {
        return time_point<Clock, To>(round<To>(_t.time_since_epoch()));
    }

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_ROUND_HPP
