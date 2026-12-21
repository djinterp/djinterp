/*******************************************************************************
* djinterp [env]                                                    env_crypto.h
*
* djinterp cryptography environment detection.
*   Compile-time detection of the cryptographic tools a platform can offer the
* crypto module, expressed through the D_ENV_CRYPTO_* interface. It covers:
*     - how a library is opened at run time (dlopen, LoadLibraryExW)    [1]
*     - which system tools a build may use, and their library names     [2]
*     - the operating system's source of random bytes                   [3]
*   Whether a tool is present on the machine a program runs on is a run-time
* question, which crypto_env.h's d_crypto_env_probe answers. This header says
* only what a build can try.
*   Naming: D_ENV_CRYPTO_HAS_<FEATURE> is 1 if available, 0 otherwise;
* D_ENV_CRYPTO_<FEATURE> is a non-boolean detected value or identifier.
*   Every flag is #ifndef-guarded, so a project may pre-define any of them
* before inclusion to override detection.
*   Library search. OpenSSL and libsodium are opened by name. On Linux and
* the BSDs a bare name is looked for along the system loader's path, which a
* privileged run (set-user-ID and the like) keeps to the system's own
* directories. On Windows a name is looked for in the program's directory and
* in System32 only, never along PATH or in the working directory. On Apple's
* systems dyld may look in the working directory for a bare name, and loading
* the system's own /usr/lib/libcrypto.dylib ends the process, so only the
* absolute paths of Homebrew's installations are tried there.
*
* HOW TO USE
* ----------
*   Include it, or crypto.h, which does, and read the flags:
*
*     #include "djinterp/modules/crypto/env/env_crypto.h"
*     #if D_ENV_CRYPTO_HAS_OPENSSL
*         ...
*     #endif
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   Reads cfg_crypto.h's D_CFG_CRYPTO_OPENSSL, _SODIUM, _CNG, _COMMONCRYPTO,
* _RANDOM, _OPENSSL_LIBRARY and _SODIUM_LIBRARY. Any D_ENV_CRYPTO_* flag may
* be pre-defined to override what is detected.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/crypto/env/env_crypto.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPENING LIBRARIES
    -----------------
    1.  Loader identifiers
         1.  D_ENV_CRYPTO_LOADER_NONE
         2.  D_ENV_CRYPTO_LOADER_DLOPEN
         3.  D_ENV_CRYPTO_LOADER_WINDOWS
    2.  Loader detection
         1.  D_ENV_CRYPTO_LOADER
2.  SYSTEM TOOLS
    ------------
    1.  Availability
         1.  D_ENV_CRYPTO_HAS_OPENSSL
         2.  D_ENV_CRYPTO_HAS_SODIUM
         3.  D_ENV_CRYPTO_HAS_CNG
         4.  D_ENV_CRYPTO_HAS_COMMONCRYPTO
         5.  D_ENV_CRYPTO_HAS_SYSTEM
    2.  Library names
         1.  D_ENV_CRYPTO_OPENSSL_NAMES
         2.  D_ENV_CRYPTO_SODIUM_NAMES
3.  RANDOMNESS
    ----------
    1.  Source identifiers
         1.  D_ENV_CRYPTO_RANDOM_NONE
         2.  D_ENV_CRYPTO_RANDOM_GETRANDOM
         3.  D_ENV_CRYPTO_RANDOM_ARC4RANDOM
         4.  D_ENV_CRYPTO_RANDOM_BCRYPT
         5.  D_ENV_CRYPTO_RANDOM_RESOLVED
         6.  D_ENV_CRYPTO_RANDOM_DEVICE
    2.  Source detection
         1.  D_ENV_CRYPTO_RANDOM
         2.  D_ENV_CRYPTO_RANDOM_NAME
*/

#ifndef DJINTERP_ENV_CRYPTO_H
#define DJINTERP_ENV_CRYPTO_H 1

