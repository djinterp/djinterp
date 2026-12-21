/*******************************************************************************
* djinterp [env]                                                   env_cppunit.h
*
* djinterp CppUnit environment detection.
*   The single home for compile-time detection tied to CppUnit, expressed
* through the D_ENV_CPPUNIT_* interface:
*     - header availability (<cppunit/TestCase.h>)                         [1]
*     - whether CppUnit was read before this header                        [2]
*     - the version, which CppUnit gives only as a string                  [3]
*     - the helper macros and the text runner                              [4]
*     - the C++ level it needs                                             [5]
*     - a rolled-up availability gate, D_ENV_CPPUNIT_AVAILABLE             [6]
*   CppUnit defines CPPUNIT_VERSION as a string, "1.15.1", which the
* preprocessor cannot compare, so the numeric version reads 0, unknown, unless
* a build pre-defines it; the string is kept as D_ENV_CPPUNIT_VERSION_STRING
* when CppUnit was included first. Since 1.14.0 (2017) CppUnit needs C++11;
* a pre-defined version below that lowers the level to C++98.
*   The header is found, not linked: whether libcppunit was built for this
* toolchain is the build's question, not this header's.
*   Every flag is #ifndef-guarded, so a project may pre-define any
* D_ENV_CPPUNIT_* macro to override detection.
*   It requires env_test.h, for D_ENV_TEST_HAS_INCLUDE and the version
* encoding, and includes it itself. It is an opt-in module and may be included
* directly.
*
* HOW TO USE
* ----------
*   Nothing to call: include it, or env_test_frameworks.h, and read its flags
* with #if. D_ENV_CPPUNIT_AVAILABLE says whether CppUnit's header is present
* and this translation unit can take it.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   Define any flag before this header is read, with -D or in a prefix header,
* and it is taken as given. It has no D_CFG_ knob, as there is no numeric
* version to probe.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/env/cppunit/env_cppunit.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.12
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  HEADER AVAILABILITY
    -------------------
    1.  Public header
         1.  D_ENV_CPPUNIT_HAS_HEADER
2.  INCLUSION STATE
    ---------------
    1.  Read before this header
         1.  D_ENV_CPPUNIT_INCLUDED
3.  VERSION
    -------
    1.  Version components
         1.  D_ENV_CPPUNIT_VERSION_MAJOR
         2.  D_ENV_CPPUNIT_VERSION_MINOR
         3.  D_ENV_CPPUNIT_VERSION_PATCH
         4.  D_ENV_CPPUNIT_VERSION_STRING
    2.  Encoded version
         1.  D_ENV_CPPUNIT_VERSION
         2.  D_ENV_CPPUNIT_VERSION_KNOWN
         3.  D_ENV_CPPUNIT_VERSION_AT_LEAST
4.  CAPABILITIES
    ------------
    1.  Extensions and runners
         1.  D_ENV_CPPUNIT_HAS_HELPER_MACROS
         2.  D_ENV_CPPUNIT_HAS_TEXT_RUNNER
5.  LANGUAGE
    --------
    1.  Language requirement
         1.  D_ENV_CPPUNIT_CPP_LEVEL
         2.  D_ENV_CPPUNIT_LANG_OK
6.  AVAILABILITY SUMMARY
    --------------------
    1.  Rolled-up availability
         1.  D_ENV_CPPUNIT_AVAILABLE
*/

#ifndef DJINTERP_ENV_TEST_CPPUNIT_ENV_CPPUNIT_H
#define DJINTERP_ENV_TEST_CPPUNIT_ENV_CPPUNIT_H 1

// djinterp
#include "../env_test.h"  // D_ENV_TEST_HAS_INCLUDE, D_ENV_TEST_VERSION_*


//==============================================================================
// 1.  HEADER AVAILABILITY
//==============================================================================

// 1.1    Public header
//------------------------------------------------------------------------------
// 1.1.1
// D_ENV_CPPUNIT_HAS_HEADER
//   feature: detect if CppUnit's core header <cppunit/TestCase.h> is
// includable.
#ifndef D_ENV_CPPUNIT_HAS_HEADER
    #if D_ENV_TEST_HAS_INCLUDE(<cppunit/TestCase.h>)
        #define D_ENV_CPPUNIT_HAS_HEADER 1
    #else
        #define D_ENV_CPPUNIT_HAS_HEADER 0
    #endif
#endif  // D_ENV_CPPUNIT_HAS_HEADER


