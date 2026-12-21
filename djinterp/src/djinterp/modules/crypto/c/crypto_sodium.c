/*******************************************************************************
* djinterp [crypto]                                              crypto_sodium.c
*
*   libsodium as a provider (crypto_internal.h, 2.3), opened at run time, so
* a build needs neither its headers nor its library. sodium_init is called
* once when the provider is opened, as libsodium asks; it may be called
* again by anyone, and a second call does nothing.
*   libsodium's hash states are structures whose size it reports at run time
* (crypto_hash_sha256_statebytes, crypto_hash_sha512_statebytes); a hash is
* offered only where its state fits a hash's room. Each call copies the
* state out of the room into a local buffer of the library's alignment and
* back, so that libsodium never reads the room through a type it was not
* declared with.
*   Ed25519 signing takes libsodium's 64-byte secret key, made from the
* seed for each call and wiped after it.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/crypto/c/crypto_sodium.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./crypto_internal.h"  // corresponding header
// std
#include <stdlib.h>  // calloc, free
#include <string.h>  // memcpy, memset
// djinterp
#include "../../../../../inc/djinterp/modules/crypto/env/env_crypto.h"  // D_ENV_CRYPTO_HAS_SODIUM

#if D_ENV_CRYPTO_HAS_SODIUM


// dj_internal_sodium
//   type: the open library and the functions found in it.
struct dj_internal_sodium
{
    void*  library;
    size_t state256;  // crypto_hash_sha256_statebytes()
    size_t state512;  // crypto_hash_sha512_statebytes()

    int         (*init)(void);
    const char* (*version)(void);
    size_t      (*sha256_bytes)(void);
    int         (*sha256_init)(void* _state);
    int         (*sha256_update)(void*                _state,
                                 const unsigned char* _data,
                                 unsigned long long   _size);
    int         (*sha256_final)(void* _state, unsigned char* _digest);
    size_t      (*sha512_bytes)(void);
    int         (*sha512_init)(void* _state);
    int         (*sha512_update)(void*                _state,
                                 const unsigned char* _data,
                                 unsigned long long   _size);
    int         (*sha512_final)(void* _state, unsigned char* _digest);
    int         (*seed_keypair)(unsigned char*       _public_key,
                                unsigned char*       _secret_key,
                                const unsigned char* _seed);
    int         (*sign)(unsigned char*       _signature,
                        unsigned long long*  _size,
                        const unsigned char* _message,
                        unsigned long long   _message_size,
                        const unsigned char* _secret_key);
    int         (*verify)(const unsigned char* _signature,
                          const unsigned char* _message,
                          unsigned long long   _message_size,
                          const unsigned char* _public_key);
    void        (*random)(void* _out, size_t _size);
};

// dj_internal_sodium_state
//   type: a local copy of a hash's state, aligned as libsodium's are.
union dj_internal_sodium_state
{
    unsigned char      bytes[D_CRYPTO_HASH_STATE_BYTES];
    unsigned long long align_integer;
    long double        align_wide;
    void*              align_pointer;
};

/**
 * @brief Begins a hash in a local state, then copies it into the room.
 *
 * @param[in]  _self   the library.
 * @param[in]  _alg    the hash.
 * @param[out] _state  the room.
 * @return D_CRYPTO_STATUS_OK or D_CRYPTO_STATUS_SYSTEM.
 */
static int
d_internal_sodium_hash_begin(
    void*    _self,
    uint32_t _alg,
    void*    _state
)
{
    struct dj_internal_sodium*     na = (struct dj_internal_sodium*)_self;
    union dj_internal_sodium_state local;
    const size_t                   size = (_alg == D_CRYPTO_ALG_SHA256)
                                              ? na->state256
                                              : na->state512;
    const int                      result = (_alg == D_CRYPTO_ALG_SHA256)
                                                ? na->sha256_init(&local)
                                                : na->sha512_init(&local);

    if (result != 0)
    {
        return D_CRYPTO_STATUS_SYSTEM;
    }

    memcpy(_state, &local, size);
    d_crypto_wipe(&local, sizeof(local));

    return D_CRYPTO_STATUS_OK;
}

/**
 * @brief Adds data to a hash.
 *
 * @param[in]     _self   the library.
 * @param[in]     _alg    the hash.
 * @param[in,out] _state  the room.
 * @param[in]     _data   the data.
 * @param[in]     _size   its length.
 * @return D_CRYPTO_STATUS_OK or D_CRYPTO_STATUS_SYSTEM.
 */
