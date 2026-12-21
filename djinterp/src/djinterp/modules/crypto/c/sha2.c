/*******************************************************************************
* djinterp [crypto]                                                       sha2.c
*
*   djinterp's own SHA-256 and SHA-512 (sha2.h), written from FIPS 180-4.
* The round constants and initial values below are the fractional parts of
* the cube and square roots of the first primes, as the standard defines
* them; the tests check every one of them by computing it again.
*   Both hashes take whole blocks straight from the caller's data and copy
* only a block's remainder into the state, so a long input is read once.
* SHA-512's state keeps its 64-bit words as pairs of 32-bit ones (sha2.h
* says why); an update joins them once, runs every block it can, and splits
* them again.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/crypto/c/sha2.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/crypto/c/sha2.h"  // corresponding header
// std
#include <string.h>  // memcpy
// djinterp
#include "../../../../../inc/djinterp/modules/crypto/c/crypto.h"  // d_crypto_wipe
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t, uint64_t


/*
D_INTERNAL_SHA256_K
  The 64 round constants of SHA-256: the first 32 bits of the fractional
parts of the cube roots of the first 64 primes (FIPS 180-4, 4.2.2).
*/
static const uint32_t D_INTERNAL_SHA256_K[64] =
{
    0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u,
    0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
    0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u,
    0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
    0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu,
    0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
    0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u,
    0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
    0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u,
    0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
    0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u,
    0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
    0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u,
    0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
    0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u,
    0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u
};

/*
D_INTERNAL_SHA256_H0
  SHA-256's initial value: the first 32 bits of the fractional parts of the
square roots of the first 8 primes (FIPS 180-4, 5.3.3).
*/
static const uint32_t D_INTERNAL_SHA256_H0[8] =
{
    0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au,
    0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u
};

/*
D_INTERNAL_SHA512_K
  The 80 round constants of SHA-512: the first 64 bits of the fractional
parts of the cube roots of the first 80 primes (FIPS 180-4, 4.2.3).
*/
static const uint64_t D_INTERNAL_SHA512_K[80] =
{
    0x428a2f98d728ae22u, 0x7137449123ef65cdu, 0xb5c0fbcfec4d3b2fu,
    0xe9b5dba58189dbbcu, 0x3956c25bf348b538u, 0x59f111f1b605d019u,
    0x923f82a4af194f9bu, 0xab1c5ed5da6d8118u, 0xd807aa98a3030242u,
    0x12835b0145706fbeu, 0x243185be4ee4b28cu, 0x550c7dc3d5ffb4e2u,
    0x72be5d74f27b896fu, 0x80deb1fe3b1696b1u, 0x9bdc06a725c71235u,
    0xc19bf174cf692694u, 0xe49b69c19ef14ad2u, 0xefbe4786384f25e3u,
    0x0fc19dc68b8cd5b5u, 0x240ca1cc77ac9c65u, 0x2de92c6f592b0275u,
    0x4a7484aa6ea6e483u, 0x5cb0a9dcbd41fbd4u, 0x76f988da831153b5u,
    0x983e5152ee66dfabu, 0xa831c66d2db43210u, 0xb00327c898fb213fu,
    0xbf597fc7beef0ee4u, 0xc6e00bf33da88fc2u, 0xd5a79147930aa725u,
    0x06ca6351e003826fu, 0x142929670a0e6e70u, 0x27b70a8546d22ffcu,
    0x2e1b21385c26c926u, 0x4d2c6dfc5ac42aedu, 0x53380d139d95b3dfu,
    0x650a73548baf63deu, 0x766a0abb3c77b2a8u, 0x81c2c92e47edaee6u,
    0x92722c851482353bu, 0xa2bfe8a14cf10364u, 0xa81a664bbc423001u,
    0xc24b8b70d0f89791u, 0xc76c51a30654be30u, 0xd192e819d6ef5218u,
    0xd69906245565a910u, 0xf40e35855771202au, 0x106aa07032bbd1b8u,
    0x19a4c116b8d2d0c8u, 0x1e376c085141ab53u, 0x2748774cdf8eeb99u,
    0x34b0bcb5e19b48a8u, 0x391c0cb3c5c95a63u, 0x4ed8aa4ae3418acbu,
    0x5b9cca4f7763e373u, 0x682e6ff3d6b2b8a3u, 0x748f82ee5defb2fcu,
    0x78a5636f43172f60u, 0x84c87814a1f0ab72u, 0x8cc702081a6439ecu,
    0x90befffa23631e28u, 0xa4506cebde82bde9u, 0xbef9a3f7b2c67915u,
    0xc67178f2e372532bu, 0xca273eceea26619cu, 0xd186b8c721c0c207u,
    0xeada7dd6cde0eb1eu, 0xf57d4f7fee6ed178u, 0x06f067aa72176fbau,
    0x0a637dc5a2c898a6u, 0x113f9804bef90daeu, 0x1b710b35131c471bu,
    0x28db77f523047d84u, 0x32caab7b40c72493u, 0x3c9ebe0a15c9bebcu,
    0x431d67c49c100d4cu, 0x4cc5d4becb3e42b6u, 0x597f299cfc657e2au,
    0x5fcb6fab3ad6faecu, 0x6c44198c4a475817u
};

