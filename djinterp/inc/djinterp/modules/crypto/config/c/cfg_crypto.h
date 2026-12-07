/*******************************************************************************
* djinterp [c][crypto]                                              cfg_crypto.h
*
*   Build-time configuration for the crypto module (modules/crypto/c): which
* backend a context takes when its caller names none, which of the system's
* own cryptographic tools a build may use, where randomness comes from, and
* how much memory scrypt may take.
* Each knob is #ifndef-guarded, so a user's -D wins, and each is checked.
*   The module has two kinds of implementation. djinterp's own (the builtin
* backend) is compiled into every build and needs nothing from the system but
* its random generator. The system's tools (OpenSSL's libcrypto, libsodium,
* Windows CNG, Apple CommonCrypto) are used only where a knob below allows
* them, the platform has them (env_crypto.h), and each passes its self-tests
* at run time.
*
*   targets:  modules/crypto/c (crypto.c, crypto_system.c, crypto_random.c)
*   requires: cfg_common.h (helpers)
*
* HOW TO USE
* ----------
*   Nothing to call: dconfig.h and crypto_common.h include this file. Define
* a knob before that, or pass it with -D, to change its default:
*
*     cc -DD_CFG_CRYPTO_BACKEND=D_CFG_CRYPTO_BACKEND_AUTO ...
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. A program chooses a
* backend at run time by passing one to d_crypto_init (crypto.h); this file
* only sets the default it falls back to.
*
* CONFIGURATION
* -------------
*   D_CFG_CRYPTO_BACKEND (D_CFG_CRYPTO_BACKEND_BUILTIN, the default,
* D_CFG_CRYPTO_BACKEND_SYSTEM or D_CFG_CRYPTO_BACKEND_AUTO);
* D_CFG_CRYPTO_OPENSSL, D_CFG_CRYPTO_SODIUM, D_CFG_CRYPTO_CNG and
* D_CFG_CRYPTO_COMMONCRYPTO (1 each: allowed where the platform has it);
* D_CFG_CRYPTO_RANDOM (D_CFG_CRYPTO_RANDOM_OS, the default, or
* D_CFG_CRYPTO_RANDOM_DEVICE); D_CFG_CRYPTO_SCRYPT_MEMORY_MAX (1024 MiB);
* and, left undefined by default, D_CFG_CRYPTO_OPENSSL_LIBRARY and
* D_CFG_CRYPTO_SODIUM_LIBRARY. Each is resolved as D_INTERNAL_CRYPTO_*.
*
*
* path:      /inc/djinterp/modules/crypto/config/c/cfg_crypto.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.04
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  BACKEND
    -------
    1.  The default backend
         1.  D_CFG_CRYPTO_BACKEND_BUILTIN
         2.  D_CFG_CRYPTO_BACKEND_SYSTEM
         3.  D_CFG_CRYPTO_BACKEND_AUTO
         4.  D_CFG_CRYPTO_BACKEND
2.  SYSTEM TOOLS
    ------------
    1.  Which tools a build may use
         1.  D_CFG_CRYPTO_OPENSSL
         2.  D_CFG_CRYPTO_SODIUM
         3.  D_CFG_CRYPTO_CNG
         4.  D_CFG_CRYPTO_COMMONCRYPTO
    2.  Where the libraries are
         1.  D_CFG_CRYPTO_OPENSSL_LIBRARY
         2.  D_CFG_CRYPTO_SODIUM_LIBRARY
3.  RANDOMNESS
    ----------
    1.  The source
         1.  D_CFG_CRYPTO_RANDOM_OS
         2.  D_CFG_CRYPTO_RANDOM_DEVICE
         3.  D_CFG_CRYPTO_RANDOM
4.  PASSWORDS
    ---------
    1.  scrypt's memory
         1.  D_CFG_CRYPTO_SCRYPT_MEMORY_MAX
5.  RESOLVED VALUES
    ---------------
    1.  What the module reads
         1.  D_INTERNAL_CRYPTO_BACKEND
         2.  D_INTERNAL_CRYPTO_OPENSSL
         3.  D_INTERNAL_CRYPTO_SODIUM
         4.  D_INTERNAL_CRYPTO_CNG
         5.  D_INTERNAL_CRYPTO_COMMONCRYPTO
         6.  D_INTERNAL_CRYPTO_RANDOM
         7.  D_INTERNAL_CRYPTO_SCRYPT_MEMORY_MAX
*/

