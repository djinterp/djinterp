/*******************************************************************************
* djinterp [crypto]                                                     crypto.c
*
*   The crypto module's interface (crypto.h, crypto_common.h): names, the
* context and its choice of providers, and every operation's dispatch to the
* provider that serves it. HMAC and HKDF are built here over any provider's
* hash; the checks every Ed25519 verification makes first are made here,
* with ed25519.h's code, whichever provider then verifies.
*
*
* path:      /src/djinterp/modules/crypto/c/crypto.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.04
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/crypto/c/crypto.h"  // corresponding header
// std
#include <string.h>  // memcpy, memset, strcmp
// djinterp
#include "../../../../../inc/djinterp/modules/crypto/c/ed25519.h"  // checks
#include "./crypto_internal.h"                                     // providers
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


D_STATIC_ASSERT(sizeof(struct dj_crypto_sha512) <= D_CRYPTO_HASH_STATE_BYTES,
                "a hash state holds djinterp's own SHA-512");

/*
d_crypto_status_name
  A switch over the codes of crypto_common.h, 2.1.
*/
const char*
d_crypto_status_name(
    int _status
)
{
    switch (_status)
    {
        case D_CRYPTO_STATUS_OK:
            return "ok";
        case D_CRYPTO_STATUS_INVALID:
            return "invalid argument";
        case D_CRYPTO_STATUS_UNSUPPORTED:
            return "unsupported";
        case D_CRYPTO_STATUS_BAD_SIGNATURE:
            return "bad signature";
        case D_CRYPTO_STATUS_BAD_KEY:
            return "bad key";
        case D_CRYPTO_STATUS_SIZE:
            return "wrong size";
        case D_CRYPTO_STATUS_SYSTEM:
            return "system failure";
        case D_CRYPTO_STATUS_SELFTEST:
            return "self-test failed";
        case D_CRYPTO_STATUS_STATE:
            return "wrong state";
        case D_CRYPTO_STATUS_FULL:
            return "no room";
        default:
            break;
    }

    return "unknown status";
}

/*
d_crypto_alg_name
  Indexed by identifier; index 0 is no algorithm.
*/
const char*
d_crypto_alg_name(
    uint32_t _alg
)
{
    static const char* const NAMES[D_CRYPTO_ALG_COUNT] =
    {
        NULL, "sha256", "sha512", "ed25519", "random"
    };

    if ( (_alg == D_CRYPTO_ALG_NONE) ||
         (_alg >= D_CRYPTO_ALG_COUNT) )
    {
        return NULL;
    }

    return NAMES[_alg];
}

/*
d_crypto_alg_from_name
  A linear search of d_crypto_alg_name's names.
*/
uint32_t
d_crypto_alg_from_name(
    const char* _name
)
{
    uint32_t alg;

    if (!_name)
    {
        return D_CRYPTO_ALG_NONE;
    }

    for (alg = 1; alg < D_CRYPTO_ALG_COUNT; ++alg)
    {
        if (strcmp(_name, d_crypto_alg_name(alg)) == 0)
        {
            return alg;
        }
    }

    return D_CRYPTO_ALG_NONE;
}

/*
d_crypto_digest_size
  The two hashes' digests.
*/
size_t
d_crypto_digest_size(
    uint32_t _alg
)
{
    if (_alg == D_CRYPTO_ALG_SHA256)
    {
        return D_CRYPTO_SHA256_BYTES;
    }

    if (_alg == D_CRYPTO_ALG_SHA512)
    {
        return D_CRYPTO_SHA512_BYTES;
    }

    return 0;
}

/*
d_crypto_block_size
  The two hashes' blocks.
*/
size_t
d_crypto_block_size(
    uint32_t _alg
)
{
    if (_alg == D_CRYPTO_ALG_SHA256)
    {
        return D_CRYPTO_SHA256_BLOCK_BYTES;
    }

    if (_alg == D_CRYPTO_ALG_SHA512)
    {
        return D_CRYPTO_SHA512_BLOCK_BYTES;
    }

    return 0;
}

/**
 * @brief Resolves D_CRYPTO_BACKEND_DEFAULT to the build's backend.
 *
 * @param[in] _backend  a backend identifier.
 * @return the backend it stands for.
 */
static uint32_t
d_internal_crypto_backend_resolve(
    uint32_t _backend
)
{
    if (_backend == D_CRYPTO_BACKEND_DEFAULT)
    {
        return (uint32_t)D_INTERNAL_CRYPTO_BACKEND;
    }

    return _backend;
}

/*
d_crypto_backend_name
  The default is named as the backend it stands for.
*/
const char*
d_crypto_backend_name(
    uint32_t _backend
)
{
    const uint32_t backend = d_internal_crypto_backend_resolve(_backend);

    if (backend == D_CRYPTO_BACKEND_BUILTIN)
    {
        return "builtin";
    }

    if (backend == D_CRYPTO_BACKEND_SYSTEM)
    {
        return "system";
    }

    if (backend == D_CRYPTO_BACKEND_AUTO)
    {
        return "auto";
    }

    return NULL;
}

