/*******************************************************************************
* djinterp [env]                                                    env_catch2.h
*
* djinterp Catch2 environment detection.
*   The single home for compile-time detection tied to Catch2, expressed
* through the D_ENV_CATCH2_* interface:
*     - header availability, for the v3 line's headers and the v2 line's
*       single header                                                      [1]
*     - whether Catch2 was read before this header                         [2]
*     - the version, from <catch2/catch_version_macros.hpp>, and the
*       release line                                                       [3]
*     - the v3 line's optional parts (benchmarks, matchers, generators)    [4]
*     - the C++ level the line needs                                       [5]
*     - a rolled-up availability gate, D_ENV_CATCH2_AVAILABLE              [6]
*   Catch2 v3 is a library of headers under catch2/ and needs C++14; v2 is one
* header, catch.hpp, and needs C++11. Where both are installed, v3 is the one
* this header describes.
*   The header is found, not linked: whether Catch2's v3 library was built for
* this toolchain is the build's question, not this header's.
*   Every flag is #ifndef-guarded, so a project may pre-define any
* D_ENV_CATCH2_* macro to override detection.
*   It requires env_test.h, for D_ENV_TEST_HAS_INCLUDE and the version
* encoding, and includes it itself. It is an opt-in module and may be included
* directly.
*
* HOW TO USE
* ----------
*   Nothing to call: include it, or env_test_frameworks.h, and read its flags
* with #if. D_ENV_CATCH2_AVAILABLE says whether a Catch2 header is present and
* this translation unit can take it; D_ENV_CATCH2_LINE, which line it is.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   Define any flag before this header is read, with -D or in a prefix header,
* and it is taken as given; otherwise each is detected from Catch2's headers
* and, where D_CFG_ENV_CATCH2_PROBE_VERSION is 1 (cfg_env_catch2.h),
* <catch2/catch_version_macros.hpp>.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/env/catch2/env_catch2.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.12
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  HEADER AVAILABILITY
    -------------------
    1.  Public headers
         1.  D_ENV_CATCH2_HAS_V3_HEADER
         2.  D_ENV_CATCH2_HAS_V2_HEADER
         3.  D_ENV_CATCH2_HAS_VERSION_HEADER
         4.  D_ENV_CATCH2_HAS_HEADER
2.  INCLUSION STATE
    ---------------
    1.  Read before this header
         1.  D_ENV_CATCH2_INCLUDED
3.  VERSION
    -------
    1.  Version probe
         1.  <catch2/catch_version_macros.hpp>
    2.  Version components
         1.  D_ENV_CATCH2_VERSION_MAJOR
         2.  D_ENV_CATCH2_VERSION_MINOR
         3.  D_ENV_CATCH2_VERSION_PATCH
    3.  Encoded version
         1.  D_ENV_CATCH2_VERSION
         2.  D_ENV_CATCH2_VERSION_KNOWN
         3.  D_ENV_CATCH2_VERSION_AT_LEAST
    4.  Release line
         1.  D_ENV_CATCH2_LINE
4.  CAPABILITIES
    ------------
    1.  The v3 line's optional parts
         1.  D_ENV_CATCH2_HAS_BENCHMARK
         2.  D_ENV_CATCH2_HAS_MATCHERS
         3.  D_ENV_CATCH2_HAS_GENERATORS
5.  LANGUAGE
    --------
    1.  Language requirement
         1.  D_ENV_CATCH2_CPP_LEVEL
         2.  D_ENV_CATCH2_LANG_OK
6.  AVAILABILITY SUMMARY
    --------------------
    1.  Rolled-up availability
         1.  D_ENV_CATCH2_AVAILABLE
*/

#ifndef DJINTERP_ENV_TEST_CATCH2_ENV_CATCH2_H
#define DJINTERP_ENV_TEST_CATCH2_ENV_CATCH2_H 1

// djinterp
#include "../env_test.h"  // D_ENV_TEST_HAS_INCLUDE, D_ENV_TEST_VERSION_*
#include "../../config/env/catch2/cfg_env_catch2.h"  // D_CFG_ENV_CATCH2_*


//==============================================================================
// 1.  HEADER AVAILABILITY
//==============================================================================

