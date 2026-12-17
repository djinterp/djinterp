/*******************************************************************************
* djinterp [crypto]                                             crypto_openssl.c
*
*   OpenSSL's libcrypto as a provider (crypto_internal.h, 2.3), opened at
* run time, so a build needs neither OpenSSL's headers nor its library.
* 1.1.1 and 3.x share every function used here: the EVP digests, the raw
* Ed25519 keys of EVP_PKEY_new_raw_*_key, EVP_DigestSign and
* EVP_DigestVerify, and RAND_bytes. A function that is missing leaves out
* the algorithms that need it.
*   OpenSSL's types are never declared here: every pointer to one is a
* void*, which is how a function found by name must be called anyway.
* After any failed call the thread's OpenSSL error queue is cleared, so
* that the failure does not surface in some other user of OpenSSL in the
* program.
*   A hash's state is an EVP_MD_CTX the provider allocates; the room keeps
* its pointer.
*
*
* path:      /src/djinterp/modules/crypto/c/crypto_openssl.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.04
*******************************************************************************/
#include "./crypto_internal.h"  // corresponding header
// std
#include <limits.h>  // INT_MAX
#include <stdlib.h>  // calloc, free
#include <string.h>  // memcpy, memset
// djinterp
#include "../../../../../inc/djinterp/modules/crypto/env/env_crypto.h"  // D_ENV_CRYPTO_HAS_OPENSSL

#if D_ENV_CRYPTO_HAS_OPENSSL


// D_INTERNAL_OPENSSL_ED25519
//   constant: OpenSSL's identifier for Ed25519 keys, NID_ED25519, which is
// the same in 1.1.1 and 3.x.
#define D_INTERNAL_OPENSSL_ED25519 1087

// dj_internal_openssl
//   type: the open library and the functions found in it.
struct dj_internal_openssl
{
    void* library;

    const char* (*version)(int _type);
    void*       (*md_ctx_new)(void);
    void        (*md_ctx_free)(void* _ctx);
    int         (*digest_init)(void* _ctx, const void* _md, void* _engine);
    int         (*digest_update)(void* _ctx, const void* _data, size_t _size);
    int         (*digest_final)(void*          _ctx,
                                unsigned char* _digest,
                                unsigned int*  _size);
    const void* (*sha256)(void);
    const void* (*sha512)(void);
    void*       (*pkey_public)(int                  _type,
                               void*                _engine,
                               const unsigned char* _key,
                               size_t               _size);
    void*       (*pkey_private)(int                  _type,
                                void*                _engine,
                                const unsigned char* _key,
                                size_t               _size);
    int         (*pkey_get_public)(const void*    _pkey,
                                   unsigned char* _key,
                                   size_t*        _size);
    void        (*pkey_free)(void* _pkey);
    int         (*sign_init)(void*       _ctx,
                             void**      _pctx,
                             const void* _md,
                             void*       _engine,
                             void*       _pkey);
    int         (*sign)(void*                _ctx,
                        unsigned char*       _signature,
                        size_t*              _size,
                        const unsigned char* _message,
                        size_t               _message_size);
    int         (*verify_init)(void*       _ctx,
                               void**      _pctx,
                               const void* _md,
                               void*       _engine,
                               void*       _pkey);
    int         (*verify)(void*                _ctx,
                          const unsigned char* _signature,
                          size_t               _size,
                          const unsigned char* _message,
                          size_t               _message_size);
    int         (*rand_bytes)(unsigned char* _out, int _size);
    void        (*error_clear)(void);
};

/**
 * @brief Clears the thread's OpenSSL error queue, where the library has the
 *        function.
 *
 * @param[in] _ssl  the library.
 */
static void
d_internal_openssl_clear(
    const struct dj_internal_openssl* _ssl
)
{
    if (_ssl->error_clear)
    {
        _ssl->error_clear();
    }

    return;
}

/**
 * @brief Reads the EVP_MD_CTX pointer a hash's room keeps.
 *
 * @param[in] _state  the room.
 * @return the pointer.
 */
static void*
d_internal_openssl_ctx(
    const void* _state
)
{
    void* ctx = NULL;

    memcpy(&ctx, _state, sizeof(ctx));

    return ctx;
}

