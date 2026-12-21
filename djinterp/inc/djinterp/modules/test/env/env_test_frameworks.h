/*******************************************************************************
* djinterp [env]                                           env_test_frameworks.h
*
* djinterp test-framework environment detection: every framework, rolled up.
*   Includes each framework header under this folder and gathers their answers
* into sets, expressed through the D_ENV_TEST_FW_* identifiers and the
* D_ENV_TEST_FRAMEWORKS_* sets:
*     - one bit for each framework, and the C and the C++ groups           [1]
*     - the sets of frameworks whose headers are present, that this
*       translation unit can use, and that were read before it            [2]
*     - a count, and tests on the sets                                     [3]
*   The frameworks: GoogleTest and GoogleMock, Catch2, doctest, Boost.Test
* and CppUnit, written for C++; Criterion, Unity, cmocka, Check and CUnit,
* written for C (Criterion for C++ as well). Each framework's own header says
* more about it than its bit here: its version, its line, its capabilities.
*   Every flag is #ifndef-guarded, so a project may pre-define any of them,
* or any framework header's, to override detection.
*   It requires the framework headers, and includes them itself. It is an
* opt-in module and may be included directly.
*
* HOW TO USE
* ----------
*   Nothing to call: include it and read its sets with #if, or test one
* framework with D_ENV_TEST_HAS_FRAMEWORK(D_ENV_TEST_FW_GTEST).
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   Define any flag before this header is read, with -D or in a prefix header,
* and it is taken as given; the framework headers' knobs are in their own
* configuration headers. It has no D_CFG_ knob of its own.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/env/env_test_frameworks.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.12
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FRAMEWORK IDENTIFIERS
    ---------------------
    1.  Written for C++
         1.  D_ENV_TEST_FW_GTEST
         2.  D_ENV_TEST_FW_GMOCK
         3.  D_ENV_TEST_FW_CATCH2
         4.  D_ENV_TEST_FW_DOCTEST
         5.  D_ENV_TEST_FW_BOOST_TEST
         6.  D_ENV_TEST_FW_CPPUNIT
    2.  Written for C
         1.  D_ENV_TEST_FW_CRITERION
         2.  D_ENV_TEST_FW_UNITY
         3.  D_ENV_TEST_FW_CMOCKA
         4.  D_ENV_TEST_FW_LIBCHECK
         5.  D_ENV_TEST_FW_CUNIT
    3.  Groups
         1.  D_ENV_TEST_FW_CPP_GROUP
         2.  D_ENV_TEST_FW_C_GROUP
         3.  D_ENV_TEST_FW_ALL
2.  FRAMEWORK SETS
    --------------
    1.  Sets
         1.  D_ENV_TEST_FRAMEWORKS_PRESENT
         2.  D_ENV_TEST_FRAMEWORKS_AVAILABLE
         3.  D_ENV_TEST_FRAMEWORKS_INCLUDED
3.  QUERIES
    -------
    1.  Counts and tests
         1.  D_ENV_TEST_FRAMEWORK_COUNT
         2.  D_ENV_TEST_HAS_FRAMEWORK
         3.  D_ENV_TEST_HAS_ANY_FRAMEWORK
*/

#ifndef DJINTERP_ENV_TEST_FRAMEWORKS_H
#define DJINTERP_ENV_TEST_FRAMEWORKS_H 1

// djinterp
#include "./env_test.h"                     // D_ENV_TEST_HAS_INCLUDE
#include "./boost_test/env_boost_test.h"    // D_ENV_BOOST_TEST_*
#include "./catch2/env_catch2.h"            // D_ENV_CATCH2_*
#include "./cmocka/env_cmocka.h"            // D_ENV_CMOCKA_*
#include "./cppunit/env_cppunit.h"          // D_ENV_CPPUNIT_*
#include "./criterion/env_criterion.h"      // D_ENV_CRITERION_*
#include "./cunit/env_cunit.h"              // D_ENV_CUNIT_*
#include "./doctest/env_doctest.h"          // D_ENV_DOCTEST_*
#include "./gtest/env_gtest.h"              // D_ENV_GTEST_*
#include "./libcheck/env_libcheck.h"        // D_ENV_LIBCHECK_*
#include "./unity/env_unity.h"              // D_ENV_UNITY_*


//==============================================================================
// 1.  FRAMEWORK IDENTIFIERS
//==============================================================================
// one bit for each framework, so that a set of them is one number. GoogleMock
// has a bit of its own, though it ships with GoogleTest, as it can be absent
// where GoogleTest is present.

// 1.1    Written for C++
//------------------------------------------------------------------------------
// 1.1.1
// D_ENV_TEST_FW_GTEST
//   constant: GoogleTest's bit.
#ifndef D_ENV_TEST_FW_GTEST
    #define D_ENV_TEST_FW_GTEST 0x0001
