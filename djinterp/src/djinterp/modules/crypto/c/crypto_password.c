/*******************************************************************************
* djinterp [crypto]                                            crypto_password.c
*
*   Keys from passwords: PBKDF2 (RFC 8018), built on HMAC over the context's
* hash, and scrypt (RFC 7914). scrypt's two PBKDF2 steps use the context's
* SHA-256; its memory-hard middle, ROMix over BlockMix over Salsa20/8, is
* djinterp's own code under every backend, since no provider record has an
* operation for it.
*   scrypt's table is the size of the work asked for: 128 r N bytes, which
* D_CFG_CRYPTO_SCRYPT_MEMORY_MAX caps. It is filled with values derived from
* the password, any of which would let a guess be checked without the
* memory-hard work, so it is wiped before it is freed.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/crypto/c/crypto_password.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/crypto/c/crypto.h"  // corresponding header
// std
#include <stdlib.h>  // malloc, free
#include <string.h>  // memcpy, memset
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t, uint64_t


// D_INTERNAL_CRYPTO_SCRYPT_BYTES_MAX
//   constant: D_CFG_CRYPTO_SCRYPT_MEMORY_MAX in bytes, as a 64-bit count.
#define D_INTERNAL_CRYPTO_SCRYPT_BYTES_MAX                                     \
    ((uint64_t)D_INTERNAL_CRYPTO_SCRYPT_MEMORY_MAX * 1048576u)

/*
d_crypto_pbkdf2
  RFC 8018, 5.2: T_i = U_1 ^ U_2 ^ ... ^ U_c, where U_1 = HMAC(P, S || INT(i))
and U_j = HMAC(P, U_(j-1)); the output is T_1 || T_2 || ..., cut to length.
A password longer than the hash's block is hashed once here, which is what
HMAC would do with it on every call.
*/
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
)
{
    static const unsigned char NOTHING[1] = { 0 };
    const size_t               digest_size = d_crypto_digest_size(_alg);

    if ( (digest_size == 0)        ||
         (!_out)                   ||
         (_iterations == 0)        ||
         ( (!_password) &&
           (_password_size > 0) )  ||
         ( (!_salt) &&
           (_salt_size > 0) ) )
    {
        return D_CRYPTO_STATUS_INVALID;
    }

    // at most 2^32 - 1 blocks
    if ( (_out_size == 0) ||
         ((uint64_t)_out_size > (uint64_t)0xFFFFFFFFu * digest_size) )
    {
        return D_CRYPTO_STATUS_SIZE;
    }

    unsigned char key[D_CRYPTO_DIGEST_MAX];
    unsigned char u[D_CRYPTO_DIGEST_MAX];
    unsigned char t[D_CRYPTO_DIGEST_MAX];
    const void*   password      = _password_size ? _password : NOTHING;
    size_t        password_size = _password_size;
    const void*   salt          = _salt_size ? _salt : NOTHING;
    size_t        done          = 0;
    uint32_t      block         = 1;
    int           status        = D_CRYPTO_STATUS_OK;

    if (_password_size > d_crypto_block_size(_alg))
    {
        status        = d_crypto_hash(_crypto, _alg, _password,
                                      _password_size, key, sizeof(key));
        password      = key;
        password_size = digest_size;
    }

    while ( (status == D_CRYPTO_STATUS_OK) &&
            (done < _out_size) )
    {
        struct dj_crypto_mac mac;
        unsigned char        index[4];
        uint32_t             i;
        size_t               k;

        index[0] = (unsigned char)(block >> 24);
        index[1] = (unsigned char)(block >> 16);
        index[2] = (unsigned char)(block >> 8);
        index[3] = (unsigned char)block;

        // U_1
        memset(&mac, 0, sizeof(mac));
        status = d_crypto_mac_begin(_crypto, &mac, _alg, password,
                                    password_size);

        if (status == D_CRYPTO_STATUS_OK)
        {
            status = d_crypto_mac_update(&mac, salt, _salt_size);
        }

        if (status == D_CRYPTO_STATUS_OK)
        {
            status = d_crypto_mac_update(&mac, index, sizeof(index));
        }

        if (status == D_CRYPTO_STATUS_OK)
        {
            status = d_crypto_mac_finish(&mac, u, sizeof(u));
        }
        else
        {
            d_crypto_mac_abort(&mac);
        }

        if (status == D_CRYPTO_STATUS_OK)
        {
            memcpy(t, u, digest_size);
        }

        // U_2 to U_c
        for (i = 1;
             (i < _iterations) &&
             (status == D_CRYPTO_STATUS_OK);
             ++i)
        {
            status = d_crypto_mac(_crypto, _alg, password, password_size,
                                  u, digest_size, u, sizeof(u));

            for (k = 0;
                 (k < digest_size) &&
                 (status == D_CRYPTO_STATUS_OK);
                 ++k)
            {
                t[k] = (unsigned char)(t[k] ^ u[k]);
            }
        }

        if (status == D_CRYPTO_STATUS_OK)
        {
            const size_t take = ((_out_size - done) < digest_size)
                                    ? (_out_size - done)
                                    : digest_size;

            memcpy(_out + done, t, take);
            done  += take;
            block += 1;
        }
    }

    d_crypto_wipe(key, sizeof(key));
    d_crypto_wipe(u, sizeof(u));
    d_crypto_wipe(t, sizeof(t));

    if (status != D_CRYPTO_STATUS_OK)
    {
        d_crypto_wipe(_out, _out_size);
    }

    return status;
}

