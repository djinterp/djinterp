/*******************************************************************************
* djinterp [env]                                                  env_compiler.h
*
* djinterp compiler detection and preprocessor limits.
*   Compiler identification and version (the D_ENV_COMPILER_* interface),
* __VA_OPT__ availability, and the preprocessor translation-limit interface
* (D_ENV_PP_*). Compiler identity is independent of architecture and OS; the
* limits block consults the OS section's D_ENV_PLATFORM_WINDOWS.
*   It includes its own configuration, cfg_env_compiler.h, and the two sections
* it reads, env_lang.h (D_ENV_LANG_*) and env_os.h (D_ENV_PLATFORM_WINDOWS), so
* it gives the same answers whether a unit includes it directly or through
* env.h.
*
* HOW TO USE
* ----------
*   Include env.h, or this header alone, and read D_ENV_COMPILER_* and
* D_ENV_PP_* in #if.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_ENV_COMPILER_ENABLED (cfg_env_compiler.h): 0 skips detection, for a
* build that pre-defines its answer; D_CFG_ENV_ISO_STRICT (cfg_env.h).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/env/env_compiler.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2023.03.27
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  COMPILER DETECTION
    ------------------
    1.  Automatic detection
         1.  Compiler identity
              1.  Clang
              2.  GCC
              3.  Microsoft Visual C++
              4.  Intel C++
              5.  Borland / Turbo C++
              6.  Unknown compiler
    2.  Predefined detection
         1.  D_ENV_DETECTED_COMPILER_* overrides
         2.  Default version information
    3.  Toolchain family
         1.  D_ENV_COMPILER_MSVC_FAMILY
    4.  Version checks
         1.  D_ENV_COMPILER_VERSION_AT_LEAST
         2.  D_ENV_COMPILER_VERSION_AT_MOST
    5.  Builtin families
         1.  D_ENV_COMPILER_HAS_ATOMIC_BUILTINS
         2.  D_ENV_COMPILER_HAS_OVERFLOW_BUILTINS
         3.  D_ENV_COMPILER_ADD_OVERFLOW and its kin
         4.  D_ENV_COMPILER_HAS_BIT_BUILTINS
    6.  Keyword extensions
         1.  D_ENV_COMPILER_HAS_RESTRICT_EXTENSION
         2.  D_ENV_COMPILER_RESTRICT
         3.  D_ENV_COMPILER_INLINE
         4.  D_ENV_COMPILER_FORCEINLINE
         5.  D_ENV_COMPILER_ALWAYS_INLINE
         6.  D_ENV_COMPILER_NOINLINE
2.  PREPROCESSOR FEATURES
    ---------------------
    1.  Variadic macros
         1.  D_ENV_PP_HAS_VARIADIC_MACROS
         2.  D_ENV_PP_VARIADIC_QUIET_BEGIN
         3.  D_ENV_PP_VARIADIC_QUIET_END
    2.  __VA_OPT__
         1.  D_ENV_PP_HAS_VA_OPT
         2.  D_ENV_PP_HAS_VA_OPT_ENABLED
3.  PREPROCESSOR LIMITS
    -------------------
    1.  Standard translation limits
         1.  C89 minimum limits
              1.  D_ENV_PP_LIMIT_C89_MACRO_ARGS
              2.  D_ENV_PP_LIMIT_C89_NESTING_DEPTH
              3.  D_ENV_PP_LIMIT_C89_MACRO_IDS
              4.  D_ENV_PP_LIMIT_C89_PARAMS
              5.  D_ENV_PP_LIMIT_C89_STRING_LENGTH
         2.  C99 and later minimum limits
              1.  D_ENV_PP_LIMIT_C99_MACRO_ARGS
              2.  D_ENV_PP_LIMIT_C99_NESTING_DEPTH
              3.  D_ENV_PP_LIMIT_C99_MACRO_IDS
              4.  D_ENV_PP_LIMIT_C99_PARAMS
              5.  D_ENV_PP_LIMIT_C99_STRING_LENGTH
         3.  C++ minimum limits
              1.  D_ENV_PP_LIMIT_CPP_MACRO_ARGS
              2.  D_ENV_PP_LIMIT_CPP_NESTING_DEPTH
              3.  D_ENV_PP_LIMIT_CPP_MACRO_IDS
              4.  D_ENV_PP_LIMIT_CPP_PARAMS
              5.  D_ENV_PP_LIMIT_CPP_STRING_LENGTH
    2.  Standard-based minimums
         1.  D_ENV_PP_MIN_*
    3.  Compiler-specific practical limits
         1.  D_ENV_PP_MAX_*
             D_ENV_PP_LIMIT_SOURCE
    4.  Limit utilities
         1.  D_ENV_PP_ARGS_WITHIN_LIMIT
         2.  D_ENV_PP_ARGS_WITHIN_STANDARD
         3.  D_ENV_PP_IS_UNLIMITED
         4.  D_ENV_PP_EFFECTIVE_LIMIT
*/

#ifndef DJINTERP_ENV_COMPILER_H
#define DJINTERP_ENV_COMPILER_H 1

// djinterp
#include "../config/env/cfg_env_compiler.h"  // D_CFG_ENV_COMPILER_ENABLED
#include "./env_lang.h"                           // D_ENV_LANG_*
#include "./env_os.h"                             // D_ENV_PLATFORM_WINDOWS


//==============================================================================
// 1.  COMPILER DETECTION
//==============================================================================
// Identifies the compiler and its version, from its predefined macros or,
// when detection is disabled, from the D_ENV_DETECTED_COMPILER_* overrides.

#if D_CFG_IS_ON(D_CFG_ENV_COMPILER_ENABLED)

