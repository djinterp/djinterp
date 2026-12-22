/*******************************************************************************
* djinterp [utility]                                                     dhash.h
*
* Hashing: FNV-1a 64 and 32, splitmix64's finaliser and generator, a combine.
*   FNV-1a 64 folds each byte into a digest by an exclusive or and a multiply
* by the FNV prime, starting from the FNV basis: d_hash_fnv1a64_byte folds one,
* d_hash_fnv1a64_bytes and d_hash_fnv1a64_text fold a run, and
* d_hash_fnv1a64_u32 and d_hash_fnv1a64_u64 fold a value's bytes least
* significant first, so that a digest is the same on every byte order.
* d_hash_fnv1a64_fold folds a whole value with one exclusive or and one
* multiply, the word-at-a-time form a table's key uses where its bytes need no
* order. d_hash_fnv1a64_field32 and d_hash_fnv1a64_text_field32 fold a run's
* 32-bit length before its bytes, so that adjacent fields cannot run into one
* another: "ab" then "c" digests apart from "a" then "bc".
*   FNV-1a 32 is the same fold on a 32-bit digest, with its own basis and
* prime, for a table whose keys are 32 bits: d_hash_fnv1a32_bytes and
* d_hash_fnv1a32_text.
*   d_hash_splitmix64_finalize is splitmix64's output step, which spreads every
* bit of its input over every bit of its result; d_hash_splitmix64_next steps a
* splitmix64 generator and returns its next output; d_hash_combine64 folds a
* value into a seed as boost's hash_combine does, then multiplies by
* splitmix64's first constant.
*   One copy of each, where fourteen files across the framework wrote out the
* FNV prime, and parse and parsegen each kept their own fold and mix. None of
* these is a cryptographic hash: an adversary can make keys collide.
*
* HOW TO USE
* ----------
*   Start from D_HASH_FNV1A64_BASIS and fold what the key holds, in order:
*         uint64_t digest = D_HASH_FNV1A64_BASIS;
*         digest = d_hash_fnv1a64_text(digest, name);
*         digest = d_hash_fnv1a64_u32(digest, arity);
* A digest kept in a file or compared across builds is the same everywhere: no
* step depends on the byte order, the size of size_t or the compiler.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/dhash.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.19
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  FNV-1a 64
         1.  D_HASH_FNV1A64_BASIS
         2.  D_HASH_FNV1A64_PRIME
    2.  splitmix64
    3.  FNV-1a 32
         1.  D_HASH_FNV1A32_BASIS
         2.  D_HASH_FNV1A32_PRIME
2.  FNV-1a 64
    ---------
    1.  Bytes
    2.  Values
    3.  Fields
3.  FNV-1a 32
    ---------
4.  MIXING
    ------
*/

#ifndef DJINTERP_C_UTIL_DHASH_H
#define DJINTERP_C_UTIL_DHASH_H 1

// std
#include <stddef.h>  // size_t
#include <string.h>  // strlen
// djinterp
#include "../djinterp.h"  // framework root
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // uint32_t, uint64_t


//==============================================================================
// 1.  CONSTANTS
//==============================================================================
//   Each 64-bit constant is written as two 32-bit halves: a 64-bit literal is
// `long long` wherever `long` has 32 bits, and ISO C++98 has no `long long`.

// D_INTERNAL_HASH_U64
//   macro (internal): the uint64_t whose high and low halves are _hi and _lo.
#define D_INTERNAL_HASH_U64(_hi, _lo)                                         \
    ( ((uint64_t)(_hi) << 32) | (uint64_t)(_lo) )

// 1.1    FNV-1a 64
//------------------------------------------------------------------------------
// 1.1.1
// D_HASH_FNV1A64_BASIS
//   constant: FNV-1a 64's offset basis, 14695981039346656037.
#define D_HASH_FNV1A64_BASIS                                                  \
    D_INTERNAL_HASH_U64(0xcbf29ce4UL,                                         \
                        0x84222325UL)

// 1.1.2
// D_HASH_FNV1A64_PRIME
//   constant: FNV-1a 64's prime, 1099511628211.
#define D_HASH_FNV1A64_PRIME                                                  \
    D_INTERNAL_HASH_U64(0x00000100UL,                                         \
                        0x000001b3UL)

// 1.2    splitmix64
//------------------------------------------------------------------------------
// D_INTERNAL_HASH_GOLDEN
//   constant (internal): 2^64 divided by the golden ratio, splitmix64's step.
#define D_INTERNAL_HASH_GOLDEN                                                \
    D_INTERNAL_HASH_U64(0x9e3779b9UL,                                         \
                        0x7f4a7c15UL)

// D_INTERNAL_HASH_MIX_A
//   constant (internal): splitmix64's first multiplier.
#define D_INTERNAL_HASH_MIX_A                                                 \
    D_INTERNAL_HASH_U64(0xbf58476dUL,                                         \
                        0x1ce4e5b9UL)

// D_INTERNAL_HASH_MIX_B
//   constant (internal): splitmix64's second multiplier.
#define D_INTERNAL_HASH_MIX_B                                                 \
    D_INTERNAL_HASH_U64(0x94d049bbUL,                                         \
                        0x133111ebUL)