// 1.1    Public headers
//------------------------------------------------------------------------------
// 1.1.1
// D_ENV_CATCH2_HAS_V3_HEADER
//   feature: detect if the v3 line's test-macro header
// <catch2/catch_test_macros.hpp> is includable.
#ifndef D_ENV_CATCH2_HAS_V3_HEADER
    #if D_ENV_TEST_HAS_INCLUDE(<catch2/catch_test_macros.hpp>)
        #define D_ENV_CATCH2_HAS_V3_HEADER 1
    #else
        #define D_ENV_CATCH2_HAS_V3_HEADER 0
    #endif
#endif  // D_ENV_CATCH2_HAS_V3_HEADER

// 1.1.2
// D_ENV_CATCH2_HAS_V2_HEADER
//   feature: detect if the v2 line's single header is includable, as
// <catch2/catch.hpp> (where v2's install puts it) or <catch.hpp> (where a
// project that vendors it usually does).
#ifndef D_ENV_CATCH2_HAS_V2_HEADER
    #if ( (D_ENV_TEST_HAS_INCLUDE(<catch2/catch.hpp>)) ||                      \
          (D_ENV_TEST_HAS_INCLUDE(<catch.hpp>)) )
        #define D_ENV_CATCH2_HAS_V2_HEADER 1
    #else
        #define D_ENV_CATCH2_HAS_V2_HEADER 0
    #endif
#endif  // D_ENV_CATCH2_HAS_V2_HEADER

// 1.1.3
// D_ENV_CATCH2_HAS_VERSION_HEADER
//   feature: detect if the v3 line's version header
// <catch2/catch_version_macros.hpp> is includable (it carries only the
// CATCH_VERSION_* macros).
#ifndef D_ENV_CATCH2_HAS_VERSION_HEADER
    #if D_ENV_TEST_HAS_INCLUDE(<catch2/catch_version_macros.hpp>)
        #define D_ENV_CATCH2_HAS_VERSION_HEADER 1
    #else
        #define D_ENV_CATCH2_HAS_VERSION_HEADER 0
    #endif
#endif  // D_ENV_CATCH2_HAS_VERSION_HEADER

// 1.1.4
// D_ENV_CATCH2_HAS_HEADER
//   feature: 1 when either line's header is includable.
#ifndef D_ENV_CATCH2_HAS_HEADER
    #if ( (D_ENV_CATCH2_HAS_V3_HEADER) ||                                      \
          (D_ENV_CATCH2_HAS_V2_HEADER) )
        #define D_ENV_CATCH2_HAS_HEADER 1
    #else
        #define D_ENV_CATCH2_HAS_HEADER 0
    #endif
#endif  // D_ENV_CATCH2_HAS_HEADER


//==============================================================================
// 2.  INCLUSION STATE
//==============================================================================
// read from the headers' include guards when this header is first read: it
// says what was included before it, so include Catch2 first for it to mean
// anything.

// 2.1    Read before this header
//------------------------------------------------------------------------------
// 2.1.1
// D_ENV_CATCH2_INCLUDED
//   feature: 1 when the v3 line's <catch2/catch_test_macros.hpp> (which
// <catch2/catch_all.hpp> includes) or the v2 line's single header was read
// before this header.
#ifndef D_ENV_CATCH2_INCLUDED
    #if ( defined(CATCH_TEST_MACROS_HPP_INCLUDED) ||                           \
          defined(TWOBLUECUBES_SINGLE_INCLUDE_CATCH_HPP_INCLUDED) )
        #define D_ENV_CATCH2_INCLUDED 1
    #else
        #define D_ENV_CATCH2_INCLUDED 0
    #endif
#endif  // D_ENV_CATCH2_INCLUDED


//==============================================================================
// 3.  VERSION
//==============================================================================
// both lines define CATCH_VERSION_MAJOR, _MINOR and _PATCH: v3 in a header of
// its own, which this one reads, and v2 in its single header, which it reads
// only when that was included first. Otherwise the version reads 0, unknown.

// 3.1    Version probe
//------------------------------------------------------------------------------
// 3.1.1
// <catch2/catch_version_macros.hpp>
//   include: included when D_CFG_ENV_CATCH2_PROBE_VERSION, cfg_env_catch2.h's
// switch, is 1, the header exists, and no Catch2 version is defined yet (a v2
// single header read first defines one, which v3's would redefine). It
// defines only the version macros, and brings in no declarations.
#if ( (D_CFG_ENV_CATCH2_PROBE_VERSION)   &&                                    \
      (D_ENV_CATCH2_HAS_VERSION_HEADER)  &&                                    \
      !defined(CATCH_VERSION_MAJOR) )
    // Catch2
    #include <catch2/catch_version_macros.hpp>  // CATCH_VERSION_*