#ifndef DJINTERP_CONFIG_C_CRYPTO_CFG_CRYPTO_H
#define DJINTERP_CONFIG_C_CRYPTO_CFG_CRYPTO_H 1

// djinterp
#include "../../../../config/cfg_common.h"  // D_CFG_NORM, D_CFG_IS_BOOL


//==============================================================================
// 1.  BACKEND
//==============================================================================
// A backend says whose implementation serves each algorithm. The builtin one
// is djinterp's own code, the same on every platform and with nothing to
// find at run time, which is why it is the default.


// 1.1    The default backend
//------------------------------------------------------------------------------
// 1.1.1
// D_CFG_CRYPTO_BACKEND_BUILTIN
//   constant: djinterp's own implementation of every algorithm; randomness
// still comes from the operating system, since djinterp has no generator of
// its own.
#define D_CFG_CRYPTO_BACKEND_BUILTIN 0

// 1.1.2
// D_CFG_CRYPTO_BACKEND_SYSTEM
//   constant: the system's tools only. An algorithm no system tool offers,
// or for which none passes its self-tests, is unavailable, and a call for it
// fails with D_CRYPTO_STATUS_UNSUPPORTED.
#define D_CFG_CRYPTO_BACKEND_SYSTEM  1

// 1.1.3
// D_CFG_CRYPTO_BACKEND_AUTO
//   constant: the system's tools where one offers the algorithm and passes
// its self-tests, and djinterp's own for the rest.
#define D_CFG_CRYPTO_BACKEND_AUTO    2

// 1.1.4
// D_CFG_CRYPTO_BACKEND
//   configuration: the backend d_crypto_init takes when its caller passes
// D_CRYPTO_BACKEND_DEFAULT. A null context (every function of crypto.h
// takes one) is always the builtin backend, whatever this says.
#ifndef D_CFG_CRYPTO_BACKEND
    #define D_CFG_CRYPTO_BACKEND D_CFG_CRYPTO_BACKEND_BUILTIN
#endif  // D_CFG_CRYPTO_BACKEND

#if ( (D_CFG_NORM(D_CFG_CRYPTO_BACKEND) != D_CFG_CRYPTO_BACKEND_BUILTIN) &&    \
      (D_CFG_NORM(D_CFG_CRYPTO_BACKEND) != D_CFG_CRYPTO_BACKEND_SYSTEM)  &&    \
      (D_CFG_NORM(D_CFG_CRYPTO_BACKEND) != D_CFG_CRYPTO_BACKEND_AUTO) )
    #error "D_CFG_CRYPTO_BACKEND must be BUILTIN, SYSTEM or AUTO"
#endif


//==============================================================================
// 2.  SYSTEM TOOLS
//==============================================================================
// Each knob allows one tool; 0 compiles it out. A tool the platform lacks is
// left out whatever its knob says (env_crypto.h decides that). OpenSSL and
// libsodium are opened at run time, so a build needs neither's headers or
// libraries; CNG and CommonCrypto are parts of their operating systems.


// 2.1    Which tools a build may use
//------------------------------------------------------------------------------
// 2.1.1
// D_CFG_CRYPTO_OPENSSL
//   configuration: 1, the default, lets a context use OpenSSL's libcrypto
// (1.1.1 or 3.x) for SHA-256, SHA-512, Ed25519 and randomness.
#ifndef D_CFG_CRYPTO_OPENSSL
    #define D_CFG_CRYPTO_OPENSSL 1
#endif  // D_CFG_CRYPTO_OPENSSL

