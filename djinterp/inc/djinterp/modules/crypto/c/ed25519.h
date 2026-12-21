/*******************************************************************************
* djinterp [crypto]                                                    ed25519.h
*
*   djinterp's own Ed25519 (RFC 8032, pure Ed25519 with no context): the
* builtin backend's signatures, usable directly where a caller wants no
* context and no provider.
*   A secret key is the 32-byte seed RFC 8032 calls the private key; the
* public key and every signature are derived from it, and signing is
* deterministic, so it needs no randomness. Signing works in constant time
* over the secret.
*   Verification is strict. It refuses a signature whose S is not below the
* group's order L (RFC 8032, 5.1.7), a public key whose encoding is not
* canonical or which is a point of small order, and an R whose encoding is
* not canonical; it then checks [S]B = R + [k]A without the cofactor. So a
* signature is never accepted in two encodings, and no public key accepts
* signatures for messages its owner never signed.
*
* HOW TO USE
* ----------
*     unsigned char public_key[D_CRYPTO_ED25519_PUBLIC_BYTES];
*     unsigned char signature[D_CRYPTO_ED25519_SIGNATURE_BYTES];
*
*     d_crypto_ed25519_public(seed, public_key);
*     d_crypto_ed25519_sign(seed, message, size, signature);
*
*     if (d_crypto_ed25519_verify(public_key, message, size, signature) ==
*         D_CRYPTO_STATUS_OK)
*     {
*         // signed by the holder of seed
*     }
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
* path:      /inc/djinterp/modules/crypto/c/ed25519.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  KEYS AND SIGNATURES
    -------------------
    1.  Keys
    2.  Signing
    3.  Verifying
    4.  Checks a verifier makes
*/

#ifndef DJINTERP_C_CRYPTO_ED25519_H
#define DJINTERP_C_CRYPTO_ED25519_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./crypto_common.h"      // D_CRYPTO_API, D_CRYPTO_STATUS_*


//==============================================================================
// 1.  KEYS AND SIGNATURES
//==============================================================================
D_EXTERN_C_BEGIN

// 1.1    Keys
//------------------------------------------------------------------------------

/**
 * @brief Derives the public key of a secret key.
 *
 * @param[in]  _seed        D_CRYPTO_ED25519_SEED_BYTES bytes: the secret key.
 * @param[out] _public_key  D_CRYPTO_ED25519_PUBLIC_BYTES bytes of room.
 * @return D_CRYPTO_STATUS_OK, or D_CRYPTO_STATUS_INVALID for a null
 *         argument.
 */
D_CRYPTO_API
int
d_crypto_ed25519_public(
    const unsigned char* _seed,
    unsigned char*       _public_key
);

// 1.2    Signing
//------------------------------------------------------------------------------

/**
 * @brief Signs a message.
 *
 * @param[in]  _seed       the secret key, D_CRYPTO_ED25519_SEED_BYTES bytes.
 * @param[in]  _message    the message; may be NULL only where _size is 0.
 * @param[in]  _size       its length in bytes.
 * @param[out] _signature  D_CRYPTO_ED25519_SIGNATURE_BYTES bytes of room.
 * @return D_CRYPTO_STATUS_OK, or D_CRYPTO_STATUS_INVALID for a null
 *         argument.
 */
D_CRYPTO_API
int
d_crypto_ed25519_sign(
    const unsigned char* _seed,
    const unsigned char* _message,
    size_t               _size,
    unsigned char*       _signature
);

// 1.3    Verifying
//------------------------------------------------------------------------------

/**
 * @brief Verifies a signature.
 *
 * @param[in] _public_key  D_CRYPTO_ED25519_PUBLIC_BYTES bytes.
 * @param[in] _message     the message; may be NULL only where _size is 0.
 * @param[in] _size        its length in bytes.
 * @param[in] _signature   D_CRYPTO_ED25519_SIGNATURE_BYTES bytes.
 * @return D_CRYPTO_STATUS_OK when the signature is the key holder's over
 *         exactly this message; D_CRYPTO_STATUS_BAD_KEY for a public key
 *         d_crypto_ed25519_check_public refuses;
 *         D_CRYPTO_STATUS_BAD_SIGNATURE for any other signature;
 *         D_CRYPTO_STATUS_INVALID for a null argument.
 */
D_CRYPTO_API
int
d_crypto_ed25519_verify(
    const unsigned char* _public_key,
    const unsigned char* _message,
    size_t               _size,
    const unsigned char* _signature
);

// 1.4    Checks a verifier makes
//------------------------------------------------------------------------------
// The checks d_crypto_ed25519_verify makes before its equation, apart, so
// that crypto.h can make them before any provider verifies: every backend
// then refuses the same keys and signatures.

/**
 * @brief Checks that a public key is one a signature may be trusted under.
 *
 * @param[in] _public_key  D_CRYPTO_ED25519_PUBLIC_BYTES bytes.
 * @return D_CRYPTO_STATUS_OK for the canonical encoding of a point whose
 *         order is not small; D_CRYPTO_STATUS_BAD_KEY otherwise;
 *         D_CRYPTO_STATUS_INVALID for a null argument.
 */
D_CRYPTO_API
int
d_crypto_ed25519_check_public(
    const unsigned char* _public_key
);

/**
 * @brief Checks a signature's form: its S is below the group's order.
 *
 * @param[in] _signature  D_CRYPTO_ED25519_SIGNATURE_BYTES bytes.
 * @return D_CRYPTO_STATUS_OK, D_CRYPTO_STATUS_BAD_SIGNATURE, or
 *         D_CRYPTO_STATUS_INVALID for a null argument.
 */
D_CRYPTO_API
int
d_crypto_ed25519_check_signature(
    const unsigned char* _signature
);

D_EXTERN_C_END


#endif  // DJINTERP_C_CRYPTO_ED25519_H
