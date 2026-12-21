/*******************************************************************************
* djinterp [env]                                                  env_libcheck.h
*
* djinterp Check environment detection.
*   The single home for compile-time detection tied to Check (libcheck), the
* C unit test framework, expressed through the D_ENV_LIBCHECK_* interface:
*     - header availability (<check.h>)                                    [1]
*     - whether Check was read before this header                          [2]
*     - the version, read when Check was included first                    [3]
*     - the language level it needs                                        [4]
*     - a rolled-up availability gate, D_ENV_LIBCHECK_AVAILABLE            [5]
*   The prefix is LIBCHECK, the name its packages and repository go by, as
* D_ENV_CHECK_* would read as a verb. Check's version macros are in check.h,
* among its declarations: this header does not include it to read them, so
* the version is known only when Check was included first, or when it is
* pre-defined. Its assertion macros are variadic, and need C99 (or C++11).
*   The header is found, not linked: whether libcheck was built for this
* toolchain is the build's question, not this header's.
*   Every flag is #ifndef-guarded, so a project may pre-define any
* D_ENV_LIBCHECK_* macro to override detection.
*   It requires env_test.h, for D_ENV_TEST_HAS_INCLUDE, the language level and
* the version encoding, and includes it itself. It is an opt-in module and may
* be included directly.
*
* HOW TO USE
* ----------
*   Nothing to call: include it, or env_test_frameworks.h, and read its flags
* with #if. D_ENV_LIBCHECK_AVAILABLE says whether Check's header is present
* and this translation unit can take it.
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
* path:      /inc/djinterp/modules/test/env/libcheck/env_libcheck.h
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
         1.  D_ENV_LIBCHECK_HAS_HEADER
2.  INCLUSION STATE
    ---------------
    1.  Read before this header
         1.  D_ENV_LIBCHECK_INCLUDED
3.  VERSION
    -------
    1.  Version components
         1.  D_ENV_LIBCHECK_VERSION_MAJOR
         2.  D_ENV_LIBCHECK_VERSION_MINOR
         3.  D_ENV_LIBCHECK_VERSION_PATCH
    2.  Encoded version
         1.  D_ENV_LIBCHECK_VERSION
         2.  D_ENV_LIBCHECK_VERSION_KNOWN
         3.  D_ENV_LIBCHECK_VERSION_AT_LEAST
4.  LANGUAGE
    --------
    1.  Language requirement
         1.  D_ENV_LIBCHECK_LANG_OK
5.  AVAILABILITY SUMMARY
    --------------------
    1.  Rolled-up availability
         1.  D_ENV_LIBCHECK_AVAILABLE
*/

#ifndef DJINTERP_ENV_TEST_LIBCHECK_ENV_LIBCHECK_H
#define DJINTERP_ENV_TEST_LIBCHECK_ENV_LIBCHECK_H 1

// djinterp
#include "../env_test.h"  // D_ENV_TEST_HAS_INCLUDE, D_ENV_TEST_LANG_*


//==============================================================================
// 1.  HEADER AVAILABILITY
//==============================================================================

// 1.1    Public header
//------------------------------------------------------------------------------
// 1.1.1
// D_ENV_LIBCHECK_HAS_HEADER
//   feature: detect if Check's public header <check.h> is includable.
#ifndef D_ENV_LIBCHECK_HAS_HEADER
    #if D_ENV_TEST_HAS_INCLUDE(<check.h>)
        #define D_ENV_LIBCHECK_HAS_HEADER 1
    #else
        #define D_ENV_LIBCHECK_HAS_HEADER 0
    #endif
#endif  // D_ENV_LIBCHECK_HAS_HEADER


//==============================================================================
// 2.  INCLUSION STATE
//==============================================================================
// read from the header's include guard when this header is first read: it
// says what was included before it, so include Check first for it to mean
// anything.

// 2.1    Read before this header
//------------------------------------------------------------------------------
// 2.1.1
// D_ENV_LIBCHECK_INCLUDED
//   feature: 1 when <check.h> was read before this header.
#ifndef D_ENV_LIBCHECK_INCLUDED
    #if defined(CHECK_H)
        #define D_ENV_LIBCHECK_INCLUDED 1
    #else
        #define D_ENV_LIBCHECK_INCLUDED 0
    #endif
#endif  // D_ENV_LIBCHECK_INCLUDED


//==============================================================================
// 3.  VERSION
//==============================================================================
// Check defines CHECK_MAJOR_VERSION, CHECK_MINOR_VERSION and
// CHECK_MICRO_VERSION in check.h; each component reads them when Check was
// included first, and 0, unknown, otherwise.

// 3.1    Version components
//------------------------------------------------------------------------------
// 3.1.1
// D_ENV_LIBCHECK_VERSION_MAJOR
//   feature: the major component of the version, or 0 when unknown.
#ifndef D_ENV_LIBCHECK_VERSION_MAJOR
    #ifdef CHECK_MAJOR_VERSION
        #define D_ENV_LIBCHECK_VERSION_MAJOR CHECK_MAJOR_VERSION
    #else
        #define D_ENV_LIBCHECK_VERSION_MAJOR 0
    #endif  // CHECK_MAJOR_VERSION