// djinterp
#include "../../../env/env.h"           // D_ENV_OS_*, D_ENV_IS_OS_*
#include "../config/c/cfg_crypto.h"     // D_INTERNAL_CRYPTO_*


//==============================================================================
// 1.  OPENING LIBRARIES
//==============================================================================

// 1.1    Loader identifiers
//------------------------------------------------------------------------------
// 1.1.1
// D_ENV_CRYPTO_LOADER_NONE
//   constant: the platform opens no library at run time; only the tools
// that are part of the operating system can be used.
#define D_ENV_CRYPTO_LOADER_NONE    0

// 1.1.2
// D_ENV_CRYPTO_LOADER_DLOPEN
//   constant: POSIX's dlopen, dlsym and dlclose, from <dlfcn.h>.
#define D_ENV_CRYPTO_LOADER_DLOPEN  1

// 1.1.3
// D_ENV_CRYPTO_LOADER_WINDOWS
//   constant: LoadLibraryExW, GetProcAddress and FreeLibrary.
#define D_ENV_CRYPTO_LOADER_WINDOWS 2

// 1.2    Loader detection
//------------------------------------------------------------------------------
// 1.2.1
// D_ENV_CRYPTO_LOADER
//   detection: Windows' own calls on Windows, dlopen on every other POSIX
// system but those of Apple's that refuse it (iOS, tvOS, watchOS, visionOS),
// and none elsewhere, as on WebAssembly.
#ifndef D_ENV_CRYPTO_LOADER
    #if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)
        #define D_ENV_CRYPTO_LOADER D_ENV_CRYPTO_LOADER_WINDOWS
    #elif ( defined(D_ENV_MOBILE_NO_DLOPEN) &&                                \
            (D_ENV_MOBILE_NO_DLOPEN) )
        #define D_ENV_CRYPTO_LOADER D_ENV_CRYPTO_LOADER_NONE
    #elif D_ENV_IS_OS_POSIX_COMPLIANT(D_ENV_OS_ID)
        #define D_ENV_CRYPTO_LOADER D_ENV_CRYPTO_LOADER_DLOPEN
    #else
        #define D_ENV_CRYPTO_LOADER D_ENV_CRYPTO_LOADER_NONE
    #endif
#endif  // D_ENV_CRYPTO_LOADER


//==============================================================================
// 2.  SYSTEM TOOLS
//==============================================================================

// 2.1    Availability
//------------------------------------------------------------------------------
// 2.1.1
// D_ENV_CRYPTO_HAS_OPENSSL
//   capability: 1 when a build may open OpenSSL's libcrypto at run time: the
// platform can open a library and D_CFG_CRYPTO_OPENSSL allows it.
#ifndef D_ENV_CRYPTO_HAS_OPENSSL
    #if ( (D_ENV_CRYPTO_LOADER != D_ENV_CRYPTO_LOADER_NONE) &&                 \
          (D_INTERNAL_CRYPTO_OPENSSL) )
        #define D_ENV_CRYPTO_HAS_OPENSSL 1
    #else
        #define D_ENV_CRYPTO_HAS_OPENSSL 0
    #endif
#endif  // D_ENV_CRYPTO_HAS_OPENSSL

// 2.1.2
// D_ENV_CRYPTO_HAS_SODIUM
//   capability: 1 when a build may open libsodium at run time.
#ifndef D_ENV_CRYPTO_HAS_SODIUM
    #if ( (D_ENV_CRYPTO_LOADER != D_ENV_CRYPTO_LOADER_NONE) &&                 \
          (D_INTERNAL_CRYPTO_SODIUM) )
        #define D_ENV_CRYPTO_HAS_SODIUM 1
    #else
        #define D_ENV_CRYPTO_HAS_SODIUM 0
    #endif
#endif  // D_ENV_CRYPTO_HAS_SODIUM

