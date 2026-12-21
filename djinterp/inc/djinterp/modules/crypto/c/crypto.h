/*******************************************************************************
* djinterp [crypto]                                                     crypto.h
*
*   General-purpose cryptography for djinterp and its users: hashing,
* message authentication (HMAC), key derivation (HKDF), keys from passwords
* (PBKDF2, scrypt), signatures, random bytes, and the small utilities each
* needs, all through one interface that does not depend on whose code does
* the work.
*   Providers. The work is done by providers: djinterp's own (the builtin
* provider, sha2.h and ed25519.h), the system's tools (OpenSSL's libcrypto,
* libsodium, Windows CNG, Apple CommonCrypto; env_crypto.h says which a
* build may use), or a provider a program adds of its own, such as a
* hardware module's. A context (struct dj_crypto) holds the providers its
* backend chose and, for each algorithm, the one that serves it.
*   Self-tests. No provider serves an algorithm until it has given the right
* answers to known-answer tests for it: the system's tools when a context
* is made, a program's own when it is added. A tool that is present but
* wrong is never used.
*   Uniform verification. Before any provider verifies an Ed25519
* signature, this interface refuses the inputs ed25519.h describes (an S not
* below L, a public key that is not canonical or is of small order), so a
* signature verifies under every backend or under none.
*   The null context. Every function takes a context first, and a null one
* means the builtin provider, with nothing to set up or tear down. A program
* that wants no choice passes NULL everywhere.
*   Threads. A context is read, never written, by the operations, so any
* number of threads may use one context at once once it is made, as long as
* none makes, extends or finishes it at the same time. A hash or MAC in
* progress belongs to one thread at a time.
*
* HOW TO USE
* ----------
*     struct dj_crypto crypto;
*     unsigned char    digest[D_CRYPTO_SHA256_BYTES];
*
*     d_crypto_init(&crypto, D_CRYPTO_BACKEND_AUTO);
*     d_crypto_hash(&crypto, D_CRYPTO_ALG_SHA256, data, size,
*                   digest, sizeof(digest));
*     d_crypto_fini(&crypto);
*
*     // or with no context: djinterp's own code
*     d_crypto_hash(NULL, D_CRYPTO_ALG_SHA256, data, size,
*                   digest, sizeof(digest));
*
* OPTIONS
* -------
*   The backend, passed to d_crypto_init: D_CRYPTO_BACKEND_BUILTIN, _SYSTEM,
* _AUTO, or _DEFAULT for the build's choice. d_crypto_backend_parse reads
* one from a program's option text ("builtin", "system", "auto").
*
* CONFIGURATION
* -------------
*   cfg_crypto.h: D_CFG_CRYPTO_BACKEND (what _DEFAULT means), the switches
* that allow each system tool, and D_CFG_CRYPTO_SCRYPT_MEMORY_MAX, the most
* memory scrypt may take.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/crypto/c/crypto.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.04
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PROVIDERS
    ---------
    1.  The provider record
         1.  D_CRYPTO_PROVIDER_ABI
         2.  D_CRYPTO_HASH_STATE_BYTES
         3.  dj_crypto_provider
    2.  The context
         1.  D_CRYPTO_PROVIDER_MAX
         2.  dj_crypto
    3.  Making and finishing a context
    4.  Asking a context
2.  HASHING
    -------
    1.  States
         1.  dj_crypto_hash_room
         2.  dj_crypto_hash
    2.  Streaming
    3.  One call
3.  MESSAGE AUTHENTICATION AND KEY DERIVATION
    -----------------------------------------
    1.  States
         1.  D_CRYPTO_MAC_TAG_MIN
         2.  dj_crypto_mac
    2.  HMAC
    3.  HKDF
    4.  Keys from passwords
         1.  D_CRYPTO_SCRYPT_R
         2.  D_CRYPTO_SCRYPT_P
         3.  D_CRYPTO_SCRYPT_LOG2_N_INTERACTIVE
         4.  D_CRYPTO_SCRYPT_LOG2_N_SENSITIVE
4.  SIGNATURES
    ----------
    1.  Keys
    2.  Signing and verifying
5.  RANDOMNESS
    ----------
    1.  Random bytes
6.  UTILITIES
    ---------
    1.  Comparing and wiping
    2.  Hexadecimal
*/

#ifndef DJINTERP_C_CRYPTO_H
#define DJINTERP_C_CRYPTO_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../c/djinterp.h"     // framework root
#include "./crypto_common.h"         // D_CRYPTO_API, D_CRYPTO_STATUS_*,
                                     // D_CRYPTO_ALG_*, D_CRYPTO_BACKEND_*
