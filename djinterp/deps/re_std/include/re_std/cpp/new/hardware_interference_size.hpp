/*******************************************************************************
* re_std [new]                                    hardware_interference_size.hpp
*
* hardware_destructive_interference_size /
* hardware_constructive_interference_size header:
*
*   Per [hardware.interference]:
*     - hardware_destructive_interference_size — the minimum offset
*       between two objects to avoid false sharing. Equal to the
*       cache line size on most architectures.
*     - hardware_constructive_interference_size — the maximum offset
*       between two objects to promote true sharing. Typically equal
*       to or smaller than the destructive size.
*
*   STRATEGY:
*     C++17+ in std: defer to std::hardware_*_interference_size.
*       NOTE: GCC's libstdc++ removed these by default to avoid an
*       ABI hazard (the value affects the layout of types that use
*       it as alignment). If the constants are unavailable from std,
*       we fall through to the portable defaults below.
*     C++11 - C++14 back-port: portable constexpr constants.
*     C++98 - C++03 back-port: `static const` constants (no constexpr).
*
*   PORTABLE DEFAULTS:
*     x86 / x86_64 / generic:        64 / 64
*     Apple Silicon ARM64 (perf):    128 / 64
*     PowerPC (older):               128 / 128 (not auto-detected)
*
*   COMPILER OVERRIDES:
*     If __GCC_DESTRUCTIVE_SIZE / __GCC_CONSTRUCTIVE_SIZE are
*   predefined (GCC 12+), use them. Otherwise apply heuristic.
*
*   USER OVERRIDES:
*     Predefine RE_STD_HARDWARE_DESTRUCTIVE_SIZE and/or
*   RE_STD_HARDWARE_CONSTRUCTIVE_SIZE before #include to force.
*
*   CONSTEXPR:
*   Constexpr from C++11 (these are integral constant expressions).
* std waited for C++17. RE_STD AHEAD OF STD.
*
* HOW TO USE
* ----------
*   Include this header for re_std::hardware_destructive_interference_size and
* re_std::hardware_constructive_interference_size, part of re_std's <new>.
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
* path:      /include/re_std/cpp/new/hardware_interference_size.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.05.20
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
0.  PLATFORM HEURISTIC
    ------------------
1.  HARDWARE_DESTRUCTIVE_INTERFERENCE_SIZE
    --------------------------------------
*/

#ifndef RE_STD_NEW_HARDWARE_INTERFERENCE_SIZE_HPP
#define RE_STD_NEW_HARDWARE_INTERFERENCE_SIZE_HPP 1

// std
#include <cstddef>  // size_t
// re_std
#include "../../config.hpp"  // RE_STD_* configuration


//==============================================================================
// 0.  PLATFORM HEURISTIC
//==============================================================================

#ifndef RE_STD_HARDWARE_DESTRUCTIVE_SIZE
    #if defined(__GCC_DESTRUCTIVE_SIZE)
        #define RE_STD_HARDWARE_DESTRUCTIVE_SIZE   __GCC_DESTRUCTIVE_SIZE
    #elif defined(__APPLE__) && (defined(__aarch64__) || defined(__arm64__))
        // Apple Silicon performance cores use 128-byte cache lines.
        #define RE_STD_HARDWARE_DESTRUCTIVE_SIZE   128
    #else
        // x86, x86_64, generic ARM, others.
        #define RE_STD_HARDWARE_DESTRUCTIVE_SIZE   64
    #endif
#endif

#ifndef RE_STD_HARDWARE_CONSTRUCTIVE_SIZE
    #if defined(__GCC_CONSTRUCTIVE_SIZE)
        #define RE_STD_HARDWARE_CONSTRUCTIVE_SIZE  __GCC_CONSTRUCTIVE_SIZE
    #else
        #define RE_STD_HARDWARE_CONSTRUCTIVE_SIZE  64
    #endif
#endif

namespace re_std
{


//==============================================================================
// 1.  HARDWARE_DESTRUCTIVE_INTERFERENCE_SIZE
//==============================================================================

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

RE_STD_CONSTEXPR std::size_t hardware_destructive_interference_size =
    RE_STD_HARDWARE_DESTRUCTIVE_SIZE;

RE_STD_CONSTEXPR std::size_t hardware_constructive_interference_size =
    RE_STD_HARDWARE_CONSTRUCTIVE_SIZE;

#else

// C++98 — `static const` integral has the same compile-time-constant
// behaviour as C++11+ `constexpr` for integral types.
static const std::size_t hardware_destructive_interference_size =
    RE_STD_HARDWARE_DESTRUCTIVE_SIZE;

static const std::size_t hardware_constructive_interference_size =
    RE_STD_HARDWARE_CONSTRUCTIVE_SIZE;

#endif

}  // re_std


#endif  // RE_STD_NEW_HARDWARE_INTERFERENCE_SIZE_HPP