/*
D_INTERNAL_SHA512_H0
  SHA-512's initial value: the first 64 bits of the fractional parts of the
square roots of the first 8 primes (FIPS 180-4, 5.3.5).
*/
static const uint64_t D_INTERNAL_SHA512_H0[8] =
{
    0x6a09e667f3bcc908u, 0xbb67ae8584caa73bu, 0x3c6ef372fe94f82bu,
    0xa54ff53a5f1d36f1u, 0x510e527fade682d1u, 0x9b05688c2b3e6c1fu,
    0x1f83d9abfb41bd6bu, 0x5be0cd19137e2179u
};

/**
 * @brief Rotates a 32-bit word right.
 *
 * @param[in] _x  the word.
 * @param[in] _n  the distance, 1 to 31.
 * @return the rotated word.
 */
static uint32_t
d_internal_sha2_rotr32(
    uint32_t _x,
    unsigned _n
)
{
    return (_x >> _n) | (_x << (32u - _n));
}

/**
 * @brief Rotates a 64-bit word right.
 *
 * @param[in] _x  the word.
 * @param[in] _n  the distance, 1 to 63.
 * @return the rotated word.
 */
static uint64_t
d_internal_sha2_rotr64(
    uint64_t _x,
    unsigned _n
)
{
    return (_x >> _n) | (_x << (64u - _n));
}

/**
 * @brief Reads a big-endian 32-bit word.
 *
 * @param[in] _p  four bytes.
 * @return the word.
 */
static uint32_t
d_internal_sha2_load32(
    const unsigned char* _p
)
{
    return ( ((uint32_t)_p[0] << 24) |
             ((uint32_t)_p[1] << 16) |
             ((uint32_t)_p[2] << 8)  |
             ((uint32_t)_p[3]) );
}

/**
 * @brief Reads a big-endian 64-bit word.
 *
 * @param[in] _p  eight bytes.
 * @return the word.
 */
static uint64_t
d_internal_sha2_load64(
    const unsigned char* _p
)
{
    return ( ((uint64_t)d_internal_sha2_load32(_p) << 32) |
             ((uint64_t)d_internal_sha2_load32(_p + 4)) );
}

/**
 * @brief Writes a 32-bit word big-endian.
 *
 * @param[out] _p  four bytes of room.
 * @param[in]  _x  the word.
 */
static void
d_internal_sha2_store32(
    unsigned char* _p,
    uint32_t       _x
)
{
    _p[0] = (unsigned char)(_x >> 24);
    _p[1] = (unsigned char)(_x >> 16);
    _p[2] = (unsigned char)(_x >> 8);
    _p[3] = (unsigned char)(_x);

    return;
}