#include "./sha2.h"                  // dj_crypto_sha256, dj_crypto_sha512
#include "../env/env_crypto.h"       // D_ENV_CRYPTO_*
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  PROVIDERS
//==============================================================================

// 1.1    The provider record
//------------------------------------------------------------------------------
// 1.1.1
// D_CRYPTO_PROVIDER_ABI
//   constant: the provider record's interface. A record of another ABI is
// refused; the record grows by its size member, as djinterp's records do.
#define D_CRYPTO_PROVIDER_ABI     1u

// 1.1.2
// D_CRYPTO_HASH_STATE_BYTES
//   constant: the room a hash state gives its provider: enough for any of
// the system tools' states, and a provider whose state is larger keeps it
// elsewhere and a pointer to it here.
#define D_CRYPTO_HASH_STATE_BYTES 256u

// 1.1.3
// dj_crypto_provider
//   type: a provider: what it offers, and a function for each operation.
// Each function returns a D_CRYPTO_STATUS_* value; verify returns
// D_CRYPTO_STATUS_OK only for a signature that verifies. A provider fills
// the members of the algorithms it offers and may leave the rest null:
//     - a hash (SHA-256, SHA-512) needs hash_begin, hash_update,
//       hash_finish and hash_abort, whose _state is the caller's
//       D_CRYPTO_HASH_STATE_BYTES of room, suitably aligned;
//     - Ed25519 needs sign_public, sign and verify, with the sizes of
//       crypto_common.h, 3.2;
//     - random needs random.
// Every function is called with self as its first argument.
struct dj_crypto_provider
{
    uint32_t    abi;         // D_CRYPTO_PROVIDER_ABI
    uint32_t    size;        // sizeof(struct dj_crypto_provider), as built
    const char* name;        // "openssl", a lowercase word
    const char* version;     // the tool's own version text, or NULL
    uint32_t    algorithms;  // D_CRYPTO_ALG_BIT of each it offers
    uint32_t    reserved;    // 0
    void*       self;        // the provider's own state

    int  (*hash_begin)(void* _self, uint32_t _alg, void* _state);
    int  (*hash_update)(void*                _self,
                        uint32_t             _alg,
                        void*                _state,
                        const unsigned char* _data,
                        size_t               _size);
    int  (*hash_finish)(void*          _self,
                        uint32_t       _alg,
                        void*          _state,
                        unsigned char* _digest);
    void (*hash_abort)(void* _self, uint32_t _alg, void* _state);

    int  (*sign_public)(void*                _self,
                        uint32_t             _alg,
                        const unsigned char* _seed,
                        unsigned char*       _public_key);
    int  (*sign)(void*                _self,
                 uint32_t             _alg,
                 const unsigned char* _seed,
                 const unsigned char* _message,
                 size_t               _size,
                 unsigned char*       _signature);
    int  (*verify)(void*                _self,
                   uint32_t             _alg,
                   const unsigned char* _public_key,
                   const unsigned char* _message,
                   size_t               _size,
                   const unsigned char* _signature);

    int  (*random)(void* _self, unsigned char* _out, size_t _size);
};

// 1.2    The context
//------------------------------------------------------------------------------
// 1.2.1
// D_CRYPTO_PROVIDER_MAX
//   constant: the providers one context holds: djinterp's own, the system's
// four, and three of a program's.
#define D_CRYPTO_PROVIDER_MAX 8u

// 1.2.2
// dj_crypto
//   type: a context: its providers and, for each algorithm, the one that
// serves it. Made by d_crypto_init and finished by d_crypto_fini; it may
// not be copied or moved while it is in use, since hashes in progress point
// into it.
struct dj_crypto
{
    uint32_t                  size;     // sizeof(struct dj_crypto), as built
    uint32_t                  backend;  // the backend chosen
    uint32_t                  count;    // providers in use
    uint32_t                  live;     // 1 between init and fini
    struct dj_crypto_provider providers[D_CRYPTO_PROVIDER_MAX];
    uint32_t                  origin[D_CRYPTO_PROVIDER_MAX];  // whose each is
    uint32_t                  passed[D_CRYPTO_PROVIDER_MAX];  // what each
                                                              // passed
    uint32_t                  chosen[D_CRYPTO_ALG_COUNT];     // a provider's
                                                              // index, or
                                                              // 0xFFFFFFFF
};

// 1.3    Making and finishing a context
//------------------------------------------------------------------------------
D_EXTERN_C_BEGIN

