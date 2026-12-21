/*******************************************************************************
* djinterp [env]                                                    env_cmocka.h
*
* djinterp cmocka environment detection.
*   The single home for compile-time detection tied to cmocka, the C unit test
* framework with mock objects, expressed through the D_ENV_CMOCKA_* interface:
*     - header availability (<cmocka.h>, <cmocka_version.h>)               [1]
*     - whether cmocka was read before this header                         [2]
*     - the version, from <cmocka_version.h>, and the release line         [3]
*     - the programming-by-contract header                                 [4]
*     - the language level the line needs                                  [5]
*     - a rolled-up availability gate, D_ENV_CMOCKA_AVAILABLE              [6]
*   cmocka has shipped <cmocka_version.h> since 2.0.0 (2025), so where
* <cmocka.h> is present and the version header is not, the line is 1.x. The
* 2.x line needs C99 (or C++11); 1.x takes C89, though it wants <stdarg.h>,
* <stddef.h>, <stdint.h> and <setjmp.h> included before <cmocka.h>.
*   The header is found, not linked: whether libcmocka was built for this
* toolchain is the build's question, not this header's.
*   Every flag is #ifndef-guarded, so a project may pre-define any
* D_ENV_CMOCKA_* macro to override detection.
*   It requires env_test.h, for D_ENV_TEST_HAS_INCLUDE, the language level and
* the version encoding, and includes it itself. It is an opt-in module and may
* be included directly.
*
* HOW TO USE
* ----------
*   Nothing to call: include it, or env_test_frameworks.h, and read its flags
* with #if. D_ENV_CMOCKA_AVAILABLE says whether cmocka's header is present and
* this translation unit can take it; D_ENV_CMOCKA_LINE, which line it is.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   Define any flag before this header is read, with -D or in a prefix header,
* and it is taken as given; otherwise each is detected from cmocka's headers
* and, where D_CFG_ENV_CMOCKA_PROBE_VERSION is 1 (cfg_env_cmocka.h),
* <cmocka_version.h>.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/env/cmocka/env_cmocka.h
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
         1.  D_ENV_CMOCKA_HAS_HEADER
         2.  D_ENV_CMOCKA_HAS_VERSION_HEADER
2.  INCLUSION STATE
    ---------------
    1.  Read before this header
         1.  D_ENV_CMOCKA_INCLUDED
3.  VERSION
    -------
    1.  Version probe
         1.  <cmocka_version.h>
    2.  Version components
         1.  D_ENV_CMOCKA_VERSION_MAJOR
         2.  D_ENV_CMOCKA_VERSION_MINOR
         3.  D_ENV_CMOCKA_VERSION_PATCH
    3.  Encoded version
         1.  D_ENV_CMOCKA_VERSION
         2.  D_ENV_CMOCKA_VERSION_KNOWN
         3.  D_ENV_CMOCKA_VERSION_AT_LEAST
    4.  Release line
         1.  D_ENV_CMOCKA_LINE
4.  CAPABILITIES
    ------------
    1.  Optional headers
         1.  D_ENV_CMOCKA_HAS_PBC
5.  LANGUAGE
    --------
    1.  Language requirement
         1.  D_ENV_CMOCKA_LANG_OK
6.  AVAILABILITY SUMMARY
    --------------------
    1.  Rolled-up availability
         1.  D_ENV_CMOCKA_AVAILABLE
*/

#ifndef DJINTERP_ENV_TEST_CMOCKA_ENV_CMOCKA_H
#define DJINTERP_ENV_TEST_CMOCKA_ENV_CMOCKA_H 1

// djinterp
#include "../env_test.h"  // D_ENV_TEST_HAS_INCLUDE, D_ENV_TEST_LANG_*
#include "../../config/env/cmocka/cfg_env_cmocka.h"  // D_CFG_ENV_CMOCKA_*


//==============================================================================
// 1.  HEADER AVAILABILITY
//==============================================================================

// 1.1    Public headers
//------------------------------------------------------------------------------
// 1.1.1
// D_ENV_CMOCKA_HAS_HEADER
//   feature: detect if cmocka's public header <cmocka.h> is includable.
#ifndef D_ENV_CMOCKA_HAS_HEADER
    #if D_ENV_TEST_HAS_INCLUDE(<cmocka.h>)
        #define D_ENV_CMOCKA_HAS_HEADER 1
    #else
        #define D_ENV_CMOCKA_HAS_HEADER 0
    #endif
#endif  // D_ENV_CMOCKA_HAS_HEADER