//==============================================================================
// 2.  INCLUSION STATE
//==============================================================================
// read from an include guard when this header is first read: it says what was
// included before it, so include CppUnit first for it to mean anything.

// 2.1    Read before this header
//------------------------------------------------------------------------------
// 2.1.1
// D_ENV_CPPUNIT_INCLUDED
//   feature: 1 when any CppUnit header was read before this header; every one
// of them includes <cppunit/Portability.h>, whose guard this reads.
#ifndef D_ENV_CPPUNIT_INCLUDED
    #if defined(CPPUNIT_PORTABILITY_H)
        #define D_ENV_CPPUNIT_INCLUDED 1
    #else
        #define D_ENV_CPPUNIT_INCLUDED 0
    #endif
#endif  // D_ENV_CPPUNIT_INCLUDED


//==============================================================================
// 3.  VERSION
//==============================================================================
// CppUnit publishes its version only as the string CPPUNIT_VERSION, so each
// numeric component reads 0, unknown, unless the build pre-defines it.

// 3.1    Version components
//------------------------------------------------------------------------------
// 3.1.1
// D_ENV_CPPUNIT_VERSION_MAJOR
//   feature: the major component of the version, or 0 when unknown.
#ifndef D_ENV_CPPUNIT_VERSION_MAJOR
    #define D_ENV_CPPUNIT_VERSION_MAJOR 0
#endif  // D_ENV_CPPUNIT_VERSION_MAJOR

// 3.1.2
// D_ENV_CPPUNIT_VERSION_MINOR
//   feature: the minor component of the version, or 0 when unknown.
#ifndef D_ENV_CPPUNIT_VERSION_MINOR
    #define D_ENV_CPPUNIT_VERSION_MINOR 0
#endif  // D_ENV_CPPUNIT_VERSION_MINOR

// 3.1.3
// D_ENV_CPPUNIT_VERSION_PATCH
//   feature: the patch component of the version, or 0 when unknown.
#ifndef D_ENV_CPPUNIT_VERSION_PATCH
    #define D_ENV_CPPUNIT_VERSION_PATCH 0
#endif  // D_ENV_CPPUNIT_VERSION_PATCH

// 3.1.4
// D_ENV_CPPUNIT_VERSION_STRING
//   feature: CppUnit's own version string, CPPUNIT_VERSION, when CppUnit was
// included first; "unknown" otherwise.
#ifndef D_ENV_CPPUNIT_VERSION_STRING
    #ifdef CPPUNIT_VERSION
        #define D_ENV_CPPUNIT_VERSION_STRING CPPUNIT_VERSION
    #else
        #define D_ENV_CPPUNIT_VERSION_STRING "unknown"
    #endif  // CPPUNIT_VERSION
#endif  // D_ENV_CPPUNIT_VERSION_STRING

// 3.2    Encoded version
//------------------------------------------------------------------------------
// 3.2.1
// D_ENV_CPPUNIT_VERSION
//   feature: the version in env_test.h's encoding, or 0 when unknown.
#ifndef D_ENV_CPPUNIT_VERSION
    #define D_ENV_CPPUNIT_VERSION                                              \
        D_ENV_TEST_VERSION_ENCODE(D_ENV_CPPUNIT_VERSION_MAJOR,                 \
                                  D_ENV_CPPUNIT_VERSION_MINOR,                 \
                                  D_ENV_CPPUNIT_VERSION_PATCH)
#endif  // D_ENV_CPPUNIT_VERSION

// 3.2.2
// D_ENV_CPPUNIT_VERSION_KNOWN
//   feature: 1 when the version is known, 0 when it reads 0.
#ifndef D_ENV_CPPUNIT_VERSION_KNOWN
    #if D_ENV_CPPUNIT_VERSION
        #define D_ENV_CPPUNIT_VERSION_KNOWN 1
    #else
        #define D_ENV_CPPUNIT_VERSION_KNOWN 0
    #endif
#endif  // D_ENV_CPPUNIT_VERSION_KNOWN

// 3.2.3
// D_ENV_CPPUNIT_VERSION_AT_LEAST
//   macro: evaluates to 1 if the version is at least major.minor.patch; false
// when the version is unknown.
#ifndef D_ENV_CPPUNIT_VERSION_AT_LEAST
    #define D_ENV_CPPUNIT_VERSION_AT_LEAST(major, minor, patch)                \
        D_ENV_TEST_VERSION_AT_LEAST(D_ENV_CPPUNIT_VERSION, major, minor, patch)