/**
 * @brief Makes a context for a backend.
 *
 * @note Under D_CRYPTO_BACKEND_SYSTEM and _AUTO each system tool the build
 *       allows is opened and self-tested here; a tool that is missing, or
 *       that fails, is left out, and the call still succeeds. Under
 *       _SYSTEM an algorithm no tool serves is then unsupported; under
 *       _AUTO djinterp's own serves it.
 *
 * @param[out] _crypto   the context.
 * @param[in]  _backend  a D_CRYPTO_BACKEND_* value.
 * @return D_CRYPTO_STATUS_OK, or D_CRYPTO_STATUS_INVALID for a null
 *         context or an unknown backend.
 * @post On success the context is live, and holds open libraries until
 *       d_crypto_fini.
 */
D_CRYPTO_API
int
d_crypto_init(
    struct dj_crypto* _crypto,
    uint32_t          _backend
);

/**
 * @brief Adds a program's own provider to a live context.
 *
 * @note The record is copied. It is self-tested for each algorithm it
 *       offers, and serves those it passes from then on, ahead of the
 *       backend's choice.
 *
 * @param[in,out] _crypto    the context.
 * @param[in]     _provider  the provider's record.
 * @param[out]    _passed    where to put the mask of algorithms it passed;
 *                           may be NULL.
 * @return D_CRYPTO_STATUS_OK when it passed at least one;
 *         D_CRYPTO_STATUS_SELFTEST when it passed none, and is not added;
 *         D_CRYPTO_STATUS_FULL when the context has no room;
 *         D_CRYPTO_STATUS_INVALID for a null argument, a context that is
 *         not live, or a record out of shape.
 */
D_CRYPTO_API
int
d_crypto_add_provider(
    struct dj_crypto*                _crypto,
    const struct dj_crypto_provider* _provider,
    uint32_t*                        _passed
);

/**
 * @brief Finishes a context: closes the libraries it opened.
 *
 * @param[in,out] _crypto  the context; may be NULL.
 * @pre No hash or MAC begun on it is still in progress.
 * @post The context is not live; making it again is allowed.
 */
D_CRYPTO_API
void
d_crypto_fini(
    struct dj_crypto* _crypto
);

// 1.4    Asking a context
//------------------------------------------------------------------------------
// The null context answers for the builtin provider.

/**
 * @brief Tells whether a context can serve an algorithm.
 *
 * @param[in] _crypto  the context, or NULL.
 * @param[in] _alg     a D_CRYPTO_ALG_* identifier.
 * @return true when some provider of the context serves it.
 */
D_CRYPTO_API
bool
d_crypto_supports(
    const struct dj_crypto* _crypto,
    uint32_t                _alg
);

/**
 * @brief Names the provider that serves an algorithm.
 *
 * @param[in] _crypto  the context, or NULL.
 * @param[in] _alg     a D_CRYPTO_ALG_* identifier.
 * @return the provider's name, such as "builtin" or "openssl"; NULL where
 *         no provider serves the algorithm. The name lives as long as the
 *         context.
 */
D_CRYPTO_API
const char*
d_crypto_provider_name(
    const struct dj_crypto* _crypto,
    uint32_t                _alg
);

D_EXTERN_C_END


//==============================================================================
// 2.  HASHING
//==============================================================================

// 2.1    States
//------------------------------------------------------------------------------
// 2.1.1
// dj_crypto_hash_room
//   type: the room a provider keeps a hash's state in, aligned for any of
// them.
union dj_crypto_hash_room
{
    struct dj_crypto_sha256 sha256;
    struct dj_crypto_sha512 sha512;
    unsigned char           bytes[D_CRYPTO_HASH_STATE_BYTES];
    void*                   align_pointer;
    double                  align_real;
    long double             align_wide;
};

// 2.1.2
// dj_crypto_hash
//   type: a hash in progress, of any provider.
struct dj_crypto_hash
{
    const struct dj_crypto_provider* provider;  // set by begin
    uint32_t                         alg;       // the hash
    uint32_t                         live;      // 1 between begin and the
                                                // end
    union dj_crypto_hash_room        room;      // the provider's state
};

// 2.2    Streaming
//------------------------------------------------------------------------------
D_EXTERN_C_BEGIN

/**
 * @brief Begins a hash.
 *
 * @param[in]  _crypto  the context, or NULL for djinterp's own.
 * @param[out] _hash    the state.
 * @param[in]  _alg     D_CRYPTO_ALG_SHA256 or D_CRYPTO_ALG_SHA512.
 * @return D_CRYPTO_STATUS_OK; D_CRYPTO_STATUS_UNSUPPORTED where the
 *         context serves no such hash; D_CRYPTO_STATUS_INVALID for a null
 *         state or an algorithm that is not a hash.
 * @post On success the state must be finished or abandoned, which may free
 *       memory a system tool holds for it.
 */