/**
 * @brief Reads a 32-bit little-endian word.
 *
 * @param[in] _p  its four bytes.
 * @return the word.
 */
static uint32_t
d_internal_crypto_load32(
    const unsigned char* _p
)
{
    return (uint32_t)_p[0]         |
           ((uint32_t)_p[1] << 8)  |
           ((uint32_t)_p[2] << 16) |
           ((uint32_t)_p[3] << 24);
}

/**
 * @brief Writes a 32-bit little-endian word.
 *
 * @param[out] _p  its four bytes.
 * @param[in]  _w  the word.
 */
static void
d_internal_crypto_store32(
    unsigned char* _p,
    uint32_t       _w
)
{
    _p[0] = (unsigned char)_w;
    _p[1] = (unsigned char)(_w >> 8);
    _p[2] = (unsigned char)(_w >> 16);
    _p[3] = (unsigned char)(_w >> 24);

    return;
}

// D_INTERNAL_CRYPTO_ROTL
//   macro: a 32-bit rotation left.
#define D_INTERNAL_CRYPTO_ROTL(_w, _n)                                         \
    (((_w) << (_n)) | ((_w) >> (32 - (_n))))

/**
 * @brief Salsa20/8's core, in place: RFC 7914, 3.
 *
 * @param[in,out] _b  sixteen words.
 */
static void
d_internal_crypto_salsa208(
    uint32_t _b[16]
)
{
    uint32_t x[16];
    int      i;

    memcpy(x, _b, sizeof(x));

    for (i = 0; i < 8; i += 2)
    {
        // columns
        x[ 4] ^= D_INTERNAL_CRYPTO_ROTL(x[ 0] + x[12],  7);
        x[ 8] ^= D_INTERNAL_CRYPTO_ROTL(x[ 4] + x[ 0],  9);
        x[12] ^= D_INTERNAL_CRYPTO_ROTL(x[ 8] + x[ 4], 13);
        x[ 0] ^= D_INTERNAL_CRYPTO_ROTL(x[12] + x[ 8], 18);
        x[ 9] ^= D_INTERNAL_CRYPTO_ROTL(x[ 5] + x[ 1],  7);
        x[13] ^= D_INTERNAL_CRYPTO_ROTL(x[ 9] + x[ 5],  9);
        x[ 1] ^= D_INTERNAL_CRYPTO_ROTL(x[13] + x[ 9], 13);
        x[ 5] ^= D_INTERNAL_CRYPTO_ROTL(x[ 1] + x[13], 18);
        x[14] ^= D_INTERNAL_CRYPTO_ROTL(x[10] + x[ 6],  7);
        x[ 2] ^= D_INTERNAL_CRYPTO_ROTL(x[14] + x[10],  9);
        x[ 6] ^= D_INTERNAL_CRYPTO_ROTL(x[ 2] + x[14], 13);
        x[10] ^= D_INTERNAL_CRYPTO_ROTL(x[ 6] + x[ 2], 18);
        x[ 3] ^= D_INTERNAL_CRYPTO_ROTL(x[15] + x[11],  7);
        x[ 7] ^= D_INTERNAL_CRYPTO_ROTL(x[ 3] + x[15],  9);
        x[11] ^= D_INTERNAL_CRYPTO_ROTL(x[ 7] + x[ 3], 13);
        x[15] ^= D_INTERNAL_CRYPTO_ROTL(x[11] + x[ 7], 18);

        // rows
        x[ 1] ^= D_INTERNAL_CRYPTO_ROTL(x[ 0] + x[ 3],  7);
        x[ 2] ^= D_INTERNAL_CRYPTO_ROTL(x[ 1] + x[ 0],  9);
        x[ 3] ^= D_INTERNAL_CRYPTO_ROTL(x[ 2] + x[ 1], 13);
        x[ 0] ^= D_INTERNAL_CRYPTO_ROTL(x[ 3] + x[ 2], 18);
        x[ 6] ^= D_INTERNAL_CRYPTO_ROTL(x[ 5] + x[ 4],  7);
        x[ 7] ^= D_INTERNAL_CRYPTO_ROTL(x[ 6] + x[ 5],  9);
        x[ 4] ^= D_INTERNAL_CRYPTO_ROTL(x[ 7] + x[ 6], 13);
        x[ 5] ^= D_INTERNAL_CRYPTO_ROTL(x[ 4] + x[ 7], 18);
        x[11] ^= D_INTERNAL_CRYPTO_ROTL(x[10] + x[ 9],  7);
        x[ 8] ^= D_INTERNAL_CRYPTO_ROTL(x[11] + x[10],  9);
        x[ 9] ^= D_INTERNAL_CRYPTO_ROTL(x[ 8] + x[11], 13);
        x[10] ^= D_INTERNAL_CRYPTO_ROTL(x[ 9] + x[ 8], 18);
        x[12] ^= D_INTERNAL_CRYPTO_ROTL(x[15] + x[14],  7);
        x[13] ^= D_INTERNAL_CRYPTO_ROTL(x[12] + x[15],  9);
        x[14] ^= D_INTERNAL_CRYPTO_ROTL(x[13] + x[12], 13);
        x[15] ^= D_INTERNAL_CRYPTO_ROTL(x[14] + x[13], 18);
    }

    for (i = 0; i < 16; ++i)
    {
        _b[i] += x[i];
    }

    return;
}

