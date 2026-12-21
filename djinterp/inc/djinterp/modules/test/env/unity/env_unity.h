/*******************************************************************************
* djinterp [env]                                                     env_unity.h
*
* djinterp Unity environment detection.
*   The single home for compile-time detection tied to Unity, ThrowTheSwitch's
* C test framework, expressed through the D_ENV_UNITY_* interface:
*     - header availability (<unity.h>)                                    [1]
*     - whether Unity was read before this header                          [2]
*     - the version, read when Unity was included first                    [3]
*     - the fixture extension                                              [4]
*     - the language level it needs                                        [5]
*     - a rolled-up availability gate, D_ENV_UNITY_AVAILABLE               [6]
*   Unity is usually built from source with a project rather than installed,
* so <unity.h> is found where the project's include path puts it. Its version
* macros are in unity.h itself, among its declarations: this header does not
* include it to read them, so the version is known only when Unity was
* included first, or when it is pre-defined. Unity is C89, and every C and C++
* level takes it.
*   Every flag is #ifndef-guarded, so a project may pre-define any
* D_ENV_UNITY_* macro to override detection.
*   It requires env_test.h, for D_ENV_TEST_HAS_INCLUDE and the version
* encoding, and includes it itself. It is an opt-in module and may be included
* directly.
*
* HOW TO USE
* ----------
*   Nothing to call: include it, or env_test_frameworks.h, and read its flags
* with #if. D_ENV_UNITY_AVAILABLE says whether Unity's header is present and
* this translation unit can take it.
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
* path:      /inc/djinterp/modules/test/env/unity/env_unity.h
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
         1.  D_ENV_UNITY_HAS_HEADER
2.  INCLUSION STATE
    ---------------
    1.  Read before this header
         1.  D_ENV_UNITY_INCLUDED
3.  VERSION
    -------
    1.  Version components
         1.  D_ENV_UNITY_VERSION_MAJOR
         2.  D_ENV_UNITY_VERSION_MINOR
         3.  D_ENV_UNITY_VERSION_PATCH
    2.  Encoded version
         1.  D_ENV_UNITY_VERSION
         2.  D_ENV_UNITY_VERSION_KNOWN
         3.  D_ENV_UNITY_VERSION_AT_LEAST
4.  CAPABILITIES
    ------------
    1.  Extensions
         1.  D_ENV_UNITY_HAS_FIXTURE
5.  LANGUAGE
    --------
    1.  Language requirement
         1.  D_ENV_UNITY_LANG_OK
6.  AVAILABILITY SUMMARY
    --------------------
    1.  Rolled-up availability
         1.  D_ENV_UNITY_AVAILABLE
*/

#ifndef DJINTERP_ENV_TEST_UNITY_ENV_UNITY_H
#define DJINTERP_ENV_TEST_UNITY_ENV_UNITY_H 1

// djinterp
#include "../env_test.h"  // D_ENV_TEST_HAS_INCLUDE, D_ENV_TEST_VERSION_*


//==============================================================================
// 1.  HEADER AVAILABILITY
//==============================================================================

// 1.1    Public header
//------------------------------------------------------------------------------
// 1.1.1
// D_ENV_UNITY_HAS_HEADER
//   feature: detect if Unity's header <unity.h> is includable.
#ifndef D_ENV_UNITY_HAS_HEADER
    #if D_ENV_TEST_HAS_INCLUDE(<unity.h>)
        #define D_ENV_UNITY_HAS_HEADER 1
    #else
        #define D_ENV_UNITY_HAS_HEADER 0
    #endif
#endif  // D_ENV_UNITY_HAS_HEADER


//==============================================================================
// 2.  INCLUSION STATE
//==============================================================================
// read from the header's include guard when this header is first read: it
// says what was included before it, so include Unity first for it to mean
// anything.

// 2.1    Read before this header
//------------------------------------------------------------------------------
// 2.1.1
// D_ENV_UNITY_INCLUDED
//   feature: 1 when <unity.h> was read before this header.
#ifndef D_ENV_UNITY_INCLUDED
    #if defined(UNITY_FRAMEWORK_H)
        #define D_ENV_UNITY_INCLUDED 1
    #else
        #define D_ENV_UNITY_INCLUDED 0
    #endif
#endif  // D_ENV_UNITY_INCLUDED


//==============================================================================
// 3.  VERSION
//==============================================================================
// Unity defines UNITY_VERSION_MAJOR, _MINOR and _BUILD in unity.h; each
// component reads them when Unity was included first, and 0, unknown,
// otherwise. Unity's build number is its patch.

// 3.1    Version components
//------------------------------------------------------------------------------
// 3.1.1
// D_ENV_UNITY_VERSION_MAJOR
//   feature: the major component of the version, or 0 when unknown.
#ifndef D_ENV_UNITY_VERSION_MAJOR
    #ifdef UNITY_VERSION_MAJOR
        #define D_ENV_UNITY_VERSION_MAJOR UNITY_VERSION_MAJOR
    #else
        #define D_ENV_UNITY_VERSION_MAJOR 0
    #endif  // UNITY_VERSION_MAJOR
