/*******************************************************************************
* djinterp [crypto]                                                       sha2.h
*
*   djinterp's own SHA-256 and SHA-512 (FIPS 180-4): the builtin backend's
* hashes, usable directly where a caller wants no context and no provider.
* Each is a state a caller keeps, fed with any number of updates and then
* finished, or a single call for data already in memory.
*   The states hold 32-bit words only, so that the header reads the same in
* C++98, which has no 64-bit integer type of its own; the 64-bit arithmetic
* SHA-512 needs is done inside sha2.c. Finishing a state wipes it.
*
* HOW TO USE
* ----------
*     struct dj_crypto_sha256 state;
*     unsigned char           digest[D_CRYPTO_SHA256_BYTES];
*
*     d_crypto_sha256_init(&state);
*     d_crypto_sha256_update(&state, "ab", 2);
*     d_crypto_sha256_update(&state, "c", 1);
*     d_crypto_sha256_final(&state, digest);
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/crypto/c/sha2.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  STATES
    ------
    1.  Types
         1.  dj_crypto_sha256
         2.  dj_crypto_sha512
2.  SHA-256
    -------
    1.  Streaming
    2.  One call
3.  SHA-512
    -------
    1.  Streaming
    2.  One call
*/

#ifndef DJINTERP_C_CRYPTO_SHA2_H
#define DJINTERP_C_CRYPTO_SHA2_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./crypto_common.h"      // D_CRYPTO_API, D_CRYPTO_SHA*_BYTES
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  STATES
//==============================================================================

// 1.1    Types
//------------------------------------------------------------------------------
// 1.1.1
// dj_crypto_sha256
//   type: a SHA-256 computation in progress.
struct dj_crypto_sha256
{
    uint32_t      h[8];       // the chaining value
    uint32_t      length[2];  // bytes taken: low word, high word
    uint32_t      used;       // bytes waiting in block
    uint32_t      reserved;   // 0
    unsigned char block[64];  // the block being filled
};

// 1.1.2
// dj_crypto_sha512
//   type: a SHA-512 computation in progress. Each 64-bit word of the
// chaining value is two 32-bit words, the high one first.
struct dj_crypto_sha512
{
    uint32_t      h[16];       // the chaining value, high word first
    uint32_t      length[2];   // bytes taken: low word, high word
    uint32_t      used;        // bytes waiting in block
    uint32_t      reserved;    // 0
    unsigned char block[128];  // the block being filled
};


//==============================================================================
// 2.  SHA-256
//==============================================================================
D_EXTERN_C_BEGIN

// 2.1    Streaming
//------------------------------------------------------------------------------
// The state's caller owns it. init readies it; update takes data of any
// length, null only where the length is 0; final writes the
// D_CRYPTO_SHA256_BYTES digest and wipes the state, which init readies
// again. None allocates or fails.

D_CRYPTO_API
void
d_crypto_sha256_init(
    struct dj_crypto_sha256* _state
);

D_CRYPTO_API
void
d_crypto_sha256_update(
    struct dj_crypto_sha256* _state,
    const void*              _data,
    size_t                   _size
);

D_CRYPTO_API
void
d_crypto_sha256_final(
    struct dj_crypto_sha256* _state,
    unsigned char*           _digest
);

// 2.2    One call
//------------------------------------------------------------------------------

/**
 * @brief Hashes data already in memory with SHA-256.
 *
 * @param[in]  _data    the data; may be NULL only where _size is 0.
 * @param[in]  _size    its length in bytes.
 * @param[out] _digest  D_CRYPTO_SHA256_BYTES bytes of room.
 */
D_CRYPTO_API
void
d_crypto_sha256(
    const void*    _data,
    size_t         _size,
    unsigned char* _digest
);


//==============================================================================
// 3.  SHA-512
//==============================================================================

// 3.1    Streaming
//------------------------------------------------------------------------------
// As SHA-256's, with a D_CRYPTO_SHA512_BYTES digest.

D_CRYPTO_API
void
d_crypto_sha512_init(
    struct dj_crypto_sha512* _state
);

D_CRYPTO_API
void
d_crypto_sha512_update(
    struct dj_crypto_sha512* _state,
    const void*              _data,
    size_t                   _size
);

D_CRYPTO_API
void
d_crypto_sha512_final(
    struct dj_crypto_sha512* _state,
    unsigned char*           _digest
);

// 3.2    One call
//------------------------------------------------------------------------------

/**
 * @brief Hashes data already in memory with SHA-512.
 *
 * @param[in]  _data    the data; may be NULL only where _size is 0.
 * @param[in]  _size    its length in bytes.
 * @param[out] _digest  D_CRYPTO_SHA512_BYTES bytes of room.
 */
D_CRYPTO_API
void
d_crypto_sha512(
    const void*    _data,
    size_t         _size,
    unsigned char* _digest
);

D_EXTERN_C_END


#endif  // DJINTERP_C_CRYPTO_SHA2_H