// 2.1.3
// D_ENV_CRYPTO_HAS_CNG
//   capability: 1 on Windows where D_CFG_CRYPTO_CNG allows CNG; bcrypt.dll
// is opened from System32 at run time.
#ifndef D_ENV_CRYPTO_HAS_CNG
    #if ( (D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)) &&                               \
          (D_INTERNAL_CRYPTO_CNG) )
        #define D_ENV_CRYPTO_HAS_CNG 1
    #else
        #define D_ENV_CRYPTO_HAS_CNG 0
    #endif
#endif  // D_ENV_CRYPTO_HAS_CNG

// 2.1.4
// D_ENV_CRYPTO_HAS_COMMONCRYPTO
//   capability: 1 on Apple's systems where D_CFG_CRYPTO_COMMONCRYPTO allows
// CommonCrypto and its header can be found (or cannot be probed for).
#ifndef D_ENV_CRYPTO_HAS_COMMONCRYPTO
    #if ( ( (D_ENV_OS_ID == D_ENV_OS_FLAG_MACOS) ||                           \
            (D_ENV_OS_ID == D_ENV_OS_FLAG_IOS) ) &&                           \
          (D_INTERNAL_CRYPTO_COMMONCRYPTO) )
        #if defined(__has_include)
            #if __has_include(<CommonCrypto/CommonDigest.h>)
                #define D_ENV_CRYPTO_HAS_COMMONCRYPTO 1
            #else
                #define D_ENV_CRYPTO_HAS_COMMONCRYPTO 0
            #endif
        #else
            #define D_ENV_CRYPTO_HAS_COMMONCRYPTO 1
        #endif
    #else
        #define D_ENV_CRYPTO_HAS_COMMONCRYPTO 0
    #endif
#endif  // D_ENV_CRYPTO_HAS_COMMONCRYPTO

// 2.1.5
// D_ENV_CRYPTO_HAS_SYSTEM
//   capability: 1 when a build can use at least one system tool.
#ifndef D_ENV_CRYPTO_HAS_SYSTEM
    #if ( (D_ENV_CRYPTO_HAS_OPENSSL)  ||                                      \
          (D_ENV_CRYPTO_HAS_SODIUM)   ||                                      \
          (D_ENV_CRYPTO_HAS_CNG)      ||                                      \
          (D_ENV_CRYPTO_HAS_COMMONCRYPTO) )
        #define D_ENV_CRYPTO_HAS_SYSTEM 1
    #else
        #define D_ENV_CRYPTO_HAS_SYSTEM 0
    #endif
#endif  // D_ENV_CRYPTO_HAS_SYSTEM

// 2.2    Library names
//------------------------------------------------------------------------------
// 2.2.1
// D_ENV_CRYPTO_OPENSSL_NAMES
//   constant: the files tried for libcrypto, in order, as the elements of an
// array initializer: D_CFG_CRYPTO_OPENSSL_LIBRARY alone where it is defined,
// else the platform's usual names, newest first.
#ifndef D_ENV_CRYPTO_OPENSSL_NAMES
    #if defined(D_CFG_CRYPTO_OPENSSL_LIBRARY)
        #define D_ENV_CRYPTO_OPENSSL_NAMES D_CFG_CRYPTO_OPENSSL_LIBRARY
    #elif D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)
        #if D_ENV_ARCH_IS_64BIT
            #define D_ENV_CRYPTO_OPENSSL_NAMES                                \
                "libcrypto-3-x64.dll", "libcrypto-1_1-x64.dll"
        #else
            #define D_ENV_CRYPTO_OPENSSL_NAMES                                \
                "libcrypto-3.dll", "libcrypto-1_1.dll"
        #endif
    #elif ( (D_ENV_OS_ID == D_ENV_OS_FLAG_MACOS) ||                           \
            (D_ENV_OS_ID == D_ENV_OS_FLAG_IOS) )
        #define D_ENV_CRYPTO_OPENSSL_NAMES                                    \
            "/opt/homebrew/opt/openssl@3/lib/libcrypto.3.dylib",              \
            "/usr/local/opt/openssl@3/lib/libcrypto.3.dylib"
    #elif D_ENV_IS_OS_BSD(D_ENV_OS_ID)
        #define D_ENV_CRYPTO_OPENSSL_NAMES                                    \
            "libcrypto.so.30", "libcrypto.so.111", "libcrypto.so"
    #else
        #define D_ENV_CRYPTO_OPENSSL_NAMES                                    \
            "libcrypto.so.3", "libcrypto.so.1.1"
    #endif