/**
 * @brief BlockMix over Salsa20/8: RFC 7914, 4. The input's 2r blocks of 64
 *        bytes are mixed in turn; the even outputs go to the first half of
 *        _out, the odd ones to the second.
 *
 * @param[in]  _in   32 r words.
 * @param[out] _out  32 r words; not _in.
 * @param[in]  _r    r.
 */
static void
d_internal_crypto_blockmix(
    const uint32_t* _in,
    uint32_t*       _out,
    uint32_t        _r
)
{
    uint32_t x[16];
    uint32_t i;
    int      k;

    memcpy(x, _in + ((2u * _r - 1u) * 16u), sizeof(x));

    for (i = 0; i < 2u * _r; ++i)
    {
        for (k = 0; k < 16; ++k)
        {
            x[k] ^= _in[i * 16u + (uint32_t)k];
        }

        d_internal_crypto_salsa208(x);
        memcpy(_out + (((i & 1u) ? _r : 0u) + i / 2u) * 16u, x, sizeof(x));
    }

    d_crypto_wipe(x, sizeof(x));

    return;
}

/**
 * @brief Wipes a table of words through a volatile pointer, a word at a
 *        time, since the table can be a gibibyte.
 *
 * @param[in,out] _words  the table.
 * @param[in]     _count  its words.
 */
static void
d_internal_crypto_wipe_words(
    uint32_t* _words,
    size_t    _count
)
{
    volatile uint32_t* w = _words;
    size_t             i;

    for (i = 0; i < _count; ++i)
    {
        w[i] = 0;
    }

    return;
}

/**
 * @brief ROMix: RFC 7914, 5. Fills the table with N successive BlockMixes
 *        of the block, then mixes in N entries of it, each chosen by the
 *        block's last 64 bytes as they stand.
 *
 * @param[in,out] _block   128 r bytes.
 * @param[in]     _r       r.
 * @param[in]     _n       N, a power of two.
 * @param[out]    _table   32 r N words.
 * @param[out]    _x       32 r words.
 * @param[out]    _y       32 r words.
 */
