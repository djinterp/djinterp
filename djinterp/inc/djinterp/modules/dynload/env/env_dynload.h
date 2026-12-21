/*******************************************************************************
* djinterp [env]                                                   env_dynload.h
*
* djinterp dynamic-loading environment detection.
*   Compile-time detection of what the dynload module needs from a platform,
* expressed through the D_ENV_DYNLOAD_* interface. It covers:
*     - how a library is opened at run time (dlopen, LoadLibraryExW)    [1]
*     - whether verified bytes can be loaded from memory (memfd)        [1]
*     - the platform's name and a module file's suffix                  [2]
*   A module is signed for one platform, named as D_ENV_DYNLOAD_PLATFORM
* names it: the operating system and the architecture joined by a hyphen,
* "linux-x86_64", "windows-arm64", "macos-arm64". The name is the module's,
* not the toolchain's, so MinGW and MSVC builds for Windows share it, and a
* program whose modules must differ by toolchain says so with
* D_CFG_DYNLOAD_PLATFORM or D_CFG_DYNLOAD_LAYOUT_EXTRA.
*   Naming: D_ENV_DYNLOAD_HAS_<FEATURE> is 1 if available, 0 otherwise;
* D_ENV_DYNLOAD_<FEATURE> is a non-boolean detected value or identifier.
* Every flag is #ifndef-guarded, so a project may pre-define any of them.
*
* HOW TO USE
* ----------
*   Include it, or dynload.h, which does, and read the flags:
*
*     #include "djinterp/modules/dynload/env/env_dynload.h"
*     puts(D_ENV_DYNLOAD_PLATFORM);
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   Reads cfg_dynload.h's D_CFG_DYNLOAD_PLATFORM and D_CFG_DYNLOAD_SUFFIX.
* Any D_ENV_DYNLOAD_* flag may be pre-defined to override what is detected.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/dynload/env/env_dynload.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  LOADING
    -------
    1.  Loader identifiers
         1.  D_ENV_DYNLOAD_LOADER_NONE
         2.  D_ENV_DYNLOAD_LOADER_DLOPEN
         3.  D_ENV_DYNLOAD_LOADER_WINDOWS
    2.  Loader detection
         1.  D_ENV_DYNLOAD_LOADER
         2.  D_ENV_DYNLOAD_HAS_MEMFD
2.  NAMES
    -----
    1.  The platform
         1.  D_ENV_DYNLOAD_OS
         2.  D_ENV_DYNLOAD_ARCH
         3.  D_ENV_DYNLOAD_PLATFORM
    2.  Files
         1.  D_ENV_DYNLOAD_SUFFIX
         2.  D_ENV_DYNLOAD_SIGNATURE_SUFFIX
*/

#ifndef DJINTERP_ENV_DYNLOAD_H
#define DJINTERP_ENV_DYNLOAD_H 1

// djinterp
#include "../../../env/env.h"         // D_ENV_OS_*, D_ENV_ARCH_*
#include "../config/c/cfg_dynload.h"  // D_CFG_DYNLOAD_PLATFORM, _SUFFIX


//==============================================================================
// 1.  LOADING
//==============================================================================

// 1.1    Loader identifiers
//------------------------------------------------------------------------------
// 1.1.1
// D_ENV_DYNLOAD_LOADER_NONE
//   constant: the platform loads no module at run time; every load fails
// with D_DYNLOAD_STATUS_UNSUPPORTED.
#define D_ENV_DYNLOAD_LOADER_NONE    0

// 1.1.2
// D_ENV_DYNLOAD_LOADER_DLOPEN
//   constant: POSIX's dlopen, dlsym and dlclose, from <dlfcn.h>.
#define D_ENV_DYNLOAD_LOADER_DLOPEN  1

// 1.1.3
// D_ENV_DYNLOAD_LOADER_WINDOWS
//   constant: LoadLibraryExW, GetProcAddress and FreeLibrary.
#define D_ENV_DYNLOAD_LOADER_WINDOWS 2

// 1.2    Loader detection
//------------------------------------------------------------------------------
// 1.2.1
// D_ENV_DYNLOAD_LOADER
//   detection: Windows' own calls on Windows, dlopen on every other POSIX
// system but those of Apple's that refuse it, and none elsewhere.
#ifndef D_ENV_DYNLOAD_LOADER
    #if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)
        #define D_ENV_DYNLOAD_LOADER D_ENV_DYNLOAD_LOADER_WINDOWS
    #elif ( defined(D_ENV_MOBILE_NO_DLOPEN) &&                                \
            (D_ENV_MOBILE_NO_DLOPEN) )
        #define D_ENV_DYNLOAD_LOADER D_ENV_DYNLOAD_LOADER_NONE
    #elif D_ENV_IS_OS_POSIX_COMPLIANT(D_ENV_OS_ID)
        #define D_ENV_DYNLOAD_LOADER D_ENV_DYNLOAD_LOADER_DLOPEN
    #else
        #define D_ENV_DYNLOAD_LOADER D_ENV_DYNLOAD_LOADER_NONE
    #endif