#endif  // D_ENV_UNITY_VERSION_MAJOR

// 3.1.2
// D_ENV_UNITY_VERSION_MINOR
//   feature: the minor component of the version, or 0 when unknown.
#ifndef D_ENV_UNITY_VERSION_MINOR
    #ifdef UNITY_VERSION_MINOR
        #define D_ENV_UNITY_VERSION_MINOR UNITY_VERSION_MINOR
    #else
        #define D_ENV_UNITY_VERSION_MINOR 0
    #endif  // UNITY_VERSION_MINOR
#endif  // D_ENV_UNITY_VERSION_MINOR

// 3.1.3
// D_ENV_UNITY_VERSION_PATCH
//   feature: the patch component of the version (Unity's build number), or 0
// when unknown.
#ifndef D_ENV_UNITY_VERSION_PATCH
    #ifdef UNITY_VERSION_BUILD
        #define D_ENV_UNITY_VERSION_PATCH UNITY_VERSION_BUILD
    #else
        #define D_ENV_UNITY_VERSION_PATCH 0
    #endif  // UNITY_VERSION_BUILD
#endif  // D_ENV_UNITY_VERSION_PATCH

// 3.2    Encoded version
//------------------------------------------------------------------------------
// 3.2.1
// D_ENV_UNITY_VERSION
//   feature: the version in env_test.h's encoding, or 0 when unknown.
#ifndef D_ENV_UNITY_VERSION
    #define D_ENV_UNITY_VERSION                                                \
        D_ENV_TEST_VERSION_ENCODE(D_ENV_UNITY_VERSION_MAJOR,                   \
                                  D_ENV_UNITY_VERSION_MINOR,                   \
                                  D_ENV_UNITY_VERSION_PATCH)
#endif  // D_ENV_UNITY_VERSION

// 3.2.2
// D_ENV_UNITY_VERSION_KNOWN
//   feature: 1 when the version is known, 0 when it reads 0.
#ifndef D_ENV_UNITY_VERSION_KNOWN
    #if D_ENV_UNITY_VERSION
        #define D_ENV_UNITY_VERSION_KNOWN 1
    #else
        #define D_ENV_UNITY_VERSION_KNOWN 0
    #endif
#endif  // D_ENV_UNITY_VERSION_KNOWN

// 3.2.3
// D_ENV_UNITY_VERSION_AT_LEAST
//   macro: evaluates to 1 if the version is at least major.minor.patch; false
// when the version is unknown.
#ifndef D_ENV_UNITY_VERSION_AT_LEAST
    #define D_ENV_UNITY_VERSION_AT_LEAST(major, minor, patch)                  \
        D_ENV_TEST_VERSION_AT_LEAST(D_ENV_UNITY_VERSION, major, minor, patch)
#endif  // D_ENV_UNITY_VERSION_AT_LEAST


//==============================================================================
// 4.  CAPABILITIES
//==============================================================================

// 4.1    Extensions
//------------------------------------------------------------------------------
// 4.1.1
// D_ENV_UNITY_HAS_FIXTURE
//   feature: detect if <unity_fixture.h>, the fixture extension (TEST_GROUP,
// TEST_SETUP, RUN_TEST_GROUP), is includable.
#ifndef D_ENV_UNITY_HAS_FIXTURE
    #if D_ENV_TEST_HAS_INCLUDE(<unity_fixture.h>)
        #define D_ENV_UNITY_HAS_FIXTURE 1
    #else
        #define D_ENV_UNITY_HAS_FIXTURE 0
    #endif
#endif  // D_ENV_UNITY_HAS_FIXTURE


//==============================================================================
// 5.  LANGUAGE
//==============================================================================

// 5.1    Language requirement
//------------------------------------------------------------------------------
// 5.1.1
// D_ENV_UNITY_LANG_OK
//   feature: 1, as Unity is C89 and every C and C++ level takes it.
#ifndef D_ENV_UNITY_LANG_OK
    #define D_ENV_UNITY_LANG_OK 1
#endif  // D_ENV_UNITY_LANG_OK


//==============================================================================
// 6.  AVAILABILITY SUMMARY
//==============================================================================

// 6.1    Rolled-up availability
//------------------------------------------------------------------------------
// 6.1.1
// D_ENV_UNITY_AVAILABLE
//   feature: 1 when Unity can be used here: its header is present AND this
// translation unit's language takes it (D_ENV_UNITY_LANG_OK).
#ifndef D_ENV_UNITY_AVAILABLE
    #if ( (D_ENV_UNITY_HAS_HEADER) &&                                          \
          (D_ENV_UNITY_LANG_OK) )
        #define D_ENV_UNITY_AVAILABLE 1
    #else
        #define D_ENV_UNITY_AVAILABLE 0
    #endif
#endif  // D_ENV_UNITY_AVAILABLE


#endif  // DJINTERP_ENV_TEST_UNITY_ENV_UNITY_H
