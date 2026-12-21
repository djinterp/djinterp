/*******************************************************************************
* djinterp [core]                                                         dbit.h
*
* Bit counts, and loads and stores in a fixed byte order.
*   d_bit_count_ones32 and d_bit_count_ones64 count a value's set bits, and
* d_bit_trailing_zeros32 and d_bit_trailing_zeros64 the clear bits below its
* lowest set one, as C23's <stdbit.h> stdc_count_ones and stdc_trailing_zeros
* do: a value of 0 has as many trailing zeros as it has bits.
*   d_load_le16 to d_load_be64 read an unsigned value from bytes in the order a
* format gives, and d_store_le16 to d_store_be64 write one: a byte at a time,
* so a pointer needs no alignment and the result is the same on every host.
*   The tier of the counts is chosen once, here, from env: the compiler's
* builtins where env finds them (D_ENV_COMPILER_HAS_BIT_BUILTINS: GCC 3.4 and
* later, Clang); else the portable forms, a parallel sum for the ones and a de
* Bruijn table for the zeros. Both give the same answers; D_BIT_TIER names the
* one a build uses. Pre-defining D_ENV_COMPILER_HAS_BIT_BUILTINS to 0 builds
* the portable tier, which is how the tests reach both.
*
* HOW TO USE
* ----------
*   Include it, and read or write a field where a format puts it:
*         const uint32_t length = d_load_le32(header + 4u);
*         d_store_be16(packet, port);
* It needs the framework root alone.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. env's D_ENV_COMPILER_HAS_BIT_BUILTINS
* chooses the tier, and a build that defines it to 0 first gets the portable
* one.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/dbit.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.19
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TIERS
    -----
    1.  The tier a build uses
         1.  D_BIT_TIER_BUILTINS
         2.  D_BIT_TIER_PORTABLE
         3.  D_BIT_TIER
2.  BIT COUNTS
    ----------
    1.  Ones
    2.  Trailing zeros
3.  BYTE ORDER
    ----------
    1.  Little-endian
    2.  Big-endian
*/

#ifndef DJINTERP_C_DBIT_H
#define DJINTERP_C_DBIT_H 1

// djinterp
#include "./djinterp.h"  // framework root
// re_std
#include "../../re_std/c/cstdint/dstdint.h"  // uint16_t, uint32_t, uint64_t


//==============================================================================
// 1.  TIERS
//==============================================================================

// 1.1    The tier a build uses
//------------------------------------------------------------------------------
// 1.1.1
// D_BIT_TIER_BUILTINS
//   constant: the better tier, the compiler's builtins.
#define D_BIT_TIER_BUILTINS     2

// 1.1.2
// D_BIT_TIER_PORTABLE
//   constant: the portable tier, which every compiler has.
#define D_BIT_TIER_PORTABLE     1

// 1.1.3
// D_BIT_TIER
//   constant: the tier this build uses, the best env reports; a test reads it
// to say which one ran.
#if D_ENV_COMPILER_HAS_BIT_BUILTINS
    #define D_BIT_TIER          D_BIT_TIER_BUILTINS
#else
    #define D_BIT_TIER          D_BIT_TIER_PORTABLE
#endif  // D_ENV_COMPILER_HAS_BIT_BUILTINS

// D_INTERNAL_BIT_U64
//   macro (internal): the uint64_t whose high and low halves are _hi and _lo;
// ISO C++98 has no 64-bit literal.
#define D_INTERNAL_BIT_U64(_hi, _lo)                                          \
    ( ((uint64_t)(_hi) << 32) | (uint64_t)(_lo) )

//   C linkage for everything below, so that C and C++ see one set of names.
D_EXTERN_C_BEGIN


//==============================================================================
// 2.  BIT COUNTS
//==============================================================================

// 2.1    Ones
//------------------------------------------------------------------------------
/**
 * @brief Counts the set bits of a 64-bit value.
 *
 * @param[in] _value  the value.
 * @return how many of its 64 bits are 1, from 0 to 64.
 */
D_NODISCARD D_INLINE
unsigned int
d_bit_count_ones64(
    uint64_t _value
)
{
#if (D_BIT_TIER == D_BIT_TIER_BUILTINS)
    return (unsigned int)__builtin_popcountll(_value);
#else
    const uint64_t fives   = D_INTERNAL_BIT_U64(0x55555555UL,
                                                0x55555555UL);
    const uint64_t threes  = D_INTERNAL_BIT_U64(0x33333333UL,
                                                0x33333333UL);
    const uint64_t nibbles = D_INTERNAL_BIT_U64(0x0F0F0F0FUL,
                                                0x0F0F0F0FUL);
    const uint64_t ones    = D_INTERNAL_BIT_U64(0x01010101UL,
                                                0x01010101UL);

    // each pair, then each nibble, then each byte holds its own count
    _value = _value - ((_value >> 1) & fives);
    _value = (_value & threes) + ((_value >> 2) & threes);
    _value = (_value + (_value >> 4)) & nibbles;

    return (unsigned int)((_value * ones) >> 56);
#endif  // D_BIT_TIER
}