// 1.1.2
// D_ENV_CMOCKA_HAS_VERSION_HEADER
//   feature: detect if the version header <cmocka_version.h>, new in 2.0.0, is
// includable (it carries only the CMOCKA_VERSION_* macros).
#ifndef D_ENV_CMOCKA_HAS_VERSION_HEADER
    #if D_ENV_TEST_HAS_INCLUDE(<cmocka_version.h>)
        #define D_ENV_CMOCKA_HAS_VERSION_HEADER 1
    #else
        #define D_ENV_CMOCKA_HAS_VERSION_HEADER 0
    #endif
#endif  // D_ENV_CMOCKA_HAS_VERSION_HEADER


//==============================================================================
// 2.  INCLUSION STATE
//==============================================================================
// read from the header's include guard when this header is first read: it
// says what was included before it, so include cmocka first for it to mean
// anything.

// 2.1    Read before this header
//------------------------------------------------------------------------------
// 2.1.1
// D_ENV_CMOCKA_INCLUDED
//   feature: 1 when <cmocka.h> was read before this header.
#ifndef D_ENV_CMOCKA_INCLUDED
    #if defined(CMOCKA_H_)
        #define D_ENV_CMOCKA_INCLUDED 1
    #else
        #define D_ENV_CMOCKA_INCLUDED 0
    #endif
#endif  // D_ENV_CMOCKA_INCLUDED


//==============================================================================
// 3.  VERSION
//==============================================================================
// cmocka 2.x defines CMOCKA_VERSION_MAJOR, _MINOR and _MICRO in
// <cmocka_version.h>. When that header is present it is included; otherwise
// the version reads 0, unknown, and the line is told by the header's absence.

// 3.1    Version probe
//------------------------------------------------------------------------------
// 3.1.1
// <cmocka_version.h>
//   include: included when D_CFG_ENV_CMOCKA_PROBE_VERSION, cfg_env_cmocka.h's
// switch, is 1 and the header exists. It defines only the version macros, and
// brings in no declarations.
#if ( (D_CFG_ENV_CMOCKA_PROBE_VERSION) &&                                      \
      (D_ENV_CMOCKA_HAS_VERSION_HEADER) )
    // cmocka
    #include <cmocka_version.h>  // CMOCKA_VERSION_*
#endif

// 3.2    Version components
//------------------------------------------------------------------------------
// 3.2.1
// D_ENV_CMOCKA_VERSION_MAJOR
//   feature: the major component of the version, or 0 when unknown.
#ifndef D_ENV_CMOCKA_VERSION_MAJOR
    #ifdef CMOCKA_VERSION_MAJOR
        #define D_ENV_CMOCKA_VERSION_MAJOR CMOCKA_VERSION_MAJOR
    #else
        #define D_ENV_CMOCKA_VERSION_MAJOR 0
    #endif  // CMOCKA_VERSION_MAJOR
#endif  // D_ENV_CMOCKA_VERSION_MAJOR

// 3.2.2
// D_ENV_CMOCKA_VERSION_MINOR
//   feature: the minor component of the version, or 0 when unknown.
#ifndef D_ENV_CMOCKA_VERSION_MINOR
    #ifdef CMOCKA_VERSION_MINOR
        #define D_ENV_CMOCKA_VERSION_MINOR CMOCKA_VERSION_MINOR
    #else
        #define D_ENV_CMOCKA_VERSION_MINOR 0
    #endif  // CMOCKA_VERSION_MINOR
#endif  // D_ENV_CMOCKA_VERSION_MINOR

// 3.2.3
// D_ENV_CMOCKA_VERSION_PATCH
//   feature: the patch component of the version (cmocka's micro), or 0 when
// unknown.
#ifndef D_ENV_CMOCKA_VERSION_PATCH
    #ifdef CMOCKA_VERSION_MICRO
        #define D_ENV_CMOCKA_VERSION_PATCH CMOCKA_VERSION_MICRO
    #else
        #define D_ENV_CMOCKA_VERSION_PATCH 0
    #endif  // CMOCKA_VERSION_MICRO
#endif  // D_ENV_CMOCKA_VERSION_PATCH

// 3.3    Encoded version
//------------------------------------------------------------------------------
// 3.3.1
// D_ENV_CMOCKA_VERSION
//   feature: the version in env_test.h's encoding, or 0 when unknown.
#ifndef D_ENV_CMOCKA_VERSION
    #define D_ENV_CMOCKA_VERSION                                               \
        D_ENV_TEST_VERSION_ENCODE(D_ENV_CMOCKA_VERSION_MAJOR,                  \
                                  D_ENV_CMOCKA_VERSION_MINOR,                  \
                                  D_ENV_CMOCKA_VERSION_PATCH)