/*
d_crypto_backend_parse
  Exact, lowercase names only: an option's value is a word, not a phrase.
*/
int
d_crypto_backend_parse(
    const char* _text,
    uint32_t*   _backend
)
{
    if ( (!_text) ||
         (!_backend) )
    {
        return D_CRYPTO_STATUS_INVALID;
    }

    if (strcmp(_text, "builtin") == 0)
    {
        *_backend = D_CRYPTO_BACKEND_BUILTIN;
    }
    else if (strcmp(_text, "system") == 0)
    {
        *_backend = D_CRYPTO_BACKEND_SYSTEM;
    }
    else if (strcmp(_text, "auto") == 0)
    {
        *_backend = D_CRYPTO_BACKEND_AUTO;
    }
    else if (strcmp(_text, "default") == 0)
    {
        *_backend = D_CRYPTO_BACKEND_DEFAULT;
    }
    else
    {
        return D_CRYPTO_STATUS_INVALID;
    }

    return D_CRYPTO_STATUS_OK;
}

/**
 * @brief Puts a provider into a context.
 *
 * @param[in,out] _crypto    the context, with room.
 * @param[in]     _provider  the record, copied.
 * @param[in]     _origin    where it came from.
 * @param[in]     _passed    the algorithms it passed.
 * @return its index.
 */
static uint32_t
d_internal_crypto_store(
    struct dj_crypto*                _crypto,
    const struct dj_crypto_provider* _provider,
    uint32_t                         _origin,
    uint32_t                         _passed
)
{
    const uint32_t index = _crypto->count;

    _crypto->providers[index] = *_provider;
    _crypto->origin[index]    = _origin;
    _crypto->passed[index]    = _passed;
    _crypto->count           += 1;

    return index;
}

/**
 * @brief Opens and self-tests every system tool the build allows, keeping
 *        those that pass something.
 *
 * @param[in,out] _crypto  the context.
 */
static void
d_internal_crypto_open_tools(
    struct dj_crypto* _crypto
)
{
    size_t                                count = 0;
    const struct dj_crypto_internal_tool* tools =
        d_crypto_internal_tools(&count);
    size_t                                i;

    for (i = 0; i < count; ++i)
    {
        struct dj_crypto_provider provider;

        // a tool the build left out, or no room for another
        if ( (!tools[i].compiled) ||
             (_crypto->count >= D_CRYPTO_PROVIDER_MAX) )
        {
            continue;
        }

        memset(&provider, 0, sizeof(provider));

        if (tools[i].open(&provider) != D_CRYPTO_STATUS_OK)
        {
            continue;
        }

        const uint32_t passed = d_crypto_internal_selftest(&provider,
                                                           provider.algorithms);

        // a tool present but wrong is never used
        if (passed == 0)
        {
            tools[i].close(&provider);

            continue;
        }

        (void)d_internal_crypto_store(_crypto,
                                      &provider,
                                      (uint32_t)(i + 1u),
                                      passed);
    }

    return;
}

/**
 * @brief Chooses, for each algorithm, the provider that serves it.
 *
 * @param[in,out] _crypto  the context, its providers in place.
 *
 * Under SYSTEM and AUTO the first system tool that passed an algorithm
 * serves it, the tools being in the table's order; AUTO then falls back to
 * djinterp's own. Randomness is the operating system's under every backend,
 * so where no tool offers it djinterp's own provider, which reads the
 * operating system's generator, serves it under SYSTEM too.
 */
static void
d_internal_crypto_choose(
    struct dj_crypto* _crypto
)
{
    uint32_t alg;

    for (alg = 1; alg < D_CRYPTO_ALG_COUNT; ++alg)
    {
        const uint32_t bit     = D_CRYPTO_ALG_BIT(alg);
        uint32_t       builtin = D_INTERNAL_CRYPTO_NONE;
        uint32_t       tool    = D_INTERNAL_CRYPTO_NONE;
        uint32_t       i;

        for (i = 0; i < _crypto->count; ++i)
        {
            if ((_crypto->passed[i] & bit) == 0)
            {
                continue;
            }

            if (_crypto->origin[i] == D_INTERNAL_CRYPTO_ORIGIN_BUILTIN)
            {
                builtin = i;
            }
            else if (tool == D_INTERNAL_CRYPTO_NONE)
            {
                tool = i;
            }
        }

        if (_crypto->backend == D_CRYPTO_BACKEND_BUILTIN)
        {
            _crypto->chosen[alg] = builtin;
        }
        else if ( (tool != D_INTERNAL_CRYPTO_NONE) ||
                  (_crypto->backend == D_CRYPTO_BACKEND_SYSTEM) )
        {
            _crypto->chosen[alg] = tool;
        }
        else
        {
            _crypto->chosen[alg] = builtin;
        }
    }

    // randomness falls back to the operating system's under SYSTEM too
    if (_crypto->chosen[D_CRYPTO_ALG_RANDOM] == D_INTERNAL_CRYPTO_NONE)
    {
        uint32_t i;

        for (i = 0; i < _crypto->count; ++i)
        {
            if ( (_crypto->origin[i] == D_INTERNAL_CRYPTO_ORIGIN_BUILTIN) &&
                 ((_crypto->passed[i] &
                   D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_RANDOM)) != 0) )
            {
                _crypto->chosen[D_CRYPTO_ALG_RANDOM] = i;
            }
        }
    }

    return;
}