// 1.1    Automatic detection
//------------------------------------------------------------------------------
// 1.1.1
// Compiler identity
//   constant: exactly one D_ENV_COMPILER_<compiler> flag, defined to 1, plus
// D_ENV_COMPILER_NAME, _FULL_NAME, _MAJOR, _MINOR, _PATCHLEVEL, and
// _VERSION_STRING. Clang is tested first because it also defines __GNUC__, and
// clang-cl is therefore classified as Clang (see D_ENV_COMPILER_MSVC_FAMILY).

    // 1.1.1.1
    // Clang
    #if defined(__clang__)
        #define D_ENV_COMPILER_CLANG 1

        #ifdef __apple_build_version__
            // D_ENV_COMPILER_APPLE_CLANG
            //   feature: 1 when the compiler is Apple's Clang.
            #define D_ENV_COMPILER_APPLE_CLANG  1
            // D_ENV_COMPILER_NAME
            //   constant: the compiler's short name, as a string.
            #define D_ENV_COMPILER_NAME         "Apple Clang"
            // D_ENV_COMPILER_FULL_NAME
            //   constant: the compiler's full name, as a string.
            #define D_ENV_COMPILER_FULL_NAME    "Apple Clang/LLVM"
        #else
            // D_ENV_COMPILER_NAME
            //   constant: the compiler's short name, as a string.
            #define D_ENV_COMPILER_NAME         "Clang"
            // D_ENV_COMPILER_FULL_NAME
            //   constant: the compiler's full name, as a string.
            #define D_ENV_COMPILER_FULL_NAME    "Clang/LLVM"
        #endif  // __apple_build_version__

        // D_ENV_COMPILER_MAJOR
        //   constant: the compiler's major version.
        #define D_ENV_COMPILER_MAJOR            __clang_major__
        // D_ENV_COMPILER_MINOR
        //   constant: the compiler's minor version.
        #define D_ENV_COMPILER_MINOR            __clang_minor__
        // D_ENV_COMPILER_PATCHLEVEL
        //   constant: the compiler's patch level.
        #define D_ENV_COMPILER_PATCHLEVEL       __clang_patchlevel__
        // D_ENV_COMPILER_VERSION_STRING
        //   constant: the compiler's version, as a string.
        #define D_ENV_COMPILER_VERSION_STRING   __clang_version__

    // 1.1.1.2
    // GCC
    #elif defined(__GNUC__)
        #define D_ENV_COMPILER_GCC 1
        // D_ENV_COMPILER_NAME
        //   constant: the compiler's short name, as a string.
        #define D_ENV_COMPILER_NAME             "GCC"
        // D_ENV_COMPILER_FULL_NAME
        //   constant: the compiler's full name, as a string.
        #define D_ENV_COMPILER_FULL_NAME        "GNU Compiler Collection"
        // D_ENV_COMPILER_MAJOR
        //   constant: the compiler's major version.
        #define D_ENV_COMPILER_MAJOR            __GNUC__
        // D_ENV_COMPILER_MINOR
        //   constant: the compiler's minor version.
        #define D_ENV_COMPILER_MINOR            __GNUC_MINOR__

        #ifdef __GNUC_PATCHLEVEL__
            // D_ENV_COMPILER_PATCHLEVEL
            //   constant: the compiler's patch level.
            #define D_ENV_COMPILER_PATCHLEVEL   __GNUC_PATCHLEVEL__
        #else
            // D_ENV_COMPILER_PATCHLEVEL
            //   constant: the compiler's patch level.
            #define D_ENV_COMPILER_PATCHLEVEL   0
        #endif  // __GNUC_PATCHLEVEL__

        #ifdef __VERSION__
            // D_ENV_COMPILER_VERSION_STRING
            //   constant: the compiler's version, as a string.
            #define D_ENV_COMPILER_VERSION_STRING __VERSION__
        #else
            // D_ENV_COMPILER_VERSION_STRING
            //   constant: the compiler's version, as a string.
            #define D_ENV_COMPILER_VERSION_STRING "GCC (version unknown)"
        #endif  // __VERSION__

    // 1.1.1.3
    // Microsoft Visual C++
    #elif defined(_MSC_VER)
        #define D_ENV_COMPILER_MSVC             1
        // D_ENV_COMPILER_NAME
        //   constant: the compiler's short name, as a string.
        #define D_ENV_COMPILER_NAME             "MSVC"
        // D_ENV_COMPILER_FULL_NAME
        //   constant: the compiler's full name, as a string.
        #define D_ENV_COMPILER_FULL_NAME        "Microsoft Visual C++"

        // version mapping for MSVC
        #if _MSC_VER >= 1930
            #define D_ENV_COMPILER_MAJOR 17
        #elif _MSC_VER >= 1920
            #define D_ENV_COMPILER_MAJOR 16
        #elif _MSC_VER >= 1910
            #define D_ENV_COMPILER_MAJOR 15
        #elif _MSC_VER >= 1900
            #define D_ENV_COMPILER_MAJOR 14
        #elif _MSC_VER >= 1800
            #define D_ENV_COMPILER_MAJOR 12
        #elif _MSC_VER >= 1700
            #define D_ENV_COMPILER_MAJOR 11
        #elif _MSC_VER >= 1600
            #define D_ENV_COMPILER_MAJOR 10
        #else
            #define D_ENV_COMPILER_MAJOR 9
        #endif

        // D_ENV_COMPILER_MINOR
        //   constant: the compiler's minor version.
        #define D_ENV_COMPILER_MINOR            ( (_MSC_VER % 100) / 10)
        // D_ENV_COMPILER_PATCHLEVEL
        //   constant: the compiler's patch level.
        #define D_ENV_COMPILER_PATCHLEVEL         (_MSC_VER % 10)
        // D_ENV_COMPILER_VERSION_STRING
        //   constant: the compiler's version, as a string.
        #define D_ENV_COMPILER_VERSION_STRING   "MSVC"

    // 1.1.1.4
    // Intel C++
    #elif ( defined(__INTEL_COMPILER)  ||                                      \
            defined(__ICL)             ||                                      \
            defined(__ICC) )
        #define D_ENV_COMPILER_INTEL 1
        // D_ENV_COMPILER_NAME
        //   constant: the compiler's short name, as a string.
        #define D_ENV_COMPILER_NAME            "Intel C++"
        // D_ENV_COMPILER_FULL_NAME
        //   constant: the compiler's full name, as a string.
        #define D_ENV_COMPILER_FULL_NAME       "Intel C++ Compiler"

        #ifdef __INTEL_COMPILER
            // D_ENV_COMPILER_MAJOR
            //   constant: the compiler's major version.
            #define D_ENV_COMPILER_MAJOR        (__INTEL_COMPILER / 100)
            // D_ENV_COMPILER_MINOR
            //   constant: the compiler's minor version.
            #define D_ENV_COMPILER_MINOR        ((__INTEL_COMPILER % 100) / 10)
            // D_ENV_COMPILER_PATCHLEVEL
            //   constant: the compiler's patch level.
            #define D_ENV_COMPILER_PATCHLEVEL   (__INTEL_COMPILER % 10)
        #else
            // D_ENV_COMPILER_MAJOR
            //   constant: the compiler's major version.
            #define D_ENV_COMPILER_MAJOR        0
            // D_ENV_COMPILER_MINOR
            //   constant: the compiler's minor version.
            #define D_ENV_COMPILER_MINOR        0
            // D_ENV_COMPILER_PATCHLEVEL
            //   constant: the compiler's patch level.
            #define D_ENV_COMPILER_PATCHLEVEL   0
        #endif  // __INTEL_COMPILER
        // D_ENV_COMPILER_VERSION_STRING
        //   constant: the compiler's version, as a string.
        #define D_ENV_COMPILER_VERSION_STRING   "Intel C++"

    // 1.1.1.5
    // Borland / Turbo C++
    #elif ( defined(__BORLANDC__) ||                                           \
            defined(__TURBOC__) )
        #define D_ENV_COMPILER_BORLAND          1
        // D_ENV_COMPILER_NAME
        //   constant: the compiler's short name, as a string.
        #define D_ENV_COMPILER_NAME             "Borland C++"
        // D_ENV_COMPILER_FULL_NAME
        //   constant: the compiler's full name, as a string.
        #define D_ENV_COMPILER_FULL_NAME        "Borland C++ Compiler"

        #ifdef __BORLANDC__
            // D_ENV_COMPILER_MAJOR
            //   constant: the compiler's major version.
            #define D_ENV_COMPILER_MAJOR        (__BORLANDC__ >> 8)
            // D_ENV_COMPILER_MINOR
            //   constant: the compiler's minor version.
            #define D_ENV_COMPILER_MINOR        ((__BORLANDC__ & 0xFF) >> 4)
            // D_ENV_COMPILER_PATCHLEVEL
            //   constant: the compiler's patch level.
            #define D_ENV_COMPILER_PATCHLEVEL   (__BORLANDC__ & 0x0F)
        #else
            // D_ENV_COMPILER_MAJOR
            //   constant: the compiler's major version.
            #define D_ENV_COMPILER_MAJOR        0
            // D_ENV_COMPILER_MINOR
            //   constant: the compiler's minor version.
            #define D_ENV_COMPILER_MINOR        0
            // D_ENV_COMPILER_PATCHLEVEL
            //   constant: the compiler's patch level.
            #define D_ENV_COMPILER_PATCHLEVEL   0
        #endif  // __BORLANDC__

        // D_ENV_COMPILER_VERSION_STRING
        //   constant: the compiler's version, as a string.
        #define D_ENV_COMPILER_VERSION_STRING   "Borland C++"

    // 1.1.1.6
    // Unknown compiler
    #else
        #define D_ENV_COMPILER_UNKNOWN          1
        // D_ENV_COMPILER_NAME
        //   constant: the compiler's short name, as a string.
        #define D_ENV_COMPILER_NAME             "unknown"
        // D_ENV_COMPILER_FULL_NAME
        //   constant: the compiler's full name, as a string.
        #define D_ENV_COMPILER_FULL_NAME        "unknown Compiler"
        // D_ENV_COMPILER_MAJOR
        //   constant: the compiler's major version.
        #define D_ENV_COMPILER_MAJOR            0
        // D_ENV_COMPILER_MINOR
        //   constant: the compiler's minor version.
        #define D_ENV_COMPILER_MINOR            0
        // D_ENV_COMPILER_PATCHLEVEL
        //   constant: the compiler's patch level.
        #define D_ENV_COMPILER_PATCHLEVEL       0
        // D_ENV_COMPILER_VERSION_STRING
        //   constant: the compiler's version, as a string.
        #define D_ENV_COMPILER_VERSION_STRING   "unknown"
    #endif
#else