/**
 * @brief Writes a 64-bit word big-endian.
 *
 * @param[out] _p  eight bytes of room.
 * @param[in]  _x  the word.
 */
static void
d_internal_sha2_store64(
    unsigned char* _p,
    uint64_t       _x
)
{
    d_internal_sha2_store32(_p, (uint32_t)(_x >> 32));
    d_internal_sha2_store32(_p + 4, (uint32_t)(_x & 0xFFFFFFFFu));

    return;
}

/**
 * @brief Adds a length to a state's byte count, kept as two 32-bit words.
 *
 * @param[in,out] _length  the count: low word, high word.
 * @param[in]     _size    the bytes added.
 *
 * size_t may be 32 bits wide, so its high part is taken with two shifts of
 * 16, never one of 32, which would be undefined there.
 */
static void
d_internal_sha2_count(
    uint32_t* _length,
    size_t    _size
)
{
    const uint32_t low  = _length[0];
    const uint32_t add  = (uint32_t)(_size & 0xFFFFFFFFu);
    const uint32_t high = (uint32_t)(((_size >> 16) >> 16) & 0xFFFFFFFFu);

    _length[0] = low + add;
    _length[1] = _length[1] + high + ((_length[0] < low) ? 1u : 0u);

    return;
}

/**
 * @brief Runs SHA-256's compression over whole blocks.
 *
 * @param[in,out] _h       the chaining value.
 * @param[in]     _data    the blocks.
 * @param[in]     _blocks  how many.
 *
 * The message schedule is the one temporary that holds data derived from the
 * input, and is wiped before the function returns.
 */
static void
d_internal_sha256_blocks(
    uint32_t*            _h,
    const unsigned char* _data,
    size_t               _blocks
)
{
    uint32_t w[64];

    while (_blocks > 0)
    {
        unsigned t;

        // the schedule: the block's 16 words, then 48 derived from them
        for (t = 0; t < 16; ++t)
        {
            w[t] = d_internal_sha2_load32(_data + (4u * t));
        }

        for (t = 16; t < 64; ++t)
        {
            const uint32_t s0 = d_internal_sha2_rotr32(w[t - 15], 7) ^
                                d_internal_sha2_rotr32(w[t - 15], 18) ^
                                (w[t - 15] >> 3);
            const uint32_t s1 = d_internal_sha2_rotr32(w[t - 2], 17) ^
                                d_internal_sha2_rotr32(w[t - 2], 19) ^
                                (w[t - 2] >> 10);

            w[t] = w[t - 16] + s0 + w[t - 7] + s1;
        }

        uint32_t a = _h[0];
        uint32_t b = _h[1];
        uint32_t c = _h[2];
        uint32_t d = _h[3];
        uint32_t e = _h[4];
        uint32_t f = _h[5];
        uint32_t g = _h[6];
        uint32_t k = _h[7];

        // the 64 rounds
        for (t = 0; t < 64; ++t)
        {
            const uint32_t big1 = d_internal_sha2_rotr32(e, 6) ^
                                  d_internal_sha2_rotr32(e, 11) ^
                                  d_internal_sha2_rotr32(e, 25);
            const uint32_t ch   = (e & f) ^ ((~e) & g);
            const uint32_t t1   = k + big1 + ch + D_INTERNAL_SHA256_K[t] +
                                  w[t];
            const uint32_t big0 = d_internal_sha2_rotr32(a, 2) ^
                                  d_internal_sha2_rotr32(a, 13) ^
                                  d_internal_sha2_rotr32(a, 22);
            const uint32_t maj  = (a & b) ^ (a & c) ^ (b & c);
            const uint32_t t2   = big0 + maj;

            k = g;
            g = f;
            f = e;
            e = d + t1;
            d = c;
            c = b;
            b = a;
            a = t1 + t2;
        }

        _h[0] += a;
        _h[1] += b;
        _h[2] += c;
        _h[3] += d;
        _h[4] += e;
        _h[5] += f;
        _h[6] += g;
        _h[7] += k;

        _data   += 64;
        _blocks -= 1;
    }

    d_crypto_wipe(w, sizeof(w));

    return;
}