/*
d_crypto_init
  djinterp's own provider goes in first under every backend, since it also
stands for the operating system's generator; the system tools follow under
SYSTEM and AUTO; then each algorithm is given its provider.
*/
int
d_crypto_init(
    struct dj_crypto* _crypto,
    uint32_t          _backend
)
{
    if (!_crypto)
    {
        return D_CRYPTO_STATUS_INVALID;
    }

    const uint32_t backend = d_internal_crypto_backend_resolve(_backend);
    uint32_t       alg;

    if ( (backend != D_CRYPTO_BACKEND_BUILTIN)  &&
         (backend != D_CRYPTO_BACKEND_SYSTEM)   &&
         (backend != D_CRYPTO_BACKEND_AUTO) )
    {
        return D_CRYPTO_STATUS_INVALID;
    }

    memset(_crypto, 0, sizeof(*_crypto));
    _crypto->size    = (uint32_t)sizeof(*_crypto);
    _crypto->backend = backend;
    _crypto->live    = 1;

    for (alg = 0; alg < D_CRYPTO_ALG_COUNT; ++alg)
    {
        _crypto->chosen[alg] = D_INTERNAL_CRYPTO_NONE;
    }

    (void)d_internal_crypto_store(_crypto,
                                  d_crypto_internal_builtin(),
                                  D_INTERNAL_CRYPTO_ORIGIN_BUILTIN,
                                  d_crypto_internal_builtin_algorithms());

    if (backend != D_CRYPTO_BACKEND_BUILTIN)
    {
        d_internal_crypto_open_tools(_crypto);
    }

    d_internal_crypto_choose(_crypto);

    return D_CRYPTO_STATUS_OK;
}

/*
d_crypto_add_provider
  The record is copied before it is tested, so that a record the caller
changes afterwards changes nothing here.
*/
int
d_crypto_add_provider(
    struct dj_crypto*                _crypto,
    const struct dj_crypto_provider* _provider,
    uint32_t*                        _passed
)
{
    if ( (!_crypto)        ||
         (!_crypto->live)  ||
         (!_provider)      ||
         (!d_crypto_internal_provider_valid(_provider)) )
    {
        return D_CRYPTO_STATUS_INVALID;
    }

    if (_crypto->count >= D_CRYPTO_PROVIDER_MAX)
    {
        return D_CRYPTO_STATUS_FULL;
    }

    struct dj_crypto_provider copy = *_provider;

    copy.size = (uint32_t)sizeof(copy);

    const uint32_t passed = d_crypto_internal_selftest(&copy, copy.algorithms);
    uint32_t       alg;

    if (_passed)
    {
        *_passed = passed;
    }

    if (passed == 0)
    {
        return D_CRYPTO_STATUS_SELFTEST;
    }

    const uint32_t index =
        d_internal_crypto_store(_crypto, &copy,
                                D_INTERNAL_CRYPTO_ORIGIN_CUSTOM, passed);

    // a program's own provider serves what it passed, ahead of the others
    for (alg = 1; alg < D_CRYPTO_ALG_COUNT; ++alg)
    {
        if ((passed & D_CRYPTO_ALG_BIT(alg)) != 0)
        {
            _crypto->chosen[alg] = index;
        }
    }

    return D_CRYPTO_STATUS_OK;
}

/*
d_crypto_fini
  Each system tool is closed by the entry that opened it; a program's own
providers are the program's to free.
*/
void
d_crypto_fini(
    struct dj_crypto* _crypto
)
{
    if ( (!_crypto) ||
         (!_crypto->live) )
    {
        return;
    }

    size_t                                count = 0;
    const struct dj_crypto_internal_tool* tools =
        d_crypto_internal_tools(&count);
    uint32_t                              i;

    for (i = 0; i < _crypto->count; ++i)
    {
        const uint32_t origin = _crypto->origin[i];

        if ( (origin != D_INTERNAL_CRYPTO_ORIGIN_BUILTIN)  &&
             (origin != D_INTERNAL_CRYPTO_ORIGIN_CUSTOM)   &&
             (origin <= count) )
        {
            tools[origin - 1u].close(&_crypto->providers[i]);
        }
    }

    d_crypto_wipe(_crypto, sizeof(*_crypto));

    return;
}

/**
 * @brief Finds the provider that serves an algorithm.
 *
 * @param[in] _crypto  the context, or NULL for djinterp's own.
 * @param[in] _alg     the algorithm.
 * @return the provider, or NULL where none serves it.
 */
static const struct dj_crypto_provider*
d_internal_crypto_pick(
    const struct dj_crypto* _crypto,
    uint32_t                _alg
)
{
    if ( (_alg == D_CRYPTO_ALG_NONE) ||
         (_alg >= D_CRYPTO_ALG_COUNT) )
    {
        return NULL;
    }

    if (!_crypto)
    {
        if ((d_crypto_internal_builtin_algorithms() &
             D_CRYPTO_ALG_BIT(_alg)) == 0)
        {
            return NULL;
        }

        return d_crypto_internal_builtin();
    }

    if ( (!_crypto->live) ||
         (_crypto->chosen[_alg] >= _crypto->count) )
    {
        return NULL;
    }

    return &_crypto->providers[_crypto->chosen[_alg]];
}