#endif  // D_ENV_TEST_FW_GTEST

// 1.1.2
// D_ENV_TEST_FW_GMOCK
//   constant: GoogleMock's bit.
#ifndef D_ENV_TEST_FW_GMOCK
    #define D_ENV_TEST_FW_GMOCK 0x0002
#endif  // D_ENV_TEST_FW_GMOCK

// 1.1.3
// D_ENV_TEST_FW_CATCH2
//   constant: Catch2's bit.
#ifndef D_ENV_TEST_FW_CATCH2
    #define D_ENV_TEST_FW_CATCH2 0x0004
#endif  // D_ENV_TEST_FW_CATCH2

// 1.1.4
// D_ENV_TEST_FW_DOCTEST
//   constant: doctest's bit.
#ifndef D_ENV_TEST_FW_DOCTEST
    #define D_ENV_TEST_FW_DOCTEST 0x0008
#endif  // D_ENV_TEST_FW_DOCTEST

// 1.1.5
// D_ENV_TEST_FW_BOOST_TEST
//   constant: Boost.Test's bit.
#ifndef D_ENV_TEST_FW_BOOST_TEST
    #define D_ENV_TEST_FW_BOOST_TEST 0x0010
#endif  // D_ENV_TEST_FW_BOOST_TEST

// 1.1.6
// D_ENV_TEST_FW_CPPUNIT
//   constant: CppUnit's bit.
#ifndef D_ENV_TEST_FW_CPPUNIT
    #define D_ENV_TEST_FW_CPPUNIT 0x0020
#endif  // D_ENV_TEST_FW_CPPUNIT

// 1.2    Written for C
//------------------------------------------------------------------------------
// 1.2.1
// D_ENV_TEST_FW_CRITERION
//   constant: Criterion's bit.
#ifndef D_ENV_TEST_FW_CRITERION
    #define D_ENV_TEST_FW_CRITERION 0x0040
#endif  // D_ENV_TEST_FW_CRITERION

// 1.2.2
// D_ENV_TEST_FW_UNITY
//   constant: Unity's bit.
#ifndef D_ENV_TEST_FW_UNITY
    #define D_ENV_TEST_FW_UNITY 0x0080
#endif  // D_ENV_TEST_FW_UNITY

// 1.2.3
// D_ENV_TEST_FW_CMOCKA
//   constant: cmocka's bit.
#ifndef D_ENV_TEST_FW_CMOCKA
    #define D_ENV_TEST_FW_CMOCKA 0x0100
#endif  // D_ENV_TEST_FW_CMOCKA

// 1.2.4
// D_ENV_TEST_FW_LIBCHECK
//   constant: Check's bit.
#ifndef D_ENV_TEST_FW_LIBCHECK
    #define D_ENV_TEST_FW_LIBCHECK 0x0200
#endif  // D_ENV_TEST_FW_LIBCHECK

// 1.2.5
// D_ENV_TEST_FW_CUNIT
//   constant: CUnit's bit.
#ifndef D_ENV_TEST_FW_CUNIT
    #define D_ENV_TEST_FW_CUNIT 0x0400
#endif  // D_ENV_TEST_FW_CUNIT

// 1.3    Groups
//------------------------------------------------------------------------------
// 1.3.1
// D_ENV_TEST_FW_CPP_GROUP
//   constant: the frameworks written for C++, which only a C++ translation
// unit can use.
#ifndef D_ENV_TEST_FW_CPP_GROUP
    #define D_ENV_TEST_FW_CPP_GROUP                                            \
        ( D_ENV_TEST_FW_GTEST      |                                           \
          D_ENV_TEST_FW_GMOCK      |                                           \
          D_ENV_TEST_FW_CATCH2     |                                           \
          D_ENV_TEST_FW_DOCTEST    |                                           \
          D_ENV_TEST_FW_BOOST_TEST |                                           \
          D_ENV_TEST_FW_CPPUNIT )
#endif  // D_ENV_TEST_FW_CPP_GROUP

// 1.3.2
// D_ENV_TEST_FW_C_GROUP
//   constant: the frameworks written for C, which a C or a C++ translation
// unit can use.
#ifndef D_ENV_TEST_FW_C_GROUP
    #define D_ENV_TEST_FW_C_GROUP                                              \
        ( D_ENV_TEST_FW_CRITERION |                                            \
          D_ENV_TEST_FW_UNITY     |                                            \
          D_ENV_TEST_FW_CMOCKA    |                                            \
          D_ENV_TEST_FW_LIBCHECK  |                                            \
          D_ENV_TEST_FW_CUNIT )
#endif  // D_ENV_TEST_FW_C_GROUP