D_CRYPTO_API
int
d_crypto_hash_begin(
    const struct dj_crypto* _crypto,
    struct dj_crypto_hash*  _hash,
    uint32_t                _alg
);

/**
 * @brief Adds data to a hash.
 *
 * @param[in,out] _hash  a begun state.
 * @param[in]     _data  the data; may be NULL only where _size is 0.
 * @param[in]     _size  its length.
 * @return D_CRYPTO_STATUS_OK; D_CRYPTO_STATUS_STATE for a state not begun;
 *         D_CRYPTO_STATUS_SYSTEM where the provider failed, after which the
 *         state is abandoned.
 */
D_CRYPTO_API
int
d_crypto_hash_update(
    struct dj_crypto_hash* _hash,
    const void*            _data,
    size_t                 _size
);

/**
 * @brief Finishes a hash and writes its digest.
 *
 * @param[in,out] _hash      a begun state; it is wiped.
 * @param[out]    _digest    the room for the digest.
 * @param[in]     _capacity  its size, at least the digest's.
 * @return D_CRYPTO_STATUS_OK; D_CRYPTO_STATUS_SIZE where the room is too
 *         small (the state is then abandoned); D_CRYPTO_STATUS_STATE for a
 *         state not begun.
 */
D_CRYPTO_API
int
d_crypto_hash_finish(
    struct dj_crypto_hash* _hash,
    unsigned char*         _digest,
    size_t                 _capacity
);

/**
 * @brief Abandons a hash, freeing what its provider holds.
 *
 * @param[in,out] _hash  the state; may be NULL, or not begun.
 */
D_CRYPTO_API
void
d_crypto_hash_abort(
    struct dj_crypto_hash* _hash
);

// 2.3    One call
//------------------------------------------------------------------------------

/**
 * @brief Hashes data already in memory.
 *
 * @param[in]  _crypto    the context, or NULL.
 * @param[in]  _alg       a hash's identifier.
 * @param[in]  _data      the data; may be NULL only where _size is 0.
 * @param[in]  _size      its length.
 * @param[out] _digest    the room for the digest.
 * @param[in]  _capacity  its size.
 * @return as d_crypto_hash_begin and d_crypto_hash_finish.
 */
D_CRYPTO_API
int
d_crypto_hash(
    const struct dj_crypto* _crypto,
    uint32_t                _alg,
    const void*             _data,
    size_t                  _size,
    unsigned char*          _digest,
    size_t                  _capacity
);

D_EXTERN_C_END


//==============================================================================
// 3.  MESSAGE AUTHENTICATION AND KEY DERIVATION
//==============================================================================
// HMAC (RFC 2104) and HKDF (RFC 5869) are built here once, over whichever
// provider serves the hash, so every provider's hash has them.

// 3.1    States
//------------------------------------------------------------------------------
// 3.1.1
// D_CRYPTO_MAC_TAG_MIN
//   constant: the shortest tag d_crypto_mac_verify takes: 16 bytes, 128
// bits, as RFC 2104 and NIST SP 800-107 advise.
#define D_CRYPTO_MAC_TAG_MIN 16u

// 3.1.2
// dj_crypto_mac
//   type: an HMAC in progress: the inner hash, and the key padded for the
// outer one.
struct dj_crypto_mac
{
    struct dj_crypto_hash hash;                     // the inner hash
    const struct dj_crypto* crypto;                 // for the outer hash
    uint32_t              alg;                      // the hash
    uint32_t              live;                     // 1 between begin and
                                                    // the end
    unsigned char         outer[D_CRYPTO_BLOCK_MAX];  // key ^ opad
};

// 3.2    HMAC
//------------------------------------------------------------------------------
D_EXTERN_C_BEGIN

/**
 * @brief Begins an HMAC.
 *
 * @param[in]  _crypto    the context, or NULL.
 * @param[out] _mac       the state.
 * @param[in]  _alg       the hash: D_CRYPTO_ALG_SHA256 or _SHA512.
 * @param[in]  _key       the key; may be NULL only where _key_size is 0.
 * @param[in]  _key_size  its length; a key longer than a block is hashed.
 * @return as d_crypto_hash_begin.
 * @post On success the state must be finished or abandoned.
 */
D_CRYPTO_API
int
d_crypto_mac_begin(
    const struct dj_crypto* _crypto,
    struct dj_crypto_mac*   _mac,
    uint32_t                _alg,
    const void*             _key,
    size_t                  _key_size
);

/**
 * @brief Adds data to an HMAC.
 *
 * @param[in,out] _mac   a begun state.
 * @param[in]     _data  the data; may be NULL only where _size is 0.
 * @param[in]     _size  its length.
 * @return as d_crypto_hash_update.
 */