/*
d_crypto_supports
  Whether d_internal_crypto_pick finds one.
*/
bool
d_crypto_supports(
    const struct dj_crypto* _crypto,
    uint32_t                _alg
)
{
    return d_internal_crypto_pick(_crypto, _alg) != NULL;
}

/*
d_crypto_provider_name
  The provider's own name.
*/
const char*
d_crypto_provider_name(
    const struct dj_crypto* _crypto,
    uint32_t                _alg
)
{
    const struct dj_crypto_provider* provider = d_internal_crypto_pick(_crypto,
                                                                       _alg);

    return provider ? provider->name : NULL;
}

/*
d_crypto_hash_begin
  The state remembers its provider, so that update and finish need no
context.
*/
int
d_crypto_hash_begin(
    const struct dj_crypto* _crypto,
    struct dj_crypto_hash*  _hash,
    uint32_t                _alg
)
{
    if ( (!_hash) ||
         (d_crypto_digest_size(_alg) == 0) )
    {
        return D_CRYPTO_STATUS_INVALID;
    }

    memset(_hash, 0, sizeof(*_hash));

    const struct dj_crypto_provider* provider = d_internal_crypto_pick(_crypto,
                                                                       _alg);

    if (!provider)
    {
        return D_CRYPTO_STATUS_UNSUPPORTED;
    }

    const int status = provider->hash_begin(provider->self,
                                            _alg,
                                            &_hash->room);

    if (status != D_CRYPTO_STATUS_OK)
    {
        d_crypto_wipe(_hash, sizeof(*_hash));

        return status;
    }

    _hash->provider = provider;
    _hash->alg      = _alg;
    _hash->live     = 1;

    return D_CRYPTO_STATUS_OK;
}

/*
d_crypto_hash_update
  A provider that fails abandons the state, so that a caller who misses the
failure cannot finish it into a digest of part of the data.
*/
int
d_crypto_hash_update(
    struct dj_crypto_hash* _hash,
    const void*            _data,
    size_t                 _size
)
{
    if ( (!_hash) ||
         (!_hash->live) )
    {
        return D_CRYPTO_STATUS_STATE;
    }

    if ( (!_data) &&
         (_size > 0) )
    {
        d_crypto_hash_abort(_hash);

        return D_CRYPTO_STATUS_INVALID;
    }

    if (_size == 0)
    {
        return D_CRYPTO_STATUS_OK;
    }

    const int status = _hash->provider->hash_update(_hash->provider->self,
                                                    _hash->alg,
                                                    &_hash->room,
                                                    (const unsigned char*)_data,
                                                    _size);

    if (status != D_CRYPTO_STATUS_OK)
    {
        d_crypto_hash_abort(_hash);
    }

    return status;
}

/*
d_crypto_hash_finish
  Room too small abandons the state rather than leaving it live, so that
every path out of finish leaves it ended.
*/
int
d_crypto_hash_finish(
    struct dj_crypto_hash* _hash,
    unsigned char*         _digest,
    size_t                 _capacity
)
{
    if ( (!_hash) ||
         (!_hash->live) )
    {
        return D_CRYPTO_STATUS_STATE;
    }

    if ( (!_digest) ||
         (_capacity < d_crypto_digest_size(_hash->alg)) )
    {
        d_crypto_hash_abort(_hash);

        return (!_digest) ? D_CRYPTO_STATUS_INVALID : D_CRYPTO_STATUS_SIZE;
    }

    const int status = _hash->provider->hash_finish(_hash->provider->self,
                                                    _hash->alg,
                                                    &_hash->room,
                                                    _digest);

    if (status != D_CRYPTO_STATUS_OK)
    {
        d_crypto_wipe(_digest, d_crypto_digest_size(_hash->alg));
    }

    d_crypto_wipe(_hash, sizeof(*_hash));

    return status;
}

/*
d_crypto_hash_abort
  The provider frees what it holds, then the state is wiped.
*/
void
d_crypto_hash_abort(
    struct dj_crypto_hash* _hash
)
{
    if (!_hash)
    {
        return;
    }

    if ( (_hash->live) &&
         (_hash->provider) )
    {
        _hash->provider->hash_abort(_hash->provider->self,
                                    _hash->alg,
                                    &_hash->room);
    }

    d_crypto_wipe(_hash, sizeof(*_hash));

    return;
}

/*
d_crypto_hash
  begin, update and finish.
*/
int
d_crypto_hash(
    const struct dj_crypto* _crypto,
    uint32_t                _alg,
    const void*             _data,
    size_t                  _size,
    unsigned char*          _digest,
    size_t                  _capacity
)
{
    struct dj_crypto_hash hash;
    int                   status = d_crypto_hash_begin(_crypto, &hash, _alg);

    if (status != D_CRYPTO_STATUS_OK)
    {
        return status;
    }

    status = d_crypto_hash_update(&hash, _data, _size);

    if (status != D_CRYPTO_STATUS_OK)
    {
        return status;
    }

    return d_crypto_hash_finish(&hash, _digest, _capacity);
}