// 1.2    Predefined detection
//------------------------------------------------------------------------------
    // 1.2.1
    // D_ENV_DETECTED_COMPILER_* overrides
    //   the first D_ENV_DETECTED_COMPILER_* defined selects the compiler.
    #ifdef D_ENV_DETECTED_COMPILER_APPLE_CLANG
        #define D_ENV_COMPILER_APPLE_CLANG 1
        // D_ENV_COMPILER_CLANG
        //   feature: 1 when the compiler is Clang.
        #define D_ENV_COMPILER_CLANG     1
        // D_ENV_COMPILER_NAME
        //   constant: the compiler's short name, as a string.
        #define D_ENV_COMPILER_NAME      "Apple Clang"
        // D_ENV_COMPILER_FULL_NAME
        //   constant: the compiler's full name, as a string.
        #define D_ENV_COMPILER_FULL_NAME "Apple Clang/LLVM"
    #elif defined(D_ENV_DETECTED_COMPILER_CLANG)
        // D_ENV_COMPILER_CLANG
        //   feature: 1 when the compiler is Clang.
        #define D_ENV_COMPILER_CLANG     1
        // D_ENV_COMPILER_NAME
        //   constant: the compiler's short name, as a string.
        #define D_ENV_COMPILER_NAME      "Clang"
        // D_ENV_COMPILER_FULL_NAME
        //   constant: the compiler's full name, as a string.
        #define D_ENV_COMPILER_FULL_NAME "Clang/LLVM"
    #elif defined(D_ENV_DETECTED_COMPILER_GCC)
        // D_ENV_COMPILER_GCC
        //   feature: 1 when the compiler is GCC.
        #define D_ENV_COMPILER_GCC       1
        // D_ENV_COMPILER_NAME
        //   constant: the compiler's short name, as a string.
        #define D_ENV_COMPILER_NAME      "GCC"
        // D_ENV_COMPILER_FULL_NAME
        //   constant: the compiler's full name, as a string.
        #define D_ENV_COMPILER_FULL_NAME "GNU Compiler Collection"
    #elif defined(D_ENV_DETECTED_COMPILER_MSVC)
        // D_ENV_COMPILER_MSVC
        //   feature: 1 when the compiler is MSVC.
        #define D_ENV_COMPILER_MSVC      1
        // D_ENV_COMPILER_NAME
        //   constant: the compiler's short name, as a string.
        #define D_ENV_COMPILER_NAME      "MSVC"
        // D_ENV_COMPILER_FULL_NAME
        //   constant: the compiler's full name, as a string.
        #define D_ENV_COMPILER_FULL_NAME "Microsoft Visual C++"
    #elif defined(D_ENV_DETECTED_COMPILER_INTEL)
        // D_ENV_COMPILER_INTEL
        //   feature: 1 when the compiler is Intel's.
        #define D_ENV_COMPILER_INTEL     1
        // D_ENV_COMPILER_NAME
        //   constant: the compiler's short name, as a string.
        #define D_ENV_COMPILER_NAME      "Intel C++"
        // D_ENV_COMPILER_FULL_NAME
        //   constant: the compiler's full name, as a string.
        #define D_ENV_COMPILER_FULL_NAME "Intel C++ Compiler"
    #elif defined(D_ENV_DETECTED_COMPILER_BORLAND)
        // D_ENV_COMPILER_BORLAND
        //   feature: 1 when the compiler is Borland's (or Embarcadero's).
        #define D_ENV_COMPILER_BORLAND    1
        // D_ENV_COMPILER_NAME
        //   constant: the compiler's short name, as a string.
        #define D_ENV_COMPILER_NAME      "Borland C++"
        // D_ENV_COMPILER_FULL_NAME
        //   constant: the compiler's full name, as a string.
        #define D_ENV_COMPILER_FULL_NAME "Borland C++ Compiler"
    #elif defined(D_ENV_DETECTED_COMPILER_UNKNOWN)
        // D_ENV_COMPILER_UNKNOWN
        //   feature: 1 when the compiler is none env knows.
        #define D_ENV_COMPILER_UNKNOWN   1
        // D_ENV_COMPILER_NAME
        //   constant: the compiler's short name, as a string.
        #define D_ENV_COMPILER_NAME      "Unknown"
        // D_ENV_COMPILER_FULL_NAME
        //   constant: the compiler's full name, as a string.
        #define D_ENV_COMPILER_FULL_NAME "Unknown Compiler"
    #endif  // D_ENV_DETECTED_COMPILER_APPLE_CLANG

    // 1.2.2
    // Default version information
    //   a simulated compiler reports version 0.0.0, "simulated".
    #ifndef D_ENV_COMPILER_MAJOR
        #define D_ENV_COMPILER_MAJOR          0
        // D_ENV_COMPILER_MINOR
        //   constant: the compiler's minor version.
        #define D_ENV_COMPILER_MINOR          0
        // D_ENV_COMPILER_PATCHLEVEL
        //   constant: the compiler's patch level.
        #define D_ENV_COMPILER_PATCHLEVEL     0
        // D_ENV_COMPILER_VERSION_STRING
        //   constant: the compiler's version, as a string.
        #define D_ENV_COMPILER_VERSION_STRING "simulated"
    #endif  // D_ENV_COMPILER_MAJOR
#endif  // !D_CFG_ENV_COMPILER_ENABLED

// 1.3    Toolchain family
//------------------------------------------------------------------------------
// 1.3.1
// D_ENV_COMPILER_MSVC_FAMILY
//   macro: 1 when the compiler uses the Microsoft toolchain's headers and C
// runtime - cl itself, and clang-cl and Intel on Windows, which define
// _MSC_VER as well but are classified above under their own names - and 0
// otherwise. Questions about the runtime rather than the compiler, such as
// whether <sys/types.h> declares ssize_t, key on this macro rather than on
// D_ENV_COMPILER_MSVC.
#if ( defined(_MSC_VER) ||                                                     \
      defined(D_ENV_COMPILER_MSVC) )
    #define D_ENV_COMPILER_MSVC_FAMILY 1
#else
    #define D_ENV_COMPILER_MSVC_FAMILY 0
#endif

// 1.4    Version checks
//------------------------------------------------------------------------------
// 1.4.1
// D_ENV_COMPILER_VERSION_AT_LEAST
//   macro: utility macro for version checking, ensuring that the compiler
// version is greater than, or equal to, the version specified.
#define D_ENV_COMPILER_VERSION_AT_LEAST(major, minor, patch)                   \
    ( (D_ENV_COMPILER_MAJOR > (major))     ||                                  \
     ( (D_ENV_COMPILER_MAJOR == (major)) &&                                    \
       (D_ENV_COMPILER_MINOR > (minor)) )  ||                                  \
     ( (D_ENV_COMPILER_MAJOR == (major))  &&                                   \
       (D_ENV_COMPILER_MINOR == (minor))  &&                                   \
       (D_ENV_COMPILER_PATCHLEVEL >= (patch)) ) )

// 1.4.2
// D_ENV_COMPILER_VERSION_AT_MOST
//   macro: utility macro for version checking, ensuring that the compiler
// version is less than, or equal to, the version specified.
#define D_ENV_COMPILER_VERSION_AT_MOST(major, minor, patch)                    \
    ( (D_ENV_COMPILER_MAJOR < (major))     ||                                  \
     ( (D_ENV_COMPILER_MAJOR == (major)) &&                                    \
       (D_ENV_COMPILER_MINOR < (minor)) )  ||                                  \
     ( (D_ENV_COMPILER_MAJOR == (major))  &&                                   \
       (D_ENV_COMPILER_MINOR == (minor))  &&                                   \
       (D_ENV_COMPILER_PATCHLEVEL <= (patch)) ) )