#endif  // D_ENV_CMOCKA_VERSION

// 3.3.2
// D_ENV_CMOCKA_VERSION_KNOWN
//   feature: 1 when the version is known, 0 when it reads 0.
#ifndef D_ENV_CMOCKA_VERSION_KNOWN
    #if D_ENV_CMOCKA_VERSION
        #define D_ENV_CMOCKA_VERSION_KNOWN 1
    #else
        #define D_ENV_CMOCKA_VERSION_KNOWN 0
    #endif
#endif  // D_ENV_CMOCKA_VERSION_KNOWN

// 3.3.3
// D_ENV_CMOCKA_VERSION_AT_LEAST
//   macro: evaluates to 1 if the version is at least major.minor.patch; false
// when the version is unknown.
#ifndef D_ENV_CMOCKA_VERSION_AT_LEAST
    #define D_ENV_CMOCKA_VERSION_AT_LEAST(major, minor, patch)                 \
        D_ENV_TEST_VERSION_AT_LEAST(D_ENV_CMOCKA_VERSION, major, minor, patch)
#endif  // D_ENV_CMOCKA_VERSION_AT_LEAST

// 3.4    Release line
//------------------------------------------------------------------------------
// 3.4.1
// D_ENV_CMOCKA_LINE
//   feature: the release line: the version's major where it is known; 2 where
// the version header is present; 1 where only <cmocka.h> is; 0 when neither.
#ifndef D_ENV_CMOCKA_LINE
    #if D_ENV_CMOCKA_VERSION_KNOWN
        #define D_ENV_CMOCKA_LINE D_ENV_CMOCKA_VERSION_MAJOR
    #elif D_ENV_CMOCKA_HAS_VERSION_HEADER
        #define D_ENV_CMOCKA_LINE 2
    #elif D_ENV_CMOCKA_HAS_HEADER
        #define D_ENV_CMOCKA_LINE 1
    #else
        #define D_ENV_CMOCKA_LINE 0
    #endif
#endif  // D_ENV_CMOCKA_LINE


//==============================================================================
// 4.  CAPABILITIES
//==============================================================================

// 4.1    Optional headers
//------------------------------------------------------------------------------
// 4.1.1
// D_ENV_CMOCKA_HAS_PBC
//   feature: detect if <cmocka_pbc.h>, the programming-by-contract assertions,
// is includable.
#ifndef D_ENV_CMOCKA_HAS_PBC
    #if D_ENV_TEST_HAS_INCLUDE(<cmocka_pbc.h>)
        #define D_ENV_CMOCKA_HAS_PBC 1
    #else
        #define D_ENV_CMOCKA_HAS_PBC 0
    #endif
#endif  // D_ENV_CMOCKA_HAS_PBC


//==============================================================================
// 5.  LANGUAGE
//==============================================================================

// 5.1    Language requirement
//------------------------------------------------------------------------------
// 5.1.1
// D_ENV_CMOCKA_LANG_OK
//   feature: 1 when this translation unit's language takes the line: from
// 2.x, C99 or later C, or C++11 or later C++ (D_ENV_TEST_LANG_C99_OR_CPP11);
// before, any level.
#ifndef D_ENV_CMOCKA_LANG_OK
    #if ( (D_ENV_CMOCKA_LINE < 2) ||                                           \
          (D_ENV_TEST_LANG_C99_OR_CPP11) )
        #define D_ENV_CMOCKA_LANG_OK 1
    #else
        #define D_ENV_CMOCKA_LANG_OK 0
    #endif
#endif  // D_ENV_CMOCKA_LANG_OK


//==============================================================================
// 6.  AVAILABILITY SUMMARY
//==============================================================================

// 6.1    Rolled-up availability
//------------------------------------------------------------------------------
// 6.1.1
// D_ENV_CMOCKA_AVAILABLE
//   feature: 1 when cmocka can be used here: its header is present AND this
// translation unit's language takes it (D_ENV_CMOCKA_LANG_OK).
#ifndef D_ENV_CMOCKA_AVAILABLE
    #if ( (D_ENV_CMOCKA_HAS_HEADER) &&                                         \
          (D_ENV_CMOCKA_LANG_OK) )
        #define D_ENV_CMOCKA_AVAILABLE 1
    #else
        #define D_ENV_CMOCKA_AVAILABLE 0
    #endif
#endif  // D_ENV_CMOCKA_AVAILABLE


#endif  // DJINTERP_ENV_TEST_CMOCKA_ENV_CMOCKA_H
