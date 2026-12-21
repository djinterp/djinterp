/*******************************************************************************
* djinterp [env]                                                 env_criterion.h
*
* djinterp Criterion environment detection.
*   The single home for compile-time detection tied to Criterion, the C and
* C++ test framework, expressed through the D_ENV_CRITERION_* interface:
*     - header availability (<criterion/criterion.h>)                      [1]
*     - whether Criterion was read before this header                      [2]
*     - the version, which Criterion does not publish                      [3]
*     - the new assertion API, parameterized tests and theories            [4]
*     - the language level it needs                                        [5]
*     - a rolled-up availability gate, D_ENV_CRITERION_AVAILABLE           [6]
*   Criterion defines no version macro, so the version reads 0, unknown,
* unless a build pre-defines it. Its headers say what it has instead: the
* new assertion API, <criterion/new/assert.h>, came with 2.4.0.
*   The header is found, not linked: whether libcriterion was built for this
* toolchain is the build's question, not this header's.
*   Every flag is #ifndef-guarded, so a project may pre-define any
* D_ENV_CRITERION_* macro to override detection.
*   It requires env_test.h, for D_ENV_TEST_HAS_INCLUDE, the language level and
* the version encoding, and includes it itself. It is an opt-in module and may
* be included directly.
*
* HOW TO USE
* ----------
*   Nothing to call: include it, or env_test_frameworks.h, and read its flags
* with #if. D_ENV_CRITERION_AVAILABLE says whether Criterion's header is
* present and this translation unit can take it.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   Define any flag before this header is read, with -D or in a prefix header,
* and it is taken as given. It has no D_CFG_ knob, as there is no version
* header to probe.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/env/criterion/env_criterion.h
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
         1.  D_ENV_CRITERION_HAS_HEADER
2.  INCLUSION STATE
    ---------------
    1.  Read before this header
         1.  D_ENV_CRITERION_INCLUDED
3.  VERSION
    -------
    1.  Version components
         1.  D_ENV_CRITERION_VERSION_MAJOR
         2.  D_ENV_CRITERION_VERSION_MINOR
         3.  D_ENV_CRITERION_VERSION_PATCH
    2.  Encoded version
         1.  D_ENV_CRITERION_VERSION
         2.  D_ENV_CRITERION_VERSION_KNOWN
         3.  D_ENV_CRITERION_VERSION_AT_LEAST
4.  CAPABILITIES
    ------------
    1.  Optional headers
         1.  D_ENV_CRITERION_HAS_NEW_ASSERT
         2.  D_ENV_CRITERION_HAS_PARAMETERIZED
         3.  D_ENV_CRITERION_HAS_THEORIES
5.  LANGUAGE
    --------
    1.  Language requirement
         1.  D_ENV_CRITERION_LANG_OK
6.  AVAILABILITY SUMMARY
    --------------------
    1.  Rolled-up availability
         1.  D_ENV_CRITERION_AVAILABLE
*/

#ifndef DJINTERP_ENV_TEST_CRITERION_ENV_CRITERION_H
#define DJINTERP_ENV_TEST_CRITERION_ENV_CRITERION_H 1

// djinterp
#include "../env_test.h"  // D_ENV_TEST_HAS_INCLUDE, D_ENV_TEST_LANG_*


//==============================================================================
// 1.  HEADER AVAILABILITY
//==============================================================================

// 1.1    Public header
//------------------------------------------------------------------------------
// 1.1.1
// D_ENV_CRITERION_HAS_HEADER
//   feature: detect if Criterion's public header <criterion/criterion.h> is
// includable.
#ifndef D_ENV_CRITERION_HAS_HEADER
    #if D_ENV_TEST_HAS_INCLUDE(<criterion/criterion.h>)
        #define D_ENV_CRITERION_HAS_HEADER 1
    #else
        #define D_ENV_CRITERION_HAS_HEADER 0
    #endif
#endif  // D_ENV_CRITERION_HAS_HEADER


//==============================================================================
// 2.  INCLUSION STATE
//==============================================================================
// read from the header's include guard when this header is first read: it
// says what was included before it, so include Criterion first for it to mean
// anything.

// 2.1    Read before this header
//------------------------------------------------------------------------------
// 2.1.1
// D_ENV_CRITERION_INCLUDED
//   feature: 1 when <criterion/criterion.h> was read before this header.
#ifndef D_ENV_CRITERION_INCLUDED
    #if defined(CRITERION_H_)
        #define D_ENV_CRITERION_INCLUDED 1
    #else
        #define D_ENV_CRITERION_INCLUDED 0
    #endif
#endif  // D_ENV_CRITERION_INCLUDED


//==============================================================================
// 3.  VERSION
//==============================================================================
// Criterion publishes no version macro, so each component reads 0, unknown,
// unless the build pre-defines it.

// 3.1    Version components
//------------------------------------------------------------------------------
// 3.1.1
// D_ENV_CRITERION_VERSION_MAJOR
//   feature: the major component of the version, or 0 when unknown.
#ifndef D_ENV_CRITERION_VERSION_MAJOR
    #define D_ENV_CRITERION_VERSION_MAJOR 0
#endif  // D_ENV_CRITERION_VERSION_MAJOR

// 3.1.2
// D_ENV_CRITERION_VERSION_MINOR
//   feature: the minor component of the version, or 0 when unknown.
#ifndef D_ENV_CRITERION_VERSION_MINOR
    #define D_ENV_CRITERION_VERSION_MINOR 0
#endif  // D_ENV_CRITERION_VERSION_MINOR

