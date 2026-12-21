/*******************************************************************************
* djinterp [crypto]                                             crypto_builtin.c
*
*   djinterp's own provider: sha2.h's hashes, ed25519.h's signatures and the
* operating system's random bytes, behind the provider record every other
* provider fills too (crypto_internal.h, 1.2); and the check a provider's
* record passes before a context takes it.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/crypto/c/crypto_builtin.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./crypto_internal.h"  // corresponding header
// std
#include <string.h>  // strlen
// djinterp
#include "../../../../../inc/djinterp/c/dversion.h"                // D_VERSION_STRING
#include "../../../../../inc/djinterp/modules/crypto/c/ed25519.h"  // Ed25519
#include "../../../../../inc/djinterp/modules/crypto/c/sha2.h"     // SHA-2
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


/**
 * @brief Begins a builtin hash in the caller's room.
 *
 * @param[in]  _self   unused.
 * @param[in]  _alg    the hash.
 * @param[out] _state  the room, a union dj_crypto_hash_room.
 * @return D_CRYPTO_STATUS_OK, or D_CRYPTO_STATUS_INVALID for a non-hash.
 */
static int
d_internal_builtin_hash_begin(
    void*    _self,
    uint32_t _alg,
    void*    _state
)
{
    union dj_crypto_hash_room* room = (union dj_crypto_hash_room*)_state;

    (void)_self;

    if (_alg == D_CRYPTO_ALG_SHA256)
    {
        d_crypto_sha256_init(&room->sha256);

        return D_CRYPTO_STATUS_OK;
    }

    if (_alg == D_CRYPTO_ALG_SHA512)
    {
        d_crypto_sha512_init(&room->sha512);

        return D_CRYPTO_STATUS_OK;
    }

    return D_CRYPTO_STATUS_INVALID;
}

/**
 * @brief Adds data to a builtin hash.
 *
 * @param[in]     _self   unused.
 * @param[in]     _alg    the hash.
 * @param[in,out] _state  the room.
 * @param[in]     _data   the data.
 * @param[in]     _size   its length.
 * @return D_CRYPTO_STATUS_OK, or D_CRYPTO_STATUS_INVALID for a non-hash.
 */
static int
d_internal_builtin_hash_update(
    void*                _self,
    uint32_t             _alg,
    void*                _state,
    const unsigned char* _data,
    size_t               _size
)
{
    union dj_crypto_hash_room* room = (union dj_crypto_hash_room*)_state;

    (void)_self;

    if (_alg == D_CRYPTO_ALG_SHA256)
    {
        d_crypto_sha256_update(&room->sha256, _data, _size);

        return D_CRYPTO_STATUS_OK;
    }

    if (_alg == D_CRYPTO_ALG_SHA512)
    {
        d_crypto_sha512_update(&room->sha512, _data, _size);

        return D_CRYPTO_STATUS_OK;
    }

    return D_CRYPTO_STATUS_INVALID;
}

/**
 * @brief Finishes a builtin hash.
 *
 * @param[in]     _self    unused.
 * @param[in]     _alg     the hash.
 * @param[in,out] _state   the room; wiped.
 * @param[out]    _digest  the digest's room.
 * @return D_CRYPTO_STATUS_OK, or D_CRYPTO_STATUS_INVALID for a non-hash.
 */
static int
d_internal_builtin_hash_finish(
    void*          _self,
    uint32_t       _alg,
    void*          _state,
    unsigned char* _digest
)
{
    union dj_crypto_hash_room* room = (union dj_crypto_hash_room*)_state;

    (void)_self;

    if (_alg == D_CRYPTO_ALG_SHA256)
    {
        d_crypto_sha256_final(&room->sha256, _digest);

        return D_CRYPTO_STATUS_OK;
    }

    if (_alg == D_CRYPTO_ALG_SHA512)
    {
        d_crypto_sha512_final(&room->sha512, _digest);

        return D_CRYPTO_STATUS_OK;
    }

    return D_CRYPTO_STATUS_INVALID;
}

/**
 * @brief Abandons a builtin hash: its state holds nothing to free.
 *
 * @param[in]     _self   unused.
 * @param[in]     _alg    unused.
 * @param[in,out] _state  the room; wiped.
 */
static void
d_internal_builtin_hash_abort(
    void*    _self,
    uint32_t _alg,
    void*    _state
)
{
    (void)_self;
    (void)_alg;
    d_crypto_wipe(_state, sizeof(union dj_crypto_hash_room));

    return;
}

/**
 * @brief Derives a public key with ed25519.h.
 *
 * @param[in]  _self        unused.
 * @param[in]  _alg         unused: always Ed25519.
 * @param[in]  _seed        the secret key.
 * @param[out] _public_key  its room.
 * @return as d_crypto_ed25519_public.
 */
static int
d_internal_builtin_sign_public(
    void*                _self,
    uint32_t             _alg,
    const unsigned char* _seed,
    unsigned char*       _public_key
)
{
    (void)_self;
    (void)_alg;

    return d_crypto_ed25519_public(_seed, _public_key);
}

/**
 * @brief Signs with ed25519.h.
 *
 * @param[in]  _self       unused.
 * @param[in]  _alg        unused: always Ed25519.
 * @param[in]  _seed       the secret key.
 * @param[in]  _message    the message.
 * @param[in]  _size       its length.
 * @param[out] _signature  its room.
 * @return as d_crypto_ed25519_sign.
 */