// 1.5    Builtin families
//------------------------------------------------------------------------------
// 1.5.1
// D_ENV_COMPILER_HAS_ATOMIC_BUILTINS
//   constant: 1 when the compiler provides the __atomic_* builtins - the
// memory-model family GCC introduced in 4.7, which Clang, clang-cl, and the
// GCC-compatible front ends implement - and 0 otherwise. MSVC does not
// provide them.
//   Detected from __ATOMIC_SEQ_CST, which every such compiler predefines in
// every language mode. The answer is therefore a property of the compiler and
// never of the language level: the builtins are as available under -std=c89
// as under -std=c23, and in C++ as in C. Pre-define it to 0 to simulate a
// compiler without them.
#ifndef D_ENV_COMPILER_HAS_ATOMIC_BUILTINS
    #if defined(__ATOMIC_SEQ_CST)
        #define D_ENV_COMPILER_HAS_ATOMIC_BUILTINS 1
    #else
        #define D_ENV_COMPILER_HAS_ATOMIC_BUILTINS 0
    #endif
#endif  // D_ENV_COMPILER_HAS_ATOMIC_BUILTINS

// 1.5.2
// D_ENV_COMPILER_HAS_OVERFLOW_BUILTINS
//   constant: 1 when the compiler provides __builtin_add_overflow,
// __builtin_sub_overflow and __builtin_mul_overflow - checked arithmetic on
// any integer types, which GCC introduced in 5 and Clang in 3.8 - and 0
// otherwise; MSVC does not provide them. Where __has_builtin exists (GCC 10
// and later, and Clang), it answers; below it, GCC's version does. Like the
// atomic builtins, the answer is a property of the compiler and never of the
// language level, C or C++. Pre-define it to 0 to simulate a compiler without
// them.
#ifndef D_ENV_COMPILER_HAS_OVERFLOW_BUILTINS
    #if defined(__has_builtin)
        #if ( (__has_builtin(__builtin_add_overflow))  &&                      \
              (__has_builtin(__builtin_sub_overflow))  &&                      \
              (__has_builtin(__builtin_mul_overflow)) )
            #define D_ENV_COMPILER_HAS_OVERFLOW_BUILTINS 1
        #else
            #define D_ENV_COMPILER_HAS_OVERFLOW_BUILTINS 0
        #endif
    #elif defined(D_ENV_COMPILER_GCC)
        #if (D_ENV_COMPILER_MAJOR >= 5)
            // D_ENV_COMPILER_HAS_OVERFLOW_BUILTINS
            //   constant: 1 when the compiler provides __builtin_add_overflow,
            // __builtin_sub_overflow and __builtin_mul_overflow - checked
            // arithmetic on any integer types, which GCC introduced in 5 and
            // Clang in 3.8 - and 0 otherwise;
            #define D_ENV_COMPILER_HAS_OVERFLOW_BUILTINS 1
        #else
            // D_ENV_COMPILER_HAS_OVERFLOW_BUILTINS
            //   constant: 1 when the compiler provides __builtin_add_overflow,
            // __builtin_sub_overflow and __builtin_mul_overflow - checked
            // arithmetic on any integer types, which GCC introduced in 5 and
            // Clang in 3.8 - and 0 otherwise;
            #define D_ENV_COMPILER_HAS_OVERFLOW_BUILTINS 0
        #endif
    #else
        // D_ENV_COMPILER_HAS_OVERFLOW_BUILTINS
        //   constant: 1 when the compiler provides __builtin_add_overflow,
        // __builtin_sub_overflow and __builtin_mul_overflow - checked
        // arithmetic on any integer types, which GCC introduced in 5 and Clang
        // in 3.8 - and 0 otherwise;
        #define D_ENV_COMPILER_HAS_OVERFLOW_BUILTINS 0
    #endif
#endif  // D_ENV_COMPILER_HAS_OVERFLOW_BUILTINS

// 1.5.3
// D_ENV_COMPILER_ADD_OVERFLOW, D_ENV_COMPILER_SUB_OVERFLOW,
// D_ENV_COMPILER_MUL_OVERFLOW
//   macro: the builtins' spellings, defined only where
// D_ENV_COMPILER_HAS_OVERFLOW_BUILTINS is 1. Each computes a op b exactly,
// stores it through result wrapped to *result's type, and is true when the
// exact value does not fit there. Vendor extensions live in the env layer
// (decision 6 of the register); the root's checked-arithmetic kit,
// dckdint.h, is their user.
#if D_ENV_COMPILER_HAS_OVERFLOW_BUILTINS
    #define D_ENV_COMPILER_ADD_OVERFLOW(a, b, result)                          \
        __builtin_add_overflow((a), (b), (result))
    // D_ENV_COMPILER_SUB_OVERFLOW
    //   macro: result = a - b; true if it overflowed. Only where
    // D_ENV_COMPILER_HAS_OVERFLOW_BUILTINS is 1.
    #define D_ENV_COMPILER_SUB_OVERFLOW(a, b, result)                          \
        __builtin_sub_overflow((a), (b), (result))
    // D_ENV_COMPILER_MUL_OVERFLOW
    //   macro: result = a * b; true if it overflowed. Only where
    // D_ENV_COMPILER_HAS_OVERFLOW_BUILTINS is 1.
    #define D_ENV_COMPILER_MUL_OVERFLOW(a, b, result)                          \
        __builtin_mul_overflow((a), (b), (result))
#endif  // D_ENV_COMPILER_HAS_OVERFLOW_BUILTINS

// 1.5.4
// D_ENV_COMPILER_HAS_BIT_BUILTINS
//   constant: 1 when the compiler provides __builtin_popcountll and
// __builtin_ctzll - a 64-bit population count and count of trailing zeros,
// which GCC has had since 3.4 and Clang always - and 0 otherwise; MSVC does
// not provide them. Where __has_builtin exists, it answers; below it, GCC's
// version does. A property of the compiler, never of the language level.
// Pre-define it to 0 to simulate a compiler without them.
#ifndef D_ENV_COMPILER_HAS_BIT_BUILTINS
    #if defined(__has_builtin)
        #if ( (__has_builtin(__builtin_popcountll))  &&                        \
              (__has_builtin(__builtin_ctzll)) )
            #define D_ENV_COMPILER_HAS_BIT_BUILTINS 1
        #else
            #define D_ENV_COMPILER_HAS_BIT_BUILTINS 0
        #endif
    #elif defined(D_ENV_COMPILER_GCC)
        #if ( (D_ENV_COMPILER_MAJOR > 3)  ||                                   \
              ( (D_ENV_COMPILER_MAJOR == 3)  &&                                \
                (D_ENV_COMPILER_MINOR >= 4) ) )
            // D_ENV_COMPILER_HAS_BIT_BUILTINS
            //   constant: 1 when the compiler provides __builtin_popcountll
            // and __builtin_ctzll, and 0 otherwise;
            #define D_ENV_COMPILER_HAS_BIT_BUILTINS 1
        #else
            // D_ENV_COMPILER_HAS_BIT_BUILTINS
            //   constant: 1 when the compiler provides __builtin_popcountll
            // and __builtin_ctzll, and 0 otherwise;
            #define D_ENV_COMPILER_HAS_BIT_BUILTINS 0
        #endif
    #else
        // D_ENV_COMPILER_HAS_BIT_BUILTINS
        //   constant: 1 when the compiler provides __builtin_popcountll and
        // __builtin_ctzll, and 0 otherwise;
        #define D_ENV_COMPILER_HAS_BIT_BUILTINS 0
    #endif
#endif  // D_ENV_COMPILER_HAS_BIT_BUILTINS

// 1.6    Keyword extensions
//------------------------------------------------------------------------------
// 1.6.1
// D_ENV_COMPILER_HAS_RESTRICT_EXTENSION
//   constant: 1 when the compiler accepts `__restrict` as a spelling of the
// C99 `restrict` qualifier in every language mode - C89, C++, and MSVC's
// default C mode, none of which have the keyword. GCC, Clang, clang-cl, MSVC,
// and the Intel front ends all do; 0 for any other compiler. Pre-define it to
// 0 to simulate a compiler without it.
#ifndef D_ENV_COMPILER_HAS_RESTRICT_EXTENSION
    #if ( defined(D_ENV_COMPILER_GCC)    ||                                    \
          defined(D_ENV_COMPILER_CLANG)  ||                                    \
          defined(D_ENV_COMPILER_INTEL)  ||                                    \
          (D_ENV_COMPILER_MSVC_FAMILY == 1) )
        #define D_ENV_COMPILER_HAS_RESTRICT_EXTENSION 1
    #else
        #define D_ENV_COMPILER_HAS_RESTRICT_EXTENSION 0
    #endif