// 2.1.2
// D_CFG_CRYPTO_SODIUM
//   configuration: 1, the default, lets a context use libsodium for SHA-256,
// SHA-512, Ed25519 and randomness.
#ifndef D_CFG_CRYPTO_SODIUM
    #define D_CFG_CRYPTO_SODIUM 1
#endif  // D_CFG_CRYPTO_SODIUM

// 2.1.3
// D_CFG_CRYPTO_CNG
//   configuration: 1, the default, lets a context use Windows CNG
// (bcrypt.dll) for SHA-256, SHA-512 and randomness. CNG has no Ed25519.
#ifndef D_CFG_CRYPTO_CNG
    #define D_CFG_CRYPTO_CNG 1
#endif  // D_CFG_CRYPTO_CNG

// 2.1.4
// D_CFG_CRYPTO_COMMONCRYPTO
//   configuration: 1, the default, lets a context use Apple's CommonCrypto
// for SHA-256, SHA-512 and randomness. CommonCrypto has no Ed25519.
#ifndef D_CFG_CRYPTO_COMMONCRYPTO
    #define D_CFG_CRYPTO_COMMONCRYPTO 1
#endif  // D_CFG_CRYPTO_COMMONCRYPTO

#if !D_CFG_IS_BOOL(D_CFG_CRYPTO_OPENSSL)
    #error "D_CFG_CRYPTO_OPENSSL must be 0 or 1"
#endif
#if !D_CFG_IS_BOOL(D_CFG_CRYPTO_SODIUM)
    #error "D_CFG_CRYPTO_SODIUM must be 0 or 1"
#endif
#if !D_CFG_IS_BOOL(D_CFG_CRYPTO_CNG)
    #error "D_CFG_CRYPTO_CNG must be 0 or 1"
#endif
#if !D_CFG_IS_BOOL(D_CFG_CRYPTO_COMMONCRYPTO)
    #error "D_CFG_CRYPTO_COMMONCRYPTO must be 0 or 1"
#endif

// 2.2    Where the libraries are
//------------------------------------------------------------------------------
// 2.2.1
// D_CFG_CRYPTO_OPENSSL_LIBRARY
//   configuration: undefined by default, when env_crypto.h's list of the
// platform's usual names is tried in order. Defined, a string literal naming
// the one file to open instead. An absolute path is safest: a bare name is
// looked for along the system loader's search path.
//     -DD_CFG_CRYPTO_OPENSSL_LIBRARY="\"/opt/ssl/lib/libcrypto.so.3\""

// 2.2.2
// D_CFG_CRYPTO_SODIUM_LIBRARY
//   configuration: as D_CFG_CRYPTO_OPENSSL_LIBRARY, for libsodium.


//==============================================================================
// 3.  RANDOMNESS
//==============================================================================
// djinterp never generates random bytes of its own: every backend's
// randomness is the operating system's, or a system tool's, which reads the
// operating system's.


// 3.1    The source
//------------------------------------------------------------------------------
// 3.1.1
// D_CFG_CRYPTO_RANDOM_OS
//   constant: the operating system's own call: getrandom on Linux and
// Android, arc4random_buf on Apple's systems, BCryptGenRandom on Windows,
// getentropy or arc4random_buf found at run time elsewhere, and the random
// device where none is found.
#define D_CFG_CRYPTO_RANDOM_OS     0

// 3.1.2
// D_CFG_CRYPTO_RANDOM_DEVICE
//   constant: /dev/urandom on every POSIX system, read through a checked
// character device. Meant for systems whose call env_crypto.h does not know,
// and for testing that path; Windows ignores it.
#define D_CFG_CRYPTO_RANDOM_DEVICE 1

// 3.1.3
// D_CFG_CRYPTO_RANDOM
//   configuration: the source of the builtin backend's random bytes.
#ifndef D_CFG_CRYPTO_RANDOM
    #define D_CFG_CRYPTO_RANDOM D_CFG_CRYPTO_RANDOM_OS
#endif  // D_CFG_CRYPTO_RANDOM

