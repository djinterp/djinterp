/*******************************************************************************
* djinterp [crypto]                                        crypto_commoncrypto.c
*
*   Apple's CommonCrypto as a provider (crypto_internal.h, 2.3): SHA-256 and
* SHA-512 through CC_SHA256_* and CC_SHA512_*, and random bytes through
* CCRandomGenerateBytes. CommonCrypto is part of libSystem, so nothing is
* opened; it has no Ed25519, so a context finds that elsewhere.
*   Each call copies the hash's context out of the room into a local of
* CommonCrypto's own type and back, so that CommonCrypto never reads the
* room through a type it was not declared with.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/crypto/c/crypto_commoncrypto.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./crypto_internal.h"  // corresponding header
// std
#include <string.h>  // memcpy, memset
// djinterp
#include "../../../../../inc/djinterp/modules/crypto/env/env_crypto.h"  // D_ENV_CRYPTO_HAS_COMMONCRYPTO

#if D_ENV_CRYPTO_HAS_COMMONCRYPTO
    // apple
    #include <CommonCrypto/CommonDigest.h>  // CC_SHA256_*, CC_SHA512_*
    #include <CommonCrypto/CommonRandom.h>  // CCRandomGenerateBytes
#endif

#if D_ENV_CRYPTO_HAS_COMMONCRYPTO


D_STATIC_ASSERT(sizeof(CC_SHA512_CTX) <= D_CRYPTO_HASH_STATE_BYTES,
                "a hash state holds CommonCrypto's SHA-512 context");
D_STATIC_ASSERT(sizeof(CC_SHA256_CTX) <= D_CRYPTO_HASH_STATE_BYTES,
                "a hash state holds CommonCrypto's SHA-256 context");

/**
 * @brief Begins a hash.
 *
 * @param[in]  _self   unused.
 * @param[in]  _alg    the hash.
 * @param[out] _state  the room.
 * @return D_CRYPTO_STATUS_OK or D_CRYPTO_STATUS_SYSTEM.
 */
static int
d_internal_cc_hash_begin(
    void*    _self,
    uint32_t _alg,
    void*    _state
)
{
    (void)_self;

    if (_alg == D_CRYPTO_ALG_SHA256)
    {
        CC_SHA256_CTX context;

        if (CC_SHA256_Init(&context) != 1)
        {
            return D_CRYPTO_STATUS_SYSTEM;
        }

        memcpy(_state, &context, sizeof(context));
    }
    else
    {
        CC_SHA512_CTX context;

        if (CC_SHA512_Init(&context) != 1)
        {
            return D_CRYPTO_STATUS_SYSTEM;
        }

        memcpy(_state, &context, sizeof(context));
    }

    return D_CRYPTO_STATUS_OK;
}

/**
 * @brief Adds data to a hash, a CC_LONG's worth at a time.
 *
 * @param[in]     _self   unused.
 * @param[in]     _alg    the hash.
 * @param[in,out] _state  the room.
 * @param[in]     _data   the data.
 * @param[in]     _size   its length.
 * @return D_CRYPTO_STATUS_OK or D_CRYPTO_STATUS_SYSTEM.
 */
static int
d_internal_cc_hash_update(
    void*                _self,
    uint32_t             _alg,
    void*                _state,
    const unsigned char* _data,
    size_t               _size
)
{
    CC_SHA256_CTX small;
    CC_SHA512_CTX large;
    size_t        done   = 0;
    int           result = 1;

    (void)_self;
    memcpy(&small, _state, sizeof(small));
    memcpy(&large, _state, sizeof(large));

    while ( (done < _size) &&
            (result == 1) )
    {
        const size_t  left = _size - done;
        const CC_LONG take = (left > 0x7FFFFFFFu) ? 0x7FFFFFFFu
                                                  : (CC_LONG)left;

        result = (_alg == D_CRYPTO_ALG_SHA256)
                     ? CC_SHA256_Update(&small, _data + done, take)
                     : CC_SHA512_Update(&large, _data + done, take);
        done  += (size_t)take;
    }

    if (_alg == D_CRYPTO_ALG_SHA256)
    {
        memcpy(_state, &small, sizeof(small));
    }
    else
    {
        memcpy(_state, &large, sizeof(large));
    }

    d_crypto_wipe(&small, sizeof(small));
    d_crypto_wipe(&large, sizeof(large));

    return (result == 1) ? D_CRYPTO_STATUS_OK : D_CRYPTO_STATUS_SYSTEM;
}