static int
d_internal_sodium_hash_update(
    void*                _self,
    uint32_t             _alg,
    void*                _state,
    const unsigned char* _data,
    size_t               _size
)
{
    struct dj_internal_sodium*     na   = (struct dj_internal_sodium*)_self;
    union dj_internal_sodium_state local;
    const size_t                   size = (_alg == D_CRYPTO_ALG_SHA256)
                                              ? na->state256
                                              : na->state512;

    memcpy(&local, _state, size);

    const int result = (_alg == D_CRYPTO_ALG_SHA256)
                           ? na->sha256_update(&local,
                                               _data,
                                               (unsigned long long)_size)
                           : na->sha512_update(&local,
                                               _data,
                                               (unsigned long long)_size);

    memcpy(_state, &local, size);
    d_crypto_wipe(&local, sizeof(local));

    return (result == 0) ? D_CRYPTO_STATUS_OK : D_CRYPTO_STATUS_SYSTEM;
}

/**
 * @brief Finishes a hash.
 *
 * @param[in]     _self    the library.
 * @param[in]     _alg     the hash.
 * @param[in,out] _state   the room; wiped.
 * @param[out]    _digest  the digest's room.
 * @return D_CRYPTO_STATUS_OK or D_CRYPTO_STATUS_SYSTEM.
 */
static int
d_internal_sodium_hash_finish(
    void*          _self,
    uint32_t       _alg,
    void*          _state,
    unsigned char* _digest
)
{
    struct dj_internal_sodium*     na   = (struct dj_internal_sodium*)_self;
    union dj_internal_sodium_state local;
    const size_t                   size = (_alg == D_CRYPTO_ALG_SHA256)
                                              ? na->state256
                                              : na->state512;

    memcpy(&local, _state, size);

    const int result = (_alg == D_CRYPTO_ALG_SHA256)
                           ? na->sha256_final(&local, _digest)
                           : na->sha512_final(&local, _digest);

    d_crypto_wipe(&local, sizeof(local));
    d_crypto_wipe(_state, size);

    return (result == 0) ? D_CRYPTO_STATUS_OK : D_CRYPTO_STATUS_SYSTEM;
}

/**
 * @brief Abandons a hash: its state holds nothing to free.
 *
 * @param[in]     _self   unused.
 * @param[in]     _alg    unused.
 * @param[in,out] _state  the room; wiped.
 */
static void
d_internal_sodium_hash_abort(
    void*    _self,
    uint32_t _alg,
    void*    _state
)
{
    (void)_self;
    (void)_alg;
    d_crypto_wipe(_state, D_CRYPTO_HASH_STATE_BYTES);

    return;
}

/**
 * @brief Derives a public key with crypto_sign_ed25519_seed_keypair.
 *
 * @param[in]  _self        the library.
 * @param[in]  _alg         unused: Ed25519.
 * @param[in]  _seed        the secret key.
 * @param[out] _public_key  its room.
 * @return D_CRYPTO_STATUS_OK or D_CRYPTO_STATUS_SYSTEM.
 */
static int
d_internal_sodium_sign_public(
    void*                _self,
    uint32_t             _alg,
    const unsigned char* _seed,
    unsigned char*       _public_key
)
{
    struct dj_internal_sodium* na = (struct dj_internal_sodium*)_self;
    unsigned char              secret[64];
    const int                  result = na->seed_keypair(_public_key,
                                                         secret,
                                                         _seed);

    (void)_alg;
    d_crypto_wipe(secret, sizeof(secret));

    return (result == 0) ? D_CRYPTO_STATUS_OK : D_CRYPTO_STATUS_SYSTEM;
}

/**
 * @brief Signs with crypto_sign_ed25519_detached.
 *
 * @param[in]  _self       the library.
 * @param[in]  _alg        unused: Ed25519.
 * @param[in]  _seed       the secret key.
 * @param[in]  _message    the message.
 * @param[in]  _size       its length.
 * @param[out] _signature  its room.
 * @return D_CRYPTO_STATUS_OK or D_CRYPTO_STATUS_SYSTEM.
 */
static int
d_internal_sodium_sign(
    void*                _self,
    uint32_t             _alg,
    const unsigned char* _seed,
    const unsigned char* _message,
    size_t               _size,
    unsigned char*       _signature
)
{
    struct dj_internal_sodium* na = (struct dj_internal_sodium*)_self;
    unsigned char              public_key[32];
    unsigned char              secret[64];
    unsigned long long         written = 0;
    int                        status  = D_CRYPTO_STATUS_SYSTEM;

    (void)_alg;

    if ( (na->seed_keypair(public_key, secret, _seed) == 0)  &&
         (na->sign(_signature,
                   &written,
                   _message,
                   (unsigned long long)_size,
                   secret) == 0)                             &&
         (written == 64u) )
    {
        status = D_CRYPTO_STATUS_OK;
    }

    d_crypto_wipe(secret, sizeof(secret));

    return status;
}