/**
 * @brief Counts the set bits of a 32-bit value.
 *
 * @param[in] _value  the value.
 * @return how many of its 32 bits are 1, from 0 to 32.
 */
D_NODISCARD D_INLINE
unsigned int
d_bit_count_ones32(
    uint32_t _value
)
{
    return d_bit_count_ones64((uint64_t)_value);
}

// 2.2    Trailing zeros
//------------------------------------------------------------------------------
/**
 * @brief Counts the clear bits below a 64-bit value's lowest set one.
 *
 * @param[in] _value  the value.
 * @return the index of its lowest set bit, from 0 to 63; 64 for 0.
 */
D_NODISCARD D_INLINE
unsigned int
d_bit_trailing_zeros64(
    uint64_t _value
)
{
    // a value with no set bit has all of its bits clear
    if (_value == 0u)
    {
        return 64u;
    }

#if (D_BIT_TIER == D_BIT_TIER_BUILTINS)
    return (unsigned int)__builtin_ctzll(_value);
#else
    static const unsigned char table[64] =
    {
         0,  1,  2, 53,  3,  7, 54, 27,  4, 38, 41,  8, 34, 55, 48, 28,
        62,  5, 39, 46, 44, 42, 22,  9, 24, 35, 59, 56, 49, 18, 29, 11,
        63, 52,  6, 26, 37, 40, 33, 47, 61, 45, 43, 21, 23, 58, 17, 10,
        51, 25, 36, 32, 60, 20, 57, 16, 50, 31, 19, 15, 30, 14, 13, 12
    };
    const uint64_t debruijn = D_INTERNAL_BIT_U64(0x022FDD63UL,
                                                 0xCC95386DUL);
    const uint64_t lowest   = _value & (~_value + 1u);

    return (unsigned int)table[(unsigned int)((lowest * debruijn) >> 58)];
#endif  // D_BIT_TIER
}

/**
 * @brief Counts the clear bits below a 32-bit value's lowest set one.
 *
 * @param[in] _value  the value.
 * @return the index of its lowest set bit, from 0 to 31; 32 for 0.
 */
D_NODISCARD D_INLINE
unsigned int
d_bit_trailing_zeros32(
    uint32_t _value
)
{
    return (_value == 0u)
           ? 32u
           : d_bit_trailing_zeros64((uint64_t)_value);
}


//==============================================================================
// 3.  BYTE ORDER
//==============================================================================
//   Each reads or writes a byte at a time: no alignment is needed, and no
// host's own byte order is consulted.

// 3.1    Little-endian
//------------------------------------------------------------------------------
/**
 * @brief Reads 16 bits stored least significant byte first.
 *
 * @param[in] _bytes  the first of two bytes; not NULL.
 * @return the value.
 */
D_NODISCARD D_INLINE
uint16_t
d_load_le16(
    const void* _bytes
)
{
    const unsigned char* const at = (const unsigned char*)_bytes;

    return (uint16_t)( (uint32_t)at[0] |
                       ((uint32_t)at[1] << 8) );
}

/**
 * @brief Reads 32 bits stored least significant byte first.
 *
 * @param[in] _bytes  the first of four bytes; not NULL.
 * @return the value.
 */
D_NODISCARD D_INLINE
uint32_t
d_load_le32(
    const void* _bytes
)
{
    const unsigned char* const at = (const unsigned char*)_bytes;

    return (uint32_t)at[0]          |
           ((uint32_t)at[1] << 8)   |
           ((uint32_t)at[2] << 16)  |
           ((uint32_t)at[3] << 24);
}

/**
 * @brief Reads 64 bits stored least significant byte first.
 *
 * @param[in] _bytes  the first of eight bytes; not NULL.
 * @return the value.
 */
D_NODISCARD D_INLINE
uint64_t
d_load_le64(
    const void* _bytes
)
{
    const unsigned char* const at = (const unsigned char*)_bytes;

    return (uint64_t)d_load_le32(at) |
           ((uint64_t)d_load_le32(at + 4) << 32);
}

/**
 * @brief Writes 16 bits least significant byte first.
 *
 * @param[out] _bytes  the first of two bytes; not NULL.
 * @param[in]  _value  the value.
 */