/*
d_crypto_mac_begin
  RFC 2104: a key longer than a block is hashed first; the key, padded with
zeros to a block, is XORed with 0x36 for the inner hash and 0x5c for the
outer, which is kept until finish.
*/
int
d_crypto_mac_begin(
    const struct dj_crypto* _crypto,
    struct dj_crypto_mac*   _mac,
    uint32_t                _alg,
    const void*             _key,
    size_t                  _key_size
)
{
    if ( (!_mac)                           ||
         (d_crypto_block_size(_alg) == 0)  ||
         ( (!_key) &&
           (_key_size > 0) ) )
    {
        return D_CRYPTO_STATUS_INVALID;
    }

    const size_t  block = d_crypto_block_size(_alg);
    unsigned char key[D_CRYPTO_BLOCK_MAX];
    unsigned char inner[D_CRYPTO_BLOCK_MAX];
    size_t        i;
    int           status;

    memset(_mac, 0, sizeof(*_mac));
    memset(key, 0, sizeof(key));

    // a key longer than a block is its hash
    if (_key_size > block)
    {
        status = d_crypto_hash(_crypto, _alg, _key, _key_size, key,
                               sizeof(key));

        if (status != D_CRYPTO_STATUS_OK)
        {
            d_crypto_wipe(key, sizeof(key));

            return status;
        }
    }
    else if (_key_size > 0)
    {
        memcpy(key, _key, _key_size);
    }

    for (i = 0; i < block; ++i)
    {
        inner[i]       = (unsigned char)(key[i] ^ 0x36u);
        _mac->outer[i] = (unsigned char)(key[i] ^ 0x5Cu);
    }

    status = d_crypto_hash_begin(_crypto, &_mac->hash, _alg);

    if (status == D_CRYPTO_STATUS_OK)
    {
        status = d_crypto_hash_update(&_mac->hash, inner, block);
    }

    d_crypto_wipe(key, sizeof(key));
    d_crypto_wipe(inner, sizeof(inner));

    if (status != D_CRYPTO_STATUS_OK)
    {
        d_crypto_wipe(_mac, sizeof(*_mac));

        return status;
    }

    _mac->crypto = _crypto;
    _mac->alg    = _alg;
    _mac->live   = 1;

    return D_CRYPTO_STATUS_OK;
}

/*
d_crypto_mac_update
  The inner hash takes the data.
*/
int
d_crypto_mac_update(
    struct dj_crypto_mac* _mac,
    const void*           _data,
    size_t                _size
)
{
    if ( (!_mac) ||
         (!_mac->live) )
    {
        return D_CRYPTO_STATUS_STATE;
    }

    const int status = d_crypto_hash_update(&_mac->hash, _data, _size);

    if (status != D_CRYPTO_STATUS_OK)
    {
        d_crypto_mac_abort(_mac);
    }

    return status;
}

/*
d_crypto_mac_finish
  The tag is the outer hash of the padded key and the inner digest.
*/
int
d_crypto_mac_finish(
    struct dj_crypto_mac* _mac,
    unsigned char*        _tag,
    size_t                _capacity
)
{
    if ( (!_mac) ||
         (!_mac->live) )
    {
        return D_CRYPTO_STATUS_STATE;
    }

    const size_t          digest_size = d_crypto_digest_size(_mac->alg);
    const size_t          block       = d_crypto_block_size(_mac->alg);
    unsigned char         digest[D_CRYPTO_DIGEST_MAX];
    struct dj_crypto_hash outer;

    if ( (!_tag) ||
         (_capacity < digest_size) )
    {
        d_crypto_mac_abort(_mac);

        return (!_tag) ? D_CRYPTO_STATUS_INVALID : D_CRYPTO_STATUS_SIZE;
    }

    int status = d_crypto_hash_finish(&_mac->hash, digest, sizeof(digest));

    if (status == D_CRYPTO_STATUS_OK)
    {
        status = d_crypto_hash_begin(_mac->crypto, &outer, _mac->alg);

        if (status == D_CRYPTO_STATUS_OK)
        {
            status = d_crypto_hash_update(&outer, _mac->outer, block);
        }

        if (status == D_CRYPTO_STATUS_OK)
        {
            status = d_crypto_hash_update(&outer, digest, digest_size);
        }

        if (status == D_CRYPTO_STATUS_OK)
        {
            status = d_crypto_hash_finish(&outer, _tag, _capacity);
        }
    }

    d_crypto_wipe(digest, sizeof(digest));
    d_crypto_wipe(_mac, sizeof(*_mac));

    return status;
}

/*
d_crypto_mac_abort
  The inner hash is abandoned and the padded key wiped.
*/
void
d_crypto_mac_abort(
    struct dj_crypto_mac* _mac
)
{
    if (!_mac)
    {
        return;
    }

    d_crypto_hash_abort(&_mac->hash);
    d_crypto_wipe(_mac, sizeof(*_mac));

    return;
}

/*
d_crypto_mac
  begin, update and finish.
*/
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
)
{
    struct dj_crypto_mac mac;
    int                  status = d_crypto_mac_begin(_crypto,
                                                     &mac,
                                                     _alg,
                                                     _key,
                                                     _key_size);

    if (status != D_CRYPTO_STATUS_OK)
    {
        return status;
    }

    status = d_crypto_mac_update(&mac, _data, _size);

    if (status != D_CRYPTO_STATUS_OK)
    {
        return status;
    }

    return d_crypto_mac_finish(&mac, _tag, _capacity);
}