// 1.3    FNV-1a 32
//------------------------------------------------------------------------------
// 1.3.1
// D_HASH_FNV1A32_BASIS
//   constant: FNV-1a 32's offset basis, 2166136261.
#define D_HASH_FNV1A32_BASIS  ((uint32_t)0x811c9dc5UL)

// 1.3.2
// D_HASH_FNV1A32_PRIME
//   constant: FNV-1a 32's prime, 16777619.
#define D_HASH_FNV1A32_PRIME  ((uint32_t)0x01000193UL)

//   C linkage for everything below, so that C and C++ see one set of names.
D_EXTERN_C_BEGIN


//==============================================================================
// 2.  FNV-1a 64
//==============================================================================

// 2.1    Bytes
//------------------------------------------------------------------------------
/**
 * @brief Folds one byte into an FNV-1a 64 digest.
 *
 * @param[in] _digest  the digest so far; D_HASH_FNV1A64_BASIS to begin.
 * @param[in] _byte    the byte; only its low eight bits are folded.
 * @return the digest with the byte folded in.
 */
D_NODISCARD D_INLINE
uint64_t
d_hash_fnv1a64_byte(
    uint64_t _digest,
    uint32_t _byte
)
{
    return (_digest ^ (uint64_t)(_byte & 0xFFu)) * D_HASH_FNV1A64_PRIME;
}

/**
 * @brief Folds a run of bytes into an FNV-1a 64 digest, in order.
 *
 * @param[in] _digest  the digest so far; D_HASH_FNV1A64_BASIS to begin.
 * @param[in] _data    the bytes; may be NULL when `_size` is 0.
 * @param[in] _size    how many.
 * @return the digest with every byte folded in.
 */
D_NODISCARD D_INLINE
uint64_t
d_hash_fnv1a64_bytes(
    uint64_t    _digest,
    const void* _data,
    size_t      _size
)
{
    const unsigned char* const bytes = (const unsigned char*)_data;

    // every byte, in order
    for (size_t at = 0u; at < _size; ++at)
    {
        _digest = (_digest ^ (uint64_t)bytes[at]) * D_HASH_FNV1A64_PRIME;
    }

    return _digest;
}

/**
 * @brief Folds a NUL-terminated text's bytes into an FNV-1a 64 digest, its
 *        terminator left out.
 *
 * @param[in] _digest  the digest so far; D_HASH_FNV1A64_BASIS to begin.
 * @param[in] _text    the text; NULL folds as the empty text, which is
 *                     nothing.
 * @return the digest with the text's bytes folded in.
 */
D_NODISCARD D_INLINE
uint64_t
d_hash_fnv1a64_text(
    uint64_t    _digest,
    const char* _text
)
{
    return (_text != NULL)
           ? d_hash_fnv1a64_bytes(_digest,
                                  _text,
                                  strlen(_text))
           : _digest;
}

// 2.2    Values
//------------------------------------------------------------------------------
/**
 * @brief Folds a 32-bit value's four bytes into an FNV-1a 64 digest, least
 *        significant first.
 *
 * @param[in] _digest  the digest so far.
 * @param[in] _value   the value.
 * @return the digest with its bytes folded in; the same on every byte order.
 */
D_NODISCARD D_INLINE
uint64_t
d_hash_fnv1a64_u32(
    uint64_t _digest,
    uint32_t _value
)
{
    // the four bytes, least significant first
    for (uint32_t shift = 0u; shift < 32u; shift += 8u)
    {
        _digest = d_hash_fnv1a64_byte(_digest,
                                      _value >> shift);
    }

    return _digest;
}

/**
 * @brief Folds a 64-bit value's eight bytes into an FNV-1a 64 digest, least
 *        significant first.
 *
 * @param[in] _digest  the digest so far.
 * @param[in] _value   the value.
 * @return the digest with its bytes folded in; the same on every byte order.
 */
D_NODISCARD D_INLINE
uint64_t
d_hash_fnv1a64_u64(
    uint64_t _digest,
    uint64_t _value
)
{
    // the eight bytes, least significant first
    for (uint32_t shift = 0u; shift < 64u; shift += 8u)
    {
        _digest = d_hash_fnv1a64_byte(_digest,
                                      (uint32_t)(_value >> shift));
    }

    return _digest;
}

/**
 * @brief Folds a whole value into an FNV-1a 64 digest with one exclusive or
 *        and one multiply.
 *
 * @note Not FNV-1a over the value's bytes, which d_hash_fnv1a64_u64 is: the
 *       word-at-a-time form, for a key whose words need no byte order.
 *
 * @param[in] _digest  the digest so far.
 * @param[in] _value   the value.
 * @return (`_digest` ^ `_value`) * D_HASH_FNV1A64_PRIME.
 */
D_NODISCARD D_INLINE
uint64_t
d_hash_fnv1a64_fold(
    uint64_t _digest,
    uint64_t _value
)
{
    return (_digest ^ _value) * D_HASH_FNV1A64_PRIME;
}

