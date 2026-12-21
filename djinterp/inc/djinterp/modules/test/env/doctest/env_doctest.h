/*******************************************************************************
* djinterp [env]                                                   env_doctest.h
*
* djinterp doctest environment detection.
*   The single home for compile-time detection tied to doctest, expressed
* through the D_ENV_DOCTEST_* interface:
*     - header availability (<doctest/doctest.h>, <doctest.h>)             [1]
*     - whether doctest was read before this header                        [2]
*     - the version, read when doctest was included first                  [3]
*     - the C++ level it needs                                             [4]
*     - a rolled-up availability gate, D_ENV_DOCTEST_AVAILABLE             [5]
*   doctest is one header, and its version macros are in it, among its whole
* API: this header does not include it to read them. The version is known only
* when doctest was included first, or when it is pre-defined.
*   Every flag is #ifndef-guarded, so a project may pre-define any
* D_ENV_DOCTEST_* macro to override detection.
*   It requires env_test.h, for D_ENV_TEST_HAS_INCLUDE and the version
* encoding, and includes it itself. It is an opt-in module and may be included
* directly.
*
* HOW TO USE
* ----------
*   Nothing to call: include it, or env_test_frameworks.h, and read its flags
* with #if. D_ENV_DOCTEST_AVAILABLE says whether doctest's header is present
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
* path:      /inc/djinterp/modules/test/env/doctest/env_doctest.h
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
         1.  D_ENV_DOCTEST_HAS_HEADER
2.  INCLUSION STATE
    ---------------
    1.  Read before this header
         1.  D_ENV_DOCTEST_INCLUDED
3.  VERSION
    -------
    1.  Version components
         1.  D_ENV_DOCTEST_VERSION_MAJOR
         2.  D_ENV_DOCTEST_VERSION_MINOR
         3.  D_ENV_DOCTEST_VERSION_PATCH
    2.  Encoded version
         1.  D_ENV_DOCTEST_VERSION
         2.  D_ENV_DOCTEST_VERSION_KNOWN
         3.  D_ENV_DOCTEST_VERSION_AT_LEAST
4.  LANGUAGE
    --------
    1.  Language requirement
         1.  D_ENV_DOCTEST_CPP_LEVEL
         2.  D_ENV_DOCTEST_LANG_OK
5.  AVAILABILITY SUMMARY
    --------------------
    1.  Rolled-up availability
         1.  D_ENV_DOCTEST_AVAILABLE
*/

#ifndef DJINTERP_ENV_TEST_DOCTEST_ENV_DOCTEST_H
#define DJINTERP_ENV_TEST_DOCTEST_ENV_DOCTEST_H 1

// djinterp
#include "../env_test.h"  // D_ENV_TEST_HAS_INCLUDE, D_ENV_TEST_VERSION_*


//==============================================================================
// 1.  HEADER AVAILABILITY
//==============================================================================

// 1.1    Public header
//------------------------------------------------------------------------------
// 1.1.1
// D_ENV_DOCTEST_HAS_HEADER
//   feature: detect if doctest's header is includable, as <doctest/doctest.h>
// (where its install puts it) or <doctest.h> (where a project that vendors it
// usually does).
#ifndef D_ENV_DOCTEST_HAS_HEADER
    #if ( (D_ENV_TEST_HAS_INCLUDE(<doctest/doctest.h>)) ||                     \
          (D_ENV_TEST_HAS_INCLUDE(<doctest.h>)) )
        #define D_ENV_DOCTEST_HAS_HEADER 1
    #else
        #define D_ENV_DOCTEST_HAS_HEADER 0
    #endif
#endif  // D_ENV_DOCTEST_HAS_HEADER


//==============================================================================
// 2.  INCLUSION STATE
//==============================================================================
// read from the header's include guard when this header is first read: it
// says what was included before it, so include doctest first for it to mean
// anything.

// 2.1    Read before this header
//------------------------------------------------------------------------------
// 2.1.1
// D_ENV_DOCTEST_INCLUDED
//   feature: 1 when doctest's header was read before this header.
#ifndef D_ENV_DOCTEST_INCLUDED
    #if defined(DOCTEST_LIBRARY_INCLUDED)
        #define D_ENV_DOCTEST_INCLUDED 1
    #else
        #define D_ENV_DOCTEST_INCLUDED 0
    #endif
#endif  // D_ENV_DOCTEST_INCLUDED


//==============================================================================
// 3.  VERSION
//==============================================================================
// doctest defines DOCTEST_VERSION_MAJOR, _MINOR and _PATCH in its one header;
// each component reads them when doctest was included first, and 0, unknown,
// otherwise.

// 3.1    Version components
//------------------------------------------------------------------------------
// 3.1.1
// D_ENV_DOCTEST_VERSION_MAJOR
//   feature: the major component of the version, or 0 when unknown.
#ifndef D_ENV_DOCTEST_VERSION_MAJOR
    #ifdef DOCTEST_VERSION_MAJOR
        #define D_ENV_DOCTEST_VERSION_MAJOR DOCTEST_VERSION_MAJOR
    #else
        #define D_ENV_DOCTEST_VERSION_MAJOR 0
    #endif  // DOCTEST_VERSION_MAJOR