/**
 * @brief Runs SHA-512's compression over whole blocks.
 *
 * @param[in,out] _h       the chaining value, as 64-bit words.
 * @param[in]     _data    the blocks.
 * @param[in]     _blocks  how many.
 */
static void
d_internal_sha512_blocks(
    uint64_t*            _h,
    const unsigned char* _data,
    size_t               _blocks
)
{
    uint64_t w[80];

    while (_blocks > 0)
    {
        unsigned t;

        // the schedule: the block's 16 words, then 64 derived from them
        for (t = 0; t < 16; ++t)
        {
            w[t] = d_internal_sha2_load64(_data + (8u * t));
        }

        for (t = 16; t < 80; ++t)
        {
            const uint64_t s0 = d_internal_sha2_rotr64(w[t - 15], 1) ^
                                d_internal_sha2_rotr64(w[t - 15], 8) ^
                                (w[t - 15] >> 7);
            const uint64_t s1 = d_internal_sha2_rotr64(w[t - 2], 19) ^
                                d_internal_sha2_rotr64(w[t - 2], 61) ^
                                (w[t - 2] >> 6);

            w[t] = w[t - 16] + s0 + w[t - 7] + s1;
        }

        uint64_t a = _h[0];
        uint64_t b = _h[1];
        uint64_t c = _h[2];
        uint64_t d = _h[3];
        uint64_t e = _h[4];
        uint64_t f = _h[5];
        uint64_t g = _h[6];
        uint64_t k = _h[7];

        // the 80 rounds
        for (t = 0; t < 80; ++t)
        {
            const uint64_t big1 = d_internal_sha2_rotr64(e, 14) ^
                                  d_internal_sha2_rotr64(e, 18) ^
                                  d_internal_sha2_rotr64(e, 41);
            const uint64_t ch   = (e & f) ^ ((~e) & g);
            const uint64_t t1   = k + big1 + ch + D_INTERNAL_SHA512_K[t] +
                                  w[t];
            const uint64_t big0 = d_internal_sha2_rotr64(a, 28) ^
                                  d_internal_sha2_rotr64(a, 34) ^
                                  d_internal_sha2_rotr64(a, 39);
            const uint64_t maj  = (a & b) ^ (a & c) ^ (b & c);
            const uint64_t t2   = big0 + maj;

            k = g;
            g = f;
            f = e;
            e = d + t1;
            d = c;
            c = b;
            b = a;
            a = t1 + t2;
        }

        _h[0] += a;
        _h[1] += b;
        _h[2] += c;
        _h[3] += d;
        _h[4] += e;
        _h[5] += f;
        _h[6] += g;
        _h[7] += k;

        _data   += 128;
        _blocks -= 1;
    }

    d_crypto_wipe(w, sizeof(w));

    return;
}

/*
d_crypto_sha256_init
  The chaining value starts at H0, and the count and block are empty.
*/
void
d_crypto_sha256_init(
    struct dj_crypto_sha256* _state
)
{
    if (!_state)
    {
        return;
    }

    memcpy(_state->h, D_INTERNAL_SHA256_H0, sizeof(_state->h));
    _state->length[0] = 0;
    _state->length[1] = 0;
    _state->used      = 0;
    _state->reserved  = 0;

    return;
}