#endif  // D_ENV_DYNLOAD_LOADER

// 1.2.2
// D_ENV_DYNLOAD_HAS_MEMFD
//   capability: 1 on Linux and Android, where memfd_create and its seals
// may exist; whether they do is found at run time, from the C library.
#ifndef D_ENV_DYNLOAD_HAS_MEMFD
    #if ( (D_ENV_DYNLOAD_LOADER == D_ENV_DYNLOAD_LOADER_DLOPEN) &&            \
          ( (D_ENV_IS_OS_LINUX(D_ENV_OS_ID)) ||                               \
            (D_ENV_OS_ID == D_ENV_OS_FLAG_ANDROID) ) )
        #define D_ENV_DYNLOAD_HAS_MEMFD 1
    #else
        #define D_ENV_DYNLOAD_HAS_MEMFD 0
    #endif
#endif  // D_ENV_DYNLOAD_HAS_MEMFD


//==============================================================================
// 2.  NAMES
//==============================================================================

// 2.1    The platform
//------------------------------------------------------------------------------
// 2.1.1
// D_ENV_DYNLOAD_OS
//   constant: the operating system's part of the platform's name.
#ifndef D_ENV_DYNLOAD_OS
    #if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)
        #define D_ENV_DYNLOAD_OS "windows"
    #elif D_ENV_IS_OS_LINUX(D_ENV_OS_ID)
        #define D_ENV_DYNLOAD_OS "linux"
    #elif (D_ENV_OS_ID == D_ENV_OS_FLAG_ANDROID)
        #define D_ENV_DYNLOAD_OS "android"
    #elif (D_ENV_OS_ID == D_ENV_OS_FLAG_MACOS)
        #define D_ENV_DYNLOAD_OS "macos"
    #elif (D_ENV_OS_ID == D_ENV_OS_FLAG_IOS)
        #define D_ENV_DYNLOAD_OS "ios"
    #elif (D_ENV_OS_ID == D_ENV_OS_FLAG_BSD_FREE)
        #define D_ENV_DYNLOAD_OS "freebsd"
    #elif (D_ENV_OS_ID == D_ENV_OS_FLAG_BSD_OPEN)
        #define D_ENV_DYNLOAD_OS "openbsd"
    #elif (D_ENV_OS_ID == D_ENV_OS_FLAG_BSD_NET)
        #define D_ENV_DYNLOAD_OS "netbsd"
    #elif (D_ENV_OS_ID == D_ENV_OS_FLAG_BSD_DRAGONFLY)
        #define D_ENV_DYNLOAD_OS "dragonfly"
    #elif (D_ENV_OS_ID == D_ENV_OS_FLAG_SOLARIS)
        #define D_ENV_DYNLOAD_OS "solaris"
    #elif D_ENV_IS_OS_POSIX_COMPLIANT(D_ENV_OS_ID)
        #define D_ENV_DYNLOAD_OS "unix"
    #else
        #define D_ENV_DYNLOAD_OS "unknown"
    #endif
#endif  // D_ENV_DYNLOAD_OS

