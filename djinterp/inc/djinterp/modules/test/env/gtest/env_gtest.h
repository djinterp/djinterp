/*******************************************************************************
* djinterp [env]                                                     env_gtest.h
*
* djinterp GoogleTest environment detection.
*   The single home for compile-time detection tied to GoogleTest and its
* mocking half, GoogleMock, expressed through the D_ENV_GTEST_* interface:
*     - header availability (<gtest/gtest.h>, <gmock/gmock.h>)             [1]
*     - whether either was read before this header                         [2]
*     - the version, which GoogleTest does not publish                     [3]
*     - the C++ level the version needs                                    [4]
*     - rolled-up availability gates, D_ENV_GTEST_AVAILABLE and
*       D_ENV_GTEST_GMOCK_AVAILABLE                                        [5]
*   GoogleTest defines no version macro, so the version reads 0, unknown,
* unless a build pre-defines it, from CMake's GTest_VERSION for instance. With
* it known, the C++ level follows it (C++17 from 1.17, C++14 from 1.13, C++11
* before); without it, the level is C++14, every release's since 1.13, and a
* C++14 build against 1.17 or later passes the test it then fails to compile.
*   The header is found, not linked: whether libgtest and libgmock were built
* for this toolchain is the build's question, not this header's.
*   Every flag is #ifndef-guarded, so a project may pre-define any
* D_ENV_GTEST_* macro to override detection.
*   It requires env_test.h, for D_ENV_TEST_HAS_INCLUDE and the version
* encoding, and includes it itself. It is an opt-in module and may be included
* directly.
*
* HOW TO USE
* ----------
*   Nothing to call: include it, or env_test_frameworks.h, and read its flags
* with #if. D_ENV_GTEST_AVAILABLE says whether GoogleTest's header is present
* and this translation unit can take it; D_ENV_GTEST_INCLUDED, whether it was
* read first.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   Define any flag before this header is read, with -D or in a prefix header,
* and it is taken as given: D_ENV_GTEST_VERSION_MAJOR, _MINOR and _PATCH
* above all. It has no D_CFG_ knob, as there is no version header to probe.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/env/gtest/env_gtest.h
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
         1.  D_ENV_GTEST_HAS_HEADER
         2.  D_ENV_GTEST_HAS_GMOCK_HEADER
2.  INCLUSION STATE
    ---------------
    1.  Read before this header
         1.  D_ENV_GTEST_INCLUDED
         2.  D_ENV_GTEST_GMOCK_INCLUDED
3.  VERSION
    -------
    1.  Version components
         1.  D_ENV_GTEST_VERSION_MAJOR
         2.  D_ENV_GTEST_VERSION_MINOR
         3.  D_ENV_GTEST_VERSION_PATCH
    2.  Encoded version
         1.  D_ENV_GTEST_VERSION
         2.  D_ENV_GTEST_VERSION_KNOWN
         3.  D_ENV_GTEST_VERSION_AT_LEAST
4.  LANGUAGE
    --------
    1.  Language requirement
         1.  D_ENV_GTEST_CPP_LEVEL
         2.  D_ENV_GTEST_LANG_OK
5.  AVAILABILITY SUMMARY
    --------------------
    1.  Rolled-up availability
         1.  D_ENV_GTEST_AVAILABLE
         2.  D_ENV_GTEST_GMOCK_AVAILABLE
*/

#ifndef DJINTERP_ENV_TEST_GTEST_ENV_GTEST_H
#define DJINTERP_ENV_TEST_GTEST_ENV_GTEST_H 1

// djinterp
#include "../env_test.h"  // D_ENV_TEST_HAS_INCLUDE, D_ENV_TEST_VERSION_*


//==============================================================================
// 1.  HEADER AVAILABILITY
//==============================================================================

// 1.1    Public headers
//------------------------------------------------------------------------------
// 1.1.1
// D_ENV_GTEST_HAS_HEADER
//   feature: detect if GoogleTest's public header <gtest/gtest.h> is
// includable.
#ifndef D_ENV_GTEST_HAS_HEADER
    #if D_ENV_TEST_HAS_INCLUDE(<gtest/gtest.h>)
        #define D_ENV_GTEST_HAS_HEADER 1
    #else
        #define D_ENV_GTEST_HAS_HEADER 0
    #endif
#endif  // D_ENV_GTEST_HAS_HEADER