/*
d_crypto_mac_verify
  The tag is computed in full and its first _tag_size bytes compared in
constant time.
*/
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
)
{
    if (!_tag)
    {
        return D_CRYPTO_STATUS_INVALID;
    }

    if ( (_tag_size < D_CRYPTO_MAC_TAG_MIN) ||
         (_tag_size > d_crypto_digest_size(_alg)) )
    {
        return D_CRYPTO_STATUS_SIZE;
    }

    unsigned char expected[D_CRYPTO_DIGEST_MAX];
    int           status = d_crypto_mac(_crypto,
                                        _alg,
                                        _key,
                                        _key_size,
                                        _data,
                                        _size,
                                        expected,
                                        sizeof(expected));

    if ( (status == D_CRYPTO_STATUS_OK) &&
         (!d_crypto_equal(expected, _tag, _tag_size)) )
    {
        status = D_CRYPTO_STATUS_BAD_SIGNATURE;
    }

    d_crypto_wipe(expected, sizeof(expected));

    return status;
}

/*
d_crypto_hkdf_extract
  PRK = HMAC(salt, IKM), with a missing salt a digest's worth of zeros.
*/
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
)
{
    static const unsigned char ZEROS[D_CRYPTO_DIGEST_MAX] = { 0 };

    if ( (!_salt) ||
         (_salt_size == 0) )
    {
        _salt      = ZEROS;
        _salt_size = d_crypto_digest_size(_alg);
    }

    return d_crypto_mac(_crypto,
                        _alg,
                        _salt,
                        _salt_size,
                        _ikm,
                        _ikm_size,
                        _prk,
                        _capacity);
}

/*
d_crypto_hkdf_expand
  T(i) = HMAC(PRK, T(i - 1) || info || i), for i from 1, until there are
enough bytes; the counter is one byte, so at most 255 blocks.
*/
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
)
{
    const size_t digest_size = d_crypto_digest_size(_alg);

    if ( (digest_size == 0)  ||
         (!_prk)             ||
         (!_out)             ||
         ( (!_info) &&
           (_info_size > 0) ) )
    {
        return D_CRYPTO_STATUS_INVALID;
    }

    if ( (_prk_size < digest_size) ||
         (_out_size > (255u * digest_size)) )
    {
        return D_CRYPTO_STATUS_SIZE;
    }

    unsigned char block[D_CRYPTO_DIGEST_MAX];
    size_t        previous = 0;
    size_t        done     = 0;
    unsigned      counter  = 1;
    int           status   = D_CRYPTO_STATUS_OK;

    while ( (done < _out_size) &&
            (status == D_CRYPTO_STATUS_OK) )
    {
        struct dj_crypto_mac mac;
        const unsigned char  index = (unsigned char)counter;

        status = d_crypto_mac_begin(_crypto, &mac, _alg, _prk, _prk_size);

        if (status == D_CRYPTO_STATUS_OK)
        {
            status = d_crypto_mac_update(&mac, block, previous);
        }

        if (status == D_CRYPTO_STATUS_OK)
        {
            status = d_crypto_mac_update(&mac, _info, _info_size);
        }

        if (status == D_CRYPTO_STATUS_OK)
        {
            status = d_crypto_mac_update(&mac, &index, 1);
        }

        if (status == D_CRYPTO_STATUS_OK)
        {
            status = d_crypto_mac_finish(&mac, block, sizeof(block));
        }

        if (status == D_CRYPTO_STATUS_OK)
        {
            const size_t take = ((_out_size - done) < digest_size)
                                    ? (_out_size - done)
                                    : digest_size;

            memcpy(_out + done, block, take);
            done     += take;
            previous  = digest_size;
            counter  += 1;
        }
    }

    d_crypto_wipe(block, sizeof(block));

    if (status != D_CRYPTO_STATUS_OK)
    {
        d_crypto_wipe(_out, _out_size);
    }

    return status;
}

/*
d_crypto_hkdf
  extract, then expand; the pseudorandom key is wiped between them.
*/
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
)
{
    unsigned char prk[D_CRYPTO_DIGEST_MAX];
    int           status = d_crypto_hkdf_extract(_crypto,
                                                 _alg,
                                                 _salt,
                                                 _salt_size,
                                                 _ikm,
                                                 _ikm_size,
                                                 prk,
                                                 sizeof(prk));

    if (status == D_CRYPTO_STATUS_OK)
    {
        status = d_crypto_hkdf_expand(_crypto,
                                      _alg,
                                      prk,
                                      d_crypto_digest_size(_alg),
                                      _info,
                                      _info_size,
                                      _out,
                                      _out_size);
    }

    d_crypto_wipe(prk, sizeof(prk));

    return status;
}