static int
d_internal_builtin_sign(
    void*                _self,
    uint32_t             _alg,
    const unsigned char* _seed,
    const unsigned char* _message,
    size_t               _size,
    unsigned char*       _signature
)
{
    (void)_self;
    (void)_alg;

    return d_crypto_ed25519_sign(_seed, _message, _size, _signature);
}

/**
 * @brief Verifies with ed25519.h.
 *
 * @param[in] _self        unused.
 * @param[in] _alg         unused: always Ed25519.
 * @param[in] _public_key  the public key.
 * @param[in] _message     the message.
 * @param[in] _size        its length.
 * @param[in] _signature   the signature.
 * @return as d_crypto_ed25519_verify.
 */
static int
d_internal_builtin_verify(
    void*                _self,
    uint32_t             _alg,
    const unsigned char* _public_key,
    const unsigned char* _message,
    size_t               _size,
    const unsigned char* _signature
)
{
    (void)_self;
    (void)_alg;

    return d_crypto_ed25519_verify(_public_key, _message, _size, _signature);
}

/**
 * @brief Gives the operating system's random bytes.
 *
 * @param[in]  _self  unused.
 * @param[out] _out   the buffer.
 * @param[in]  _size  its size.
 * @return as d_crypto_internal_os_random.
 */
static int
d_internal_builtin_random(
    void*          _self,
    unsigned char* _out,
    size_t         _size
)
{
    (void)_self;

    return d_crypto_internal_os_random(_out, _size);
}

/*
d_crypto_internal_builtin
  One static record, which no one writes.
*/
const struct dj_crypto_provider*
d_crypto_internal_builtin(void)
{
    static const struct dj_crypto_provider BUILTIN =
    {
        D_CRYPTO_PROVIDER_ABI,
        (uint32_t)sizeof(struct dj_crypto_provider),
        "builtin",
        "djinterp " D_VERSION_STRING,
        ( D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_SHA256)  |
          D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_SHA512)  |
          D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_ED25519) |
          D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_RANDOM) ),
        0,
        NULL,
        d_internal_builtin_hash_begin,
        d_internal_builtin_hash_update,
        d_internal_builtin_hash_finish,
        d_internal_builtin_hash_abort,
        d_internal_builtin_sign_public,
        d_internal_builtin_sign,
        d_internal_builtin_verify,
        d_internal_builtin_random
    };

    return &BUILTIN;
}

/*
d_crypto_internal_builtin_algorithms
  Random only where env_crypto.h found the platform a source.
*/
uint32_t
d_crypto_internal_builtin_algorithms(void)
{
    uint32_t algorithms = ( D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_SHA256) |
                            D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_SHA512) |
                            D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_ED25519) );

    if (D_ENV_CRYPTO_RANDOM != D_ENV_CRYPTO_RANDOM_NONE)
    {
        algorithms |= D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_RANDOM);
    }

    return algorithms;
}

/**
 * @brief Checks a provider's name: a lowercase word of 1 to 32 characters,
 *        letters, digits, '_' and '-'.
 *
 * @param[in] _name  the name.
 * @return true when it is one.
 */
static bool
d_internal_builtin_name_valid(
    const char* _name
)
{
    size_t i;

    if (!_name)
    {
        return false;
    }

    for (i = 0; _name[i] != '\0'; ++i)
    {
        const char c = _name[i];

        if ( (i >= 32) ||
             ( !( (c >= 'a') && (c <= 'z') )  &&
               !( (c >= '0') && (c <= '9') )  &&
               (c != '_')                     &&
               (c != '-') ) )
        {
            return false;
        }
    }

    return i > 0;
}

/*
d_crypto_internal_provider_valid
  The record's shape only; whether its answers are right is the self-tests'
question.
*/
bool
d_crypto_internal_provider_valid(
    const struct dj_crypto_provider* _provider
)
{
    const uint32_t all    = ( D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_SHA256)  |
                              D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_SHA512)  |
                              D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_ED25519) |
                              D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_RANDOM) );
    const uint32_t hashes = ( D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_SHA256) |
                              D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_SHA512) );

    if ( (!_provider)                                                     ||
         (_provider->abi != D_CRYPTO_PROVIDER_ABI)                        ||
         (_provider->size < (uint32_t)sizeof(struct dj_crypto_provider))  ||
         (!d_internal_builtin_name_valid(_provider->name))                ||
         (_provider->algorithms == 0)                                     ||
         ((_provider->algorithms & ~all) != 0) )
    {
        return false;
    }

    // a function for each operation of each algorithm offered
    if ( ((_provider->algorithms & hashes) != 0) &&
         ( (!_provider->hash_begin)   ||
           (!_provider->hash_update)  ||
           (!_provider->hash_finish)  ||
           (!_provider->hash_abort) ) )
    {
        return false;
    }

    if ( ((_provider->algorithms &
           D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_ED25519)) != 0) &&
         ( (!_provider->sign_public)  ||
           (!_provider->sign)         ||
           (!_provider->verify) ) )
    {
        return false;
    }

    if ( ((_provider->algorithms &
           D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_RANDOM)) != 0) &&
         (!_provider->random) )
    {
        return false;
    }

    return true;
}
