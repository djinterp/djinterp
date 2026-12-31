/*******************************************************************************
* re_std [chrono]                                                        abs.hpp
*
* chrono::abs for durations:
*   The magnitude of a duration, as a duration of the same type.
*
*   CONSTRAINED TO SIGNED REPRESENTATIONS:
*   For an unsigned rep the operation is meaningless - every value is
* already its own magnitude, and negating one would wrap. The standard
* constrains it on numeric_limits<Rep>::is_signed, and expressing that as
* SFINAE means abs(an_unsigned_duration) does not match rather than
* compiling into a wrap.
*
*   THE ONE VALUE WITH NO MAGNITUDE:
*   abs(duration::min()) is undefined behaviour, for the same reason
* abs(INT_MIN) is: on a two's complement rep the most negative count has
* no representable negation. re_std adds no check, matching std - a
* branch on every call to catch one input would be the wrong trade, and
* the check the caller actually wants is usually a range assertion
* further out. It is named here so it is known rather than discovered.
*
*   BACK-PORT: std added chrono::abs in C++17; re_std provides it from
* C++11, constexpr throughout.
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
* path:      /include/re_std/cpp/chrono/abs.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_CHRONO_ABS_HPP
#define RE_STD_CHRONO_ABS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./duration.hpp"                // duration
#include "./duration_compare.hpp"        // duration_compare
#include "../limits/numeric_limits.hpp"  // numeric_limits, is_signed
#include "../type_traits/enable_if.hpp"  // enable_if


namespace re_std
{

namespace chrono
{

    /**
     * @brief Returns the magnitude of a duration.
     *
     * @param[in] _d  the duration.
     * @pre    Rep is signed, and _d is not duration::min(), whose magnitude
     *         does not fit.
     * @return _d, or -_d when negative.
     */
    template<typename Rep,
             typename Period>
    RE_STD_CONSTEXPR
    typename enable_if< numeric_limits<Rep>::is_signed,
                        duration<Rep, Period> >::type
    abs(
        const duration<Rep, Period>& _d
    )
    {
        return (_d < duration<Rep, Period>::zero()) ? -_d : _d;
    }

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_ABS_HPP