#endif  // D_ENV_CPPUNIT_VERSION_AT_LEAST


//==============================================================================
// 4.  CAPABILITIES
//==============================================================================

// 4.1    Extensions and runners
//------------------------------------------------------------------------------
// 4.1.1
// D_ENV_CPPUNIT_HAS_HELPER_MACROS
//   feature: detect if <cppunit/extensions/HelperMacros.h>, the
// CPPUNIT_TEST_SUITE registration macros, is includable.
#ifndef D_ENV_CPPUNIT_HAS_HELPER_MACROS
    #if D_ENV_TEST_HAS_INCLUDE(<cppunit/extensions/HelperMacros.h>)
        #define D_ENV_CPPUNIT_HAS_HELPER_MACROS 1
    #else
        #define D_ENV_CPPUNIT_HAS_HELPER_MACROS 0
    #endif
#endif  // D_ENV_CPPUNIT_HAS_HELPER_MACROS

// 4.1.2
// D_ENV_CPPUNIT_HAS_TEXT_RUNNER
//   feature: detect if <cppunit/ui/text/TestRunner.h>, the console runner, is
// includable.
#ifndef D_ENV_CPPUNIT_HAS_TEXT_RUNNER
    #if D_ENV_TEST_HAS_INCLUDE(<cppunit/ui/text/TestRunner.h>)
        #define D_ENV_CPPUNIT_HAS_TEXT_RUNNER 1
    #else
        #define D_ENV_CPPUNIT_HAS_TEXT_RUNNER 0
    #endif
#endif  // D_ENV_CPPUNIT_HAS_TEXT_RUNNER


//==============================================================================
// 5.  LANGUAGE
//==============================================================================

// 5.1    Language requirement
//------------------------------------------------------------------------------
// 5.1.1
// D_ENV_CPPUNIT_CPP_LEVEL
//   feature: the C++ level CppUnit needs, as its year's last two digits: 11,
// as every release since 1.14.0 does, or 98 when a pre-defined version is
// below 1.14.0.
#ifndef D_ENV_CPPUNIT_CPP_LEVEL
    #if ( (D_ENV_CPPUNIT_VERSION_KNOWN) &&                                     \
          (!D_ENV_CPPUNIT_VERSION_AT_LEAST(1, 14, 0)) )
        #define D_ENV_CPPUNIT_CPP_LEVEL 98
    #else
        #define D_ENV_CPPUNIT_CPP_LEVEL 11
    #endif
#endif  // D_ENV_CPPUNIT_CPP_LEVEL

// 5.1.2
// D_ENV_CPPUNIT_LANG_OK
//   feature: 1 when this translation unit is C++ at D_ENV_CPPUNIT_CPP_LEVEL or
// later, 0 otherwise (and always 0 in C).
#ifndef D_ENV_CPPUNIT_LANG_OK
    #if ( ( (D_ENV_CPPUNIT_CPP_LEVEL == 11) &&                                 \
            (D_ENV_LANG_IS_CPP11_OR_HIGHER) ) ||                               \
          ( (D_ENV_CPPUNIT_CPP_LEVEL == 98) &&                                 \
            (D_ENV_LANG_USING_CPP) ) )
        #define D_ENV_CPPUNIT_LANG_OK 1
    #else
        #define D_ENV_CPPUNIT_LANG_OK 0
    #endif
#endif  // D_ENV_CPPUNIT_LANG_OK


//==============================================================================
// 6.  AVAILABILITY SUMMARY
//==============================================================================

// 6.1    Rolled-up availability
//------------------------------------------------------------------------------
// 6.1.1
// D_ENV_CPPUNIT_AVAILABLE
//   feature: 1 when CppUnit can be used here: its header is present AND this
// translation unit's language takes it (D_ENV_CPPUNIT_LANG_OK).
#ifndef D_ENV_CPPUNIT_AVAILABLE
    #if ( (D_ENV_CPPUNIT_HAS_HEADER) &&                                        \
          (D_ENV_CPPUNIT_LANG_OK) )
        #define D_ENV_CPPUNIT_AVAILABLE 1
    #else
        #define D_ENV_CPPUNIT_AVAILABLE 0
    #endif
#endif  // D_ENV_CPPUNIT_AVAILABLE


#endif  // DJINTERP_ENV_TEST_CPPUNIT_ENV_CPPUNIT_H