// 1.3.3
// D_ENV_TEST_FW_ALL
//   constant: every framework these headers detect.
#ifndef D_ENV_TEST_FW_ALL
    #define D_ENV_TEST_FW_ALL                                                  \
        ( D_ENV_TEST_FW_CPP_GROUP | D_ENV_TEST_FW_C_GROUP )
#endif  // D_ENV_TEST_FW_ALL


//==============================================================================
// 2.  FRAMEWORK SETS
//==============================================================================
// each set ORs together the bits of the frameworks one flag of theirs holds
// for. GoogleMock's bit follows its own flags, D_ENV_GTEST_HAS_GMOCK_HEADER,
// D_ENV_GTEST_GMOCK_AVAILABLE and D_ENV_GTEST_GMOCK_INCLUDED.

// 2.1    Sets
//------------------------------------------------------------------------------
// 2.1.1
// D_ENV_TEST_FRAMEWORKS_PRESENT
//   feature: the frameworks whose headers are present (D_ENV_*_HAS_HEADER),
// whatever this translation unit's language.
#ifndef D_ENV_TEST_FRAMEWORKS_PRESENT
    #define D_ENV_TEST_FRAMEWORKS_PRESENT                                      \
        ( ((D_ENV_GTEST_HAS_HEADER)       ? D_ENV_TEST_FW_GTEST      : 0) |    \
          ((D_ENV_GTEST_HAS_GMOCK_HEADER) ? D_ENV_TEST_FW_GMOCK      : 0) |    \
          ((D_ENV_CATCH2_HAS_HEADER)      ? D_ENV_TEST_FW_CATCH2     : 0) |    \
          ((D_ENV_DOCTEST_HAS_HEADER)     ? D_ENV_TEST_FW_DOCTEST    : 0) |    \
          ((D_ENV_BOOST_TEST_HAS_HEADER)  ? D_ENV_TEST_FW_BOOST_TEST : 0) |    \
          ((D_ENV_CPPUNIT_HAS_HEADER)     ? D_ENV_TEST_FW_CPPUNIT    : 0) |    \
          ((D_ENV_CRITERION_HAS_HEADER)   ? D_ENV_TEST_FW_CRITERION  : 0) |    \
          ((D_ENV_UNITY_HAS_HEADER)       ? D_ENV_TEST_FW_UNITY      : 0) |    \
          ((D_ENV_CMOCKA_HAS_HEADER)      ? D_ENV_TEST_FW_CMOCKA     : 0) |    \
          ((D_ENV_LIBCHECK_HAS_HEADER)    ? D_ENV_TEST_FW_LIBCHECK   : 0) |    \
          ((D_ENV_CUNIT_HAS_HEADER)       ? D_ENV_TEST_FW_CUNIT      : 0) )
#endif  // D_ENV_TEST_FRAMEWORKS_PRESENT

// 2.1.2
// D_ENV_TEST_FRAMEWORKS_AVAILABLE
//   feature: the frameworks this translation unit can use (D_ENV_*_AVAILABLE):
// present, and in a language and at a level that takes them.
#ifndef D_ENV_TEST_FRAMEWORKS_AVAILABLE
    #define D_ENV_TEST_FRAMEWORKS_AVAILABLE                                    \
        ( ((D_ENV_GTEST_AVAILABLE)       ? D_ENV_TEST_FW_GTEST      : 0) |     \
          ((D_ENV_GTEST_GMOCK_AVAILABLE) ? D_ENV_TEST_FW_GMOCK      : 0) |     \
          ((D_ENV_CATCH2_AVAILABLE)      ? D_ENV_TEST_FW_CATCH2     : 0) |     \
          ((D_ENV_DOCTEST_AVAILABLE)     ? D_ENV_TEST_FW_DOCTEST    : 0) |     \
          ((D_ENV_BOOST_TEST_AVAILABLE)  ? D_ENV_TEST_FW_BOOST_TEST : 0) |     \
          ((D_ENV_CPPUNIT_AVAILABLE)     ? D_ENV_TEST_FW_CPPUNIT    : 0) |     \
          ((D_ENV_CRITERION_AVAILABLE)   ? D_ENV_TEST_FW_CRITERION  : 0) |     \
          ((D_ENV_UNITY_AVAILABLE)       ? D_ENV_TEST_FW_UNITY      : 0) |     \
          ((D_ENV_CMOCKA_AVAILABLE)      ? D_ENV_TEST_FW_CMOCKA     : 0) |     \
          ((D_ENV_LIBCHECK_AVAILABLE)    ? D_ENV_TEST_FW_LIBCHECK   : 0) |     \
          ((D_ENV_CUNIT_AVAILABLE)       ? D_ENV_TEST_FW_CUNIT      : 0) )
#endif  // D_ENV_TEST_FRAMEWORKS_AVAILABLE