#endif

// 3.2    Version components
//------------------------------------------------------------------------------
// 3.2.1
// D_ENV_CATCH2_VERSION_MAJOR
//   feature: the major component of the version, or 0 when unknown.
#ifndef D_ENV_CATCH2_VERSION_MAJOR
    #ifdef CATCH_VERSION_MAJOR
        #define D_ENV_CATCH2_VERSION_MAJOR CATCH_VERSION_MAJOR
    #else
        #define D_ENV_CATCH2_VERSION_MAJOR 0
    #endif  // CATCH_VERSION_MAJOR
#endif  // D_ENV_CATCH2_VERSION_MAJOR

// 3.2.2
// D_ENV_CATCH2_VERSION_MINOR
//   feature: the minor component of the version, or 0 when unknown.
#ifndef D_ENV_CATCH2_VERSION_MINOR
    #ifdef CATCH_VERSION_MINOR
        #define D_ENV_CATCH2_VERSION_MINOR CATCH_VERSION_MINOR
    #else
        #define D_ENV_CATCH2_VERSION_MINOR 0
    #endif  // CATCH_VERSION_MINOR
#endif  // D_ENV_CATCH2_VERSION_MINOR

// 3.2.3
// D_ENV_CATCH2_VERSION_PATCH
//   feature: the patch component of the version, or 0 when unknown.
#ifndef D_ENV_CATCH2_VERSION_PATCH
    #ifdef CATCH_VERSION_PATCH
        #define D_ENV_CATCH2_VERSION_PATCH CATCH_VERSION_PATCH
    #else
        #define D_ENV_CATCH2_VERSION_PATCH 0
    #endif  // CATCH_VERSION_PATCH
#endif  // D_ENV_CATCH2_VERSION_PATCH

// 3.3    Encoded version
//------------------------------------------------------------------------------
// 3.3.1
// D_ENV_CATCH2_VERSION
//   feature: the version in env_test.h's encoding, or 0 when unknown.
#ifndef D_ENV_CATCH2_VERSION
    #define D_ENV_CATCH2_VERSION                                               \
        D_ENV_TEST_VERSION_ENCODE(D_ENV_CATCH2_VERSION_MAJOR,                  \
                                  D_ENV_CATCH2_VERSION_MINOR,                  \
                                  D_ENV_CATCH2_VERSION_PATCH)
#endif  // D_ENV_CATCH2_VERSION

// 3.3.2
// D_ENV_CATCH2_VERSION_KNOWN
//   feature: 1 when the version is known, 0 when it reads 0.
#ifndef D_ENV_CATCH2_VERSION_KNOWN
    #if D_ENV_CATCH2_VERSION
        #define D_ENV_CATCH2_VERSION_KNOWN 1
    #else
        #define D_ENV_CATCH2_VERSION_KNOWN 0
    #endif
#endif  // D_ENV_CATCH2_VERSION_KNOWN

// 3.3.3
// D_ENV_CATCH2_VERSION_AT_LEAST
//   macro: evaluates to 1 if the version is at least major.minor.patch; false
// when the version is unknown.
#ifndef D_ENV_CATCH2_VERSION_AT_LEAST
    #define D_ENV_CATCH2_VERSION_AT_LEAST(major, minor, patch)                 \
        D_ENV_TEST_VERSION_AT_LEAST(D_ENV_CATCH2_VERSION, major, minor, patch)
#endif  // D_ENV_CATCH2_VERSION_AT_LEAST

// 3.4    Release line
//------------------------------------------------------------------------------
// 3.4.1
// D_ENV_CATCH2_LINE
//   feature: the release line, 3 or 2: the version's major where it is known,
// otherwise the line whose header is present (v3 first); 0 when neither is.
#ifndef D_ENV_CATCH2_LINE
    #if D_ENV_CATCH2_VERSION_KNOWN
        #define D_ENV_CATCH2_LINE D_ENV_CATCH2_VERSION_MAJOR
    #elif D_ENV_CATCH2_HAS_V3_HEADER
        #define D_ENV_CATCH2_LINE 3
    #elif D_ENV_CATCH2_HAS_V2_HEADER
        #define D_ENV_CATCH2_LINE 2
    #else
        #define D_ENV_CATCH2_LINE 0
    #endif
#endif  // D_ENV_CATCH2_LINE


//==============================================================================
// 4.  CAPABILITIES
//==============================================================================
// the v3 line ships its optional parts as headers of their own; v2 keeps them
// in its single header, behind CATCH_CONFIG_* switches, so these read 0 for
// v2 and say nothing about it.

