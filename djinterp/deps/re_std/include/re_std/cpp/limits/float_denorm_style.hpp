/*******************************************************************************
* re_std [limits]                                         float_denorm_style.hpp
*
* the float_denorm_style subnormal-support enumeration:
*   the plain enumeration naming a floating-point type's subnormal (denormal)
*   support, used as numeric_limits<T>::has_denorm. A plain enum (matching std)
*   so it works on C++98. std deprecated this enum and has_denorm in C++23;
*   re_std still provides it for portability and does not attach a deprecation
*   attribute. C++98 baseline.
*
* HOW TO USE
* ----------
*   Include this header for re_std::float_denorm_style, part of re_std's
* <limits>.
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
* requires:  C++98 <--> C++26
* path:      /include/re_std/cpp/limits/float_denorm_style.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.05
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_LIMITS_FLOAT_DENORM_STYLE_HPP
#define RE_STD_LIMITS_FLOAT_DENORM_STYLE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


namespace re_std
{

    // float_denorm_style
    //   enum: subnormal support (numeric_limits<T>::has_denorm). Deprecated in
    // std since C++23; retained here for portability.
    enum float_denorm_style
    {
        denorm_indeterminate = -1,
        denorm_absent        = 0,
        denorm_present       = 1
    };

}  // re_std


#endif  // RE_STD_LIMITS_FLOAT_DENORM_STYLE_HPP