#endif  // D_ENV_CRYPTO_OPENSSL_NAMES

// 2.2.2
// D_ENV_CRYPTO_SODIUM_NAMES
//   constant: the files tried for libsodium, as D_ENV_CRYPTO_OPENSSL_NAMES.
#ifndef D_ENV_CRYPTO_SODIUM_NAMES
    #if defined(D_CFG_CRYPTO_SODIUM_LIBRARY)
        #define D_ENV_CRYPTO_SODIUM_NAMES D_CFG_CRYPTO_SODIUM_LIBRARY
    #elif D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)
        #define D_ENV_CRYPTO_SODIUM_NAMES "libsodium.dll", "libsodium-26.dll"
    #elif ( (D_ENV_OS_ID == D_ENV_OS_FLAG_MACOS) ||                           \
            (D_ENV_OS_ID == D_ENV_OS_FLAG_IOS) )
        #define D_ENV_CRYPTO_SODIUM_NAMES                                     \
            "/opt/homebrew/opt/libsodium/lib/libsodium.dylib",                \
            "/usr/local/opt/libsodium/lib/libsodium.dylib"
    #else
        #define D_ENV_CRYPTO_SODIUM_NAMES                                     \
            "libsodium.so.26", "libsodium.so.23"
    #endif
#endif  // D_ENV_CRYPTO_SODIUM_NAMES


//==============================================================================
// 3.  RANDOMNESS
//==============================================================================

// 3.1    Source identifiers
//------------------------------------------------------------------------------
// 3.1.1
// D_ENV_CRYPTO_RANDOM_NONE
//   constant: no source; random bytes cannot be had, as on WebAssembly
// without a host that gives them.
#define D_ENV_CRYPTO_RANDOM_NONE       0

// 3.1.2
// D_ENV_CRYPTO_RANDOM_GETRANDOM
//   constant: Linux's getrandom(2), from <sys/random.h>.
#define D_ENV_CRYPTO_RANDOM_GETRANDOM  1

// 3.1.3
// D_ENV_CRYPTO_RANDOM_ARC4RANDOM
//   constant: arc4random_buf(3), from <stdlib.h>, on Apple's systems.
#define D_ENV_CRYPTO_RANDOM_ARC4RANDOM 2

// 3.1.4
// D_ENV_CRYPTO_RANDOM_BCRYPT
//   constant: BCryptGenRandom with the system's preferred generator.
#define D_ENV_CRYPTO_RANDOM_BCRYPT     3

// 3.1.5
// D_ENV_CRYPTO_RANDOM_RESOLVED
//   constant: getentropy or arc4random_buf, found in the C library at run
// time, so that no feature-test macro decides whether either is declared;
// the random device where neither is found.
#define D_ENV_CRYPTO_RANDOM_RESOLVED   4

// 3.1.6
// D_ENV_CRYPTO_RANDOM_DEVICE
//   constant: /dev/urandom, opened as a character device.
#define D_ENV_CRYPTO_RANDOM_DEVICE     5