D_CRYPTO_API
int
d_crypto_mac_update(
    struct dj_crypto_mac* _mac,
    const void*           _data,
    size_t                _size
);

/**
 * @brief Finishes an HMAC and writes its tag, the hash's digest size.
 *
 * @param[in,out] _mac       a begun state; it is wiped.
 * @param[out]    _tag       the room for the tag.
 * @param[in]     _capacity  its size, at least the digest's.
 * @return as d_crypto_hash_finish.
 */
D_CRYPTO_API
int
d_crypto_mac_finish(
    struct dj_crypto_mac* _mac,
    unsigned char*        _tag,
    size_t                _capacity
);

/**
 * @brief Abandons an HMAC.
 *
 * @param[in,out] _mac  the state; may be NULL, or not begun.
 */
D_CRYPTO_API
void
d_crypto_mac_abort(
    struct dj_crypto_mac* _mac
);

/**
 * @brief Computes an HMAC of data already in memory.
 *
 * @param[in]  _crypto    the context, or NULL.
 * @param[in]  _alg       the hash.
 * @param[in]  _key       the key.
 * @param[in]  _key_size  its length.
 * @param[in]  _data      the data.
 * @param[in]  _size      its length.
 * @param[out] _tag       the room for the tag.
 * @param[in]  _capacity  its size, at least the digest's.
 * @return as d_crypto_mac_begin and d_crypto_mac_finish.
 */
D_CRYPTO_API
int
d_crypto_mac(
    const struct dj_crypto* _crypto,
    uint32_t                _alg,
    const void*             _key,
    size_t                  _key_size,
    const void*             _data,
    size_t                  _size,
    unsigned char*          _tag,
    size_t                  _capacity
);

/**
 * @brief Checks an HMAC tag, comparing in constant time.
 *
 * @param[in] _crypto    the context, or NULL.
 * @param[in] _alg       the hash.
 * @param[in] _key       the key.
 * @param[in] _key_size  its length.
 * @param[in] _data      the data.
 * @param[in] _size      its length.
 * @param[in] _tag       the tag to check: the digest, or its first
 *                       _tag_size bytes.
 * @param[in] _tag_size  from D_CRYPTO_MAC_TAG_MIN to the digest's size.
 * @return D_CRYPTO_STATUS_OK for a tag that matches;
 *         D_CRYPTO_STATUS_BAD_SIGNATURE for one that does not;
 *         D_CRYPTO_STATUS_SIZE for a tag size out of range; otherwise as
 *         d_crypto_mac.
 */
D_CRYPTO_API
int
d_crypto_mac_verify(
    const struct dj_crypto* _crypto,
    uint32_t                _alg,
    const void*             _key,
    size_t                  _key_size,
    const void*             _data,
    size_t                  _size,
    const unsigned char*    _tag,
    size_t                  _tag_size
);

// 3.3    HKDF
//------------------------------------------------------------------------------

/**
 * @brief HKDF's first step: a pseudorandom key from input keying material.
 *
 * @param[in]  _crypto     the context, or NULL.
 * @param[in]  _alg        the hash.
 * @param[in]  _salt       the salt; NULL or empty means a block of zeros
 *                         the digest's size, as RFC 5869 says.
 * @param[in]  _salt_size  its length.
 * @param[in]  _ikm        the input keying material.
 * @param[in]  _ikm_size   its length.
 * @param[out] _prk        the room for the key, the digest's size.
 * @param[in]  _capacity   its size.
 * @return as d_crypto_mac.
 */
D_CRYPTO_API
int
d_crypto_hkdf_extract(
    const struct dj_crypto* _crypto,
    uint32_t                _alg,
    const void*             _salt,
    size_t                  _salt_size,
    const void*             _ikm,
    size_t                  _ikm_size,
    unsigned char*          _prk,
    size_t                  _capacity
);

/**
 * @brief HKDF's second step: output keying material from a pseudorandom
 *        key.
 *
 * @param[in]  _crypto     the context, or NULL.
 * @param[in]  _alg        the hash.
 * @param[in]  _prk        the pseudorandom key.
 * @param[in]  _prk_size   its length, at least the digest's size.
 * @param[in]  _info       context and application-specific information;
 *                         may be NULL only where _info_size is 0.
 * @param[in]  _info_size  its length.
 * @param[out] _out        the room for the material.
 * @param[in]  _out_size   the material's length, at most 255 digests.
 * @return as d_crypto_mac; D_CRYPTO_STATUS_SIZE for a length out of range.
 */
