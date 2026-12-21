/*******************************************************************************
* djinterp [env]                                                env_boost_test.h
*
* djinterp Boost.Test environment detection.
*   The single home for compile-time detection tied to Boost.Test, expressed
* through the D_ENV_BOOST_TEST_* interface:
*     - header availability (<boost/test/unit_test.hpp>, and Boost's
*       <boost/version.hpp>)                                               [1]
*     - whether Boost.Test was read before this header                     [2]
*     - the version, Boost's, from <boost/version.hpp>                     [3]
*     - the header-only variant and data-driven test cases                 [4]
*     - the C++ level it needs                                             [5]
*     - a rolled-up availability gate, D_ENV_BOOST_TEST_AVAILABLE          [6]
*   Boost.Test is versioned with Boost, so its version is BOOST_VERSION,
* major * 100000 + minor * 100 + patch, decomposed. It still takes C++03.
*   The header is found, not linked: whether the compiled Boost.Test library
* was built for this toolchain is the build's question, not this header's;
* the header-only variant (D_ENV_BOOST_TEST_HAS_HEADER_ONLY) needs none.
*   Every flag is #ifndef-guarded, so a project may pre-define any
* D_ENV_BOOST_TEST_* macro to override detection.
*   It requires env_test.h, for D_ENV_TEST_HAS_INCLUDE and the version
* encoding, and includes it itself. It is an opt-in module and may be included
* directly.
*
* HOW TO USE
* ----------
*   Nothing to call: include it, or env_test_frameworks.h, and read its flags
* with #if. D_ENV_BOOST_TEST_AVAILABLE says whether Boost.Test's header is
* present and this translation unit can take it.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   Define any flag before this header is read, with -D or in a prefix header,
* and it is taken as given; otherwise each is detected from Boost.Test's
* headers and, where D_CFG_ENV_BOOST_TEST_PROBE_VERSION is 1
* (cfg_env_boost_test.h), <boost/version.hpp>.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/env/boost_test/env_boost_test.h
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
         1.  D_ENV_BOOST_TEST_HAS_HEADER
         2.  D_ENV_BOOST_TEST_HAS_VERSION_HEADER
2.  INCLUSION STATE
    ---------------
    1.  Read before this header
         1.  D_ENV_BOOST_TEST_INCLUDED
3.  VERSION
    -------
    1.  Version probe
         1.  <boost/version.hpp>
    2.  Version components
         1.  D_ENV_BOOST_TEST_VERSION_MAJOR
         2.  D_ENV_BOOST_TEST_VERSION_MINOR
         3.  D_ENV_BOOST_TEST_VERSION_PATCH
    3.  Encoded version
         1.  D_ENV_BOOST_TEST_VERSION
         2.  D_ENV_BOOST_TEST_VERSION_KNOWN
         3.  D_ENV_BOOST_TEST_VERSION_AT_LEAST
4.  CAPABILITIES
    ------------
    1.  Variants and extensions
         1.  D_ENV_BOOST_TEST_HAS_HEADER_ONLY
         2.  D_ENV_BOOST_TEST_HAS_DATA
5.  LANGUAGE
    --------
    1.  Language requirement
         1.  D_ENV_BOOST_TEST_CPP_LEVEL
         2.  D_ENV_BOOST_TEST_LANG_OK
6.  AVAILABILITY SUMMARY
    --------------------
    1.  Rolled-up availability
         1.  D_ENV_BOOST_TEST_AVAILABLE
*/

#ifndef DJINTERP_ENV_TEST_BOOST_TEST_ENV_BOOST_TEST_H
#define DJINTERP_ENV_TEST_BOOST_TEST_ENV_BOOST_TEST_H 1

// djinterp
#include "../env_test.h"  // D_ENV_TEST_HAS_INCLUDE, D_ENV_TEST_VERSION_*
#include "../../config/env/boost_test/cfg_env_boost_test.h"  // switch


//==============================================================================
// 1.  HEADER AVAILABILITY
//==============================================================================

// 1.1    Public headers
//------------------------------------------------------------------------------
// 1.1.1
// D_ENV_BOOST_TEST_HAS_HEADER
//   feature: detect if Boost.Test's public header <boost/test/unit_test.hpp>
// is includable.
#ifndef D_ENV_BOOST_TEST_HAS_HEADER
    #if D_ENV_TEST_HAS_INCLUDE(<boost/test/unit_test.hpp>)
        #define D_ENV_BOOST_TEST_HAS_HEADER 1
    #else
        #define D_ENV_BOOST_TEST_HAS_HEADER 0
    #endif
#endif  // D_ENV_BOOST_TEST_HAS_HEADER