// 3.2    Source detection
//------------------------------------------------------------------------------
// 3.2.1
// D_ENV_CRYPTO_RANDOM
//   detection: the operating system's source, unless D_CFG_CRYPTO_RANDOM
// asks for the device on a POSIX system.
#ifndef D_ENV_CRYPTO_RANDOM
    #if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)
        #define D_ENV_CRYPTO_RANDOM D_ENV_CRYPTO_RANDOM_BCRYPT
    #elif ( (D_INTERNAL_CRYPTO_RANDOM == D_CFG_CRYPTO_RANDOM_DEVICE) &&        \
            ( (D_ENV_IS_OS_POSIX_COMPLIANT(D_ENV_OS_ID)) ||                   \
              (D_ENV_OS_ID == D_ENV_OS_FLAG_IOS) ) )
        #define D_ENV_CRYPTO_RANDOM D_ENV_CRYPTO_RANDOM_DEVICE
    #elif ( (D_ENV_OS_ID == D_ENV_OS_FLAG_MACOS) ||                           \
            (D_ENV_OS_ID == D_ENV_OS_FLAG_IOS) )
        #define D_ENV_CRYPTO_RANDOM D_ENV_CRYPTO_RANDOM_ARC4RANDOM
    #elif !D_ENV_IS_OS_POSIX_COMPLIANT(D_ENV_OS_ID)
        #define D_ENV_CRYPTO_RANDOM D_ENV_CRYPTO_RANDOM_NONE
    #elif ( (D_ENV_IS_OS_LINUX(D_ENV_OS_ID)) ||                               \
            (D_ENV_OS_ID == D_ENV_OS_FLAG_ANDROID) )
        #if defined(__has_include)
            #if __has_include(<sys/random.h>)
                #define D_ENV_CRYPTO_RANDOM D_ENV_CRYPTO_RANDOM_GETRANDOM
            #else
                #define D_ENV_CRYPTO_RANDOM D_ENV_CRYPTO_RANDOM_DEVICE
            #endif
        #else
            #define D_ENV_CRYPTO_RANDOM D_ENV_CRYPTO_RANDOM_DEVICE
        #endif
    #elif (D_ENV_CRYPTO_LOADER == D_ENV_CRYPTO_LOADER_DLOPEN)
        #define D_ENV_CRYPTO_RANDOM D_ENV_CRYPTO_RANDOM_RESOLVED
    #else
        #define D_ENV_CRYPTO_RANDOM D_ENV_CRYPTO_RANDOM_DEVICE
    #endif
#endif  // D_ENV_CRYPTO_RANDOM

// 3.2.2
// D_ENV_CRYPTO_RANDOM_NAME
//   constant: the source's name, for reports.
#ifndef D_ENV_CRYPTO_RANDOM_NAME
    #if (D_ENV_CRYPTO_RANDOM == D_ENV_CRYPTO_RANDOM_GETRANDOM)
        #define D_ENV_CRYPTO_RANDOM_NAME "getrandom"
    #elif (D_ENV_CRYPTO_RANDOM == D_ENV_CRYPTO_RANDOM_ARC4RANDOM)
        #define D_ENV_CRYPTO_RANDOM_NAME "arc4random_buf"
    #elif (D_ENV_CRYPTO_RANDOM == D_ENV_CRYPTO_RANDOM_BCRYPT)
        #define D_ENV_CRYPTO_RANDOM_NAME "BCryptGenRandom"
    #elif (D_ENV_CRYPTO_RANDOM == D_ENV_CRYPTO_RANDOM_RESOLVED)
        #define D_ENV_CRYPTO_RANDOM_NAME "getentropy or arc4random_buf"
    #elif (D_ENV_CRYPTO_RANDOM == D_ENV_CRYPTO_RANDOM_DEVICE)
        #define D_ENV_CRYPTO_RANDOM_NAME "/dev/urandom"
    #else
        #define D_ENV_CRYPTO_RANDOM_NAME "none"
    #endif
#endif  // D_ENV_CRYPTO_RANDOM_NAME


#endif  // DJINTERP_ENV_CRYPTO_H