D_CRYPTO_API
int
d_crypto_hkdf_expand(
    const struct dj_crypto* _crypto,
    uint32_t                _alg,
    const unsigned char*    _prk,
    size_t                  _prk_size,
    const void*             _info,
    size_t                  _info_size,
    unsigned char*          _out,
    size_t                  _out_size
);

/**
 * @brief HKDF's two steps in one call.
 *
 * @param[in]  _crypto     the context, or NULL.
 * @param[in]  _alg        the hash.
 * @param[in]  _salt       the salt, or NULL.
 * @param[in]  _salt_size  its length.
 * @param[in]  _ikm        the input keying material.
 * @param[in]  _ikm_size   its length.
 * @param[in]  _info       the information, or NULL.
 * @param[in]  _info_size  its length.
 * @param[out] _out        the room for the material.
 * @param[in]  _out_size   the material's length.
 * @return as d_crypto_hkdf_extract and d_crypto_hkdf_expand.
 */
D_CRYPTO_API
int
d_crypto_hkdf(
    const struct dj_crypto* _crypto,
    uint32_t                _alg,
    const void*             _salt,
    size_t                  _salt_size,
    const void*             _ikm,
    size_t                  _ikm_size,
    const void*             _info,
    size_t                  _info_size,
    unsigned char*          _out,
    size_t                  _out_size
);

D_EXTERN_C_END

// 3.4    Keys from passwords
//------------------------------------------------------------------------------
// A password is a weak key: an attacker who has something derived from it
// tries guesses offline, as fast as the derivation allows. scrypt makes each
// guess cost memory as well as time, which is what slows hardware built for
// guessing; it is the one to use for a new format. PBKDF2 costs time only,
// and is here for formats that already use it.

// 3.4.1
// D_CRYPTO_SCRYPT_R
//   constant: scrypt's block size factor nearly everyone uses.
#define D_CRYPTO_SCRYPT_R                   8u

// 3.4.2
// D_CRYPTO_SCRYPT_P
//   constant: scrypt's parallelism factor nearly everyone uses.
#define D_CRYPTO_SCRYPT_P                   1u

// 3.4.3
// D_CRYPTO_SCRYPT_LOG2_N_INTERACTIVE
//   constant: log2 of N for a password typed at a login: with r = 8,
// 16 MiB and tens of milliseconds.
#define D_CRYPTO_SCRYPT_LOG2_N_INTERACTIVE  14u

// 3.4.4
// D_CRYPTO_SCRYPT_LOG2_N_SENSITIVE
//   constant: log2 of N for a password guarding a long-lived secret, such
// as a signing key: with r = 8, 1 GiB and a few seconds.
#define D_CRYPTO_SCRYPT_LOG2_N_SENSITIVE    20u

D_EXTERN_C_BEGIN

/**
 * @brief PBKDF2 (RFC 8018): a key from a password, with HMAC over a hash.
 *
 * Each of the _iterations computes one HMAC from the password, so it costs
 * about twice what an implementation keeping HMAC's padded keys costs;
 * prefer d_crypto_scrypt for anything new.
 *
 * @param[in]  _crypto         the context, or NULL.
 * @param[in]  _alg            the hash: D_CRYPTO_ALG_SHA256 or _SHA512.
 * @param[in]  _password       the password; may be NULL only where
 *                             _password_size is 0.
 * @param[in]  _password_size  its length.
 * @param[in]  _salt           the salt; may be NULL only where _salt_size
 *                             is 0.
 * @param[in]  _salt_size      its length.
 * @param[in]  _iterations     the count, at least 1.
 * @param[out] _out            the room for the key.
 * @param[in]  _out_size       the key's length, from 1 to 2^32 - 1 digests.
 * @return D_CRYPTO_STATUS_OK; _INVALID for an argument out of range; _SIZE
 *         for a length out of range; as d_crypto_mac otherwise.
 * @post Arguments it refuses leave _out untouched; a failure part way wipes
 *       it.
 */
D_CRYPTO_API
int
d_crypto_pbkdf2(
    const struct dj_crypto* _crypto,
    uint32_t                _alg,
    const void*             _password,
    size_t                  _password_size,
    const void*             _salt,
    size_t                  _salt_size,
    uint32_t                _iterations,
    unsigned char*          _out,
    size_t                  _out_size
);