/*
d_crypto_sign_public
  Sizes first, then the provider.
*/
int
d_crypto_sign_public(
    const struct dj_crypto* _crypto,
    uint32_t                _alg,
    const unsigned char*    _seed,
    size_t                  _seed_size,
    unsigned char*          _public_key,
    size_t                  _capacity
)
{
    if ( (_alg != D_CRYPTO_ALG_ED25519)  ||
         (!_seed)                        ||
         (!_public_key) )
    {
        return D_CRYPTO_STATUS_INVALID;
    }

    if ( (_seed_size != D_CRYPTO_ED25519_SEED_BYTES) ||
         (_capacity < D_CRYPTO_ED25519_PUBLIC_BYTES) )
    {
        return D_CRYPTO_STATUS_SIZE;
    }

    const struct dj_crypto_provider* provider = d_internal_crypto_pick(_crypto,
                                                                       _alg);

    if (!provider)
    {
        return D_CRYPTO_STATUS_UNSUPPORTED;
    }

    return provider->sign_public(provider->self, _alg, _seed, _public_key);
}

/*
d_crypto_keypair
  Random bytes become the seed; on any failure the seed is wiped, so no
partial secret is left behind.
*/
int
d_crypto_keypair(
    const struct dj_crypto* _crypto,
    uint32_t                _alg,
    unsigned char*          _seed,
    size_t                  _seed_capacity,
    unsigned char*          _public_key,
    size_t                  _public_capacity
)
{
    if ( (_alg != D_CRYPTO_ALG_ED25519)  ||
         (!_seed)                        ||
         (!_public_key) )
    {
        return D_CRYPTO_STATUS_INVALID;
    }

    if ( (_seed_capacity < D_CRYPTO_ED25519_SEED_BYTES) ||
         (_public_capacity < D_CRYPTO_ED25519_PUBLIC_BYTES) )
    {
        return D_CRYPTO_STATUS_SIZE;
    }

    int status = d_crypto_random(_crypto, _seed, D_CRYPTO_ED25519_SEED_BYTES);

    if (status == D_CRYPTO_STATUS_OK)
    {
        status = d_crypto_sign_public(_crypto,
                                      _alg,
                                      _seed,
                                      D_CRYPTO_ED25519_SEED_BYTES,
                                      _public_key,
                                      _public_capacity);
    }

    if (status != D_CRYPTO_STATUS_OK)
    {
        d_crypto_wipe(_seed, _seed_capacity);
    }

    return status;
}

/*
d_crypto_sign
  Sizes first, then the provider; a message of no bytes may be NULL, and is
then passed as an empty string, which no provider should have to handle.
*/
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
)
{
    if ( (_alg != D_CRYPTO_ALG_ED25519)  ||
         (!_seed)                        ||
         (!_signature)                   ||
         ( (!_message) &&
           (_size > 0) ) )
    {
        return D_CRYPTO_STATUS_INVALID;
    }

    if ( (_seed_size != D_CRYPTO_ED25519_SEED_BYTES) ||
         (_capacity < D_CRYPTO_ED25519_SIGNATURE_BYTES) )
    {
        return D_CRYPTO_STATUS_SIZE;
    }

    const struct dj_crypto_provider* provider = d_internal_crypto_pick(_crypto,
                                                                       _alg);

    if (!provider)
    {
        return D_CRYPTO_STATUS_UNSUPPORTED;
    }

    const unsigned char* message = _message ? (const unsigned char*)_message
                                            : (const unsigned char*)"";
    const int            status  = provider->sign(provider->self,
                                                  _alg,
                                                  _seed,
                                                  message,
                                                  _size,
                                                  _signature);

    if (status != D_CRYPTO_STATUS_OK)
    {
        d_crypto_wipe(_signature, D_CRYPTO_ED25519_SIGNATURE_BYTES);

        return status;
    }

    if (_written)
    {
        *_written = D_CRYPTO_ED25519_SIGNATURE_BYTES;
    }

    return D_CRYPTO_STATUS_OK;
}

/*
d_crypto_verify
  The signature's length, its S, and the public key are checked here, with
djinterp's own code, before any provider sees them; the provider's answer
then counts only when it is exactly D_CRYPTO_STATUS_OK.
*/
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
)
{
    if ( (_alg != D_CRYPTO_ALG_ED25519)  ||
         (!_public_key)                  ||
         (!_signature)                   ||
         ( (!_message) &&
           (_size > 0) ) )
    {
        return D_CRYPTO_STATUS_INVALID;
    }

    if (_public_size != D_CRYPTO_ED25519_PUBLIC_BYTES)
    {
        return D_CRYPTO_STATUS_BAD_KEY;
    }

    if ( (_signature_size != D_CRYPTO_ED25519_SIGNATURE_BYTES) ||
         (d_crypto_ed25519_check_signature(_signature) !=
          D_CRYPTO_STATUS_OK) )
    {
        return D_CRYPTO_STATUS_BAD_SIGNATURE;
    }

    if (d_crypto_ed25519_check_public(_public_key) != D_CRYPTO_STATUS_OK)
    {
        return D_CRYPTO_STATUS_BAD_KEY;
    }

    const struct dj_crypto_provider* provider = d_internal_crypto_pick(_crypto,
                                                                       _alg);

    if (!provider)
    {
        return D_CRYPTO_STATUS_UNSUPPORTED;
    }

    const unsigned char* message = _message ? (const unsigned char*)_message
                                            : (const unsigned char*)"";
    const int            status  = provider->verify(provider->self,
                                                    _alg,
                                                    _public_key,
                                                    message,
                                                    _size,
                                                    _signature);

    if (status == D_CRYPTO_STATUS_OK)
    {
        return D_CRYPTO_STATUS_OK;
    }

    // whatever else a provider says, the signature did not verify
    return (status == D_CRYPTO_STATUS_BAD_KEY) ? D_CRYPTO_STATUS_BAD_KEY
                                               : D_CRYPTO_STATUS_BAD_SIGNATURE;
}