static void
d_internal_crypto_romix(
    unsigned char* _block,
    uint32_t       _r,
    uint64_t       _n,
    uint32_t*      _table,
    uint32_t*      _x,
    uint32_t*      _y
)
{
    const size_t words = 32u * (size_t)_r;
    uint32_t*    x     = _x;
    uint32_t*    y     = _y;
    uint32_t*    swap;
    uint64_t     i;
    size_t       k;

    for (k = 0; k < words; ++k)
    {
        x[k] = d_internal_crypto_load32(_block + 4u * k);
    }

    for (i = 0; i < _n; ++i)
    {
        memcpy(_table + (size_t)i * words, x, words * sizeof(uint32_t));
        d_internal_crypto_blockmix(x, y, _r);
        swap = x;
        x    = y;
        y    = swap;
    }

    for (i = 0; i < _n; ++i)
    {
        // Integerify: the last block's first eight bytes, modulo N
        const uint32_t* last = x + (2u * (size_t)_r - 1u) * 16u;
        const uint64_t  j    = ( ((uint64_t)last[1] << 32) |
                                 (uint64_t)last[0] ) & (_n - 1u);
        const uint32_t* v    = _table + (size_t)j * words;

        for (k = 0; k < words; ++k)
        {
            x[k] ^= v[k];
        }

        d_internal_crypto_blockmix(x, y, _r);
        swap = x;
        x    = y;
        y    = swap;
    }

    for (k = 0; k < words; ++k)
    {
        d_internal_crypto_store32(_block + 4u * k, x[k]);
    }

    return;
}

/*
d_crypto_scrypt
  RFC 7914, 6: B = PBKDF2-HMAC-SHA-256(P, S, 1, p 128 r); each of B's p
blocks through ROMix in turn; the key is PBKDF2-HMAC-SHA-256(P, B, 1, dkLen).
Every limit is checked, and the memory needed counted in 64 bits, before
anything is allocated.
*/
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
)
{
    if ( (!_out)                                     ||
         ( (!_password) &&
           (_password_size > 0) )                    ||
         ( (!_salt) &&
           (_salt_size > 0) )                        ||
         (_log2_n < 1u)                              ||
         (_log2_n > 63u)                             ||
         (_r < 1u)                                   ||
         (_p < 1u)                                   ||
         ((uint64_t)_r * _p >= ((uint64_t)1 << 30))  ||
         ((uint64_t)_log2_n >= 16u * (uint64_t)_r) )
    {
        return D_CRYPTO_STATUS_INVALID;
    }

    if ( (_out_size == 0) ||
         ((uint64_t)_out_size >
          (uint64_t)0xFFFFFFFFu * D_CRYPTO_SHA256_BYTES) )
    {
        return D_CRYPTO_STATUS_SIZE;
    }

    // the table, 128 r N bytes, and the p blocks, 128 r p, each within the
    // cap; r p < 2^30 keeps every product below 2^64
    const uint64_t block_bytes = 128u * (uint64_t)_r;
    const uint64_t cap         = D_INTERNAL_CRYPTO_SCRYPT_BYTES_MAX;

    if ( (block_bytes > (cap >> _log2_n))                     ||
         (block_bytes * _p > cap)                             ||
         ((block_bytes << _log2_n) > (uint64_t)((size_t)-1))  ||
         (block_bytes * _p > (uint64_t)((size_t)-1)) )
    {
        return D_CRYPTO_STATUS_SIZE;
    }

    const uint64_t n           = (uint64_t)1 << _log2_n;
    const size_t   table_words = (size_t)((block_bytes << _log2_n) / 4u);
    const size_t   b_bytes     = (size_t)(block_bytes * _p);
    const size_t   words       = (size_t)(block_bytes / 4u);
    uint32_t*      table;
    uint32_t*      xy;
    unsigned char* b;
    uint32_t       i;
    int            status;

    table = (uint32_t*)malloc(table_words * sizeof(uint32_t));
    xy    = (uint32_t*)malloc(2u * words * sizeof(uint32_t));
    b     = (unsigned char*)malloc(b_bytes);

    if ( (!table)  ||
         (!xy)     ||
         (!b) )
    {
        free(table);
        free(xy);
        free(b);

        return D_CRYPTO_STATUS_SYSTEM;
    }

    status = d_crypto_pbkdf2(_crypto, D_CRYPTO_ALG_SHA256, _password,
                             _password_size, _salt, _salt_size, 1u, b,
                             b_bytes);

    if (status == D_CRYPTO_STATUS_OK)
    {
        for (i = 0; i < _p; ++i)
        {
            d_internal_crypto_romix(b + (size_t)i * (size_t)block_bytes, _r,
                                    n, table, xy, xy + words);
        }

        status = d_crypto_pbkdf2(_crypto, D_CRYPTO_ALG_SHA256, _password,
                                 _password_size, b, b_bytes, 1u, _out,
                                 _out_size);
    }

    d_internal_crypto_wipe_words(table, table_words);
    d_internal_crypto_wipe_words(xy, 2u * words);
    d_crypto_wipe(b, b_bytes);
    free(table);
    free(xy);
    free(b);

    if (status != D_CRYPTO_STATUS_OK)
    {
        d_crypto_wipe(_out, _out_size);
    }

    return status;
}