/**
 * @brief Begins a hash: a new EVP_MD_CTX, initialised for the digest.
 *
 * @param[in]  _self   the library.
 * @param[in]  _alg    the hash.
 * @param[out] _state  the room, which keeps the context's pointer.
 * @return D_CRYPTO_STATUS_OK or D_CRYPTO_STATUS_SYSTEM.
 */
static int
d_internal_openssl_hash_begin(
    void*    _self,
    uint32_t _alg,
    void*    _state
)
{
    struct dj_internal_openssl* ssl = (struct dj_internal_openssl*)_self;
    const void*                 md  = (_alg == D_CRYPTO_ALG_SHA256)
                                          ? ssl->sha256()
                                          : ssl->sha512();
    void*                       ctx = ssl->md_ctx_new();

    if ( (!ctx)  ||
         (!md)   ||
         (ssl->digest_init(ctx, md, NULL) != 1) )
    {
        if (ctx)
        {
            ssl->md_ctx_free(ctx);
        }

        d_internal_openssl_clear(ssl);

        return D_CRYPTO_STATUS_SYSTEM;
    }

    memcpy(_state, &ctx, sizeof(ctx));

    return D_CRYPTO_STATUS_OK;
}

/**
 * @brief Adds data to a hash.
 *
 * @param[in]     _self   the library.
 * @param[in]     _alg    unused.
 * @param[in,out] _state  the room.
 * @param[in]     _data   the data.
 * @param[in]     _size   its length.
 * @return D_CRYPTO_STATUS_OK or D_CRYPTO_STATUS_SYSTEM.
 */
static int
d_internal_openssl_hash_update(
    void*                _self,
    uint32_t             _alg,
    void*                _state,
    const unsigned char* _data,
    size_t               _size
)
{
    struct dj_internal_openssl* ssl = (struct dj_internal_openssl*)_self;

    (void)_alg;

    if (ssl->digest_update(d_internal_openssl_ctx(_state), _data, _size) != 1)
    {
        d_internal_openssl_clear(ssl);

        return D_CRYPTO_STATUS_SYSTEM;
    }

    return D_CRYPTO_STATUS_OK;
}

/**
 * @brief Finishes a hash and frees its context.
 *
 * @param[in]     _self    the library.
 * @param[in]     _alg     the hash.
 * @param[in,out] _state   the room.
 * @param[out]    _digest  the digest's room.
 * @return D_CRYPTO_STATUS_OK, or D_CRYPTO_STATUS_SYSTEM where OpenSSL
 *         failed or wrote a digest of the wrong size.
 */
static int
d_internal_openssl_hash_finish(
    void*          _self,
    uint32_t       _alg,
    void*          _state,
    unsigned char* _digest
)
{
    struct dj_internal_openssl* ssl    = (struct dj_internal_openssl*)_self;
    void*                       ctx    = d_internal_openssl_ctx(_state);
    unsigned int                size   = 0;
    const int                   result = ssl->digest_final(ctx, _digest, &size);

    ssl->md_ctx_free(ctx);
    memset(_state, 0, sizeof(ctx));

    if ( (result != 1) ||
         (size != (unsigned int)d_crypto_digest_size(_alg)) )
    {
        d_internal_openssl_clear(ssl);

        return D_CRYPTO_STATUS_SYSTEM;
    }

    return D_CRYPTO_STATUS_OK;
}

/**
 * @brief Abandons a hash, freeing its context.
 *
 * @param[in]     _self   the library.
 * @param[in]     _alg    unused.
 * @param[in,out] _state  the room.
 */
static void
d_internal_openssl_hash_abort(
    void*    _self,
    uint32_t _alg,
    void*    _state
)
{
    struct dj_internal_openssl* ssl = (struct dj_internal_openssl*)_self;
    void*                       ctx = d_internal_openssl_ctx(_state);

    (void)_alg;

    if (ctx)
    {
        ssl->md_ctx_free(ctx);
    }

    memset(_state, 0, sizeof(ctx));

    return;
}

/**
 * @brief Derives a public key: a raw private key, asked for its public
 *        half.
 *
 * @param[in]  _self        the library.
 * @param[in]  _alg         unused: Ed25519.
 * @param[in]  _seed        the secret key.
 * @param[out] _public_key  its room.
 * @return D_CRYPTO_STATUS_OK or D_CRYPTO_STATUS_SYSTEM.
 */