#endif  // D_ENV_COMPILER_HAS_RESTRICT_EXTENSION

// The compiler's own spellings of the qualifiers djinterp.h's public kit
// names (D_RESTRICT, D_INLINE and its kin, D_NOINLINE): vendor extensions
// live in the env layer, and the root keeps only the public names (decision 6
// of the register). Each is empty for a compiler without the spelling.

// 1.6.2
// D_ENV_COMPILER_RESTRICT
//   keyword: `restrict` where the language has no keyword for it (C++):
// `__restrict__` on GCC and Clang, `__restrict` on MSVC.
#if ( defined(D_ENV_COMPILER_GCC) ||                                           \
      defined(D_ENV_COMPILER_CLANG) )
    #define D_ENV_COMPILER_RESTRICT         __restrict__
#elif defined(D_ENV_COMPILER_MSVC)
    #define D_ENV_COMPILER_RESTRICT         __restrict
#else
    #define D_ENV_COMPILER_RESTRICT
#endif

// 1.6.3
// D_ENV_COMPILER_INLINE
//   keyword: an inline keyword every C mode accepts without a diagnostic, C89
// and MSVC's default C included: `__inline__` on GCC and Clang, `__inline` on
// MSVC, and the standard `inline` elsewhere.
#if ( defined(D_ENV_COMPILER_GCC) ||                                           \
      defined(D_ENV_COMPILER_CLANG) )
    #define D_ENV_COMPILER_INLINE           __inline__
#elif defined(D_ENV_COMPILER_MSVC)
    #define D_ENV_COMPILER_INLINE           __inline
#else
    #define D_ENV_COMPILER_INLINE           inline
#endif

// 1.6.4
// D_ENV_COMPILER_FORCEINLINE
//   keyword: MSVC's `__forceinline`, which replaces the inline keyword; empty
// elsewhere, where D_ENV_COMPILER_ALWAYS_INLINE is the attribute added to it.
#if defined(D_ENV_COMPILER_MSVC)
    #define D_ENV_COMPILER_FORCEINLINE      __forceinline
#else
    #define D_ENV_COMPILER_FORCEINLINE
#endif

// 1.6.5
// D_ENV_COMPILER_ALWAYS_INLINE
//   attribute: GCC's and Clang's `__attribute__((always_inline))`, written
// after an inline keyword; empty elsewhere.
#if ( defined(D_ENV_COMPILER_GCC) ||                                           \
      defined(D_ENV_COMPILER_CLANG) )
    #define D_ENV_COMPILER_ALWAYS_INLINE    __attribute__((always_inline))
#else
    #define D_ENV_COMPILER_ALWAYS_INLINE
#endif

// 1.6.6
// D_ENV_COMPILER_NOINLINE
//   attribute: keeps a function out of line: `__declspec(noinline)` on MSVC,
// `__attribute__((noinline))` on GCC and Clang; empty elsewhere.
#if defined(D_ENV_COMPILER_MSVC)
    #define D_ENV_COMPILER_NOINLINE         __declspec(noinline)
#elif ( defined(D_ENV_COMPILER_GCC) ||                                         \
        defined(D_ENV_COMPILER_CLANG) )
    #define D_ENV_COMPILER_NOINLINE         __attribute__((noinline))
#else
    #define D_ENV_COMPILER_NOINLINE
#endif


//==============================================================================
// 2.  PREPROCESSOR FEATURES
//==============================================================================

// 2.1    Variadic macros
//------------------------------------------------------------------------------
// 2.1.1
// D_ENV_PP_HAS_VARIADIC_MACROS
//   constant: 1 when the build may define variadic macros (`...`,
// __VA_ARGS__), 0 otherwise. They are standard from C99 and C++11. Below
// C++11 they are an extension every common compiler offers - the default
// C++98 mode, built with -Wno-variadic-macros (decision 3.6) - unless the
// build asks for ISO strictness (D_CFG_ENV_ISO_STRICT): ISO C++98 has none,
// so there every variadic family is absent, never an error (decision 4.5).
// The C floor is C99, which has them.
//   pre-definable: 0 also simulates a build without them.
#ifndef D_ENV_PP_HAS_VARIADIC_MACROS
    #if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) ||                                   \
          (D_ENV_LANG_IS_C99_OR_HIGHER) )
        #define D_ENV_PP_HAS_VARIADIC_MACROS 1
    #elif D_CFG_IS_ON(D_CFG_ENV_ISO_STRICT)
        #define D_ENV_PP_HAS_VARIADIC_MACROS 0
    #elif ( defined(__GNUC__)          ||                                      \
            defined(__clang__)         ||                                      \
            defined(_MSC_VER)          ||                                      \
            defined(__INTEL_COMPILER)  ||                                      \
            defined(__IBMCPP__)        ||                                      \
            defined(__SUNPRO_CC) )
        // before C99 and C++11: a common compiler extension
        #define D_ENV_PP_HAS_VARIADIC_MACROS 1
    #else
        #define D_ENV_PP_HAS_VARIADIC_MACROS 0
    #endif
#endif  // D_ENV_PP_HAS_VARIADIC_MACROS

// 2.1.2
// D_ENV_PP_VARIADIC_QUIET_BEGIN
//   macro: silences the variadic-macro warning on the definitions that
// follow, to D_ENV_PP_VARIADIC_QUIET_END. Below C99 and C++11, with
// -Wpedantic, GCC and Clang warn once for each variadic macro a header
// defines; a header that defines them puts its definitions between the two,
// so that only a user's own variadic macros still warn (ruled 2026.11.17).
// GCC honours the pragma for a preprocessor warning in C++ only from GCC 13
// (its PR 53431); before that, in C++, the header marks itself a system
// header, which also quiets any other warning in it from there on. MSVC has
// no such warning.
//   usage: in a header, before its first variadic #define, and the end
// after its last:
//     D_ENV_PP_VARIADIC_QUIET_BEGIN
//     #define D_MY_FAMILY(...)  ...
//     D_ENV_PP_VARIADIC_QUIET_END
#if defined(__clang__)
    #define D_ENV_PP_VARIADIC_QUIET_BEGIN                                      \
        _Pragma("clang diagnostic push")                                       \
        _Pragma("clang diagnostic ignored \"-Wvariadic-macros\"")
#elif ( defined(__GNUC__)                              &&                      \
        ( !defined(__cplusplus) || (__GNUC__ >= 13) )  &&                      \
        ( (__GNUC__ > 4) || ((__GNUC__ == 4) && (__GNUC_MINOR__ >= 6)) ) )
    // D_INTERNAL_ENV_PP_VARIADIC_QUIET_PUSHES
    //   constant: 1 when D_ENV_PP_VARIADIC_QUIET_BEGIN pushes a diagnostic
    // state that _END pops.
    #define D_INTERNAL_ENV_PP_VARIADIC_QUIET_PUSHES 1
    // D_ENV_PP_VARIADIC_QUIET_BEGIN
    //   macro: silences the variadic-macro warning on the definitions that
    // follow, to D_ENV_PP_VARIADIC_QUIET_END.
    #define D_ENV_PP_VARIADIC_QUIET_BEGIN                                      \
        _Pragma("GCC diagnostic push")                                         \
        _Pragma("GCC diagnostic ignored \"-Wvariadic-macros\"")
#elif defined(__GNUC__)
    // D_ENV_PP_VARIADIC_QUIET_BEGIN
    //   macro: silences the variadic-macro warning on the definitions that
    // follow, to D_ENV_PP_VARIADIC_QUIET_END.
    #define D_ENV_PP_VARIADIC_QUIET_BEGIN                                      \
        _Pragma("GCC system_header")
#else
    // D_ENV_PP_VARIADIC_QUIET_BEGIN
    //   macro: silences the variadic-macro warning on the definitions that
    // follow, to D_ENV_PP_VARIADIC_QUIET_END.
    #define D_ENV_PP_VARIADIC_QUIET_BEGIN
#endif

// 2.1.3
// D_ENV_PP_VARIADIC_QUIET_END
//   macro: ends D_ENV_PP_VARIADIC_QUIET_BEGIN's silence, so the warning
// holds again for what follows.
#if defined(__clang__)
    #define D_ENV_PP_VARIADIC_QUIET_END                                        \
        _Pragma("clang diagnostic pop")