// 1.1.2
// D_ENV_BOOST_TEST_HAS_VERSION_HEADER
//   feature: detect if Boost's version header <boost/version.hpp> is
// includable (it carries only BOOST_VERSION and BOOST_LIB_VERSION).
#ifndef D_ENV_BOOST_TEST_HAS_VERSION_HEADER
    #if D_ENV_TEST_HAS_INCLUDE(<boost/version.hpp>)
        #define D_ENV_BOOST_TEST_HAS_VERSION_HEADER 1
    #else
        #define D_ENV_BOOST_TEST_HAS_VERSION_HEADER 0
    #endif
#endif  // D_ENV_BOOST_TEST_HAS_VERSION_HEADER


//==============================================================================
// 2.  INCLUSION STATE
//==============================================================================
// read from the headers' include guards when this header is first read: it
// says what was included before it, so include Boost.Test first for it to
// mean anything.

// 2.1    Read before this header
//------------------------------------------------------------------------------
// 2.1.1
// D_ENV_BOOST_TEST_INCLUDED
//   feature: 1 when <boost/test/unit_test.hpp>, or the header-only variant
// <boost/test/included/unit_test.hpp>, was read before this header.
#ifndef D_ENV_BOOST_TEST_INCLUDED
    #if ( defined(BOOST_TEST_UNIT_TEST_HPP_071894GER) ||                       \
          defined(BOOST_INCLUDED_UNIT_TEST_FRAMEWORK_HPP_071894GER) )
        #define D_ENV_BOOST_TEST_INCLUDED 1
    #else
        #define D_ENV_BOOST_TEST_INCLUDED 0
    #endif
#endif  // D_ENV_BOOST_TEST_INCLUDED


//==============================================================================
// 3.  VERSION
//==============================================================================
// Boost packs its version into BOOST_VERSION as major * 100000 + minor * 100
// + patch. When the version header is present it is included and the number
// decomposed; otherwise the version reads 0, unknown, unless a Boost header
// was read first.

// 3.1    Version probe
//------------------------------------------------------------------------------
// 3.1.1
// <boost/version.hpp>
//   include: included when D_CFG_ENV_BOOST_TEST_PROBE_VERSION,
// cfg_env_boost_test.h's switch, is 1 and the header exists. It defines only
// the version macros, and brings in no declarations.
#if ( (D_CFG_ENV_BOOST_TEST_PROBE_VERSION) &&                                  \
      (D_ENV_BOOST_TEST_HAS_VERSION_HEADER) )
    // Boost
    #include <boost/version.hpp>  // BOOST_VERSION
#endif

// 3.2    Version components
//------------------------------------------------------------------------------
// 3.2.1
// D_ENV_BOOST_TEST_VERSION_MAJOR
//   feature: the major component of Boost's version, or 0 when unknown.
#ifndef D_ENV_BOOST_TEST_VERSION_MAJOR
    #ifdef BOOST_VERSION
        #define D_ENV_BOOST_TEST_VERSION_MAJOR (BOOST_VERSION / 100000)
    #else
        #define D_ENV_BOOST_TEST_VERSION_MAJOR 0
    #endif  // BOOST_VERSION
#endif  // D_ENV_BOOST_TEST_VERSION_MAJOR

// 3.2.2
// D_ENV_BOOST_TEST_VERSION_MINOR
//   feature: the minor component of Boost's version, or 0 when unknown.
#ifndef D_ENV_BOOST_TEST_VERSION_MINOR
    #ifdef BOOST_VERSION
        #define D_ENV_BOOST_TEST_VERSION_MINOR ((BOOST_VERSION / 100) % 1000)
    #else
        #define D_ENV_BOOST_TEST_VERSION_MINOR 0
    #endif  // BOOST_VERSION
#endif  // D_ENV_BOOST_TEST_VERSION_MINOR

// 3.2.3
// D_ENV_BOOST_TEST_VERSION_PATCH
//   feature: the patch component of Boost's version, or 0 when unknown.
#ifndef D_ENV_BOOST_TEST_VERSION_PATCH
    #ifdef BOOST_VERSION
        #define D_ENV_BOOST_TEST_VERSION_PATCH (BOOST_VERSION % 100)
    #else
        #define D_ENV_BOOST_TEST_VERSION_PATCH 0
    #endif  // BOOST_VERSION
#endif  // D_ENV_BOOST_TEST_VERSION_PATCH

// 3.3    Encoded version
//------------------------------------------------------------------------------
// 3.3.1
// D_ENV_BOOST_TEST_VERSION
//   feature: the version in env_test.h's encoding, or 0 when unknown.
#ifndef D_ENV_BOOST_TEST_VERSION
    #define D_ENV_BOOST_TEST_VERSION                                           \
        D_ENV_TEST_VERSION_ENCODE(D_ENV_BOOST_TEST_VERSION_MAJOR,              \
                                  D_ENV_BOOST_TEST_VERSION_MINOR,              \
                                  D_ENV_BOOST_TEST_VERSION_PATCH)