// 2.3    Fields
//------------------------------------------------------------------------------
/**
 * @brief Folds a run of bytes as a field: its length's four bytes, least
 *        significant first, then the bytes.
 *
 * @param[in] _digest  the digest so far.
 * @param[in] _data    the bytes; may be NULL when `_size` is 0.
 * @param[in] _size    how many.
 * @return the digest with the field folded in.
 */
D_NODISCARD D_INLINE
uint64_t
d_hash_fnv1a64_field32(
    uint64_t    _digest,
    const void* _data,
    uint32_t    _size
)
{
    return d_hash_fnv1a64_bytes(d_hash_fnv1a64_u32(_digest,
                                                   _size),
                                _data,
                                (size_t)_size);
}

/**
 * @brief Folds a NUL-terminated text as a field: its length's four bytes,
 *        then its bytes, its terminator left out.
 *
 * @param[in] _digest  the digest so far.
 * @param[in] _text    the text; NULL folds as the empty text, a length of 0.
 *                     Its length is taken modulo 2^32.
 * @return the digest with the field folded in.
 */
D_NODISCARD D_INLINE
uint64_t
d_hash_fnv1a64_text_field32(
    uint64_t    _digest,
    const char* _text
)
{
    const char* const text = (_text != NULL) ? _text : "";

    return d_hash_fnv1a64_field32(_digest,
                                  text,
                                  (uint32_t)strlen(text));
}


//==============================================================================
// 3.  FNV-1a 32
//==============================================================================

/**
 * @brief Folds a run of bytes into an FNV-1a 32 digest, in order.
 *
 * @param[in] _digest  the digest so far; D_HASH_FNV1A32_BASIS to begin.
 * @param[in] _data    the bytes; may be NULL when `_size` is 0.
 * @param[in] _size    how many.
 * @return the digest with every byte folded in.
 */
D_NODISCARD D_INLINE
uint32_t
d_hash_fnv1a32_bytes(
    uint32_t    _digest,
    const void* _data,
    size_t      _size
)
{
    const unsigned char* const bytes = (const unsigned char*)_data;

    // every byte, in order
    for (size_t at = 0u; at < _size; ++at)
    {
        _digest = (uint32_t)((_digest ^ (uint32_t)bytes[at]) *
                             D_HASH_FNV1A32_PRIME);
    }

    return _digest;
}

/**
 * @brief Folds a string's bytes, its terminator left out, into an FNV-1a 32
 *        digest.
 *
 * @param[in] _digest  the digest so far; D_HASH_FNV1A32_BASIS to begin.
 * @param[in] _text    the string; NULL folds nothing.
 * @return the digest with every byte of the string folded in.
 */
D_NODISCARD D_INLINE
uint32_t
d_hash_fnv1a32_text(
    uint32_t    _digest,
    const char* _text
)
{
    // a null string folds nothing
    if (!_text)
    {
        return _digest;
    }

    return d_hash_fnv1a32_bytes(_digest,
                                _text,
                                strlen(_text));
}


//==============================================================================
// 4.  MIXING
//==============================================================================

/**
 * @brief splitmix64's finaliser: spreads every bit of a value over every bit
 *        of the result.
 *
 * @param[in] _value  the value.
 * @return the value after splitmix64's three shifts and two multiplies; a
 *         bijection on 64-bit values, so distinct inputs stay distinct.
 */
D_NODISCARD D_INLINE
uint64_t
d_hash_splitmix64_finalize(
    uint64_t _value
)
{
    _value ^= _value >> 30;
    _value *= D_INTERNAL_HASH_MIX_A;
    _value ^= _value >> 27;
    _value *= D_INTERNAL_HASH_MIX_B;
    _value ^= _value >> 31;

    return _value;
}

/**
 * @brief Steps a splitmix64 generator and returns its next output.
 *
 * @param[in,out] _state  the generator's state; advanced by splitmix64's
 *                        golden step.
 * @return the finaliser of the new state: from a state of 0, splitmix64's
 *         published sequence, 0xe220a8397b1dcdaf first.
 *
 * Fast and well spread, for test data, jitter or names; not for anything an
 * adversary must not predict.
 */
D_INLINE
uint64_t
d_hash_splitmix64_next(
    uint64_t* _state
)
{
    *_state += D_INTERNAL_HASH_GOLDEN;

    return d_hash_splitmix64_finalize(*_state);
}

/**
 * @brief Folds a value into a seed, as boost's hash_combine does, then
 *        multiplies by splitmix64's first constant.
 *
 * @param[in] _seed   the seed so far.
 * @param[in] _value  the value.
 * @return (`_seed` ^ (`_value` + the golden step + (`_seed` << 6) + (`_seed`
 *         >> 2))) times splitmix64's first multiplier.
 */
D_NODISCARD D_INLINE
uint64_t
d_hash_combine64(
    uint64_t _seed,
    uint64_t _value
)
{
    _seed ^= _value + D_INTERNAL_HASH_GOLDEN + (_seed << 6) + (_seed >> 2);

    return _seed * D_INTERNAL_HASH_MIX_A;
}

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_DHASH_H
