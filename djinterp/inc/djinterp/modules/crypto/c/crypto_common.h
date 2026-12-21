/*******************************************************************************
* djinterp [crypto]                                              crypto_common.h
*
*   The crypto module's shared vocabulary: its status codes, its algorithm
* identifiers and their sizes, its backends, and its export macro. Every
* other header of the module includes this one, and a caller that only needs
* the names (to store an algorithm's identifier, or test a status) may
* include it alone.
*
* HOW TO USE
* ----------
*   Include it through crypto.h, sha2.h or ed25519.h, or alone:
*
*     #include "djinterp/modules/crypto/c/crypto_common.h"
*
*     if (status != D_CRYPTO_STATUS_OK)
*     {
*         fprintf(stderr, "%s\n", d_crypto_status_name(status));
*     }
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It includes cfg_crypto.h, whose
* D_CFG_CRYPTO_BACKEND gives D_CRYPTO_BACKEND_DEFAULT its meaning. Built shared,
* the library defines D_CRYPTO_SHARED, and D_CRYPTO_BUILDING for its own
* sources.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/crypto/c/crypto_common.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  LINKAGE
    -------
    1.  Export
         1.  D_CRYPTO_API
2.  STATUS
    ------
    1.  Status codes
         1.  D_CRYPTO_STATUS_OK
         2.  D_CRYPTO_STATUS_INVALID
         3.  D_CRYPTO_STATUS_UNSUPPORTED
         4.  D_CRYPTO_STATUS_BAD_SIGNATURE
         5.  D_CRYPTO_STATUS_BAD_KEY
         6.  D_CRYPTO_STATUS_SIZE
         7.  D_CRYPTO_STATUS_SYSTEM
         8.  D_CRYPTO_STATUS_SELFTEST
         9.  D_CRYPTO_STATUS_STATE
         10. D_CRYPTO_STATUS_FULL
    2.  Names
3.  ALGORITHMS
    ----------
    1.  Identifiers
         1.  D_CRYPTO_ALG_NONE
         2.  D_CRYPTO_ALG_SHA256
         3.  D_CRYPTO_ALG_SHA512
         4.  D_CRYPTO_ALG_ED25519
         5.  D_CRYPTO_ALG_RANDOM
         6.  D_CRYPTO_ALG_COUNT
         7.  D_CRYPTO_ALG_BIT
    2.  Sizes
         1.  D_CRYPTO_SHA256_BYTES
         2.  D_CRYPTO_SHA512_BYTES
         3.  D_CRYPTO_SHA256_BLOCK_BYTES
         4.  D_CRYPTO_SHA512_BLOCK_BYTES
         5.  D_CRYPTO_DIGEST_MAX
         6.  D_CRYPTO_BLOCK_MAX
         7.  D_CRYPTO_ED25519_SEED_BYTES
         8.  D_CRYPTO_ED25519_PUBLIC_BYTES
         9.  D_CRYPTO_ED25519_SIGNATURE_BYTES
    3.  Names and sizes
4.  BACKENDS
    --------
    1.  Identifiers
         1.  D_CRYPTO_BACKEND_BUILTIN
         2.  D_CRYPTO_BACKEND_SYSTEM
         3.  D_CRYPTO_BACKEND_AUTO
         4.  D_CRYPTO_BACKEND_DEFAULT
    2.  Names
*/

#ifndef DJINTERP_C_CRYPTO_COMMON_H
#define DJINTERP_C_CRYPTO_COMMON_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../c/djinterp.h"                   // framework root
#include "../../../env/c/env_vendor_attributes.h"  // D_EXPORT, D_IMPORT
#include "../config/c/cfg_crypto.h"                // D_CFG_CRYPTO_BACKEND_*
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  LINKAGE
//==============================================================================

// 1.1    Export
//------------------------------------------------------------------------------
// 1.1.1
// D_CRYPTO_API
//   macro: marks a function of the crypto library for export, when the
// library is built shared (env_vendor_attributes.h, 6.1.4).
#if defined(D_CRYPTO_SHARED)
    #if defined(D_CRYPTO_BUILDING)
        #define D_CRYPTO_API D_EXPORT
    #else
        #define D_CRYPTO_API D_IMPORT
    #endif
#else
    #define D_CRYPTO_API
#endif


//==============================================================================
// 2.  STATUS
//==============================================================================
// Every function of the module that can fail returns one of these: zero for
// success, a negative number for each reason it did not. A verification
// that fails returns D_CRYPTO_STATUS_BAD_SIGNATURE, never zero, so a caller
// tests a result against D_CRYPTO_STATUS_OK and nothing else.

// 2.1    Status codes
//------------------------------------------------------------------------------
// 2.1.1
// D_CRYPTO_STATUS_OK
//   constant: the call did what it was asked; a verification passed.
#define D_CRYPTO_STATUS_OK             0

