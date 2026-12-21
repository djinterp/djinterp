/*******************************************************************************
* djinterp [env]                                                     env_cunit.h
*
* djinterp CUnit environment detection.
*   The single home for compile-time detection tied to CUnit, the C unit test
* framework, expressed through the D_ENV_CUNIT_* interface:
*     - header availability (<CUnit/CUnit.h>)                              [1]
*     - whether CUnit was read before this header                          [2]
*     - the version, which CUnit gives only as a string                    [3]
*     - its run interfaces (basic, automated, console)                     [4]
*     - the language level it needs                                        [5]
*     - a rolled-up availability gate, D_ENV_CUNIT_AVAILABLE               [6]
*   CUnit defines CU_VERSION as a string, "2.1-3", which the preprocessor
* cannot compare, so the numeric version reads 0, unknown, unless a build
* pre-defines it; the string is kept as D_ENV_CUNIT_VERSION_STRING when CUnit
* was included first. CUnit is C89, and every C and C++ level takes it.
*   The header is found, not linked: whether libcunit was built for this
* toolchain is the build's question, not this header's.
*   Every flag is #ifndef-guarded, so a project may pre-define any
* D_ENV_CUNIT_* macro to override detection.
*   It requires env_test.h, for D_ENV_TEST_HAS_INCLUDE and the version
* encoding, and includes it itself. It is an opt-in module and may be included
* directly.
*
* HOW TO USE
* ----------
*   Nothing to call: include it, or env_test_frameworks.h, and read its flags
* with #if. D_ENV_CUNIT_AVAILABLE says whether CUnit's header is present and
* this translation unit can take it.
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
* path:      /inc/djinterp/modules/test/env/cunit/env_cunit.h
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
         1.  D_ENV_CUNIT_HAS_HEADER
2.  INCLUSION STATE
    ---------------
    1.  Read before this header
         1.  D_ENV_CUNIT_INCLUDED
3.  VERSION
    -------
    1.  Version components
         1.  D_ENV_CUNIT_VERSION_MAJOR
         2.  D_ENV_CUNIT_VERSION_MINOR
         3.  D_ENV_CUNIT_VERSION_PATCH
         4.  D_ENV_CUNIT_VERSION_STRING
    2.  Encoded version
         1.  D_ENV_CUNIT_VERSION
         2.  D_ENV_CUNIT_VERSION_KNOWN
         3.  D_ENV_CUNIT_VERSION_AT_LEAST
4.  CAPABILITIES
    ------------
    1.  Run interfaces
         1.  D_ENV_CUNIT_HAS_BASIC
         2.  D_ENV_CUNIT_HAS_AUTOMATED
         3.  D_ENV_CUNIT_HAS_CONSOLE
5.  LANGUAGE
    --------
    1.  Language requirement
         1.  D_ENV_CUNIT_LANG_OK
6.  AVAILABILITY SUMMARY
    --------------------
    1.  Rolled-up availability
         1.  D_ENV_CUNIT_AVAILABLE
*/

#ifndef DJINTERP_ENV_TEST_CUNIT_ENV_CUNIT_H
#define DJINTERP_ENV_TEST_CUNIT_ENV_CUNIT_H 1

// djinterp
#include "../env_test.h"  // D_ENV_TEST_HAS_INCLUDE, D_ENV_TEST_VERSION_*


//==============================================================================
// 1.  HEADER AVAILABILITY
//==============================================================================

// 1.1    Public header
//------------------------------------------------------------------------------
// 1.1.1
// D_ENV_CUNIT_HAS_HEADER
//   feature: detect if CUnit's core header <CUnit/CUnit.h> is includable.
#ifndef D_ENV_CUNIT_HAS_HEADER
    #if D_ENV_TEST_HAS_INCLUDE(<CUnit/CUnit.h>)
        #define D_ENV_CUNIT_HAS_HEADER 1
    #else
        #define D_ENV_CUNIT_HAS_HEADER 0
    #endif
#endif  // D_ENV_CUNIT_HAS_HEADER


//==============================================================================
// 2.  INCLUSION STATE
//==============================================================================
// read from the header's include guard when this header is first read: it
// says what was included before it, so include CUnit first for it to mean
// anything.

// 2.1    Read before this header
//------------------------------------------------------------------------------
// 2.1.1
// D_ENV_CUNIT_INCLUDED
//   feature: 1 when <CUnit/CUnit.h>, which each of its run interfaces
// includes, was read before this header.
#ifndef D_ENV_CUNIT_INCLUDED
    #if defined(CUNIT_CUNIT_H_SEEN)
        #define D_ENV_CUNIT_INCLUDED 1
    #else
        #define D_ENV_CUNIT_INCLUDED 0
    #endif
#endif  // D_ENV_CUNIT_INCLUDED


//==============================================================================
// 3.  VERSION
//==============================================================================
// CUnit publishes its version only as the string CU_VERSION, so each numeric
// component reads 0, unknown, unless the build pre-defines it.

// 3.1    Version components
//------------------------------------------------------------------------------
// 3.1.1
// D_ENV_CUNIT_VERSION_MAJOR
//   feature: the major component of the version, or 0 when unknown.
#ifndef D_ENV_CUNIT_VERSION_MAJOR
    #define D_ENV_CUNIT_VERSION_MAJOR 0
#endif  // D_ENV_CUNIT_VERSION_MAJOR

// 3.1.2
// D_ENV_CUNIT_VERSION_MINOR
//   feature: the minor component of the version, or 0 when unknown.
#ifndef D_ENV_CUNIT_VERSION_MINOR
    #define D_ENV_CUNIT_VERSION_MINOR 0
#endif  // D_ENV_CUNIT_VERSION_MINOR