// 2.1.3
// D_ENV_TEST_FRAMEWORKS_INCLUDED
//   feature: the frameworks read before the framework headers were
// (D_ENV_*_INCLUDED).
#ifndef D_ENV_TEST_FRAMEWORKS_INCLUDED
    #define D_ENV_TEST_FRAMEWORKS_INCLUDED                                     \
        ( ((D_ENV_GTEST_INCLUDED)       ? D_ENV_TEST_FW_GTEST      : 0) |      \
          ((D_ENV_GTEST_GMOCK_INCLUDED) ? D_ENV_TEST_FW_GMOCK      : 0) |      \
          ((D_ENV_CATCH2_INCLUDED)      ? D_ENV_TEST_FW_CATCH2     : 0) |      \
          ((D_ENV_DOCTEST_INCLUDED)     ? D_ENV_TEST_FW_DOCTEST    : 0) |      \
          ((D_ENV_BOOST_TEST_INCLUDED)  ? D_ENV_TEST_FW_BOOST_TEST : 0) |      \
          ((D_ENV_CPPUNIT_INCLUDED)     ? D_ENV_TEST_FW_CPPUNIT    : 0) |      \
          ((D_ENV_CRITERION_INCLUDED)   ? D_ENV_TEST_FW_CRITERION  : 0) |      \
          ((D_ENV_UNITY_INCLUDED)       ? D_ENV_TEST_FW_UNITY      : 0) |      \
          ((D_ENV_CMOCKA_INCLUDED)      ? D_ENV_TEST_FW_CMOCKA     : 0) |      \
          ((D_ENV_LIBCHECK_INCLUDED)    ? D_ENV_TEST_FW_LIBCHECK   : 0) |      \
          ((D_ENV_CUNIT_INCLUDED)       ? D_ENV_TEST_FW_CUNIT      : 0) )
#endif  // D_ENV_TEST_FRAMEWORKS_INCLUDED


//==============================================================================
// 3.  QUERIES
//==============================================================================

// 3.1    Counts and tests
//------------------------------------------------------------------------------
// 3.1.1
// D_ENV_TEST_FRAMEWORK_COUNT
//   feature: the number of frameworks this translation unit can use, the bits
// D_ENV_TEST_FRAMEWORKS_AVAILABLE holds.
#ifndef D_ENV_TEST_FRAMEWORK_COUNT
    #define D_ENV_TEST_FRAMEWORK_COUNT                                         \
        ( ((D_ENV_GTEST_AVAILABLE)       ? 1 : 0) +                            \
          ((D_ENV_GTEST_GMOCK_AVAILABLE) ? 1 : 0) +                            \
          ((D_ENV_CATCH2_AVAILABLE)      ? 1 : 0) +                            \
          ((D_ENV_DOCTEST_AVAILABLE)     ? 1 : 0) +                            \
          ((D_ENV_BOOST_TEST_AVAILABLE)  ? 1 : 0) +                            \
          ((D_ENV_CPPUNIT_AVAILABLE)     ? 1 : 0) +                            \
          ((D_ENV_CRITERION_AVAILABLE)   ? 1 : 0) +                            \
          ((D_ENV_UNITY_AVAILABLE)       ? 1 : 0) +                            \
          ((D_ENV_CMOCKA_AVAILABLE)      ? 1 : 0) +                            \
          ((D_ENV_LIBCHECK_AVAILABLE)    ? 1 : 0) +                            \
          ((D_ENV_CUNIT_AVAILABLE)       ? 1 : 0) )
#endif  // D_ENV_TEST_FRAMEWORK_COUNT

// 3.1.2
// D_ENV_TEST_HAS_FRAMEWORK
//   macro: evaluates to 1 if this translation unit can use every framework
// whose bit FRAMEWORKS holds, e.g.
// D_ENV_TEST_HAS_FRAMEWORK(D_ENV_TEST_FW_GTEST | D_ENV_TEST_FW_GMOCK).
#ifndef D_ENV_TEST_HAS_FRAMEWORK
    #define D_ENV_TEST_HAS_FRAMEWORK(FRAMEWORKS)                               \
        ( (D_ENV_TEST_FRAMEWORKS_AVAILABLE & (FRAMEWORKS)) == (FRAMEWORKS) )
#endif  // D_ENV_TEST_HAS_FRAMEWORK

// 3.1.3
// D_ENV_TEST_HAS_ANY_FRAMEWORK
//   feature: 1 when this translation unit can use at least one framework.
#ifndef D_ENV_TEST_HAS_ANY_FRAMEWORK
    #if D_ENV_TEST_FRAMEWORKS_AVAILABLE
        #define D_ENV_TEST_HAS_ANY_FRAMEWORK 1
    #else
        #define D_ENV_TEST_HAS_ANY_FRAMEWORK 0
    #endif
#endif  // D_ENV_TEST_HAS_ANY_FRAMEWORK


#endif  // DJINTERP_ENV_TEST_FRAMEWORKS_H