D_INLINE
void
d_store_le16(
    void*    _bytes,
    uint16_t _value
)
{
    unsigned char* const at = (unsigned char*)_bytes;

    at[0] = (unsigned char)(_value & 0xFFu);
    at[1] = (unsigned char)((_value >> 8) & 0xFFu);

    return;
}

/**
 * @brief Writes 32 bits least significant byte first.
 *
 * @param[out] _bytes  the first of four bytes; not NULL.
 * @param[in]  _value  the value.
 */
D_INLINE
void
d_store_le32(
    void*    _bytes,
    uint32_t _value
)
{
    unsigned char* const at = (unsigned char*)_bytes;

    at[0] = (unsigned char)(_value & 0xFFu);
    at[1] = (unsigned char)((_value >> 8) & 0xFFu);
    at[2] = (unsigned char)((_value >> 16) & 0xFFu);
    at[3] = (unsigned char)((_value >> 24) & 0xFFu);

    return;
}

/**
 * @brief Writes 64 bits least significant byte first.
 *
 * @param[out] _bytes  the first of eight bytes; not NULL.
 * @param[in]  _value  the value.
 */
D_INLINE
void
d_store_le64(
    void*    _bytes,
    uint64_t _value
)
{
    unsigned char* const at = (unsigned char*)_bytes;

    d_store_le32(at,
                 (uint32_t)(_value & 0xFFFFFFFFu));
    d_store_le32(at + 4,
                 (uint32_t)(_value >> 32));

    return;
}

// 3.2    Big-endian
//------------------------------------------------------------------------------
/**
 * @brief Reads 16 bits stored most significant byte first.
 *
 * @param[in] _bytes  the first of two bytes; not NULL.
 * @return the value.
 */
D_NODISCARD D_INLINE
uint16_t
d_load_be16(
    const void* _bytes
)
{
    const unsigned char* const at = (const unsigned char*)_bytes;

    return (uint16_t)( ((uint32_t)at[0] << 8) |
                       (uint32_t)at[1] );
}

/**
 * @brief Reads 32 bits stored most significant byte first.
 *
 * @param[in] _bytes  the first of four bytes; not NULL.
 * @return the value.
 */
D_NODISCARD D_INLINE
uint32_t
d_load_be32(
    const void* _bytes
)
{
    const unsigned char* const at = (const unsigned char*)_bytes;

    return ((uint32_t)at[0] << 24)  |
           ((uint32_t)at[1] << 16)  |
           ((uint32_t)at[2] << 8)   |
           (uint32_t)at[3];
}

/**
 * @brief Reads 64 bits stored most significant byte first.
 *
 * @param[in] _bytes  the first of eight bytes; not NULL.
 * @return the value.
 */
D_NODISCARD D_INLINE
uint64_t
d_load_be64(
    const void* _bytes
)
{
    const unsigned char* const at = (const unsigned char*)_bytes;

    return ((uint64_t)d_load_be32(at) << 32) |
           (uint64_t)d_load_be32(at + 4);
}

/**
 * @brief Writes 16 bits most significant byte first.
 *
 * @param[out] _bytes  the first of two bytes; not NULL.
 * @param[in]  _value  the value.
 */
D_INLINE
void
d_store_be16(
    void*    _bytes,
    uint16_t _value
)
{
    unsigned char* const at = (unsigned char*)_bytes;

    at[0] = (unsigned char)((_value >> 8) & 0xFFu);
    at[1] = (unsigned char)(_value & 0xFFu);

    return;
}

/**
 * @brief Writes 32 bits most significant byte first.
 *
 * @param[out] _bytes  the first of four bytes; not NULL.
 * @param[in]  _value  the value.
 */
D_INLINE
void
d_store_be32(
    void*    _bytes,
    uint32_t _value
)
{
    unsigned char* const at = (unsigned char*)_bytes;

    at[0] = (unsigned char)((_value >> 24) & 0xFFu);
    at[1] = (unsigned char)((_value >> 16) & 0xFFu);
    at[2] = (unsigned char)((_value >> 8) & 0xFFu);
    at[3] = (unsigned char)(_value & 0xFFu);

    return;
}

/**
 * @brief Writes 64 bits most significant byte first.
 *
 * @param[out] _bytes  the first of eight bytes; not NULL.
 * @param[in]  _value  the value.
 */
D_INLINE
void
d_store_be64(
    void*    _bytes,
    uint64_t _value
)
{
    unsigned char* const at = (unsigned char*)_bytes;

    d_store_be32(at,
                 (uint32_t)(_value >> 32));
    d_store_be32(at + 4,
                 (uint32_t)(_value & 0xFFFFFFFFu));

    return;
}

D_EXTERN_C_END


#endif  // DJINTERP_C_DBIT_H