// 3.1.3
// D_ENV_CUNIT_VERSION_PATCH
//   feature: the patch component of the version, or 0 when unknown.
#ifndef D_ENV_CUNIT_VERSION_PATCH
    #define D_ENV_CUNIT_VERSION_PATCH 0
#endif  // D_ENV_CUNIT_VERSION_PATCH

// 3.1.4
// D_ENV_CUNIT_VERSION_STRING
//   feature: CUnit's own version string, CU_VERSION, when CUnit was included
// first; "unknown" otherwise.
#ifndef D_ENV_CUNIT_VERSION_STRING
    #ifdef CU_VERSION
        #define D_ENV_CUNIT_VERSION_STRING CU_VERSION
    #else
        #define D_ENV_CUNIT_VERSION_STRING "unknown"
    #endif  // CU_VERSION
#endif  // D_ENV_CUNIT_VERSION_STRING

// 3.2    Encoded version
//------------------------------------------------------------------------------
// 3.2.1
// D_ENV_CUNIT_VERSION
//   feature: the version in env_test.h's encoding, or 0 when unknown.
#ifndef D_ENV_CUNIT_VERSION
    #define D_ENV_CUNIT_VERSION                                                \
        D_ENV_TEST_VERSION_ENCODE(D_ENV_CUNIT_VERSION_MAJOR,                   \
                                  D_ENV_CUNIT_VERSION_MINOR,                   \
                                  D_ENV_CUNIT_VERSION_PATCH)
#endif  // D_ENV_CUNIT_VERSION

// 3.2.2
// D_ENV_CUNIT_VERSION_KNOWN
//   feature: 1 when the version is known, 0 when it reads 0.
#ifndef D_ENV_CUNIT_VERSION_KNOWN
    #if D_ENV_CUNIT_VERSION
        #define D_ENV_CUNIT_VERSION_KNOWN 1
    #else
        #define D_ENV_CUNIT_VERSION_KNOWN 0
    #endif
#endif  // D_ENV_CUNIT_VERSION_KNOWN

// 3.2.3
// D_ENV_CUNIT_VERSION_AT_LEAST
//   macro: evaluates to 1 if the version is at least major.minor.patch; false
// when the version is unknown.
#ifndef D_ENV_CUNIT_VERSION_AT_LEAST
    #define D_ENV_CUNIT_VERSION_AT_LEAST(major, minor, patch)                  \
        D_ENV_TEST_VERSION_AT_LEAST(D_ENV_CUNIT_VERSION, major, minor, patch)
#endif  // D_ENV_CUNIT_VERSION_AT_LEAST


//==============================================================================
// 4.  CAPABILITIES
//==============================================================================

// 4.1    Run interfaces
//------------------------------------------------------------------------------
// 4.1.1
// D_ENV_CUNIT_HAS_BASIC
//   feature: detect if <CUnit/Basic.h>, the non-interactive runner, is
// includable.
#ifndef D_ENV_CUNIT_HAS_BASIC
    #if D_ENV_TEST_HAS_INCLUDE(<CUnit/Basic.h>)
        #define D_ENV_CUNIT_HAS_BASIC 1
    #else
        #define D_ENV_CUNIT_HAS_BASIC 0
    #endif
#endif  // D_ENV_CUNIT_HAS_BASIC

// 4.1.2
// D_ENV_CUNIT_HAS_AUTOMATED
//   feature: detect if <CUnit/Automated.h>, the XML-reporting runner, is
// includable.
#ifndef D_ENV_CUNIT_HAS_AUTOMATED
    #if D_ENV_TEST_HAS_INCLUDE(<CUnit/Automated.h>)
        #define D_ENV_CUNIT_HAS_AUTOMATED 1
    #else
        #define D_ENV_CUNIT_HAS_AUTOMATED 0
    #endif
#endif  // D_ENV_CUNIT_HAS_AUTOMATED

// 4.1.3
// D_ENV_CUNIT_HAS_CONSOLE
//   feature: detect if <CUnit/Console.h>, the interactive console runner, is
// includable.
#ifndef D_ENV_CUNIT_HAS_CONSOLE
    #if D_ENV_TEST_HAS_INCLUDE(<CUnit/Console.h>)
        #define D_ENV_CUNIT_HAS_CONSOLE 1
    #else
        #define D_ENV_CUNIT_HAS_CONSOLE 0
    #endif
#endif  // D_ENV_CUNIT_HAS_CONSOLE


//==============================================================================
// 5.  LANGUAGE
//==============================================================================

// 5.1    Language requirement
//------------------------------------------------------------------------------
// 5.1.1
// D_ENV_CUNIT_LANG_OK
//   feature: 1, as CUnit is C89 and every C and C++ level takes it.
#ifndef D_ENV_CUNIT_LANG_OK
    #define D_ENV_CUNIT_LANG_OK 1
#endif  // D_ENV_CUNIT_LANG_OK


//==============================================================================
// 6.  AVAILABILITY SUMMARY
//==============================================================================

// 6.1    Rolled-up availability
//------------------------------------------------------------------------------
// 6.1.1
// D_ENV_CUNIT_AVAILABLE
//   feature: 1 when CUnit can be used here: its header is present AND this
// translation unit's language takes it (D_ENV_CUNIT_LANG_OK).
#ifndef D_ENV_CUNIT_AVAILABLE
    #if ( (D_ENV_CUNIT_HAS_HEADER) &&                                          \
          (D_ENV_CUNIT_LANG_OK) )
        #define D_ENV_CUNIT_AVAILABLE 1
    #else
        #define D_ENV_CUNIT_AVAILABLE 0
    #endif
#endif  // D_ENV_CUNIT_AVAILABLE


#endif  // DJINTERP_ENV_TEST_CUNIT_ENV_CUNIT_H