static int
d_internal_openssl_sign_public(
    void*                _self,
    uint32_t             _alg,
    const unsigned char* _seed,
    unsigned char*       _public_key
)
{
    struct dj_internal_openssl* ssl  = (struct dj_internal_openssl*)_self;
    void*                       pkey = ssl->pkey_private(
                                           D_INTERNAL_OPENSSL_ED25519,
                                           NULL,
                                           _seed,
                                           32);
    size_t                      size = 32;
    int                         status = D_CRYPTO_STATUS_SYSTEM;

    (void)_alg;

    if ( (pkey)                                                 &&
         (ssl->pkey_get_public(pkey, _public_key, &size) == 1)  &&
         (size == 32) )
    {
        status = D_CRYPTO_STATUS_OK;
    }

    if (pkey)
    {
        ssl->pkey_free(pkey);
    }

    if (status != D_CRYPTO_STATUS_OK)
    {
        d_internal_openssl_clear(ssl);
    }

    return status;
}

/**
 * @brief Signs: EVP_DigestSign with a raw private key and no digest, as
 *        pure Ed25519 takes it.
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
d_internal_openssl_sign(
    void*                _self,
    uint32_t             _alg,
    const unsigned char* _seed,
    const unsigned char* _message,
    size_t               _size,
    unsigned char*       _signature
)
{
    struct dj_internal_openssl* ssl    = (struct dj_internal_openssl*)_self;
    void*                       pkey   = ssl->pkey_private(
                                             D_INTERNAL_OPENSSL_ED25519,
                                             NULL,
                                             _seed,
                                             32);
    void*                       ctx    = ssl->md_ctx_new();
    size_t                      size   = 64;
    int                         status = D_CRYPTO_STATUS_SYSTEM;

    (void)_alg;

    if ( (pkey)                                                     &&
         (ctx)                                                      &&
         (ssl->sign_init(ctx, NULL, NULL, NULL, pkey) == 1)         &&
         (ssl->sign(ctx, _signature, &size, _message, _size) == 1)  &&
         (size == 64) )
    {
        status = D_CRYPTO_STATUS_OK;
    }

    if (ctx)
    {
        ssl->md_ctx_free(ctx);
    }

    if (pkey)
    {
        ssl->pkey_free(pkey);
    }

    if (status != D_CRYPTO_STATUS_OK)
    {
        d_internal_openssl_clear(ssl);
    }

    return status;
}

/**
 * @brief Verifies: EVP_DigestVerify with a raw public key. Only a result of
 *        exactly 1 is a signature that verifies; 0 and every error are not.
 *
 * @param[in] _self        the library.
 * @param[in] _alg         unused: Ed25519.
 * @param[in] _public_key  the public key.
 * @param[in] _message     the message.
 * @param[in] _size        its length.
 * @param[in] _signature   the signature.
 * @return D_CRYPTO_STATUS_OK, D_CRYPTO_STATUS_BAD_KEY or
 *         D_CRYPTO_STATUS_BAD_SIGNATURE.
 */
static int
d_internal_openssl_verify(
    void*                _self,
    uint32_t             _alg,
    const unsigned char* _public_key,
    const unsigned char* _message,
    size_t               _size,
    const unsigned char* _signature
)
{
    struct dj_internal_openssl* ssl  = (struct dj_internal_openssl*)_self;
    void*                       pkey = ssl->pkey_public(
                                           D_INTERNAL_OPENSSL_ED25519,
                                           NULL,
                                           _public_key,
                                           32);

    (void)_alg;

    if (!pkey)
    {
        d_internal_openssl_clear(ssl);

        return D_CRYPTO_STATUS_BAD_KEY;
    }

    void* ctx    = ssl->md_ctx_new();
    int   status = D_CRYPTO_STATUS_BAD_SIGNATURE;

    if ( (ctx)                                                 &&
         (ssl->verify_init(ctx, NULL, NULL, NULL, pkey) == 1)  &&
         (ssl->verify(ctx, _signature, 64, _message, _size) == 1) )
    {
        status = D_CRYPTO_STATUS_OK;
    }

    if (ctx)
    {
        ssl->md_ctx_free(ctx);
    }

    ssl->pkey_free(pkey);

    if (status != D_CRYPTO_STATUS_OK)
    {
        d_internal_openssl_clear(ssl);
    }

    return status;
}