/*
d_crypto_random
  A source that fails leaves nothing behind: the buffer is zeroed.
*/
int
d_crypto_random(
    const struct dj_crypto* _crypto,
    unsigned char*          _out,
    size_t                  _size
)
{
    if ( (!_out) &&
         (_size > 0) )
    {
        return D_CRYPTO_STATUS_INVALID;
    }

    if (_size == 0)
    {
        return D_CRYPTO_STATUS_OK;
    }

    const struct dj_crypto_provider* provider = d_internal_crypto_pick(
                                                    _crypto,
                                                    D_CRYPTO_ALG_RANDOM);

    if (!provider)
    {
        memset(_out, 0, _size);

        return D_CRYPTO_STATUS_UNSUPPORTED;
    }

    const int status = provider->random(provider->self, _out, _size);

    if (status != D_CRYPTO_STATUS_OK)
    {
        d_crypto_wipe(_out, _size);
    }

    return status;
}

/*
d_crypto_equal
  Every byte is read and every difference ORed in; the answer is made from
the accumulation only at the end.
*/
int
d_crypto_equal(
    const void* _a,
    const void* _b,
    size_t      _size
)
{
    if (_size == 0)
    {
        return 1;
    }

    if ( (!_a) ||
         (!_b) )
    {
        return 0;
    }

    const volatile unsigned char* a =
        (const volatile unsigned char*)_a;
    const volatile unsigned char* b =
        (const volatile unsigned char*)_b;
    unsigned                      difference = 0;
    size_t                        i;

    for (i = 0; i < _size; ++i)
    {
        difference |= (unsigned)(a[i] ^ b[i]);
    }

    return (int)(1u & ((difference - 1u) >> 8));
}

/*
d_crypto_wipe
  Stores through a volatile pointer, which the compiler must perform even
when the memory is never read again.
*/
void
d_crypto_wipe(
    void*  _p,
    size_t _size
)
{
    volatile unsigned char* p = (volatile unsigned char*)_p;
    size_t                  i;

    if (!_p)
    {
        return;
    }

    for (i = 0; i < _size; ++i)
    {
        p[i] = 0;
    }

    return;
}

/*
d_crypto_hex_encode
  Lowercase digits from a table.
*/
int
d_crypto_hex_encode(
    const unsigned char* _in,
    size_t               _size,
    char*                _out,
    size_t               _capacity
)
{
    static const char DIGITS[] = "0123456789abcdef";

    if ( (!_out) ||
         ( (!_in) &&
           (_size > 0) ) )
    {
        return D_CRYPTO_STATUS_INVALID;
    }

    if ( (_capacity == 0) ||
         (_size > ((_capacity - 1u) / 2u)) )
    {
        return D_CRYPTO_STATUS_SIZE;
    }

    size_t i;

    for (i = 0; i < _size; ++i)
    {
        _out[2u * i]        = DIGITS[(_in[i] >> 4) & 0x0Fu];
        _out[(2u * i) + 1u] = DIGITS[_in[i] & 0x0Fu];
    }

    _out[2u * _size] = '\0';

    return D_CRYPTO_STATUS_OK;
}

/**
 * @brief Gives a hexadecimal digit's value.
 *
 * @param[in] _c  the character.
 * @return 0 to 15, or -1 for a character that is not a digit.
 */
static int
d_internal_crypto_hex_digit(
    char _c
)
{
    if ( (_c >= '0') &&
         (_c <= '9') )
    {
        return _c - '0';
    }

    if ( (_c >= 'a') &&
         (_c <= 'f') )
    {
        return (_c - 'a') + 10;
    }

    if ( (_c >= 'A') &&
         (_c <= 'F') )
    {
        return (_c - 'A') + 10;
    }

    return -1;
}

/*
d_crypto_hex_decode
  All or nothing: a bad digit anywhere zeroes what was written.
*/
int
d_crypto_hex_decode(
    const char*    _text,
    size_t         _length,
    unsigned char* _out,
    size_t         _size
)
{
    if ( (!_out) ||
         (_size > (((size_t)-1) / 2u)) )
    {
        return D_CRYPTO_STATUS_INVALID;
    }

    // a caller that ignores the status reads zeros, never stale bytes
    if ( (!_text) ||
         (_length != (2u * _size)) )
    {
        memset(_out, 0, _size);

        return D_CRYPTO_STATUS_INVALID;
    }

    size_t i;

    for (i = 0; i < _size; ++i)
    {
        const int high = d_internal_crypto_hex_digit(_text[2u * i]);
        const int low  = d_internal_crypto_hex_digit(_text[(2u * i) + 1u]);

        if ( (high < 0) ||
             (low < 0) )
        {
            memset(_out, 0, _size);

            return D_CRYPTO_STATUS_INVALID;
        }

        _out[i] = (unsigned char)((high << 4) | low);
    }

    return D_CRYPTO_STATUS_OK;
}