// 2.1.2
// D_CRYPTO_STATUS_INVALID
//   constant: an argument was out of shape: a null pointer, an unknown
// algorithm, a size the algorithm does not take.
#define D_CRYPTO_STATUS_INVALID        (-1)

// 2.1.3
// D_CRYPTO_STATUS_UNSUPPORTED
//   constant: no provider of the context offers the algorithm.
#define D_CRYPTO_STATUS_UNSUPPORTED    (-2)

// 2.1.4
// D_CRYPTO_STATUS_BAD_SIGNATURE
//   constant: a signature, or a message authentication code, does not
// verify.
#define D_CRYPTO_STATUS_BAD_SIGNATURE  (-3)

// 2.1.5
// D_CRYPTO_STATUS_BAD_KEY
//   constant: a public key cannot be decoded, or is one no signature should
// be trusted under (a point of small order).
#define D_CRYPTO_STATUS_BAD_KEY        (-4)

// 2.1.6
// D_CRYPTO_STATUS_SIZE
//   constant: an output buffer is too small, or an input too long.
#define D_CRYPTO_STATUS_SIZE           (-5)

// 2.1.7
// D_CRYPTO_STATUS_SYSTEM
//   constant: a call into the operating system or a system tool failed.
#define D_CRYPTO_STATUS_SYSTEM         (-6)

// 2.1.8
// D_CRYPTO_STATUS_SELFTEST
//   constant: a provider gave a wrong answer to a known-answer test, and is
// not used.
#define D_CRYPTO_STATUS_SELFTEST       (-7)

// 2.1.9
// D_CRYPTO_STATUS_STATE
//   constant: a hash or MAC was used after it was finished or abandoned, or
// before it was begun.
#define D_CRYPTO_STATUS_STATE          (-8)

// 2.1.10
// D_CRYPTO_STATUS_FULL
//   constant: a context holds as many providers as it has room for.
#define D_CRYPTO_STATUS_FULL           (-9)

// 2.2    Names
//------------------------------------------------------------------------------
D_EXTERN_C_BEGIN

/**
 * @brief Names a status code, for messages.
 *
 * @param[in] _status  a D_CRYPTO_STATUS_* value.
 * @return a static string, such as "bad signature"; "unknown status" for a
 *         value that is none of them.
 */
D_CRYPTO_API
const char*
d_crypto_status_name(
    int _status
);

D_EXTERN_C_END


//==============================================================================
// 3.  ALGORITHMS
//==============================================================================
// An algorithm's identifier is small, so that a set of them is a bit mask:
// D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_SHA256) is SHA-256's bit. HMAC and HKDF are
// not algorithms here but constructions over a hash, built once over every
// provider's hash (crypto.h).

// 3.1    Identifiers
//------------------------------------------------------------------------------
// 3.1.1
// D_CRYPTO_ALG_NONE
//   constant: no algorithm.
#define D_CRYPTO_ALG_NONE     0u

// 3.1.2
// D_CRYPTO_ALG_SHA256
//   constant: SHA-256 (FIPS 180-4).
#define D_CRYPTO_ALG_SHA256   1u

// 3.1.3
// D_CRYPTO_ALG_SHA512
//   constant: SHA-512 (FIPS 180-4).
#define D_CRYPTO_ALG_SHA512   2u

// 3.1.4
// D_CRYPTO_ALG_ED25519
//   constant: Ed25519 signatures (RFC 8032, pure, no context).
#define D_CRYPTO_ALG_ED25519  3u

// 3.1.5
// D_CRYPTO_ALG_RANDOM
//   constant: random bytes fit for keys.
#define D_CRYPTO_ALG_RANDOM   4u

// 3.1.6
// D_CRYPTO_ALG_COUNT
//   constant: one more than the largest identifier.
#define D_CRYPTO_ALG_COUNT    5u

// 3.1.7
// D_CRYPTO_ALG_BIT
//   macro: an algorithm's bit in a mask of algorithms.
#define D_CRYPTO_ALG_BIT(_alg) (1u << (_alg))

// 3.2    Sizes
//------------------------------------------------------------------------------
// 3.2.1
// D_CRYPTO_SHA256_BYTES
//   constant: the size of a SHA-256 digest.
#define D_CRYPTO_SHA256_BYTES             32u

// 3.2.2
// D_CRYPTO_SHA512_BYTES
//   constant: the size of a SHA-512 digest.
#define D_CRYPTO_SHA512_BYTES             64u

// 3.2.3
// D_CRYPTO_SHA256_BLOCK_BYTES
//   constant: the size of a SHA-256 block, which HMAC pads its key to.
#define D_CRYPTO_SHA256_BLOCK_BYTES       64u

// 3.2.4
// D_CRYPTO_SHA512_BLOCK_BYTES
//   constant: the size of a SHA-512 block.
#define D_CRYPTO_SHA512_BLOCK_BYTES       128u