/*
d_crypto_sha256_update
  A block left part-filled by the last update is filled first; then whole
blocks run straight from the caller's data, and what is left waits in the
block.
*/
void
d_crypto_sha256_update(
    struct dj_crypto_sha256* _state,
    const void*              _data,
    size_t                   _size
)
{
    if ( (!_state)     ||
         (_size == 0)  ||
         (!_data) )
    {
        return;
    }

    const unsigned char* p = (const unsigned char*)_data;

    d_internal_sha2_count(_state->length, _size);

    // finish the block a previous update left part-filled
    if (_state->used > 0)
    {
        const size_t room = 64u - _state->used;
        const size_t take = (_size < room) ? _size : room;

        memcpy(_state->block + _state->used, p, take);
        _state->used += (uint32_t)take;
        p            += take;
        _size        -= take;

        if (_state->used < 64u)
        {
            return;
        }

        d_internal_sha256_blocks(_state->h, _state->block, 1);
        _state->used = 0;
    }

    // whole blocks, straight from the data
    if (_size >= 64u)
    {
        const size_t blocks = _size / 64u;

        d_internal_sha256_blocks(_state->h, p, blocks);
        p     += blocks * 64u;
        _size -= blocks * 64u;
    }

    // what is left waits for the next update or the end
    if (_size > 0)
    {
        memcpy(_state->block, p, _size);
        _state->used = (uint32_t)_size;
    }

    return;
}

/*
d_crypto_sha256_final
  The padding is a 1 bit, zeros to 56 bytes of the last block, and the
message's length in bits as a 64-bit big-endian number; that length is the
byte count shifted left by 3, carried across its two words.
*/
void
d_crypto_sha256_final(
    struct dj_crypto_sha256* _state,
    unsigned char*           _digest
)
{
    if ( (!_state) ||
         (!_digest) )
    {
        return;
    }

    const uint32_t bits_low  = _state->length[0] << 3;
    const uint32_t bits_high = (_state->length[1] << 3) |
                               (_state->length[0] >> 29);
    size_t         used      = _state->used;
    unsigned       i;

    _state->block[used] = 0x80u;
    used += 1;

    // no room for the length: pad this block out and run it
    if (used > 56u)
    {
        memset(_state->block + used, 0, 64u - used);
        d_internal_sha256_blocks(_state->h, _state->block, 1);
        used = 0;
    }

    memset(_state->block + used, 0, 56u - used);
    d_internal_sha2_store32(_state->block + 56, bits_high);
    d_internal_sha2_store32(_state->block + 60, bits_low);
    d_internal_sha256_blocks(_state->h, _state->block, 1);

    for (i = 0; i < 8; ++i)
    {
        d_internal_sha2_store32(_digest + (4u * i), _state->h[i]);
    }

    d_crypto_wipe(_state, sizeof(*_state));

    return;
}

/*
d_crypto_sha256
  A state on the stack, run once.
*/
void
d_crypto_sha256(
    const void*    _data,
    size_t         _size,
    unsigned char* _digest
)
{
    struct dj_crypto_sha256 state;

    d_crypto_sha256_init(&state);
    d_crypto_sha256_update(&state, _data, _size);
    d_crypto_sha256_final(&state, _digest);

    return;
}

/**
 * @brief Joins a SHA-512 state's chaining value into 64-bit words.
 *
 * @param[in]  _state  the state.
 * @param[out] _h      eight words of room.
 */
static void
d_internal_sha512_join(
    const struct dj_crypto_sha512* _state,
    uint64_t*                      _h
)
{
    unsigned i;

    for (i = 0; i < 8; ++i)
    {
        _h[i] = ((uint64_t)_state->h[2u * i] << 32) |
                (uint64_t)_state->h[(2u * i) + 1u];
    }

    return;
}

/**
 * @brief Splits 64-bit words back into a SHA-512 state's chaining value.
 *
 * @param[out] _state  the state.
 * @param[in]  _h      the eight words.
 */
static void
d_internal_sha512_split(
    struct dj_crypto_sha512* _state,
    const uint64_t*          _h
)
{
    unsigned i;

    for (i = 0; i < 8; ++i)
    {
        _state->h[2u * i]        = (uint32_t)(_h[i] >> 32);
        _state->h[(2u * i) + 1u] = (uint32_t)(_h[i] & 0xFFFFFFFFu);
    }

    return;
}