/**
 * @brief Gives random bytes from RAND_bytes, an int's worth at a time.
 *
 * @param[in]  _self  the library.
 * @param[out] _out   the buffer.
 * @param[in]  _size  its size.
 * @return D_CRYPTO_STATUS_OK or D_CRYPTO_STATUS_SYSTEM.
 */
static int
d_internal_openssl_random(
    void*          _self,
    unsigned char* _out,
    size_t         _size
)
{
    struct dj_internal_openssl* ssl  = (struct dj_internal_openssl*)_self;
    size_t                      done = 0;

    while (done < _size)
    {
        const size_t left = _size - done;
        const int    take = (left > (size_t)INT_MAX) ? INT_MAX : (int)left;

        if (ssl->rand_bytes(_out + done, take) != 1)
        {
            d_internal_openssl_clear(ssl);

            return D_CRYPTO_STATUS_SYSTEM;
        }

        done += (size_t)take;
    }

    return D_CRYPTO_STATUS_OK;
}

/**
 * @brief Finds every function the provider uses.
 *
 * @param[in,out] _ssl  the library, open.
 *
 * Each is looked for alone; one that is missing stays null, and the
 * algorithms that need it are not offered.
 */
static void
d_internal_openssl_bind(
    struct dj_internal_openssl* _ssl
)
{
    void* lib = _ssl->library;

    (void)d_crypto_internal_library_symbol(lib, "OpenSSL_version",
                                           &_ssl->version,
                                           sizeof(_ssl->version));
    (void)d_crypto_internal_library_symbol(lib, "EVP_MD_CTX_new",
                                           &_ssl->md_ctx_new,
                                           sizeof(_ssl->md_ctx_new));
    (void)d_crypto_internal_library_symbol(lib, "EVP_MD_CTX_free",
                                           &_ssl->md_ctx_free,
                                           sizeof(_ssl->md_ctx_free));
    (void)d_crypto_internal_library_symbol(lib, "EVP_DigestInit_ex",
                                           &_ssl->digest_init,
                                           sizeof(_ssl->digest_init));
    (void)d_crypto_internal_library_symbol(lib, "EVP_DigestUpdate",
                                           &_ssl->digest_update,
                                           sizeof(_ssl->digest_update));
    (void)d_crypto_internal_library_symbol(lib, "EVP_DigestFinal_ex",
                                           &_ssl->digest_final,
                                           sizeof(_ssl->digest_final));
    (void)d_crypto_internal_library_symbol(lib, "EVP_sha256",
                                           &_ssl->sha256,
                                           sizeof(_ssl->sha256));
    (void)d_crypto_internal_library_symbol(lib, "EVP_sha512",
                                           &_ssl->sha512,
                                           sizeof(_ssl->sha512));
    (void)d_crypto_internal_library_symbol(lib,
                                           "EVP_PKEY_new_raw_public_key",
                                           &_ssl->pkey_public,
                                           sizeof(_ssl->pkey_public));
    (void)d_crypto_internal_library_symbol(lib,
                                           "EVP_PKEY_new_raw_private_key",
                                           &_ssl->pkey_private,
                                           sizeof(_ssl->pkey_private));
    (void)d_crypto_internal_library_symbol(lib,
                                           "EVP_PKEY_get_raw_public_key",
                                           &_ssl->pkey_get_public,
                                           sizeof(_ssl->pkey_get_public));
    (void)d_crypto_internal_library_symbol(lib, "EVP_PKEY_free",
                                           &_ssl->pkey_free,
                                           sizeof(_ssl->pkey_free));
    (void)d_crypto_internal_library_symbol(lib, "EVP_DigestSignInit",
                                           &_ssl->sign_init,
                                           sizeof(_ssl->sign_init));
    (void)d_crypto_internal_library_symbol(lib, "EVP_DigestSign",
                                           &_ssl->sign,
                                           sizeof(_ssl->sign));
    (void)d_crypto_internal_library_symbol(lib, "EVP_DigestVerifyInit",
                                           &_ssl->verify_init,
                                           sizeof(_ssl->verify_init));
    (void)d_crypto_internal_library_symbol(lib, "EVP_DigestVerify",
                                           &_ssl->verify,
                                           sizeof(_ssl->verify));
    (void)d_crypto_internal_library_symbol(lib, "RAND_bytes",
                                           &_ssl->rand_bytes,
                                           sizeof(_ssl->rand_bytes));
    (void)d_crypto_internal_library_symbol(lib, "ERR_clear_error",
                                           &_ssl->error_clear,
                                           sizeof(_ssl->error_clear));

    return;
}