// 3.2.5
// D_CRYPTO_DIGEST_MAX
//   constant: the largest digest of any hash the module offers.
#define D_CRYPTO_DIGEST_MAX               64u

// 3.2.6
// D_CRYPTO_BLOCK_MAX
//   constant: the largest block of any hash the module offers.
#define D_CRYPTO_BLOCK_MAX                128u

// 3.2.7
// D_CRYPTO_ED25519_SEED_BYTES
//   constant: the size of an Ed25519 secret key, the seed RFC 8032 calls the
// private key.
#define D_CRYPTO_ED25519_SEED_BYTES       32u

// 3.2.8
// D_CRYPTO_ED25519_PUBLIC_BYTES
//   constant: the size of an Ed25519 public key.
#define D_CRYPTO_ED25519_PUBLIC_BYTES     32u

// 3.2.9
// D_CRYPTO_ED25519_SIGNATURE_BYTES
//   constant: the size of an Ed25519 signature.
#define D_CRYPTO_ED25519_SIGNATURE_BYTES  64u

// 3.3    Names and sizes
//------------------------------------------------------------------------------
D_EXTERN_C_BEGIN

/**
 * @brief Names an algorithm: "sha256", "sha512", "ed25519" or "random".
 *
 * @param[in] _alg  a D_CRYPTO_ALG_* identifier.
 * @return a static string; NULL for an identifier that is none of them.
 */
D_CRYPTO_API
const char*
d_crypto_alg_name(
    uint32_t _alg
);

/**
 * @brief Finds an algorithm by its name, as d_crypto_alg_name gives it.
 *
 * @param[in] _name  the name; may be NULL.
 * @return the identifier; D_CRYPTO_ALG_NONE for a name that is none.
 */
D_CRYPTO_API
uint32_t
d_crypto_alg_from_name(
    const char* _name
);

/**
 * @brief Gives a hash's digest size.
 *
 * @param[in] _alg  a hash's identifier.
 * @return the digest's size in bytes; 0 for anything that is not a hash.
 */
D_CRYPTO_API
size_t
d_crypto_digest_size(
    uint32_t _alg
);

/**
 * @brief Gives a hash's block size, which HMAC needs.
 *
 * @param[in] _alg  a hash's identifier.
 * @return the block's size in bytes; 0 for anything that is not a hash.
 */
D_CRYPTO_API
size_t
d_crypto_block_size(
    uint32_t _alg
);

D_EXTERN_C_END


//==============================================================================
// 4.  BACKENDS
//==============================================================================

// 4.1    Identifiers
//------------------------------------------------------------------------------
// 4.1.1
// D_CRYPTO_BACKEND_BUILTIN
//   constant: djinterp's own implementations (cfg_crypto.h, 1.1.1).
#define D_CRYPTO_BACKEND_BUILTIN  ((uint32_t)D_CFG_CRYPTO_BACKEND_BUILTIN)

// 4.1.2
// D_CRYPTO_BACKEND_SYSTEM
//   constant: the system's tools only (cfg_crypto.h, 1.1.2).
#define D_CRYPTO_BACKEND_SYSTEM   ((uint32_t)D_CFG_CRYPTO_BACKEND_SYSTEM)

// 4.1.3
// D_CRYPTO_BACKEND_AUTO
//   constant: the system's tools first, djinterp's own for the rest
// (cfg_crypto.h, 1.1.3).
#define D_CRYPTO_BACKEND_AUTO     ((uint32_t)D_CFG_CRYPTO_BACKEND_AUTO)

// 4.1.4
// D_CRYPTO_BACKEND_DEFAULT
//   constant: whichever backend D_CFG_CRYPTO_BACKEND names.
#define D_CRYPTO_BACKEND_DEFAULT  0xFFFFFFFFu

// 4.2    Names
//------------------------------------------------------------------------------
D_EXTERN_C_BEGIN

/**
 * @brief Names a backend: "builtin", "system" or "auto".
 *
 * @param[in] _backend  a D_CRYPTO_BACKEND_* identifier;
 *                      D_CRYPTO_BACKEND_DEFAULT names the one it stands for.
 * @return a static string; NULL for an identifier that is none of them.
 */
D_CRYPTO_API
const char*
d_crypto_backend_name(
    uint32_t _backend
);

/**
 * @brief Reads a backend's name, as a program's option might give it.
 *
 * @param[in]  _text     "builtin", "system", "auto" or "default".
 * @param[out] _backend  the identifier read; untouched on failure.
 * @return D_CRYPTO_STATUS_OK, or D_CRYPTO_STATUS_INVALID for a null
 *         argument or a name that is none of them.
 */
D_CRYPTO_API
int
d_crypto_backend_parse(
    const char* _text,
    uint32_t*   _backend
);

D_EXTERN_C_END


#endif  // DJINTERP_C_CRYPTO_COMMON_H