#endif  // D_ENV_LIBCHECK_VERSION_MAJOR

// 3.1.2
// D_ENV_LIBCHECK_VERSION_MINOR
//   feature: the minor component of the version, or 0 when unknown.
#ifndef D_ENV_LIBCHECK_VERSION_MINOR
    #ifdef CHECK_MINOR_VERSION
        #define D_ENV_LIBCHECK_VERSION_MINOR CHECK_MINOR_VERSION
    #else
        #define D_ENV_LIBCHECK_VERSION_MINOR 0
    #endif  // CHECK_MINOR_VERSION
#endif  // D_ENV_LIBCHECK_VERSION_MINOR

// 3.1.3
// D_ENV_LIBCHECK_VERSION_PATCH
//   feature: the patch component of the version (Check's micro), or 0 when
// unknown.
#ifndef D_ENV_LIBCHECK_VERSION_PATCH
    #ifdef CHECK_MICRO_VERSION
        #define D_ENV_LIBCHECK_VERSION_PATCH CHECK_MICRO_VERSION
    #else
        #define D_ENV_LIBCHECK_VERSION_PATCH 0
    #endif  // CHECK_MICRO_VERSION
#endif  // D_ENV_LIBCHECK_VERSION_PATCH

// 3.2    Encoded version
//------------------------------------------------------------------------------
// 3.2.1
// D_ENV_LIBCHECK_VERSION
//   feature: the version in env_test.h's encoding, or 0 when unknown.
#ifndef D_ENV_LIBCHECK_VERSION
    #define D_ENV_LIBCHECK_VERSION                                             \
        D_ENV_TEST_VERSION_ENCODE(D_ENV_LIBCHECK_VERSION_MAJOR,                \
                                  D_ENV_LIBCHECK_VERSION_MINOR,                \
                                  D_ENV_LIBCHECK_VERSION_PATCH)
#endif  // D_ENV_LIBCHECK_VERSION

// 3.2.2
// D_ENV_LIBCHECK_VERSION_KNOWN
//   feature: 1 when the version is known, 0 when it reads 0.
#ifndef D_ENV_LIBCHECK_VERSION_KNOWN
    #if D_ENV_LIBCHECK_VERSION
        #define D_ENV_LIBCHECK_VERSION_KNOWN 1
    #else
        #define D_ENV_LIBCHECK_VERSION_KNOWN 0
    #endif
#endif  // D_ENV_LIBCHECK_VERSION_KNOWN

// 3.2.3
// D_ENV_LIBCHECK_VERSION_AT_LEAST
//   macro: evaluates to 1 if the version is at least major.minor.patch; false
// when the version is unknown.
#ifndef D_ENV_LIBCHECK_VERSION_AT_LEAST
    #define D_ENV_LIBCHECK_VERSION_AT_LEAST(major, minor, patch)               \
        D_ENV_TEST_VERSION_AT_LEAST(D_ENV_LIBCHECK_VERSION,                    \
                                    major,                                     \
                                    minor,                                     \
                                    patch)
#endif  // D_ENV_LIBCHECK_VERSION_AT_LEAST


//==============================================================================
// 4.  LANGUAGE
//==============================================================================

// 4.1    Language requirement
//------------------------------------------------------------------------------
// 4.1.1
// D_ENV_LIBCHECK_LANG_OK
//   feature: 1 when this translation unit is C99 or later C, or C++11 or later
// C++ (D_ENV_TEST_LANG_C99_OR_CPP11), the levels Check's variadic assertion
// macros need.
#ifndef D_ENV_LIBCHECK_LANG_OK
    #if D_ENV_TEST_LANG_C99_OR_CPP11
        #define D_ENV_LIBCHECK_LANG_OK 1
    #else
        #define D_ENV_LIBCHECK_LANG_OK 0
    #endif
#endif  // D_ENV_LIBCHECK_LANG_OK


//==============================================================================
// 5.  AVAILABILITY SUMMARY
//==============================================================================

// 5.1    Rolled-up availability
//------------------------------------------------------------------------------
// 5.1.1
// D_ENV_LIBCHECK_AVAILABLE
//   feature: 1 when Check can be used here: its header is present AND this
// translation unit's language takes it (D_ENV_LIBCHECK_LANG_OK).
#ifndef D_ENV_LIBCHECK_AVAILABLE
    #if ( (D_ENV_LIBCHECK_HAS_HEADER) &&                                       \
          (D_ENV_LIBCHECK_LANG_OK) )
        #define D_ENV_LIBCHECK_AVAILABLE 1
    #else
        #define D_ENV_LIBCHECK_AVAILABLE 0
    #endif
#endif  // D_ENV_LIBCHECK_AVAILABLE


#endif  // DJINTERP_ENV_TEST_LIBCHECK_ENV_LIBCHECK_H