#elif defined(D_INTERNAL_ENV_PP_VARIADIC_QUIET_PUSHES)
    #define D_ENV_PP_VARIADIC_QUIET_END                                        \
        _Pragma("GCC diagnostic pop")
#else
    #define D_ENV_PP_VARIADIC_QUIET_END
#endif

// 2.2    __VA_OPT__
//------------------------------------------------------------------------------
// 2.2.1
// D_ENV_PP_HAS_VA_OPT
//   constant: 1 when __VA_OPT__ is available, 0 otherwise, decided in order:
//     - without variadic macros (D_ENV_PP_HAS_VARIADIC_MACROS) there is no
//       __VA_OPT__, and no probe, which would itself be variadic.
//     - __cpp_va_opt, where a C++ compiler defines it (GCC 13 and Clang 18
//       do not, even at C++20), answers directly.
//     - a strict ISO mode (__STRICT_ANSI__) whose standard predates
//       __VA_OPT__ - C++ before C++20, C before C2x - reports 0: it is not
//       part of the language there, and GCC's -pedantic rejects it even in
//       a macro that is never expanded. GCC before 13 rejects it at C2x too.
//     - anything else probes: with __VA_OPT__ support, __VA_OPT__(,) in a
//       non-empty argument list expands to a comma, which shifts which
//       argument the probe selects. The EXPAND step re-scans the forwarded
//       arguments, which MSVC's traditional preprocessor otherwise passes on
//       as one.
#ifndef D_ENV_PP_HAS_VA_OPT
    #if !D_ENV_PP_HAS_VARIADIC_MACROS
        #define D_ENV_PP_HAS_VA_OPT 0
    #elif ( defined(__cpp_va_opt) &&                                           \
          (__cpp_va_opt >= 201803L) )
        #define D_ENV_PP_HAS_VA_OPT 1
    #elif ( defined(__STRICT_ANSI__)  &&                                       \
            (D_ENV_LANG_USING_CPP)    &&                                       \
            (D_ENV_LANG_CPP_STANDARD < D_ENV_LANG_CPP_STANDARD_CPP20) )
        #define D_ENV_PP_HAS_VA_OPT 0
    #elif ( defined(__STRICT_ANSI__)  &&                                       \
            (!D_ENV_LANG_USING_CPP)   &&                                       \
            (D_ENV_LANG_C_STANDARD <= D_ENV_LANG_C_STANDARD_C17) )
        #define D_ENV_PP_HAS_VA_OPT 0
    #elif ( defined(__STRICT_ANSI__)     &&                                    \
            (!D_ENV_LANG_USING_CPP)      &&                                    \
            defined(D_ENV_COMPILER_GCC)  &&                                    \
            (D_ENV_COMPILER_MAJOR < 13) )
        #define D_ENV_PP_HAS_VA_OPT 0
    #else
        //   a dummy argument (~) keeps __VA_ARGS__ non-empty, and the
        // tildes around __VA_OPT__(,) and at the end keep every argument
        // non-empty, since an empty macro argument is itself an extension
        // before C99 and C++11:
        //     __VA_OPT__ works:    "~ , ~" is two arguments, third is 1
        //     __VA_OPT__ literal:  "~ __VA_OPT__(,) ~" is one, third is 0
        //   The answer is computed here, once, and kept as a literal 0 or
        // 1, so a later #if never expands the probe again.

        // D_INTERNAL_ENV_VA_OPT_EXPAND / D_INTERNAL_ENV_VA_OPT_THIRD_ARG_ /
        // D_INTERNAL_ENV_VA_OPT_THIRD_ARG / D_INTERNAL_ENV_VA_OPT_PROBE
        //   macro (internal): the probe's argument-selection machinery.
        D_ENV_PP_VARIADIC_QUIET_BEGIN
        #define D_INTERNAL_ENV_VA_OPT_EXPAND(x) x
        // D_INTERNAL_ENV_VA_OPT_THIRD_ARG_
        //   macro: the third of its arguments.
        #define D_INTERNAL_ENV_VA_OPT_THIRD_ARG_(a, b, c, ...) c
        // D_INTERNAL_ENV_VA_OPT_THIRD_ARG
        //   macro: the third of its arguments, expanded first.
        #define D_INTERNAL_ENV_VA_OPT_THIRD_ARG(...)                           \
            D_INTERNAL_ENV_VA_OPT_EXPAND(                                      \
                D_INTERNAL_ENV_VA_OPT_THIRD_ARG_(__VA_ARGS__))
        // D_INTERNAL_ENV_VA_OPT_PROBE
        //   macro: 1 if the preprocessor expands __VA_OPT__, 0 otherwise; read
        // once, by D_ENV_PP_HAS_VA_OPT.
        #define D_INTERNAL_ENV_VA_OPT_PROBE(...)                               \
            D_INTERNAL_ENV_VA_OPT_THIRD_ARG(~ __VA_OPT__(,) ~, 1, 0, ~)
        #if D_INTERNAL_ENV_VA_OPT_PROBE(~)
            // D_ENV_PP_HAS_VA_OPT
            //   constant: 1 when __VA_OPT__ is available, 0 otherwise, decided
            // in order: - without variadic macros
            // (D_ENV_PP_HAS_VARIADIC_MACROS) there is no __VA_OPT__, and no
            // probe, which would itself be variadic.
            #define D_ENV_PP_HAS_VA_OPT 1
        #else
            // D_ENV_PP_HAS_VA_OPT
            //   constant: 1 when __VA_OPT__ is available, 0 otherwise, decided
            // in order: - without variadic macros
            // (D_ENV_PP_HAS_VARIADIC_MACROS) there is no __VA_OPT__, and no
            // probe, which would itself be variadic.
            #define D_ENV_PP_HAS_VA_OPT 0
        #endif
        D_ENV_PP_VARIADIC_QUIET_END
    #endif
#endif  // D_ENV_PP_HAS_VA_OPT

// 2.2.2
// D_ENV_PP_HAS_VA_OPT_ENABLED
//   macro: alias for D_ENV_PP_HAS_VA_OPT, for cleaner conditionals.
#define D_ENV_PP_HAS_VA_OPT_ENABLED                                            \
    D_ENV_PP_HAS_VA_OPT


//==============================================================================
// 3.  PREPROCESSOR LIMITS
//==============================================================================
// Translation limits: the minimums the C and C++ standards require every
// conforming implementation to support (D_ENV_PP_MIN_*), and the practical
// maximums documented or measured for each compiler (D_ENV_PP_MAX_*), which
// typically far exceed them. A maximum of 0 means the compiler imposes no
// hard limit.

// 3.1    Standard translation limits
//------------------------------------------------------------------------------
// 3.1.1
// C89 minimum limits

// 3.1.1.1
// D_ENV_PP_LIMIT_C89_MACRO_ARGS
//   constant: C89 / C90 minimum for arguments in one macro invocation.
#define D_ENV_PP_LIMIT_C89_MACRO_ARGS       31

// 3.1.1.2
// D_ENV_PP_LIMIT_C89_NESTING_DEPTH
//   constant: C89 / C90 minimum for nesting levels of #included files.
#define D_ENV_PP_LIMIT_C89_NESTING_DEPTH    8

// 3.1.1.3
// D_ENV_PP_LIMIT_C89_MACRO_IDS
//   constant: C89 / C90 minimum for macro identifiers defined at once.
#define D_ENV_PP_LIMIT_C89_MACRO_IDS        1024

// 3.1.1.4
// D_ENV_PP_LIMIT_C89_PARAMS
//   constant: C89 / C90 minimum for parameters in one function definition.
#define D_ENV_PP_LIMIT_C89_PARAMS           31

// 3.1.1.5
// D_ENV_PP_LIMIT_C89_STRING_LENGTH
//   constant: C89 / C90 minimum for characters in one string literal.
#define D_ENV_PP_LIMIT_C89_STRING_LENGTH    509

// 3.1.2
// C99 and later minimum limits

// 3.1.2.1
// D_ENV_PP_LIMIT_C99_MACRO_ARGS
//   constant: C99 and later minimum for arguments in one macro invocation.
#define D_ENV_PP_LIMIT_C99_MACRO_ARGS       127