/**
 * @brief scrypt (RFC 7914): a key from a password, costing 128 r N bytes
 *        of memory and time in proportion to N p.
 *
 * Its two PBKDF2 steps use the context's SHA-256; its memory-hard mixing is
 * djinterp's own code under every backend. The memory is allocated for the
 * call, wiped, and freed before it returns.
 *
 * @param[in]  _crypto         the context, or NULL.
 * @param[in]  _password       the password; may be NULL only where
 *                             _password_size is 0.
 * @param[in]  _password_size  its length.
 * @param[in]  _salt           the salt; may be NULL only where _salt_size
 *                             is 0.
 * @param[in]  _salt_size      its length.
 * @param[in]  _log2_n         log2 of N, from 1 to below 16 r.
 * @param[in]  _r              the block size factor, at least 1.
 * @param[in]  _p              the parallelism factor, at least 1, with
 *                             r p below 2^30.
 * @param[out] _out            the room for the key.
 * @param[in]  _out_size       the key's length, from 1 to 2^32 - 1 times
 *                             32 bytes.
 * @return D_CRYPTO_STATUS_OK; _INVALID for parameters RFC 7914 does not
 *         allow; _SIZE for a length out of range or memory past
 *         D_CFG_CRYPTO_SCRYPT_MEMORY_MAX; _SYSTEM where the memory cannot
 *         be had; as d_crypto_pbkdf2 otherwise.
 * @post Arguments it refuses leave _out untouched; a failure part way wipes
 *       it.
 */
D_CRYPTO_API
int
d_crypto_scrypt(
    const struct dj_crypto* _crypto,
    const void*             _password,
    size_t                  _password_size,
    const void*             _salt,
    size_t                  _salt_size,
    uint32_t                _log2_n,
    uint32_t                _r,
    uint32_t                _p,
    unsigned char*          _out,
    size_t                  _out_size
);

D_EXTERN_C_END


//==============================================================================
// 4.  SIGNATURES
//==============================================================================
// Only Ed25519 today. Sizes are passed with every buffer, so that a scheme
// of other sizes can be added without changing these functions.

// 4.1    Keys
//------------------------------------------------------------------------------
D_EXTERN_C_BEGIN

/**
 * @brief Derives a public key from a secret key.
 *
 * @param[in]  _crypto       the context, or NULL.
 * @param[in]  _alg          D_CRYPTO_ALG_ED25519.
 * @param[in]  _seed         the secret key.
 * @param[in]  _seed_size    its length: D_CRYPTO_ED25519_SEED_BYTES.
 * @param[out] _public_key   the room for the public key.
 * @param[in]  _capacity     its size, at least
 *                           D_CRYPTO_ED25519_PUBLIC_BYTES.
 * @return D_CRYPTO_STATUS_OK; D_CRYPTO_STATUS_SIZE for a size that does not
 *         fit; D_CRYPTO_STATUS_UNSUPPORTED or _INVALID as the others.
 */
D_CRYPTO_API
int
d_crypto_sign_public(
    const struct dj_crypto* _crypto,
    uint32_t                _alg,
    const unsigned char*    _seed,
    size_t                  _seed_size,
    unsigned char*          _public_key,
    size_t                  _capacity
);

/**
 * @brief Makes a new key pair from random bytes.
 *
 * @param[in]  _crypto           the context, or NULL.
 * @param[in]  _alg              D_CRYPTO_ALG_ED25519.
 * @param[out] _seed             the room for the secret key.
 * @param[in]  _seed_capacity    its size, at least the key's.
 * @param[out] _public_key       the room for the public key.
 * @param[in]  _public_capacity  its size, at least the key's.
 * @return as d_crypto_random and d_crypto_sign_public; on failure nothing
 *         is left in _seed.
 * @post The secret key is the caller's to keep secret, and to wipe.
 */
D_CRYPTO_API
int
d_crypto_keypair(
    const struct dj_crypto* _crypto,
    uint32_t                _alg,
    unsigned char*          _seed,
    size_t                  _seed_capacity,
    unsigned char*          _public_key,
    size_t                  _public_capacity
);

// 4.2    Signing and verifying
//------------------------------------------------------------------------------

/**
 * @brief Signs a message.
 *
 * @param[in]  _crypto     the context, or NULL.
 * @param[in]  _alg        D_CRYPTO_ALG_ED25519.
 * @param[in]  _seed       the secret key.
 * @param[in]  _seed_size  its length.
 * @param[in]  _message    the message; may be NULL only where _size is 0.
 * @param[in]  _size       its length.
 * @param[out] _signature  the room for the signature.
 * @param[in]  _capacity   its size, at least the signature's.
 * @param[out] _written    where to put the signature's length; may be NULL.
 * @return as d_crypto_sign_public.
 */
D_CRYPTO_API
int
d_crypto_sign(
    const struct dj_crypto* _crypto,
    uint32_t                _alg,
    const unsigned char*    _seed,
    size_t                  _seed_size,
    const void*             _message,
    size_t                  _size,
    unsigned char*          _signature,
    size_t                  _capacity,
    size_t*                 _written
);