/**
 * @brief Finishes a hash.
 *
 * @param[in]     _self    unused.
 * @param[in]     _alg     the hash.
 * @param[in,out] _state   the room; wiped.
 * @param[out]    _digest  the digest's room.
 * @return D_CRYPTO_STATUS_OK or D_CRYPTO_STATUS_SYSTEM.
 */
static int
d_internal_cc_hash_finish(
    void*          _self,
    uint32_t       _alg,
    void*          _state,
    unsigned char* _digest
)
{
    int result;

    (void)_self;

    if (_alg == D_CRYPTO_ALG_SHA256)
    {
        CC_SHA256_CTX context;

        memcpy(&context, _state, sizeof(context));
        result = CC_SHA256_Final(_digest, &context);
        d_crypto_wipe(&context, sizeof(context));
    }
    else
    {
        CC_SHA512_CTX context;

        memcpy(&context, _state, sizeof(context));
        result = CC_SHA512_Final(_digest, &context);
        d_crypto_wipe(&context, sizeof(context));
    }

    d_crypto_wipe(_state, D_CRYPTO_HASH_STATE_BYTES);

    return (result == 1) ? D_CRYPTO_STATUS_OK : D_CRYPTO_STATUS_SYSTEM;
}

/**
 * @brief Abandons a hash: its context holds nothing to free.
 *
 * @param[in]     _self   unused.
 * @param[in]     _alg    unused.
 * @param[in,out] _state  the room; wiped.
 */
static void
d_internal_cc_hash_abort(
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
 * @brief Gives random bytes from CCRandomGenerateBytes.
 *
 * @param[in]  _self  unused.
 * @param[out] _out   the buffer.
 * @param[in]  _size  its size.
 * @return D_CRYPTO_STATUS_OK or D_CRYPTO_STATUS_SYSTEM.
 */
static int
d_internal_cc_random(
    void*          _self,
    unsigned char* _out,
    size_t         _size
)
{
    (void)_self;

    return (CCRandomGenerateBytes(_out, _size) == kCCSuccess)
               ? D_CRYPTO_STATUS_OK
               : D_CRYPTO_STATUS_SYSTEM;
}

/*
d_crypto_internal_commoncrypto_open
  Nothing to open: a record over libSystem's functions.
*/
int
d_crypto_internal_commoncrypto_open(
    struct dj_crypto_provider* _provider
)
{
    if (!_provider)
    {
        return D_CRYPTO_STATUS_INVALID;
    }

    memset(_provider, 0, sizeof(*_provider));
    _provider->abi         = D_CRYPTO_PROVIDER_ABI;
    _provider->size        = (uint32_t)sizeof(*_provider);
    _provider->name        = "commoncrypto";
    _provider->version     = "Apple CommonCrypto";
    _provider->algorithms  = ( D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_SHA256) |
                               D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_SHA512) |
                               D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_RANDOM) );
    _provider->hash_begin  = d_internal_cc_hash_begin;
    _provider->hash_update = d_internal_cc_hash_update;
    _provider->hash_finish = d_internal_cc_hash_finish;
    _provider->hash_abort  = d_internal_cc_hash_abort;
    _provider->random      = d_internal_cc_random;

    return D_CRYPTO_STATUS_OK;
}

/*
d_crypto_internal_commoncrypto_close
  Nothing was opened.
*/
void
d_crypto_internal_commoncrypto_close(
    struct dj_crypto_provider* _provider
)
{
    (void)_provider;

    return;
}

#else

/*
d_crypto_internal_commoncrypto_open
  Not an Apple system, or the build leaves CommonCrypto out.
*/
int
d_crypto_internal_commoncrypto_open(
    struct dj_crypto_provider* _provider
)
{
    (void)_provider;

    return D_CRYPTO_STATUS_UNSUPPORTED;
}

/*
d_crypto_internal_commoncrypto_close
  Nothing was opened.
*/
void
d_crypto_internal_commoncrypto_close(
    struct dj_crypto_provider* _provider
)
{
    (void)_provider;

    return;
}


#endif  // D_ENV_CRYPTO_HAS_COMMONCRYPTO