// 2.1.2
// D_ENV_DYNLOAD_ARCH
//   constant: the architecture's part of the platform's name, its width
// and, where an architecture comes in both, its byte order.
#ifndef D_ENV_DYNLOAD_ARCH
    #if (D_ENV_ARCH_TYPE == D_ENV_ARCH_TYPE_X64)
        #define D_ENV_DYNLOAD_ARCH "x86_64"
    #elif (D_ENV_ARCH_TYPE == D_ENV_ARCH_TYPE_X86)
        #define D_ENV_DYNLOAD_ARCH "x86"
    #elif (D_ENV_ARCH_TYPE == D_ENV_ARCH_TYPE_ARM64)
        #define D_ENV_DYNLOAD_ARCH "arm64"
    #elif (D_ENV_ARCH_TYPE == D_ENV_ARCH_TYPE_ARM)
        #define D_ENV_DYNLOAD_ARCH "arm"
    #elif (D_ENV_ARCH_TYPE == D_ENV_ARCH_TYPE_RISCV)
        #if D_ENV_ARCH_IS_64BIT
            #define D_ENV_DYNLOAD_ARCH "riscv64"
        #else
            #define D_ENV_DYNLOAD_ARCH "riscv32"
        #endif
    #elif (D_ENV_ARCH_TYPE == D_ENV_ARCH_TYPE_POWERPC)
        #if ( (D_ENV_ARCH_IS_64BIT) &&                                        \
              (D_ENV_ARCH_ENDIAN == D_ENV_ARCH_ENDIAN_LITTLE) )
            #define D_ENV_DYNLOAD_ARCH "ppc64le"
        #elif D_ENV_ARCH_IS_64BIT
            #define D_ENV_DYNLOAD_ARCH "ppc64"
        #else
            #define D_ENV_DYNLOAD_ARCH "ppc"
        #endif
    #elif (D_ENV_ARCH_TYPE == D_ENV_ARCH_TYPE_MIPS)
        #if ( (D_ENV_ARCH_IS_64BIT) &&                                        \
              (D_ENV_ARCH_ENDIAN == D_ENV_ARCH_ENDIAN_LITTLE) )
            #define D_ENV_DYNLOAD_ARCH "mips64el"
        #elif D_ENV_ARCH_IS_64BIT
            #define D_ENV_DYNLOAD_ARCH "mips64"
        #elif (D_ENV_ARCH_ENDIAN == D_ENV_ARCH_ENDIAN_LITTLE)
            #define D_ENV_DYNLOAD_ARCH "mipsel"
        #else
            #define D_ENV_DYNLOAD_ARCH "mips"
        #endif
    #elif (D_ENV_ARCH_TYPE == D_ENV_ARCH_TYPE_SPARC)
        #if D_ENV_ARCH_IS_64BIT
            #define D_ENV_DYNLOAD_ARCH "sparc64"
        #else
            #define D_ENV_DYNLOAD_ARCH "sparc"
        #endif
    #elif (D_ENV_ARCH_TYPE == D_ENV_ARCH_TYPE_S390)
        #if D_ENV_ARCH_IS_64BIT
            #define D_ENV_DYNLOAD_ARCH "s390x"
        #else
            #define D_ENV_DYNLOAD_ARCH "s390"
        #endif
    #elif (D_ENV_ARCH_TYPE == D_ENV_ARCH_TYPE_IA64)
        #define D_ENV_DYNLOAD_ARCH "ia64"
    #elif (D_ENV_ARCH_TYPE == D_ENV_ARCH_TYPE_ALPHA)
        #define D_ENV_DYNLOAD_ARCH "alpha"
    #elif (D_ENV_ARCH_TYPE == D_ENV_ARCH_TYPE_WASM)
        #if D_ENV_ARCH_IS_64BIT
            #define D_ENV_DYNLOAD_ARCH "wasm64"
        #else
            #define D_ENV_DYNLOAD_ARCH "wasm32"
        #endif
    #else
        #define D_ENV_DYNLOAD_ARCH "unknown"
    #endif
#endif  // D_ENV_DYNLOAD_ARCH

// 2.1.3
// D_ENV_DYNLOAD_PLATFORM
//   constant: the platform's name, as a signature names it:
// D_CFG_DYNLOAD_PLATFORM where it is defined, else the operating system's
// part and the architecture's joined by a hyphen.
#ifndef D_ENV_DYNLOAD_PLATFORM
    #if defined(D_CFG_DYNLOAD_PLATFORM)
        #define D_ENV_DYNLOAD_PLATFORM D_CFG_DYNLOAD_PLATFORM
    #else
        #define D_ENV_DYNLOAD_PLATFORM D_ENV_DYNLOAD_OS "-" D_ENV_DYNLOAD_ARCH
    #endif
#endif  // D_ENV_DYNLOAD_PLATFORM

// 2.2    Files
//------------------------------------------------------------------------------
// 2.2.1
// D_ENV_DYNLOAD_SUFFIX
//   constant: what follows a module's name in its file's name:
// D_CFG_DYNLOAD_SUFFIX where it is defined, else the platform's own.
#ifndef D_ENV_DYNLOAD_SUFFIX
    #if defined(D_CFG_DYNLOAD_SUFFIX)
        #define D_ENV_DYNLOAD_SUFFIX D_CFG_DYNLOAD_SUFFIX
    #elif D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)
        #define D_ENV_DYNLOAD_SUFFIX ".dll"
    #elif ( (D_ENV_OS_ID == D_ENV_OS_FLAG_MACOS) ||                           \
            (D_ENV_OS_ID == D_ENV_OS_FLAG_IOS) )
        #define D_ENV_DYNLOAD_SUFFIX ".dylib"
    #else
        #define D_ENV_DYNLOAD_SUFFIX ".so"
    #endif
#endif  // D_ENV_DYNLOAD_SUFFIX

// 2.2.2
// D_ENV_DYNLOAD_SIGNATURE_SUFFIX
//   constant: what follows a module's file name in its signature's:
// "x.so" is signed in "x.so.djsig".
#ifndef D_ENV_DYNLOAD_SIGNATURE_SUFFIX
    #define D_ENV_DYNLOAD_SIGNATURE_SUFFIX ".djsig"
#endif  // D_ENV_DYNLOAD_SIGNATURE_SUFFIX


#endif  // DJINTERP_ENV_DYNLOAD_H