/*
d_crypto_sha512_init
  As SHA-256's, with SHA-512's initial value split into word pairs.
*/
void
d_crypto_sha512_init(
    struct dj_crypto_sha512* _state
)
{
    if (!_state)
    {
        return;
    }

    d_internal_sha512_split(_state, D_INTERNAL_SHA512_H0);
    _state->length[0] = 0;
    _state->length[1] = 0;
    _state->used      = 0;
    _state->reserved  = 0;

    return;
}

/*
d_crypto_sha512_update
  As SHA-256's, with 128-byte blocks; the chaining value is joined once
before the blocks run and split once after.
*/
void
d_crypto_sha512_update(
    struct dj_crypto_sha512* _state,
    const void*              _data,
    size_t                   _size
)
{
    if ( (!_state)     ||
         (_size == 0)  ||
         (!_data) )
    {
        return;
    }

    const unsigned char* p = (const unsigned char*)_data;
    uint64_t             h[8];

    d_internal_sha2_count(_state->length, _size);
    d_internal_sha512_join(_state, h);

    // finish the block a previous update left part-filled
    if (_state->used > 0)
    {
        const size_t room = 128u - _state->used;
        const size_t take = (_size < room) ? _size : room;

        memcpy(_state->block + _state->used, p, take);
        _state->used += (uint32_t)take;
        p            += take;
        _size        -= take;

        if (_state->used == 128u)
        {
            d_internal_sha512_blocks(h, _state->block, 1);
            _state->used = 0;
        }
    }

    // whole blocks, straight from the data
    if (_size >= 128u)
    {
        const size_t blocks = _size / 128u;

        d_internal_sha512_blocks(h, p, blocks);
        p     += blocks * 128u;
        _size -= blocks * 128u;
    }

    // what is left waits for the next update or the end
    if (_size > 0)
    {
        memcpy(_state->block, p, _size);
        _state->used = (uint32_t)_size;
    }

    d_internal_sha512_split(_state, h);
    d_crypto_wipe(h, sizeof(h));

    return;
}

/*
d_crypto_sha512_final
  The padding is a 1 bit, zeros to 112 bytes of the last block, and the
length in bits as a 128-bit big-endian number. The byte count is 64 bits,
so the length's high half is the count's top three bits.
*/
void
d_crypto_sha512_final(
    struct dj_crypto_sha512* _state,
    unsigned char*           _digest
)
{
    if ( (!_state) ||
         (!_digest) )
    {
        return;
    }

    const uint64_t bytes = ((uint64_t)_state->length[1] << 32) |
                           (uint64_t)_state->length[0];
    size_t         used  = _state->used;
    uint64_t       h[8];
    unsigned       i;

    d_internal_sha512_join(_state, h);
    _state->block[used] = 0x80u;
    used += 1;

    // no room for the length: pad this block out and run it
    if (used > 112u)
    {
        memset(_state->block + used, 0, 128u - used);
        d_internal_sha512_blocks(h, _state->block, 1);
        used = 0;
    }

    memset(_state->block + used, 0, 112u - used);
    d_internal_sha2_store64(_state->block + 112, bytes >> 61);
    d_internal_sha2_store64(_state->block + 120, bytes << 3);
    d_internal_sha512_blocks(h, _state->block, 1);

    for (i = 0; i < 8; ++i)
    {
        d_internal_sha2_store64(_digest + (8u * i), h[i]);
    }

    d_crypto_wipe(h, sizeof(h));
    d_crypto_wipe(_state, sizeof(*_state));

    return;
}

/*
d_crypto_sha512
  A state on the stack, run once.
*/
void
d_crypto_sha512(
    const void*    _data,
    size_t         _size,
    unsigned char* _digest
)
{
    struct dj_crypto_sha512 state;

    d_crypto_sha512_init(&state);
    d_crypto_sha512_update(&state, _data, _size);
    d_crypto_sha512_final(&state, _digest);

    return;
}