// 1.1.2
// D_ENV_GTEST_HAS_GMOCK_HEADER
//   feature: detect if GoogleMock's public header <gmock/gmock.h> is
// includable.
#ifndef D_ENV_GTEST_HAS_GMOCK_HEADER
    #if D_ENV_TEST_HAS_INCLUDE(<gmock/gmock.h>)
        #define D_ENV_GTEST_HAS_GMOCK_HEADER 1
    #else
        #define D_ENV_GTEST_HAS_GMOCK_HEADER 0
    #endif
#endif  // D_ENV_GTEST_HAS_GMOCK_HEADER


//==============================================================================
// 2.  INCLUSION STATE
//==============================================================================
// read from the headers' include guards when this header is first read: it
// says what was included before it, so include GoogleTest first for these to
// mean anything. Release 1.11.0 renamed both guards; either spelling counts.

// 2.1    Read before this header
//------------------------------------------------------------------------------
// 2.1.1
// D_ENV_GTEST_INCLUDED
//   feature: 1 when <gtest/gtest.h> was read before this header.
#ifndef D_ENV_GTEST_INCLUDED
    #if ( defined(GOOGLETEST_INCLUDE_GTEST_GTEST_H_) ||                        \
          defined(GTEST_INCLUDE_GTEST_GTEST_H_) )
        #define D_ENV_GTEST_INCLUDED 1
    #else
        #define D_ENV_GTEST_INCLUDED 0
    #endif
#endif  // D_ENV_GTEST_INCLUDED

// 2.1.2
// D_ENV_GTEST_GMOCK_INCLUDED
//   feature: 1 when <gmock/gmock.h> was read before this header.
#ifndef D_ENV_GTEST_GMOCK_INCLUDED
    #if ( defined(GOOGLEMOCK_INCLUDE_GMOCK_GMOCK_H_) ||                        \
          defined(GMOCK_INCLUDE_GMOCK_GMOCK_H_) )
        #define D_ENV_GTEST_GMOCK_INCLUDED 1
    #else
        #define D_ENV_GTEST_GMOCK_INCLUDED 0
    #endif
#endif  // D_ENV_GTEST_GMOCK_INCLUDED


//==============================================================================
// 3.  VERSION
//==============================================================================
// GoogleTest publishes no version macro, so each component reads 0, unknown,
// unless the build pre-defines it.

// 3.1    Version components
//------------------------------------------------------------------------------
// 3.1.1
// D_ENV_GTEST_VERSION_MAJOR
//   feature: the major component of the version, or 0 when unknown.
#ifndef D_ENV_GTEST_VERSION_MAJOR
    #define D_ENV_GTEST_VERSION_MAJOR 0
#endif  // D_ENV_GTEST_VERSION_MAJOR

// 3.1.2
// D_ENV_GTEST_VERSION_MINOR
//   feature: the minor component of the version, or 0 when unknown.
#ifndef D_ENV_GTEST_VERSION_MINOR
    #define D_ENV_GTEST_VERSION_MINOR 0
#endif  // D_ENV_GTEST_VERSION_MINOR

// 3.1.3
// D_ENV_GTEST_VERSION_PATCH
//   feature: the patch component of the version, or 0 when unknown.
#ifndef D_ENV_GTEST_VERSION_PATCH
    #define D_ENV_GTEST_VERSION_PATCH 0
#endif  // D_ENV_GTEST_VERSION_PATCH

// 3.2    Encoded version
//------------------------------------------------------------------------------
// 3.2.1
// D_ENV_GTEST_VERSION
//   feature: the version in env_test.h's encoding, or 0 when unknown.
#ifndef D_ENV_GTEST_VERSION
    #define D_ENV_GTEST_VERSION                                                \
        D_ENV_TEST_VERSION_ENCODE(D_ENV_GTEST_VERSION_MAJOR,                   \
                                  D_ENV_GTEST_VERSION_MINOR,                   \
                                  D_ENV_GTEST_VERSION_PATCH)
#endif  // D_ENV_GTEST_VERSION

// 3.2.2
// D_ENV_GTEST_VERSION_KNOWN
//   feature: 1 when the version is known, 0 when it reads 0.
#ifndef D_ENV_GTEST_VERSION_KNOWN
    #if D_ENV_GTEST_VERSION
        #define D_ENV_GTEST_VERSION_KNOWN 1
    #else
        #define D_ENV_GTEST_VERSION_KNOWN 0
    #endif