// 3.1.3
// D_ENV_CRITERION_VERSION_PATCH
//   feature: the patch component of the version, or 0 when unknown.
#ifndef D_ENV_CRITERION_VERSION_PATCH
    #define D_ENV_CRITERION_VERSION_PATCH 0
#endif  // D_ENV_CRITERION_VERSION_PATCH

// 3.2    Encoded version
//------------------------------------------------------------------------------
// 3.2.1
// D_ENV_CRITERION_VERSION
//   feature: the version in env_test.h's encoding, or 0 when unknown.
#ifndef D_ENV_CRITERION_VERSION
    #define D_ENV_CRITERION_VERSION                                            \
        D_ENV_TEST_VERSION_ENCODE(D_ENV_CRITERION_VERSION_MAJOR,               \
                                  D_ENV_CRITERION_VERSION_MINOR,               \
                                  D_ENV_CRITERION_VERSION_PATCH)
#endif  // D_ENV_CRITERION_VERSION

// 3.2.2
// D_ENV_CRITERION_VERSION_KNOWN
//   feature: 1 when the version is known, 0 when it reads 0.
#ifndef D_ENV_CRITERION_VERSION_KNOWN
    #if D_ENV_CRITERION_VERSION
        #define D_ENV_CRITERION_VERSION_KNOWN 1
    #else
        #define D_ENV_CRITERION_VERSION_KNOWN 0
    #endif
#endif  // D_ENV_CRITERION_VERSION_KNOWN

// 3.2.3
// D_ENV_CRITERION_VERSION_AT_LEAST
//   macro: evaluates to 1 if the version is at least major.minor.patch; false
// when the version is unknown.
#ifndef D_ENV_CRITERION_VERSION_AT_LEAST
    #define D_ENV_CRITERION_VERSION_AT_LEAST(major, minor, patch)              \
        D_ENV_TEST_VERSION_AT_LEAST(D_ENV_CRITERION_VERSION,                   \
                                    major,                                     \
                                    minor,                                     \
                                    patch)
#endif  // D_ENV_CRITERION_VERSION_AT_LEAST


//==============================================================================
// 4.  CAPABILITIES
//==============================================================================

// 4.1    Optional headers
//------------------------------------------------------------------------------
// 4.1.1
// D_ENV_CRITERION_HAS_NEW_ASSERT
//   feature: detect if <criterion/new/assert.h>, the assertion API added in
// 2.4.0 (cr_assert(eq(...))), is includable.
#ifndef D_ENV_CRITERION_HAS_NEW_ASSERT
    #if D_ENV_TEST_HAS_INCLUDE(<criterion/new/assert.h>)
        #define D_ENV_CRITERION_HAS_NEW_ASSERT 1
    #else
        #define D_ENV_CRITERION_HAS_NEW_ASSERT 0
    #endif
#endif  // D_ENV_CRITERION_HAS_NEW_ASSERT

// 4.1.2
// D_ENV_CRITERION_HAS_PARAMETERIZED
//   feature: detect if <criterion/parameterized.h>, the parameterized tests
// (ParameterizedTest), is includable.
#ifndef D_ENV_CRITERION_HAS_PARAMETERIZED
    #if D_ENV_TEST_HAS_INCLUDE(<criterion/parameterized.h>)
        #define D_ENV_CRITERION_HAS_PARAMETERIZED 1
    #else
        #define D_ENV_CRITERION_HAS_PARAMETERIZED 0
    #endif
#endif  // D_ENV_CRITERION_HAS_PARAMETERIZED

// 4.1.3
// D_ENV_CRITERION_HAS_THEORIES
//   feature: detect if <criterion/theories.h>, the theories (Theory), is
// includable.
#ifndef D_ENV_CRITERION_HAS_THEORIES
    #if D_ENV_TEST_HAS_INCLUDE(<criterion/theories.h>)
        #define D_ENV_CRITERION_HAS_THEORIES 1
    #else
        #define D_ENV_CRITERION_HAS_THEORIES 0
    #endif
#endif  // D_ENV_CRITERION_HAS_THEORIES


//==============================================================================
// 5.  LANGUAGE
//==============================================================================

// 5.1    Language requirement
//------------------------------------------------------------------------------
// 5.1.1
// D_ENV_CRITERION_LANG_OK
//   feature: 1 when this translation unit is C99 or later C, or C++11 or later
// C++ (D_ENV_TEST_LANG_C99_OR_CPP11), the levels Criterion is written for.
#ifndef D_ENV_CRITERION_LANG_OK
    #if D_ENV_TEST_LANG_C99_OR_CPP11
        #define D_ENV_CRITERION_LANG_OK 1
    #else
        #define D_ENV_CRITERION_LANG_OK 0
    #endif
#endif  // D_ENV_CRITERION_LANG_OK


//==============================================================================
// 6.  AVAILABILITY SUMMARY
//==============================================================================

// 6.1    Rolled-up availability
//------------------------------------------------------------------------------
// 6.1.1
// D_ENV_CRITERION_AVAILABLE
//   feature: 1 when Criterion can be used here: its header is present AND
// this translation unit's language takes it (D_ENV_CRITERION_LANG_OK).
#ifndef D_ENV_CRITERION_AVAILABLE
    #if ( (D_ENV_CRITERION_HAS_HEADER) &&                                      \
          (D_ENV_CRITERION_LANG_OK) )
        #define D_ENV_CRITERION_AVAILABLE 1
    #else
        #define D_ENV_CRITERION_AVAILABLE 0
    #endif
#endif  // D_ENV_CRITERION_AVAILABLE


#endif  // DJINTERP_ENV_TEST_CRITERION_ENV_CRITERION_H