// 4.1    The v3 line's optional parts
//------------------------------------------------------------------------------
// 4.1.1
// D_ENV_CATCH2_HAS_BENCHMARK
//   feature: detect if <catch2/benchmark/catch_benchmark.hpp>, the
// micro-benchmarking support, is includable.
#ifndef D_ENV_CATCH2_HAS_BENCHMARK
    #if D_ENV_TEST_HAS_INCLUDE(<catch2/benchmark/catch_benchmark.hpp>)
        #define D_ENV_CATCH2_HAS_BENCHMARK 1
    #else
        #define D_ENV_CATCH2_HAS_BENCHMARK 0
    #endif
#endif  // D_ENV_CATCH2_HAS_BENCHMARK

// 4.1.2
// D_ENV_CATCH2_HAS_MATCHERS
//   feature: detect if <catch2/matchers/catch_matchers.hpp>, the matcher
// framework, is includable.
#ifndef D_ENV_CATCH2_HAS_MATCHERS
    #if D_ENV_TEST_HAS_INCLUDE(<catch2/matchers/catch_matchers.hpp>)
        #define D_ENV_CATCH2_HAS_MATCHERS 1
    #else
        #define D_ENV_CATCH2_HAS_MATCHERS 0
    #endif
#endif  // D_ENV_CATCH2_HAS_MATCHERS

// 4.1.3
// D_ENV_CATCH2_HAS_GENERATORS
//   feature: detect if <catch2/generators/catch_generators.hpp>, the data
// generators behind GENERATE, is includable.
#ifndef D_ENV_CATCH2_HAS_GENERATORS
    #if D_ENV_TEST_HAS_INCLUDE(<catch2/generators/catch_generators.hpp>)
        #define D_ENV_CATCH2_HAS_GENERATORS 1
    #else
        #define D_ENV_CATCH2_HAS_GENERATORS 0
    #endif
#endif  // D_ENV_CATCH2_HAS_GENERATORS


//==============================================================================
// 5.  LANGUAGE
//==============================================================================

// 5.1    Language requirement
//------------------------------------------------------------------------------
// 5.1.1
// D_ENV_CATCH2_CPP_LEVEL
//   feature: the C++ level the line needs, as its year's last two digits: 11
// for v2, 14 for v3 and for no line found.
#ifndef D_ENV_CATCH2_CPP_LEVEL
    #if D_ENV_CATCH2_LINE == 2
        #define D_ENV_CATCH2_CPP_LEVEL 11
    #else
        #define D_ENV_CATCH2_CPP_LEVEL 14
    #endif
#endif  // D_ENV_CATCH2_CPP_LEVEL

// 5.1.2
// D_ENV_CATCH2_LANG_OK
//   feature: 1 when this translation unit is C++ at D_ENV_CATCH2_CPP_LEVEL or
// later, 0 otherwise (and always 0 in C).
#ifndef D_ENV_CATCH2_LANG_OK
    #if ( ( (D_ENV_CATCH2_CPP_LEVEL == 14) &&                                  \
            (D_ENV_LANG_IS_CPP14_OR_HIGHER) ) ||                               \
          ( (D_ENV_CATCH2_CPP_LEVEL == 11) &&                                  \
            (D_ENV_LANG_IS_CPP11_OR_HIGHER) ) )
        #define D_ENV_CATCH2_LANG_OK 1
    #else
        #define D_ENV_CATCH2_LANG_OK 0
    #endif
#endif  // D_ENV_CATCH2_LANG_OK


//==============================================================================
// 6.  AVAILABILITY SUMMARY
//==============================================================================

// 6.1    Rolled-up availability
//------------------------------------------------------------------------------
// 6.1.1
// D_ENV_CATCH2_AVAILABLE
//   feature: 1 when Catch2 can be used here: a line's header is present AND
// this translation unit's language takes it (D_ENV_CATCH2_LANG_OK).
#ifndef D_ENV_CATCH2_AVAILABLE
    #if ( (D_ENV_CATCH2_HAS_HEADER) &&                                         \
          (D_ENV_CATCH2_LANG_OK) )
        #define D_ENV_CATCH2_AVAILABLE 1
    #else
        #define D_ENV_CATCH2_AVAILABLE 0
    #endif
#endif  // D_ENV_CATCH2_AVAILABLE


#endif  // DJINTERP_ENV_TEST_CATCH2_ENV_CATCH2_H
