/*******************************************************************************
* djinterp [re_std]                                           ratio_typedefs.hpp
*
* SI prefix typedefs header:
*   The twenty named ratios of the SI prefix system, from atto to exa
* unconditionally and the four wider ones when intmax_t can hold them.
*
*     milli = ratio<1, 1000>        kilo = ratio<1000, 1>
*     micro = ratio<1, 1000000>     mega = ratio<1000000, 1>
*
*   WHY FOUR OF THEM ARE CONDITIONAL:
*   zepto/zetta need 10^21 and yocto/yotta need 10^24. A 64-bit
* intmax_t tops out near 9.22 x 10^18, so those four literals are not
* representable and merely WRITING them would be ill-formed - not a
* silently wrong value, a hard error. The standard makes them
* conditionally present for exactly this reason, and the #if below is
* the condition, tested against INTMAX_MAX rather than against a
* guessed width.
*
*   exa and atto (10^18) are the largest that always fit, which is why
* the unconditional block stops there.
*
*   These are typedefs, not aliases, so they work as written on every
* tier this module supports.
*
*   PORTABILITY:
*   C++11, matching std. C++26 adds quecto/ronto/ronna/quetta (10^-30
* through 10^30); those need at least a 128-bit intmax_t and are not
* provided here, since no platform re_std targets has one.
*
* HOW TO USE
* ----------
*   Include this header for re_std::atto, re_std::femto, re_std::pico and
* re_std::nano, part of re_std's <ratio>; it needs C++11 or later.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no RE_STD_CFG_ knob changes it; the language level config.hpp finds
* chooses what it declares.
*
*
* path:      /inc/re_std/cpp/ratio/ratio_typedefs.hpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.11
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SUB-UNIT PREFIXES (always available)
    ------------------------------------
2.  MULTIPLE PREFIXES (always available)
    ------------------------------------
3.  WIDE PREFIXES (only when intmax_t can represent them)
    -----------------------------------------------------
*/

#ifndef RE_STD_RATIO_TYPEDEFS_HPP
#define RE_STD_RATIO_TYPEDEFS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <climits>  // CHAR_BIT

// re_std
#include "./ratio.hpp"             // ratio
#include "../cstdint/cstdint.hpp"  // INTMAX_MAX


namespace re_std
{


//==============================================================================
// 1.  SUB-UNIT PREFIXES (always available)
//==============================================================================

typedef ratio<1, 1000000000000000000> atto;
typedef ratio<1,    1000000000000000> femto;
typedef ratio<1,       1000000000000> pico;
typedef ratio<1,          1000000000> nano;
typedef ratio<1,             1000000> micro;
typedef ratio<1,                1000> milli;
typedef ratio<1,                 100> centi;
typedef ratio<1,                  10> deci;


//==============================================================================
// 2.  MULTIPLE PREFIXES (always available)
//==============================================================================

typedef ratio<                  10, 1> deca;
typedef ratio<                 100, 1> hecto;
typedef ratio<                1000, 1> kilo;
typedef ratio<             1000000, 1> mega;
typedef ratio<          1000000000, 1> giga;
typedef ratio<       1000000000000, 1> tera;
typedef ratio<    1000000000000000, 1> peta;
typedef ratio< 1000000000000000000, 1> exa;


//==============================================================================
// 3.  WIDE PREFIXES (only when intmax_t can represent them)
//==============================================================================

// 10^21 and 10^24 exceed a 64-bit intmax_t. The literals themselves would
// be ill-formed, so the whole block is gated rather than the typedefs
// being defined with clamped values.
#if defined(INTMAX_MAX) && (INTMAX_MAX / 1000000000000000000) >= 1000

    typedef ratio<1, 1000000000000000000000>    zepto;
    typedef ratio<1, 1000000000000000000000000> yocto;

    typedef ratio<1000000000000000000000,    1> zetta;
    typedef ratio<1000000000000000000000000, 1> yotta;

    #define RE_STD_HAS_WIDE_SI_PREFIXES 1

#else

    // signals to a consumer that zepto / yocto / zetta / yotta are absent
    // on this platform, so it can diagnose rather than fail to find them.
    #define RE_STD_HAS_WIDE_SI_PREFIXES 0

#endif

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

#endif  // RE_STD_RATIO_TYPEDEFS_HPP
