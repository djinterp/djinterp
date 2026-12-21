/*******************************************************************************
* djinterp [env]                                                      env_test.h
*
* djinterp test-framework environment detection: the base.
*   What the per-framework headers under this folder share, expressed through
* the D_ENV_TEST_* interface:
*     - the __has_include feature probe (D_ENV_TEST_HAS_INCLUDE)           [1]
*     - the language level the C frameworks' variadic macros need          [2]
*     - the one version encoding every framework's version is given in    [3]
*   Each framework header, env_boost_test.h through env_unity.h, includes this
* one and detects one framework: whether its headers are present, whether they
* were read before it, its version where the framework publishes one, a few
* capabilities its headers show, and whether this translation unit's language
* can take it. env_test_frameworks.h includes them all and rolls them up.
*   These headers only detect. Nothing here includes a framework's API or
* links to it; running another framework's tests through DTest, or reporting
* DTest's results to one, is later work, and builds on these answers.
*   Every flag is #ifndef-guarded, so a project may pre-define any D_ENV_TEST_*
* macro to override detection.
*   It requires env_lang.h, for the D_ENV_LANG_* predicates, and includes it
* itself. It is an opt-in module and may be included directly.
*
* HOW TO USE
* ----------
*   Nothing to call: include a framework's header, or env_test_frameworks.h for
* all of them, and read its flags with #if. This header is for the framework
* headers; a caller rarely needs it alone.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   Define any flag before this header is read, with -D or in a prefix header,
* and it is taken as given; otherwise each is detected from the toolchain. It
* has no D_CFG_ knob.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/env/env_test.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.12
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FEATURE PROBE
    -------------
    1.  The __has_include probe
         1.  D_ENV_TEST_CAN_PROBE_INCLUDE
         2.  D_ENV_TEST_HAS_INCLUDE
2.  LANGUAGE LEVEL
    --------------
    1.  Variadic macros
         1.  D_ENV_TEST_LANG_C99_OR_CPP11
3.  VERSION ENCODING
    ----------------
    1.  Encoding and comparison
         1.  D_ENV_TEST_VERSION_ENCODE
         2.  D_ENV_TEST_VERSION_AT_LEAST
*/

#ifndef DJINTERP_ENV_TEST_H
#define DJINTERP_ENV_TEST_H 1

// djinterp
#include "../../../env/env_lang.h"  // D_ENV_LANG_USING_CPP, D_ENV_LANG_IS_*


//==============================================================================
// 1.  FEATURE PROBE
//==============================================================================
// __has_include is a preprocessor operator standardized in C++17 and C23, and
// available as an extension in GCC, Clang and MSVC 2017+ well before that.
// The wrapper collapses to 0 on a toolchain that lacks it, so that a framework
// header never spells the defined(__has_include) guard itself; there, every
// framework reads as absent unless its flags are pre-defined.

// 1.1    The __has_include probe
//------------------------------------------------------------------------------
// 1.1.1
// D_ENV_TEST_CAN_PROBE_INCLUDE
//   feature: 1 when the __has_include operator is usable, 0 otherwise.
#ifndef D_ENV_TEST_CAN_PROBE_INCLUDE
    #if defined(__has_include)
        #define D_ENV_TEST_CAN_PROBE_INCLUDE 1
    #else
        #define D_ENV_TEST_CAN_PROBE_INCLUDE 0
    #endif
#endif  // D_ENV_TEST_CAN_PROBE_INCLUDE

// 1.1.2
// D_ENV_TEST_HAS_INCLUDE
//   macro: evaluates to 1 if HEADER is includable, 0 otherwise (and 0 on a
// toolchain without __has_include). HEADER is spelled exactly as in an
// #include directive, e.g. D_ENV_TEST_HAS_INCLUDE(<gtest/gtest.h>).
#ifndef D_ENV_TEST_HAS_INCLUDE
    #if D_ENV_TEST_CAN_PROBE_INCLUDE
        #define D_ENV_TEST_HAS_INCLUDE(HEADER) __has_include(HEADER)
    #else
        #define D_ENV_TEST_HAS_INCLUDE(HEADER) 0
    #endif
#endif  // D_ENV_TEST_HAS_INCLUDE


//==============================================================================
// 2.  LANGUAGE LEVEL
//==============================================================================
// the C++ frameworks name the C++ level they need, which env_lang.h's
// D_ENV_LANG_IS_CPP*_OR_HIGHER predicates answer directly. The C frameworks
// that need more than C89 need its variadic macros, which C has from C99 and
// C++ from C++11; this names that one level for both languages.

// 2.1    Variadic macros
//------------------------------------------------------------------------------
// 2.1.1
// D_ENV_TEST_LANG_C99_OR_CPP11
//   feature: 1 when this translation unit is C99 or later C, or C++11 or later
// C++: the level at which a framework's variadic assertion macros compile.
#ifndef D_ENV_TEST_LANG_C99_OR_CPP11
    #if D_ENV_LANG_USING_CPP
        #if D_ENV_LANG_IS_CPP11_OR_HIGHER
            #define D_ENV_TEST_LANG_C99_OR_CPP11 1
        #else
            #define D_ENV_TEST_LANG_C99_OR_CPP11 0
        #endif
    #elif D_ENV_LANG_IS_C99_OR_HIGHER
        #define D_ENV_TEST_LANG_C99_OR_CPP11 1
    #else
        #define D_ENV_TEST_LANG_C99_OR_CPP11 0
    #endif
#endif  // D_ENV_TEST_LANG_C99_OR_CPP11


//==============================================================================
// 3.  VERSION ENCODING
//==============================================================================
// the frameworks publish their versions in as many forms as there are
// frameworks (three macros, one packed number, a string, or nothing). Each
// framework header gives its version as D_ENV_<FRAMEWORK>_VERSION_MAJOR,
// _MINOR and _PATCH, and as one number in this encoding, 0 when unknown, so
// that every framework's version compares the same way.

// 3.1    Encoding and comparison
//------------------------------------------------------------------------------
// 3.1.1
// D_ENV_TEST_VERSION_ENCODE
//   macro: the version major.minor.patch as one number, major * 1000000 +
// minor * 1000 + patch; minor and patch must be below 1000.
#ifndef D_ENV_TEST_VERSION_ENCODE
    #define D_ENV_TEST_VERSION_ENCODE(major, minor, patch)                     \
        ( ((major) * 1000000L) + ((minor) * 1000L) + (patch) )
#endif  // D_ENV_TEST_VERSION_ENCODE

// 3.1.2
// D_ENV_TEST_VERSION_AT_LEAST
//   macro: evaluates to 1 if the encoded version VERSION is at least
// major.minor.patch. An unknown version, 0, is below every release, so the
// test doubles as "is this version known to be at least that".
#ifndef D_ENV_TEST_VERSION_AT_LEAST
    #define D_ENV_TEST_VERSION_AT_LEAST(version, major, minor, patch)          \
        ( (version) >= D_ENV_TEST_VERSION_ENCODE(major, minor, patch) )
#endif  // D_ENV_TEST_VERSION_AT_LEAST


#endif  // DJINTERP_ENV_TEST_H
