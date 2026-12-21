/*******************************************************************************
* djinterp [env]                                                           env.c
*
* djinterp environment detection: the debug report.
*   Under D_DEBUG, print_compiler_info prints what env.h detected: the
* compiler and its version, the architecture, the OS, the language standard
* and the build type. env.h declares d_env_print_compiler_info under D_DEBUG_
* instead, and no source defines that name yet (cfg_testing.h says so).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/env/env.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.02.16
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "../../../inc/djinterp/env/env.h"  // corresponding header
// std
#include <stdio.h>  // printf

#ifdef D_DEBUG
    /*
    print_compiler_info
      One printf a line: the compiler and its version, the architecture and
    its byte order, the OS and its class, the language standard, the build
    type and the architecture's family; then what the compiler itself
    reports.
    */
    void
    print_compiler_info(void)
    {
        printf("compiler: %s\n",
               D_ENV_COMPILER_FULL_NAME);
        printf("version: %d.%d.%d\n",
               D_ENV_COMPILER_MAJOR,
               D_ENV_COMPILER_MINOR,
               D_ENV_COMPILER_PATCHLEVEL);
        printf("version String: %s\n",
               D_ENV_COMPILER_VERSION_STRING);
        printf("architecture: %s (%d-bit)\n",
               D_ENV_ARCH_NAME,
               D_ENV_ARCH_BITS);
        printf("endianness: %s\n",
               (D_ENV_ARCH_ENDIAN == D_ENV_ARCH_ENDIAN_LITTLE)
                   ? "Little Endian"
                   : (D_ENV_ARCH_ENDIAN == D_ENV_ARCH_ENDIAN_BIG)
                       ? "Big Endian"
                       : "Unknown");
        printf("operating System: %s\n",
               D_ENV_OS_NAME);
        printf("OS ID: 0x%02X\n",
               D_ENV_OS_ID);

        // OS classification
        if (D_ENV_IS_OS_MOBILE(D_ENV_OS_ID))
        {
            printf("OS Type: Mobile\n");
        }
        else if (D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID))
        {
            printf("OS Type: Windows\n");
        }
        else if (D_ENV_IS_OS_FLAG_UNIX(D_ENV_OS_ID))
        {
            printf("OS Type: Unix-like\n");
        }
        else if (D_ENV_IS_OS_DISCONTINUED(D_ENV_OS_ID))
        {
            printf("OS Type: Discontinued\n");
        }
        else if (D_ENV_IS_OS_UNSUPPORTED(D_ENV_OS_ID))
        {
            printf("OS Type: Unsupported\n");
        }

    #ifdef __cplusplus
        printf("Language Standard: %s\n",
               D_ENV_LANG_CPP_STANDARD_NAME);
    #else
        printf("Language Standard: %s\n",
               D_ENV_LANG_C_STANDARD_NAME);
    #endif  // __cplusplus

        printf("Build Type: %s\n",
               D_ENV_BUILD_TYPE);

        // Architecture family info
        if (D_ENV_ARCH_IS_X86_FAMILY)
        {
            printf("Architecture Family: x86\n");
        }
        else if (D_ENV_ARCH_IS_ARM_FAMILY)
        {
            printf("Architecture Family: ARM\n");
        }

        // Additional compiler-specific info
    #ifdef D_ENV_COMPILER_CLANG
        printf("Clang version string: %s\n",
               __clang_version__);
    #ifdef __apple_build_version__
        printf("Apple build version: %d\n",
               __apple_build_version__);
    #endif  // __apple_build_version__
    #endif  // D_ENV_COMPILER_CLANG

        #ifdef D_ENV_DETECTED_COMPILER_MSVC
            printf("MSVC version: %d\n",
                   _MSC_VER);
            printf("MSVC full version: %d\n",
                   _MSC_FULL_VER);
        #endif  // D_ENV_DETECTED_COMPILER_MSVC

        #ifdef D_ENV_COMPILER_GCC
            #ifdef  __VERSION__
                printf("GCC version string: %s\n",
                       __VERSION__);
            #endif  // __VERSION__
        #endif  // D_ENV_COMPILER_GCC

        return;
    }

    // D_ENV_COMPILER_STATIC_ASSERT
    //   macro: a compile-time assertion for version checks: static_assert
    // from C++11, a negative-size array's typedef before it and in C.
    #ifdef __cplusplus
        #if __cplusplus >= 201103L
            // std
            #include <type_traits>  // the traits a version check may test

            // D_ENV_COMPILER_STATIC_ASSERT
            //   macro: stops the build, with message where it can say one, when
            // the constant expression condition is false.
            #define D_ENV_COMPILER_STATIC_ASSERT(condition, message)          \
                static_assert(condition, message)
        #else
            // D_ENV_COMPILER_STATIC_ASSERT
            //   macro: stops the build, with message where it can say one, when
            // the constant expression condition is false.
            #define D_ENV_COMPILER_STATIC_ASSERT(condition, message)          \
                typedef char static_assertion_##__LINE__[(condition) ? 1 : -1]
        #endif  // __cplusplus >= ...
    #else
        // D_ENV_COMPILER_STATIC_ASSERT
        //   macro: stops the build, with message where it can say one, when the
        // constant expression condition is false.
        #define D_ENV_COMPILER_STATIC_ASSERT(condition, message)              \
            typedef char static_assertion_##__LINE__[(condition) ? 1 : -1]
    #endif  // __cplusplus


#endif  // D_DEBUG