/**
 * @brief Verifies with crypto_sign_ed25519_verify_detached, which returns
 *        0 for a signature that verifies and -1 for any other.
 *
 * @param[in] _self        the library.
 * @param[in] _alg         unused: Ed25519.
 * @param[in] _public_key  the public key.
 * @param[in] _message     the message.
 * @param[in] _size        its length.
 * @param[in] _signature   the signature.
 * @return D_CRYPTO_STATUS_OK or D_CRYPTO_STATUS_BAD_SIGNATURE.
 */
static int
d_internal_sodium_verify(
    void*                _self,
    uint32_t             _alg,
    const unsigned char* _public_key,
    const unsigned char* _message,
    size_t               _size,
    const unsigned char* _signature
)
{
    struct dj_internal_sodium* na = (struct dj_internal_sodium*)_self;

    (void)_alg;

    return (na->verify(_signature,
                       _message,
                       (unsigned long long)_size,
                       _public_key) == 0) ? D_CRYPTO_STATUS_OK
                                          : D_CRYPTO_STATUS_BAD_SIGNATURE;
}

/**
 * @brief Gives random bytes from randombytes_buf, which cannot fail.
 *
 * @param[in]  _self  the library.
 * @param[out] _out   the buffer.
 * @param[in]  _size  its size.
 * @return D_CRYPTO_STATUS_OK.
 */
static int
d_internal_sodium_random(
    void*          _self,
    unsigned char* _out,
    size_t         _size
)
{
    struct dj_internal_sodium* na = (struct dj_internal_sodium*)_self;

    na->random(_out, _size);

    return D_CRYPTO_STATUS_OK;
}

/**
 * @brief Finds every function the provider uses.
 *
 * @param[in,out] _na  the library, open.
 */
static void
d_internal_sodium_bind(
    struct dj_internal_sodium* _na
)
{
    void* lib = _na->library;

    (void)d_crypto_internal_library_symbol(lib, "sodium_init",
                                           &_na->init, sizeof(_na->init));
    (void)d_crypto_internal_library_symbol(lib, "sodium_version_string",
                                           &_na->version,
                                           sizeof(_na->version));
    (void)d_crypto_internal_library_symbol(lib,
                                           "crypto_hash_sha256_statebytes",
                                           &_na->sha256_bytes,
                                           sizeof(_na->sha256_bytes));
    (void)d_crypto_internal_library_symbol(lib, "crypto_hash_sha256_init",
                                           &_na->sha256_init,
                                           sizeof(_na->sha256_init));
    (void)d_crypto_internal_library_symbol(lib, "crypto_hash_sha256_update",
                                           &_na->sha256_update,
                                           sizeof(_na->sha256_update));
    (void)d_crypto_internal_library_symbol(lib, "crypto_hash_sha256_final",
                                           &_na->sha256_final,
                                           sizeof(_na->sha256_final));
    (void)d_crypto_internal_library_symbol(lib,
                                           "crypto_hash_sha512_statebytes",
                                           &_na->sha512_bytes,
                                           sizeof(_na->sha512_bytes));
    (void)d_crypto_internal_library_symbol(lib, "crypto_hash_sha512_init",
                                           &_na->sha512_init,
                                           sizeof(_na->sha512_init));
    (void)d_crypto_internal_library_symbol(lib, "crypto_hash_sha512_update",
                                           &_na->sha512_update,
                                           sizeof(_na->sha512_update));
    (void)d_crypto_internal_library_symbol(lib, "crypto_hash_sha512_final",
                                           &_na->sha512_final,
                                           sizeof(_na->sha512_final));
    (void)d_crypto_internal_library_symbol(lib,
                                           "crypto_sign_ed25519_seed_keypair",
                                           &_na->seed_keypair,
                                           sizeof(_na->seed_keypair));
    (void)d_crypto_internal_library_symbol(lib,
                                           "crypto_sign_ed25519_detached",
                                           &_na->sign, sizeof(_na->sign));
    (void)d_crypto_internal_library_symbol(
              lib,
              "crypto_sign_ed25519_verify_detached",
              &_na->verify,
              sizeof(_na->verify));
    (void)d_crypto_internal_library_symbol(lib, "randombytes_buf",
                                           &_na->random,
                                           sizeof(_na->random));

    return;
}

/**
 * @brief Says which algorithms the functions found can serve, with room
 *        for their states.
 *
 * @param[in,out] _na  the library, bound; its state sizes are read here.
 * @return a mask.
 */