// 3.1.2.2
// D_ENV_PP_LIMIT_C99_NESTING_DEPTH
//   constant: C99 and later minimum for nesting levels of #included files.
#define D_ENV_PP_LIMIT_C99_NESTING_DEPTH    15

// 3.1.2.3
// D_ENV_PP_LIMIT_C99_MACRO_IDS
//   constant: C99 and later minimum for macro identifiers defined at once.
#define D_ENV_PP_LIMIT_C99_MACRO_IDS        4095

// 3.1.2.4
// D_ENV_PP_LIMIT_C99_PARAMS
//   constant: C99 and later minimum for parameters in one function definition.
#define D_ENV_PP_LIMIT_C99_PARAMS           127

// 3.1.2.5
// D_ENV_PP_LIMIT_C99_STRING_LENGTH
//   constant: C99 and later minimum for characters in one string literal.
#define D_ENV_PP_LIMIT_C99_STRING_LENGTH    4095

// 3.1.3
// C++ minimum limits

// 3.1.3.1
// D_ENV_PP_LIMIT_CPP_MACRO_ARGS
//   constant: C++ minimum for arguments in one macro invocation.
#define D_ENV_PP_LIMIT_CPP_MACRO_ARGS       256

// 3.1.3.2
// D_ENV_PP_LIMIT_CPP_NESTING_DEPTH
//   constant: C++ minimum for nesting levels of #included files.
#define D_ENV_PP_LIMIT_CPP_NESTING_DEPTH    256

// 3.1.3.3
// D_ENV_PP_LIMIT_CPP_MACRO_IDS
//   constant: C++ minimum for macro identifiers defined at once.
#define D_ENV_PP_LIMIT_CPP_MACRO_IDS        65536

// 3.1.3.4
// D_ENV_PP_LIMIT_CPP_PARAMS
//   constant: C++ minimum for parameters in one function definition.
#define D_ENV_PP_LIMIT_CPP_PARAMS           256

// 3.1.3.5
// D_ENV_PP_LIMIT_CPP_STRING_LENGTH
//   constant: C++ minimum for characters in one string literal.
#define D_ENV_PP_LIMIT_CPP_STRING_LENGTH    65536

// 3.2    Standard-based minimums
//------------------------------------------------------------------------------
// 3.2.1
// D_ENV_PP_MIN_*
//   constant: D_ENV_PP_MIN_MACRO_ARGS, _NESTING_DEPTH, _MACRO_IDS, _PARAMS, and
// _STRING_LENGTH: the 3.1 limits of the detected language standard.
#ifdef D_ENV_LANG_CPP_STANDARD
    #define D_ENV_PP_MIN_MACRO_ARGS     D_ENV_PP_LIMIT_CPP_MACRO_ARGS
    // D_ENV_PP_MIN_NESTING_DEPTH
    //   constant: the #if and #include nesting the language's standard
    // guarantees.
    #define D_ENV_PP_MIN_NESTING_DEPTH  D_ENV_PP_LIMIT_CPP_NESTING_DEPTH
    // D_ENV_PP_MIN_MACRO_IDS
    //   constant: the macros defined at once the language's standard
    // guarantees.
    #define D_ENV_PP_MIN_MACRO_IDS      D_ENV_PP_LIMIT_CPP_MACRO_IDS
    // D_ENV_PP_MIN_PARAMS
    //   constant: the parameters to a function the language's standard
    // guarantees.
    #define D_ENV_PP_MIN_PARAMS         D_ENV_PP_LIMIT_CPP_PARAMS
    // D_ENV_PP_MIN_STRING_LENGTH
    //   constant: the string literal length the language's standard guarantees.
    #define D_ENV_PP_MIN_STRING_LENGTH  D_ENV_PP_LIMIT_CPP_STRING_LENGTH
#elif D_ENV_LANG_IS_C99_OR_HIGHER
    // D_ENV_PP_MIN_MACRO_ARGS
    //   constant: the arguments to a macro call the language's standard
    // guarantees.
    #define D_ENV_PP_MIN_MACRO_ARGS     D_ENV_PP_LIMIT_C99_MACRO_ARGS
    // D_ENV_PP_MIN_NESTING_DEPTH
    //   constant: the #if and #include nesting the language's standard
    // guarantees.
    #define D_ENV_PP_MIN_NESTING_DEPTH  D_ENV_PP_LIMIT_C99_NESTING_DEPTH
    // D_ENV_PP_MIN_MACRO_IDS
    //   constant: the macros defined at once the language's standard
    // guarantees.
    #define D_ENV_PP_MIN_MACRO_IDS      D_ENV_PP_LIMIT_C99_MACRO_IDS
    // D_ENV_PP_MIN_PARAMS
    //   constant: the parameters to a function the language's standard
    // guarantees.
    #define D_ENV_PP_MIN_PARAMS         D_ENV_PP_LIMIT_C99_PARAMS
    // D_ENV_PP_MIN_STRING_LENGTH
    //   constant: the string literal length the language's standard guarantees.
    #define D_ENV_PP_MIN_STRING_LENGTH  D_ENV_PP_LIMIT_C99_STRING_LENGTH
#else
    // D_ENV_PP_MIN_MACRO_ARGS
    //   constant: the arguments to a macro call the language's standard
    // guarantees.
    #define D_ENV_PP_MIN_MACRO_ARGS     D_ENV_PP_LIMIT_C89_MACRO_ARGS
    // D_ENV_PP_MIN_NESTING_DEPTH
    //   constant: the #if and #include nesting the language's standard
    // guarantees.
    #define D_ENV_PP_MIN_NESTING_DEPTH  D_ENV_PP_LIMIT_C89_NESTING_DEPTH
    // D_ENV_PP_MIN_MACRO_IDS
    //   constant: the macros defined at once the language's standard
    // guarantees.
    #define D_ENV_PP_MIN_MACRO_IDS      D_ENV_PP_LIMIT_C89_MACRO_IDS
    // D_ENV_PP_MIN_PARAMS
    //   constant: the parameters to a function the language's standard
    // guarantees.
    #define D_ENV_PP_MIN_PARAMS         D_ENV_PP_LIMIT_C89_PARAMS
    // D_ENV_PP_MIN_STRING_LENGTH
    //   constant: the string literal length the language's standard guarantees.
    #define D_ENV_PP_MIN_STRING_LENGTH  D_ENV_PP_LIMIT_C89_STRING_LENGTH
#endif  // D_ENV_LANG_CPP_STANDARD

// 3.3    Compiler-specific practical limits
//------------------------------------------------------------------------------
// 3.3.1
// D_ENV_PP_MAX_* and D_ENV_PP_LIMIT_SOURCE
//   constant: D_ENV_PP_MAX_MACRO_ARGS, _NESTING_DEPTH, _MACRO_IDS, and
// _STRING_LENGTH for the detected compiler, with D_ENV_PP_LIMIT_SOURCE naming
// where the values come from.
// note: GCC and Clang do not impose hard limits on macro arguments; they are
// constrained only by available memory and recursion depth. The values below
// are conservative practical limits tested to work reliably.

#if defined(D_ENV_COMPILER_GCC)
    // GCC: No hard-coded limit; memory-constrained
    // tested to reliably handle 10000+ arguments
    #define D_ENV_PP_MAX_MACRO_ARGS         10000
    // D_ENV_PP_MAX_NESTING_DEPTH
    //   constant: the deepest #if and #include nesting this compiler takes.
    #define D_ENV_PP_MAX_NESTING_DEPTH      200
    // D_ENV_PP_MAX_MACRO_IDS
    //   constant: the most macros this compiler may define at once; 0, no hard
    // limit.
    #define D_ENV_PP_MAX_MACRO_IDS          0       // 0: no hard limit
    // D_ENV_PP_MAX_STRING_LENGTH
    //   constant: the longest string literal this compiler takes; 0, no hard
    // limit.
    #define D_ENV_PP_MAX_STRING_LENGTH      0       // 0: no hard limit
    // D_ENV_PP_LIMIT_SOURCE
    //   constant: where the preprocessor limits come from, as a string.
    #define D_ENV_PP_LIMIT_SOURCE           "GCC (practical)"

