/*******************************************************************************
* re_std [ratio]                                              ratio_typedefs.hpp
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
*   None: no knob of its own changes it. The language level config.hpp finds
* chooses what it declares.
*
*
* requires:  C++11 <--> C++26
* path:      /include/re_std/cpp/ratio/ratio_typedefs.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.21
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

// atto
//   type: the SI prefix atto: 10^-18.
typedef ratio<1, 1000000000000000000> atto;

// femto
//   type: the SI prefix femto: 10^-15.
typedef ratio<1, 1000000000000000> femto;

// pico
//   type: the SI prefix pico: 10^-12.
typedef ratio<1, 1000000000000> pico;

// nano
//   type: the SI prefix nano: 10^-9.
typedef ratio<1, 1000000000> nano;

// micro
//   type: the SI prefix micro: 10^-6.
typedef ratio<1, 1000000> micro;

// milli
//   type: the SI prefix milli: 10^-3.
typedef ratio<1, 1000> milli;

// centi
//   type: the SI prefix centi: 10^-2.
typedef ratio<1, 100> centi;

// deci
//   type: the SI prefix deci: 10^-1.
typedef ratio<1, 10> deci;


//==============================================================================
// 2.  MULTIPLE PREFIXES (always available)
//==============================================================================

// deca
//   type: the SI prefix deca: 10^1.
typedef ratio<10, 1> deca;

// hecto
//   type: the SI prefix hecto: 10^2.
typedef ratio<100, 1> hecto;

// kilo
//   type: the SI prefix kilo: 10^3.
typedef ratio<1000, 1> kilo;

// mega
//   type: the SI prefix mega: 10^6.
typedef ratio<1000000, 1> mega;

// giga
//   type: the SI prefix giga: 10^9.
typedef ratio<1000000000, 1> giga;

// tera
//   type: the SI prefix tera: 10^12.
typedef ratio<1000000000000, 1> tera;

// peta
//   type: the SI prefix peta: 10^15.
typedef ratio<1000000000000000, 1> peta;

// exa
//   type: the SI prefix exa: 10^18.
typedef ratio<1000000000000000000, 1> exa;


//==============================================================================
// 3.  WIDE PREFIXES (only when intmax_t can represent them)
//==============================================================================

// 10^21 and 10^24 exceed a 64-bit intmax_t. The literals themselves would
// be ill-formed, so the whole block is gated rather than the typedefs
// being defined with clamped values.
#if defined(INTMAX_MAX) && (INTMAX_MAX / 1000000000000000000) >= 1000

    // zepto
    //   type: the SI prefix zepto: 10^-21. Declared only where intmax_t can
    // hold it.
    typedef ratio<1, 1000000000000000000000> zepto;

    // yocto
    //   type: the SI prefix yocto: 10^-24. Declared only where intmax_t can
    // hold it.
    typedef ratio<1, 1000000000000000000000000> yocto;

    // zetta
    //   type: the SI prefix zetta: 10^21. Declared only where intmax_t can hold
    // it.
    typedef ratio<1000000000000000000000, 1> zetta;

    // yotta
    //   type: the SI prefix yotta: 10^24. Declared only where intmax_t can hold
    // it.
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
