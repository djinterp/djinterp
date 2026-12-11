/*******************************************************************************
* djinterp [crypto]                                                 crypto_cng.c
*
*   Windows CNG (bcrypt.dll) as a provider (crypto_internal.h, 2.3): SHA-256
* and SHA-512 through BCryptCreateHash, and random bytes through
* BCryptGenRandom with the system's preferred generator. CNG has no
* Ed25519, so a context finds that elsewhere.
*   The two hash algorithms are opened once, when the provider is opened,
* and each hash lets CNG allocate its own object (Windows 7 and later),
* whose handle the room keeps.
*
*
* path:      /src/djinterp/modules/crypto/c/crypto_cng.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.04
*******************************************************************************/
#include "./crypto_internal.h"  // corresponding header
// std
#include <stdlib.h>  // calloc, free
#include <string.h>  // memcpy, memset
// djinterp
#include "../../../../../inc/djinterp/modules/crypto/env/env_crypto.h"  // D_ENV_CRYPTO_HAS_CNG

#if D_ENV_CRYPTO_HAS_CNG
    // windows
    #include <windows.h>  // ULONG, NTSTATUS
    #include <bcrypt.h>   // BCrypt*
#endif

#if D_ENV_CRYPTO_HAS_CNG


// dj_internal_cng
//   type: the two open hash algorithms.
struct dj_internal_cng
{
    BCRYPT_ALG_HANDLE sha256;
    BCRYPT_ALG_HANDLE sha512;
};

/**
 * @brief Reads the hash handle a room keeps.
 *
 * @param[in] _state  the room.
 * @return the handle.
 */
static BCRYPT_HASH_HANDLE
d_internal_cng_handle(
    const void* _state
)
{
    BCRYPT_HASH_HANDLE handle = NULL;

    memcpy(&handle, _state, sizeof(handle));

    return handle;
}

/**
 * @brief Begins a hash: a new hash object of the algorithm.
 *
 * @param[in]  _self   the open algorithms.
 * @param[in]  _alg    the hash.
 * @param[out] _state  the room, which keeps the handle.
 * @return D_CRYPTO_STATUS_OK or D_CRYPTO_STATUS_SYSTEM.
 */
static int
d_internal_cng_hash_begin(
    void*    _self,
    uint32_t _alg,
    void*    _state
)
{
    struct dj_internal_cng* cng    = (struct dj_internal_cng*)_self;
    BCRYPT_HASH_HANDLE      handle = NULL;
    const NTSTATUS          status = BCryptCreateHash(
                                         (_alg == D_CRYPTO_ALG_SHA256)
                                             ? cng->sha256
                                             : cng->sha512,
                                         &handle,
                                         NULL,
                                         0,
                                         NULL,
                                         0,
                                         0);

    if (!BCRYPT_SUCCESS(status))
    {
        return D_CRYPTO_STATUS_SYSTEM;
    }

    memcpy(_state, &handle, sizeof(handle));

    return D_CRYPTO_STATUS_OK;
}

/**
 * @brief Adds data to a hash, a ULONG's worth at a time.
 *
 * @param[in]     _self   unused.
 * @param[in]     _alg    unused.
 * @param[in,out] _state  the room.
 * @param[in]     _data   the data.
 * @param[in]     _size   its length.
 * @return D_CRYPTO_STATUS_OK or D_CRYPTO_STATUS_SYSTEM.
 */
static int
d_internal_cng_hash_update(
    void*                _self,
    uint32_t             _alg,
    void*                _state,
    const unsigned char* _data,
    size_t               _size
)
{
    BCRYPT_HASH_HANDLE handle = d_internal_cng_handle(_state);
    size_t             done   = 0;

    (void)_self;
    (void)_alg;

    while (done < _size)
    {
        const size_t left = _size - done;
        const ULONG  take = (left > 0x7FFFFFFFu) ? 0x7FFFFFFFu : (ULONG)left;

        // CNG takes a PUCHAR, and does not write through it
        if (!BCRYPT_SUCCESS(BCryptHashData(handle,
                                           (PUCHAR)(_data + done),
                                           take,
                                           0)))
        {
            return D_CRYPTO_STATUS_SYSTEM;
        }

        done += (size_t)take;
    }

    return D_CRYPTO_STATUS_OK;
}

/**
 * @brief Finishes a hash and destroys its object.
 *
 * @param[in]     _self    unused.
 * @param[in]     _alg     the hash.
 * @param[in,out] _state   the room.
 * @param[out]    _digest  the digest's room.
 * @return D_CRYPTO_STATUS_OK or D_CRYPTO_STATUS_SYSTEM.
 */