#endif  // D_ENV_BOOST_TEST_VERSION

// 3.3.2
// D_ENV_BOOST_TEST_VERSION_KNOWN
//   feature: 1 when the version is known, 0 when it reads 0.
#ifndef D_ENV_BOOST_TEST_VERSION_KNOWN
    #if D_ENV_BOOST_TEST_VERSION
        #define D_ENV_BOOST_TEST_VERSION_KNOWN 1
    #else
        #define D_ENV_BOOST_TEST_VERSION_KNOWN 0
    #endif
#endif  // D_ENV_BOOST_TEST_VERSION_KNOWN

// 3.3.3
// D_ENV_BOOST_TEST_VERSION_AT_LEAST
//   macro: evaluates to 1 if the version is at least major.minor.patch; false
// when the version is unknown.
#ifndef D_ENV_BOOST_TEST_VERSION_AT_LEAST
    #define D_ENV_BOOST_TEST_VERSION_AT_LEAST(major, minor, patch)             \
        D_ENV_TEST_VERSION_AT_LEAST(D_ENV_BOOST_TEST_VERSION,                  \
                                    major,                                     \
                                    minor,                                     \
                                    patch)
#endif  // D_ENV_BOOST_TEST_VERSION_AT_LEAST


//==============================================================================
// 4.  CAPABILITIES
//==============================================================================

// 4.1    Variants and extensions
//------------------------------------------------------------------------------
// 4.1.1
// D_ENV_BOOST_TEST_HAS_HEADER_ONLY
//   feature: detect if the header-only variant
// <boost/test/included/unit_test.hpp> is includable; with it a test program
// needs no compiled Boost.Test library.
#ifndef D_ENV_BOOST_TEST_HAS_HEADER_ONLY
    #if D_ENV_TEST_HAS_INCLUDE(<boost/test/included/unit_test.hpp>)
        #define D_ENV_BOOST_TEST_HAS_HEADER_ONLY 1
    #else
        #define D_ENV_BOOST_TEST_HAS_HEADER_ONLY 0
    #endif
#endif  // D_ENV_BOOST_TEST_HAS_HEADER_ONLY

// 4.1.2
// D_ENV_BOOST_TEST_HAS_DATA
//   feature: detect if <boost/test/data/test_case.hpp>, the data-driven test
// cases (BOOST_DATA_TEST_CASE), is includable.
#ifndef D_ENV_BOOST_TEST_HAS_DATA
    #if D_ENV_TEST_HAS_INCLUDE(<boost/test/data/test_case.hpp>)
        #define D_ENV_BOOST_TEST_HAS_DATA 1
    #else
        #define D_ENV_BOOST_TEST_HAS_DATA 0
    #endif
#endif  // D_ENV_BOOST_TEST_HAS_DATA


//==============================================================================
// 5.  LANGUAGE
//==============================================================================

// 5.1    Language requirement
//------------------------------------------------------------------------------
// 5.1.1
// D_ENV_BOOST_TEST_CPP_LEVEL
//   feature: the C++ level Boost.Test needs, as its year's last two digits:
// 98, as it still takes C++03.
#ifndef D_ENV_BOOST_TEST_CPP_LEVEL
    #define D_ENV_BOOST_TEST_CPP_LEVEL 98
#endif  // D_ENV_BOOST_TEST_CPP_LEVEL

// 5.1.2
// D_ENV_BOOST_TEST_LANG_OK
//   feature: 1 when this translation unit is C++, 0 otherwise.
#ifndef D_ENV_BOOST_TEST_LANG_OK
    #if D_ENV_LANG_USING_CPP
        #define D_ENV_BOOST_TEST_LANG_OK 1
    #else
        #define D_ENV_BOOST_TEST_LANG_OK 0
    #endif
#endif  // D_ENV_BOOST_TEST_LANG_OK


//==============================================================================
// 6.  AVAILABILITY SUMMARY
//==============================================================================

// 6.1    Rolled-up availability
//------------------------------------------------------------------------------
// 6.1.1
// D_ENV_BOOST_TEST_AVAILABLE
//   feature: 1 when Boost.Test can be used here: its header is present AND
// this translation unit's language takes it (D_ENV_BOOST_TEST_LANG_OK).
#ifndef D_ENV_BOOST_TEST_AVAILABLE
    #if ( (D_ENV_BOOST_TEST_HAS_HEADER) &&                                     \
          (D_ENV_BOOST_TEST_LANG_OK) )
        #define D_ENV_BOOST_TEST_AVAILABLE 1
    #else
        #define D_ENV_BOOST_TEST_AVAILABLE 0
    #endif
#endif  // D_ENV_BOOST_TEST_AVAILABLE


#endif  // DJINTERP_ENV_TEST_BOOST_TEST_ENV_BOOST_TEST_H