#if ( (D_CFG_NORM(D_CFG_CRYPTO_RANDOM) != D_CFG_CRYPTO_RANDOM_OS) &&           \
      (D_CFG_NORM(D_CFG_CRYPTO_RANDOM) != D_CFG_CRYPTO_RANDOM_DEVICE) )
    #error "D_CFG_CRYPTO_RANDOM must be D_CFG_CRYPTO_RANDOM_OS or _DEVICE"
#endif


//==============================================================================
// 4.  PASSWORDS
//==============================================================================
// scrypt's cost is memory: a table of 128 r N bytes, filled and read back in
// an order no one can predict. The cap below is checked before anything is
// allocated, so parameters from an untrusted file cannot make a program
// take more than this.


// 4.1    scrypt's memory
//------------------------------------------------------------------------------
// 4.1.1
// D_CFG_CRYPTO_SCRYPT_MEMORY_MAX
//   configuration: the most memory, in MiB, d_crypto_scrypt's table may
// take, and separately its p blocks; 1024 (1 GiB) by default, what N = 2^20
// with r = 8 needs. A call that would need more is refused with
// D_CRYPTO_STATUS_SIZE.
#ifndef D_CFG_CRYPTO_SCRYPT_MEMORY_MAX
    #define D_CFG_CRYPTO_SCRYPT_MEMORY_MAX 1024
#endif  // D_CFG_CRYPTO_SCRYPT_MEMORY_MAX

#if ( (D_CFG_NORM(D_CFG_CRYPTO_SCRYPT_MEMORY_MAX) < 1) ||                      \
      (D_CFG_NORM(D_CFG_CRYPTO_SCRYPT_MEMORY_MAX) > 1048576) )
    #error "D_CFG_CRYPTO_SCRYPT_MEMORY_MAX must be from 1 to 1048576 (MiB)"
#endif


//==============================================================================
// 5.  RESOLVED VALUES
//==============================================================================


// 5.1    What the module reads
//------------------------------------------------------------------------------
// 5.1.1
// D_INTERNAL_CRYPTO_BACKEND
//   constant: the resolved default backend.
#define D_INTERNAL_CRYPTO_BACKEND       D_CFG_NORM(D_CFG_CRYPTO_BACKEND)

// 5.1.2
// D_INTERNAL_CRYPTO_OPENSSL
//   constant: the resolved OpenSSL switch, before the platform's say.
#define D_INTERNAL_CRYPTO_OPENSSL       D_CFG_NORM(D_CFG_CRYPTO_OPENSSL)

// 5.1.3
// D_INTERNAL_CRYPTO_SODIUM
//   constant: the resolved libsodium switch, before the platform's say.
#define D_INTERNAL_CRYPTO_SODIUM        D_CFG_NORM(D_CFG_CRYPTO_SODIUM)

// 5.1.4
// D_INTERNAL_CRYPTO_CNG
//   constant: the resolved CNG switch, before the platform's say.
#define D_INTERNAL_CRYPTO_CNG           D_CFG_NORM(D_CFG_CRYPTO_CNG)

// 5.1.5
// D_INTERNAL_CRYPTO_COMMONCRYPTO
//   constant: the resolved CommonCrypto switch, before the platform's say.
#define D_INTERNAL_CRYPTO_COMMONCRYPTO  D_CFG_NORM(D_CFG_CRYPTO_COMMONCRYPTO)

// 5.1.6
// D_INTERNAL_CRYPTO_RANDOM
//   constant: the resolved source of random bytes.
#define D_INTERNAL_CRYPTO_RANDOM        D_CFG_NORM(D_CFG_CRYPTO_RANDOM)

// 5.1.7
// D_INTERNAL_CRYPTO_SCRYPT_MEMORY_MAX
//   constant: the resolved cap on scrypt's memory, in MiB.
#define D_INTERNAL_CRYPTO_SCRYPT_MEMORY_MAX                                    \
    D_CFG_NORM(D_CFG_CRYPTO_SCRYPT_MEMORY_MAX)


#endif  // DJINTERP_CONFIG_C_CRYPTO_CFG_CRYPTO_H