static int
d_internal_cng_hash_finish(
    void*          _self,
    uint32_t       _alg,
    void*          _state,
    unsigned char* _digest
)
{
    BCRYPT_HASH_HANDLE handle = d_internal_cng_handle(_state);
    const NTSTATUS     status = BCryptFinishHash(
                                    handle,
                                    _digest,
                                    (ULONG)d_crypto_digest_size(_alg),
                                    0);

    (void)_self;
    (void)BCryptDestroyHash(handle);
    memset(_state, 0, sizeof(handle));

    return BCRYPT_SUCCESS(status) ? D_CRYPTO_STATUS_OK
                                  : D_CRYPTO_STATUS_SYSTEM;
}

/**
 * @brief Abandons a hash, destroying its object.
 *
 * @param[in]     _self   unused.
 * @param[in]     _alg    unused.
 * @param[in,out] _state  the room.
 */
static void
d_internal_cng_hash_abort(
    void*    _self,
    uint32_t _alg,
    void*    _state
)
{
    BCRYPT_HASH_HANDLE handle = d_internal_cng_handle(_state);

    (void)_self;
    (void)_alg;

    if (handle)
    {
        (void)BCryptDestroyHash(handle);
    }

    memset(_state, 0, sizeof(handle));

    return;
}

/**
 * @brief Gives random bytes from the system's preferred generator.
 *
 * @param[in]  _self  unused.
 * @param[out] _out   the buffer.
 * @param[in]  _size  its size.
 * @return D_CRYPTO_STATUS_OK or D_CRYPTO_STATUS_SYSTEM.
 */
static int
d_internal_cng_random(
    void*          _self,
    unsigned char* _out,
    size_t         _size
)
{
    (void)_self;

    return d_crypto_internal_os_random(_out, _size);
}

/*
d_crypto_internal_cng_open
  Both algorithms opened; a provider that opens neither offers random
bytes alone.
*/
int
d_crypto_internal_cng_open(
    struct dj_crypto_provider* _provider
)
{
    if (!_provider)
    {
        return D_CRYPTO_STATUS_INVALID;
    }

    struct dj_internal_cng* cng = (struct dj_internal_cng*)calloc(
                                      1,
                                      sizeof(*cng));
    uint32_t                algorithms = D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_RANDOM);

    if (!cng)
    {
        return D_CRYPTO_STATUS_SYSTEM;
    }

    if (BCRYPT_SUCCESS(BCryptOpenAlgorithmProvider(&cng->sha256,
                                                   BCRYPT_SHA256_ALGORITHM,
                                                   NULL,
                                                   0)))
    {
        algorithms |= D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_SHA256);
    }
    else
    {
        cng->sha256 = NULL;
    }

    if (BCRYPT_SUCCESS(BCryptOpenAlgorithmProvider(&cng->sha512,
                                                   BCRYPT_SHA512_ALGORITHM,
                                                   NULL,
                                                   0)))
    {
        algorithms |= D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_SHA512);
    }
    else
    {
        cng->sha512 = NULL;
    }

    memset(_provider, 0, sizeof(*_provider));
    _provider->abi         = D_CRYPTO_PROVIDER_ABI;
    _provider->size        = (uint32_t)sizeof(*_provider);
    _provider->name        = "cng";
    _provider->version     = "Windows CNG";
    _provider->algorithms  = algorithms;
    _provider->self        = cng;
    _provider->hash_begin  = d_internal_cng_hash_begin;
    _provider->hash_update = d_internal_cng_hash_update;
    _provider->hash_finish = d_internal_cng_hash_finish;
    _provider->hash_abort  = d_internal_cng_hash_abort;
    _provider->random      = d_internal_cng_random;

    return D_CRYPTO_STATUS_OK;
}

/*
d_crypto_internal_cng_close
  Each algorithm that opened is closed.
*/
void
d_crypto_internal_cng_close(
    struct dj_crypto_provider* _provider
)
{
    if ( (!_provider) ||
         (!_provider->self) )
    {
        return;
    }

    struct dj_internal_cng* cng = (struct dj_internal_cng*)_provider->self;

    if (cng->sha256)
    {
        (void)BCryptCloseAlgorithmProvider(cng->sha256, 0);
    }

    if (cng->sha512)
    {
        (void)BCryptCloseAlgorithmProvider(cng->sha512, 0);
    }

    free(cng);
    _provider->self = NULL;

    return;
}

#else

/*
d_crypto_internal_cng_open
  Not Windows, or the build leaves CNG out.
*/
int
d_crypto_internal_cng_open(
    struct dj_crypto_provider* _provider
)
{
    (void)_provider;

    return D_CRYPTO_STATUS_UNSUPPORTED;
}

/*
d_crypto_internal_cng_close
  Nothing was opened.
*/
void
d_crypto_internal_cng_close(
    struct dj_crypto_provider* _provider
)
{
    (void)_provider;

    return;
}

#endif  // D_ENV_CRYPTO_HAS_CNG