static uint32_t
d_internal_sodium_algorithms(
    struct dj_internal_sodium* _na
)
{
    uint32_t algorithms = 0;

    if ( (_na->sha256_bytes)   &&
         (_na->sha256_init)    &&
         (_na->sha256_update)  &&
         (_na->sha256_final) )
    {
        _na->state256 = _na->sha256_bytes();

        if (_na->state256 <= D_CRYPTO_HASH_STATE_BYTES)
        {
            algorithms |= D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_SHA256);
        }
    }

    if ( (_na->sha512_bytes)   &&
         (_na->sha512_init)    &&
         (_na->sha512_update)  &&
         (_na->sha512_final) )
    {
        _na->state512 = _na->sha512_bytes();

        if (_na->state512 <= D_CRYPTO_HASH_STATE_BYTES)
        {
            algorithms |= D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_SHA512);
        }
    }

    if ( (_na->seed_keypair)  &&
         (_na->sign)          &&
         (_na->verify) )
    {
        algorithms |= D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_ED25519);
    }

    if (_na->random)
    {
        algorithms |= D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_RANDOM);
    }

    return algorithms;
}

/*
d_crypto_internal_sodium_open
  The first of the platform's names that opens, initialised, its functions
found, and a record made of what they can serve.
*/
int
d_crypto_internal_sodium_open(
    struct dj_crypto_provider* _provider
)
{
    static const char* const NAMES[] = { D_ENV_CRYPTO_SODIUM_NAMES };
    void*                    library = NULL;

    if (!_provider)
    {
        return D_CRYPTO_STATUS_INVALID;
    }

    if (d_crypto_internal_library_open(NAMES,
                                       sizeof(NAMES) / sizeof(NAMES[0]),
                                       &library) != D_CRYPTO_STATUS_OK)
    {
        return D_CRYPTO_STATUS_UNSUPPORTED;
    }

    struct dj_internal_sodium* na = (struct dj_internal_sodium*)calloc(
                                        1,
                                        sizeof(*na));

    if (!na)
    {
        d_crypto_internal_library_close(library);

        return D_CRYPTO_STATUS_SYSTEM;
    }

    na->library = library;
    d_internal_sodium_bind(na);

    // sodium_init: 0 the first time, 1 after, -1 when it cannot run
    const uint32_t algorithms = ( (na->init) &&
                                  (na->init() >= 0) )
                                    ? d_internal_sodium_algorithms(na)
                                    : 0u;

    if (algorithms == 0)
    {
        d_crypto_internal_library_close(library);
        free(na);

        return D_CRYPTO_STATUS_UNSUPPORTED;
    }

    memset(_provider, 0, sizeof(*_provider));
    _provider->abi         = D_CRYPTO_PROVIDER_ABI;
    _provider->size        = (uint32_t)sizeof(*_provider);
    _provider->name        = "libsodium";
    _provider->version     = na->version ? na->version() : NULL;
    _provider->algorithms  = algorithms;
    _provider->self        = na;
    _provider->hash_begin  = d_internal_sodium_hash_begin;
    _provider->hash_update = d_internal_sodium_hash_update;
    _provider->hash_finish = d_internal_sodium_hash_finish;
    _provider->hash_abort  = d_internal_sodium_hash_abort;
    _provider->sign_public = d_internal_sodium_sign_public;
    _provider->sign        = d_internal_sodium_sign;
    _provider->verify      = d_internal_sodium_verify;
    _provider->random      = d_internal_sodium_random;

    return D_CRYPTO_STATUS_OK;
}

/*
d_crypto_internal_sodium_close
  The library is closed and its functions forgotten.
*/
void
d_crypto_internal_sodium_close(
    struct dj_crypto_provider* _provider
)
{
    if ( (!_provider) ||
         (!_provider->self) )
    {
        return;
    }

    struct dj_internal_sodium* na = (struct dj_internal_sodium*)_provider->self;

    d_crypto_internal_library_close(na->library);
    d_crypto_wipe(na, sizeof(*na));
    free(na);
    _provider->self = NULL;

    return;
}

#else

/*
d_crypto_internal_sodium_open
  The build leaves libsodium out.
*/
int
d_crypto_internal_sodium_open(
    struct dj_crypto_provider* _provider
)
{
    (void)_provider;

    return D_CRYPTO_STATUS_UNSUPPORTED;
}

/*
d_crypto_internal_sodium_close
  Nothing was opened.
*/
void
d_crypto_internal_sodium_close(
    struct dj_crypto_provider* _provider
)
{
    (void)_provider;

    return;
}


#endif  // D_ENV_CRYPTO_HAS_SODIUM