#endif  // D_ENV_DOCTEST_VERSION_MAJOR

// 3.1.2
// D_ENV_DOCTEST_VERSION_MINOR
//   feature: the minor component of the version, or 0 when unknown.
#ifndef D_ENV_DOCTEST_VERSION_MINOR
    #ifdef DOCTEST_VERSION_MINOR
        #define D_ENV_DOCTEST_VERSION_MINOR DOCTEST_VERSION_MINOR
    #else
        #define D_ENV_DOCTEST_VERSION_MINOR 0
    #endif  // DOCTEST_VERSION_MINOR
#endif  // D_ENV_DOCTEST_VERSION_MINOR

// 3.1.3
// D_ENV_DOCTEST_VERSION_PATCH
//   feature: the patch component of the version, or 0 when unknown.
#ifndef D_ENV_DOCTEST_VERSION_PATCH
    #ifdef DOCTEST_VERSION_PATCH
        #define D_ENV_DOCTEST_VERSION_PATCH DOCTEST_VERSION_PATCH
    #else
        #define D_ENV_DOCTEST_VERSION_PATCH 0
    #endif  // DOCTEST_VERSION_PATCH
#endif  // D_ENV_DOCTEST_VERSION_PATCH

// 3.2    Encoded version
//------------------------------------------------------------------------------
// 3.2.1
// D_ENV_DOCTEST_VERSION
//   feature: the version in env_test.h's encoding, or 0 when unknown.
#ifndef D_ENV_DOCTEST_VERSION
    #define D_ENV_DOCTEST_VERSION                                              \
        D_ENV_TEST_VERSION_ENCODE(D_ENV_DOCTEST_VERSION_MAJOR,                 \
                                  D_ENV_DOCTEST_VERSION_MINOR,                 \
                                  D_ENV_DOCTEST_VERSION_PATCH)
#endif  // D_ENV_DOCTEST_VERSION

// 3.2.2
// D_ENV_DOCTEST_VERSION_KNOWN
//   feature: 1 when the version is known, 0 when it reads 0.
#ifndef D_ENV_DOCTEST_VERSION_KNOWN
    #if D_ENV_DOCTEST_VERSION
        #define D_ENV_DOCTEST_VERSION_KNOWN 1
    #else
        #define D_ENV_DOCTEST_VERSION_KNOWN 0
    #endif
#endif  // D_ENV_DOCTEST_VERSION_KNOWN

// 3.2.3
// D_ENV_DOCTEST_VERSION_AT_LEAST
//   macro: evaluates to 1 if the version is at least major.minor.patch; false
// when the version is unknown.
#ifndef D_ENV_DOCTEST_VERSION_AT_LEAST
    #define D_ENV_DOCTEST_VERSION_AT_LEAST(major, minor, patch)                \
        D_ENV_TEST_VERSION_AT_LEAST(D_ENV_DOCTEST_VERSION, major, minor, patch)
#endif  // D_ENV_DOCTEST_VERSION_AT_LEAST


//==============================================================================
// 4.  LANGUAGE
//==============================================================================

// 4.1    Language requirement
//------------------------------------------------------------------------------
// 4.1.1
// D_ENV_DOCTEST_CPP_LEVEL
//   feature: the C++ level doctest needs, as its year's last two digits: 11.
#ifndef D_ENV_DOCTEST_CPP_LEVEL
    #define D_ENV_DOCTEST_CPP_LEVEL 11
#endif  // D_ENV_DOCTEST_CPP_LEVEL

// 4.1.2
// D_ENV_DOCTEST_LANG_OK
//   feature: 1 when this translation unit is C++11 or later, 0 otherwise (and
// always 0 in C).
#ifndef D_ENV_DOCTEST_LANG_OK
    #if D_ENV_LANG_IS_CPP11_OR_HIGHER
        #define D_ENV_DOCTEST_LANG_OK 1
    #else
        #define D_ENV_DOCTEST_LANG_OK 0
    #endif
#endif  // D_ENV_DOCTEST_LANG_OK


//==============================================================================
// 5.  AVAILABILITY SUMMARY
//==============================================================================

// 5.1    Rolled-up availability
//------------------------------------------------------------------------------
// 5.1.1
// D_ENV_DOCTEST_AVAILABLE
//   feature: 1 when doctest can be used here: its header is present AND this
// translation unit's language takes it (D_ENV_DOCTEST_LANG_OK).
#ifndef D_ENV_DOCTEST_AVAILABLE
    #if ( (D_ENV_DOCTEST_HAS_HEADER) &&                                        \
          (D_ENV_DOCTEST_LANG_OK) )
        #define D_ENV_DOCTEST_AVAILABLE 1
    #else
        #define D_ENV_DOCTEST_AVAILABLE 0
    #endif
#endif  // D_ENV_DOCTEST_AVAILABLE


#endif  // DJINTERP_ENV_TEST_DOCTEST_ENV_DOCTEST_H