/**
 * @brief Verifies a signature.
 *
 * @param[in] _crypto          the context, or NULL.
 * @param[in] _alg             D_CRYPTO_ALG_ED25519.
 * @param[in] _public_key      the public key.
 * @param[in] _public_size     its length.
 * @param[in] _message         the message; may be NULL only where _size
 *                             is 0.
 * @param[in] _size            its length.
 * @param[in] _signature       the signature.
 * @param[in] _signature_size  its length, which must be exactly the
 *                             algorithm's.
 * @return D_CRYPTO_STATUS_OK for a signature that verifies, and nothing
 *         else; D_CRYPTO_STATUS_BAD_SIGNATURE for one that does not, or is
 *         of the wrong length; D_CRYPTO_STATUS_BAD_KEY for a key refused;
 *         D_CRYPTO_STATUS_UNSUPPORTED or _INVALID as the others.
 */
D_CRYPTO_API
int
d_crypto_verify(
    const struct dj_crypto* _crypto,
    uint32_t                _alg,
    const unsigned char*    _public_key,
    size_t                  _public_size,
    const void*             _message,
    size_t                  _size,
    const unsigned char*    _signature,
    size_t                  _signature_size
);

D_EXTERN_C_END


//==============================================================================
// 5.  RANDOMNESS
//==============================================================================

// 5.1    Random bytes
//------------------------------------------------------------------------------
D_EXTERN_C_BEGIN

/**
 * @brief Fills a buffer with random bytes fit for keys.
 *
 * @param[in]  _crypto  the context, or NULL for the operating system's.
 * @param[out] _out     the buffer.
 * @param[in]  _size    its size.
 * @return D_CRYPTO_STATUS_OK; D_CRYPTO_STATUS_UNSUPPORTED where the
 *         platform has no source; D_CRYPTO_STATUS_SYSTEM where the source
 *         failed, in which case the buffer is zeroed rather than left part
 *         filled.
 */
D_CRYPTO_API
int
d_crypto_random(
    const struct dj_crypto* _crypto,
    unsigned char*          _out,
    size_t                  _size
);

D_EXTERN_C_END


//==============================================================================
// 6.  UTILITIES
//==============================================================================

// 6.1    Comparing and wiping
//------------------------------------------------------------------------------
D_EXTERN_C_BEGIN

/**
 * @brief Compares two buffers in time that depends only on their size.
 *
 * @param[in] _a     a buffer.
 * @param[in] _b     a buffer.
 * @param[in] _size  their size.
 * @return 1 when they are equal, 0 when they differ or either is NULL with
 *         a size that is not 0.
 */
D_CRYPTO_API
int
d_crypto_equal(
    const void* _a,
    const void* _b,
    size_t      _size
);

/**
 * @brief Zeroes memory in a way the compiler may not remove.
 *
 * @param[out] _p     the memory; may be NULL.
 * @param[in]  _size  its size.
 */
D_CRYPTO_API
void
d_crypto_wipe(
    void*  _p,
    size_t _size
);

// 6.2    Hexadecimal
//------------------------------------------------------------------------------

/**
 * @brief Writes bytes as lowercase hexadecimal, NUL-terminated.
 *
 * @param[in]  _in        the bytes.
 * @param[in]  _size      how many.
 * @param[out] _out       the room for the text.
 * @param[in]  _capacity  its size, at least 2 _size + 1.
 * @return D_CRYPTO_STATUS_OK; D_CRYPTO_STATUS_SIZE where the room is too
 *         small; D_CRYPTO_STATUS_INVALID for a null argument.
 */
D_CRYPTO_API
int
d_crypto_hex_encode(
    const unsigned char* _in,
    size_t               _size,
    char*                _out,
    size_t               _capacity
);

/**
 * @brief Reads hexadecimal into exactly as many bytes as asked.
 *
 * @param[in]  _text    the text: 2 _size digits, either case, nothing else.
 * @param[in]  _length  its length.
 * @param[out] _out     the room for the bytes.
 * @param[in]  _size    how many bytes to read.
 * @return D_CRYPTO_STATUS_OK; D_CRYPTO_STATUS_INVALID for a null argument,
 *         a length that is not 2 _size, or a character that is not a
 *         digit.
 * @post On failure _out, when it is not NULL, is all zero.
 */
D_CRYPTO_API
int
d_crypto_hex_decode(
    const char*    _text,
    size_t         _length,
    unsigned char* _out,
    size_t         _size
);

D_EXTERN_C_END


#endif  // DJINTERP_C_CRYPTO_H