#elif defined(D_ENV_COMPILER_CLANG)
    // Clang: Similar to GCC, no hard limit
    // default macro recursion depth is 256, adjustable via
    // -fmacro-backtrace-limit
    #define D_ENV_PP_MAX_MACRO_ARGS         10000
    // D_ENV_PP_MAX_NESTING_DEPTH
    //   constant: the deepest #if and #include nesting this compiler takes.
    #define D_ENV_PP_MAX_NESTING_DEPTH      256
    // D_ENV_PP_MAX_MACRO_IDS
    //   constant: the most macros this compiler may define at once; 0, no hard
    // limit.
    #define D_ENV_PP_MAX_MACRO_IDS          0       // 0: no hard limit
    // D_ENV_PP_MAX_STRING_LENGTH
    //   constant: the longest string literal this compiler takes; 0, no hard
    // limit.
    #define D_ENV_PP_MAX_STRING_LENGTH      0       // 0: no hard limit
    // D_ENV_PP_LIMIT_SOURCE
    //   constant: where the preprocessor limits come from, as a string.
    #define D_ENV_PP_LIMIT_SOURCE           "Clang (practical)"

#elif defined(D_ENV_COMPILER_MSVC)
    // MSVC: More conservative, historically stricter limits
    // /Za (strict ANSI) mode may impose additional restrictions
    #define D_ENV_PP_MAX_MACRO_ARGS         127
    // D_ENV_PP_MAX_NESTING_DEPTH
    //   constant: the deepest #if and #include nesting this compiler takes.
    #define D_ENV_PP_MAX_NESTING_DEPTH      256
    // D_ENV_PP_MAX_MACRO_IDS
    //   constant: the most macros this compiler may define at once; 0, no hard
    // limit.
    #define D_ENV_PP_MAX_MACRO_IDS          16380
    // D_ENV_PP_MAX_STRING_LENGTH
    //   constant: the longest string literal this compiler takes; 0, no hard
    // limit.
    #define D_ENV_PP_MAX_STRING_LENGTH      16380
    // D_ENV_PP_LIMIT_SOURCE
    //   constant: where the preprocessor limits come from, as a string.
    #define D_ENV_PP_LIMIT_SOURCE           "MSVC (documented)"

#elif defined(D_ENV_COMPILER_INTEL)
    // Intel C++: Generally follows GCC/Clang behavior on Linux,
    // MSVC behavior on Windows
    #if defined(D_ENV_PLATFORM_WINDOWS)
        #define D_ENV_PP_MAX_MACRO_ARGS     127
        // D_ENV_PP_MAX_NESTING_DEPTH
        //   constant: the deepest #if and #include nesting this compiler takes.
        #define D_ENV_PP_MAX_NESTING_DEPTH  256
        // D_ENV_PP_MAX_MACRO_IDS
        //   constant: the most macros this compiler may define at once; 0, no
        // hard limit.
        #define D_ENV_PP_MAX_MACRO_IDS      16380
        // D_ENV_PP_MAX_STRING_LENGTH
        //   constant: the longest string literal this compiler takes; 0, no
        // hard limit.
        #define D_ENV_PP_MAX_STRING_LENGTH  16380
        // D_ENV_PP_LIMIT_SOURCE
        //   constant: where the preprocessor limits come from, as a string.
        #define D_ENV_PP_LIMIT_SOURCE       "Intel (Windows/MSVC-compat)"
    #else
        // D_ENV_PP_MAX_MACRO_ARGS
        //   constant: the most arguments a macro call may take with this
        // compiler.
        #define D_ENV_PP_MAX_MACRO_ARGS     10000
        // D_ENV_PP_MAX_NESTING_DEPTH
        //   constant: the deepest #if and #include nesting this compiler takes.
        #define D_ENV_PP_MAX_NESTING_DEPTH  200
        // D_ENV_PP_MAX_MACRO_IDS
        //   constant: the most macros this compiler may define at once; 0, no
        // hard limit.
        #define D_ENV_PP_MAX_MACRO_IDS      0
        // D_ENV_PP_MAX_STRING_LENGTH
        //   constant: the longest string literal this compiler takes; 0, no
        // hard limit.
        #define D_ENV_PP_MAX_STRING_LENGTH  0
        // D_ENV_PP_LIMIT_SOURCE
        //   constant: where the preprocessor limits come from, as a string.
        #define D_ENV_PP_LIMIT_SOURCE       "Intel (Linux/GCC-compat)"
    #endif

#elif defined(D_ENV_COMPILER_BORLAND)
    // Borland/Turbo C++: Legacy compiler with stricter limits
    #define D_ENV_PP_MAX_MACRO_ARGS         32
    // D_ENV_PP_MAX_NESTING_DEPTH
    //   constant: the deepest #if and #include nesting this compiler takes.
    #define D_ENV_PP_MAX_NESTING_DEPTH      32
    // D_ENV_PP_MAX_MACRO_IDS
    //   constant: the most macros this compiler may define at once; 0, no hard
    // limit.
    #define D_ENV_PP_MAX_MACRO_IDS          1024
    // D_ENV_PP_MAX_STRING_LENGTH
    //   constant: the longest string literal this compiler takes; 0, no hard
    // limit.
    #define D_ENV_PP_MAX_STRING_LENGTH      4096
    // D_ENV_PP_LIMIT_SOURCE
    //   constant: where the preprocessor limits come from, as a string.
    #define D_ENV_PP_LIMIT_SOURCE           "Borland (estimated)"

#else
    // unknown compiler: fall back to standard minimums
    #define D_ENV_PP_MAX_MACRO_ARGS         D_ENV_PP_MIN_MACRO_ARGS
    // D_ENV_PP_MAX_NESTING_DEPTH
    //   constant: the deepest #if and #include nesting this compiler takes.
    #define D_ENV_PP_MAX_NESTING_DEPTH      D_ENV_PP_MIN_NESTING_DEPTH
    // D_ENV_PP_MAX_MACRO_IDS
    //   constant: the most macros this compiler may define at once; 0, no hard
    // limit.
    #define D_ENV_PP_MAX_MACRO_IDS          D_ENV_PP_MIN_MACRO_IDS
    // D_ENV_PP_MAX_STRING_LENGTH
    //   constant: the longest string literal this compiler takes; 0, no hard
    // limit.
    #define D_ENV_PP_MAX_STRING_LENGTH      D_ENV_PP_MIN_STRING_LENGTH
    // D_ENV_PP_LIMIT_SOURCE
    //   constant: where the preprocessor limits come from, as a string.
    #define D_ENV_PP_LIMIT_SOURCE           "Unknown (standard minimum)"

#endif

// 3.4    Limit utilities
//------------------------------------------------------------------------------
// 3.4.1
// D_ENV_PP_ARGS_WITHIN_LIMIT
//   macro: evaluates to 1 if the given count is within the practical limit.
// usage:
//   #if D_ENV_PP_ARGS_WITHIN_LIMIT(64)
//       // safe to use 64-argument macro
//   #endif
#define D_ENV_PP_ARGS_WITHIN_LIMIT(count)                                      \
    ((count) <= D_ENV_PP_MAX_MACRO_ARGS)

// 3.4.2
// D_ENV_PP_ARGS_WITHIN_STANDARD
//   macro: evaluates to 1 if the given count is within the standard minimum.
// usage:
//   #if D_ENV_PP_ARGS_WITHIN_STANDARD(31)
//       // portable across all conforming compilers
//   #endif
#define D_ENV_PP_ARGS_WITHIN_STANDARD(count)                                   \
    ((count) <= D_ENV_PP_MIN_MACRO_ARGS)

// 3.4.3
// D_ENV_PP_IS_UNLIMITED
//   macro: evaluates to 1 if the compiler has no hard limit (value is 0).
#define D_ENV_PP_IS_UNLIMITED(limit) ((limit) == 0)

// 3.4.4
// D_ENV_PP_EFFECTIVE_LIMIT
//   macro: returns the effective limit, treating 0 as a large practical value.
#define D_ENV_PP_EFFECTIVE_LIMIT(limit)                                        \
    (D_ENV_PP_IS_UNLIMITED(limit) ? 2147483647L : (limit))


#endif  // DJINTERP_ENV_COMPILER_H