/**
 * @brief Says which algorithms the functions found can serve.
 *
 * @param[in] _ssl  the library, bound.
 * @return a mask.
 */
static uint32_t
d_internal_openssl_algorithms(
    const struct dj_internal_openssl* _ssl
)
{
    uint32_t algorithms = 0;

    if ( (_ssl->md_ctx_new)     &&
         (_ssl->md_ctx_free)    &&
         (_ssl->digest_init)    &&
         (_ssl->digest_update)  &&
         (_ssl->digest_final) )
    {
        if (_ssl->sha256)
        {
            algorithms |= D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_SHA256);
        }

        if (_ssl->sha512)
        {
            algorithms |= D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_SHA512);
        }

        if ( (_ssl->pkey_public)      &&
             (_ssl->pkey_private)     &&
             (_ssl->pkey_get_public)  &&
             (_ssl->pkey_free)        &&
             (_ssl->sign_init)        &&
             (_ssl->sign)             &&
             (_ssl->verify_init)      &&
             (_ssl->verify) )
        {
            algorithms |= D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_ED25519);
        }
    }

    if (_ssl->rand_bytes)
    {
        algorithms |= D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_RANDOM);
    }

    return algorithms;
}

/*
d_crypto_internal_openssl_open
  The first of the platform's names that opens (env_crypto.h, 2.2.1), its
functions found, and a record made of what they can serve.
*/
int
d_crypto_internal_openssl_open(
    struct dj_crypto_provider* _provider
)
{
    static const char* const NAMES[] = { D_ENV_CRYPTO_OPENSSL_NAMES };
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

    struct dj_internal_openssl* ssl = (struct dj_internal_openssl*)calloc(
                                          1,
                                          sizeof(*ssl));

    if (!ssl)
    {
        d_crypto_internal_library_close(library);

        return D_CRYPTO_STATUS_SYSTEM;
    }

    ssl->library = library;
    d_internal_openssl_bind(ssl);

    const uint32_t algorithms = d_internal_openssl_algorithms(ssl);

    if (algorithms == 0)
    {
        d_crypto_internal_library_close(library);
        free(ssl);

        return D_CRYPTO_STATUS_UNSUPPORTED;
    }

    memset(_provider, 0, sizeof(*_provider));
    _provider->abi         = D_CRYPTO_PROVIDER_ABI;
    _provider->size        = (uint32_t)sizeof(*_provider);
    _provider->name        = "openssl";
    _provider->version     = ssl->version ? ssl->version(0) : NULL;
    _provider->algorithms  = algorithms;
    _provider->self        = ssl;
    _provider->hash_begin  = d_internal_openssl_hash_begin;
    _provider->hash_update = d_internal_openssl_hash_update;
    _provider->hash_finish = d_internal_openssl_hash_finish;
    _provider->hash_abort  = d_internal_openssl_hash_abort;
    _provider->sign_public = d_internal_openssl_sign_public;
    _provider->sign        = d_internal_openssl_sign;
    _provider->verify      = d_internal_openssl_verify;
    _provider->random      = d_internal_openssl_random;

    return D_CRYPTO_STATUS_OK;
}

/*
d_crypto_internal_openssl_close
  The library is closed and its functions forgotten.
*/
void
d_crypto_internal_openssl_close(
    struct dj_crypto_provider* _provider
)
{
    if ( (!_provider) ||
         (!_provider->self) )
    {
        return;
    }

    struct dj_internal_openssl* ssl =
        (struct dj_internal_openssl*)_provider->self;

    d_crypto_internal_library_close(ssl->library);
    d_crypto_wipe(ssl, sizeof(*ssl));
    free(ssl);
    _provider->self = NULL;

    return;
}

#else

/*
d_crypto_internal_openssl_open
  The build leaves OpenSSL out.
*/
int
d_crypto_internal_openssl_open(
    struct dj_crypto_provider* _provider
)
{
    (void)_provider;

    return D_CRYPTO_STATUS_UNSUPPORTED;
}

/*
d_crypto_internal_openssl_close
  Nothing was opened.
*/
void
d_crypto_internal_openssl_close(
    struct dj_crypto_provider* _provider
)
{
    (void)_provider;

    return;
}

#endif  // D_ENV_CRYPTO_HAS_OPENSSL