#endif  // D_ENV_GTEST_VERSION_KNOWN

// 3.2.3
// D_ENV_GTEST_VERSION_AT_LEAST
//   macro: evaluates to 1 if the version is at least major.minor.patch; false
// when the version is unknown.
#ifndef D_ENV_GTEST_VERSION_AT_LEAST
    #define D_ENV_GTEST_VERSION_AT_LEAST(major, minor, patch)                  \
        D_ENV_TEST_VERSION_AT_LEAST(D_ENV_GTEST_VERSION, major, minor, patch)
#endif  // D_ENV_GTEST_VERSION_AT_LEAST


//==============================================================================
// 4.  LANGUAGE
//==============================================================================

// 4.1    Language requirement
//------------------------------------------------------------------------------
// 4.1.1
// D_ENV_GTEST_CPP_LEVEL
//   feature: the C++ level the version needs, as its year's last two digits:
// 17 from 1.17.0, 14 from 1.13.0, 11 before; with the version unknown, 14, the
// level of every release since 1.13.0.
#ifndef D_ENV_GTEST_CPP_LEVEL
    #if D_ENV_GTEST_VERSION_AT_LEAST(1, 17, 0)
        #define D_ENV_GTEST_CPP_LEVEL 17
    #elif ( (D_ENV_GTEST_VERSION_AT_LEAST(1, 13, 0)) ||                        \
            (!D_ENV_GTEST_VERSION_KNOWN) )
        #define D_ENV_GTEST_CPP_LEVEL 14
    #else
        #define D_ENV_GTEST_CPP_LEVEL 11
    #endif
#endif  // D_ENV_GTEST_CPP_LEVEL

// 4.1.2
// D_ENV_GTEST_LANG_OK
//   feature: 1 when this translation unit is C++ at D_ENV_GTEST_CPP_LEVEL or
// later, 0 otherwise (and always 0 in C).
#ifndef D_ENV_GTEST_LANG_OK
    #if ( ( (D_ENV_GTEST_CPP_LEVEL == 17) &&                                   \
            (D_ENV_LANG_IS_CPP17_OR_HIGHER) )  ||                              \
          ( (D_ENV_GTEST_CPP_LEVEL == 14) &&                                   \
            (D_ENV_LANG_IS_CPP14_OR_HIGHER) )  ||                              \
          ( (D_ENV_GTEST_CPP_LEVEL == 11) &&                                   \
            (D_ENV_LANG_IS_CPP11_OR_HIGHER) ) )
        #define D_ENV_GTEST_LANG_OK 1
    #else
        #define D_ENV_GTEST_LANG_OK 0
    #endif
#endif  // D_ENV_GTEST_LANG_OK


//==============================================================================
// 5.  AVAILABILITY SUMMARY
//==============================================================================

// 5.1    Rolled-up availability
//------------------------------------------------------------------------------
// 5.1.1
// D_ENV_GTEST_AVAILABLE
//   feature: 1 when GoogleTest can be used here: its header is present AND
// this translation unit's language takes it (D_ENV_GTEST_LANG_OK).
#ifndef D_ENV_GTEST_AVAILABLE
    #if ( (D_ENV_GTEST_HAS_HEADER) &&                                          \
          (D_ENV_GTEST_LANG_OK) )
        #define D_ENV_GTEST_AVAILABLE 1
    #else
        #define D_ENV_GTEST_AVAILABLE 0
    #endif
#endif  // D_ENV_GTEST_AVAILABLE

// 5.1.2
// D_ENV_GTEST_GMOCK_AVAILABLE
//   feature: 1 when GoogleMock can be used here: GoogleTest is available AND
// GoogleMock's header is present.
#ifndef D_ENV_GTEST_GMOCK_AVAILABLE
    #if ( (D_ENV_GTEST_AVAILABLE) &&                                           \
          (D_ENV_GTEST_HAS_GMOCK_HEADER) )
        #define D_ENV_GTEST_GMOCK_AVAILABLE 1
    #else
        #define D_ENV_GTEST_GMOCK_AVAILABLE 0
    #endif
#endif  // D_ENV_GTEST_GMOCK_AVAILABLE


#endif  // DJINTERP_ENV_TEST_GTEST_ENV_GTEST_H
