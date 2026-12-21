/*******************************************************************************
* djinterp [core]                                                      dckdint.h
*
* Checked arithmetic on sizes.
*   d_ckd_add, d_ckd_sub and d_ckd_mul compute the sum, difference or product
* of two size_t values and say, in the same call, whether it fits: each stores
* the result through its first argument, wrapped as unsigned arithmetic
* wraps, and returns true when the exact value does not fit, as C23's
* ckd_add, ckd_sub and ckd_mul do. A size is then computed and checked once,
* before the call that uses it:
*         if (d_ckd_mul(&bytes, count, element_size)) { return false; }
*   The tier is chosen once, here, from env: C23's <stdckdint.h> where env
* finds it (D_ENV_C_HAS_STDCKDINT_H); else the compiler's checked builtins
* (D_ENV_COMPILER_HAS_OVERFLOW_BUILTINS: GCC 5 and later, Clang 3.8 and
* later, at every level of C and C++); else the portable test, a comparison
* for the sum and the difference and a division for the product, as memory's
* d_mem_*_would_overflow predicates test. Every tier gives the same answer
* and stores the same value; D_CKD_TIER names the one a build uses.
* Pre-defining D_ENV_C_HAS_STDCKDINT_H or D_ENV_COMPILER_HAS_OVERFLOW_BUILTINS
* to 0 builds a lower tier, which is how the tests reach all three.
*   It serves every module that computes a size from a count: an
* allocation, a copy's length, a buffer's growth.
*   The same three operations take uint64_t, for a count kept at 64 bits
* whatever size_t is (d_ckd_add_u64 and its kin), and intmax_t, for a signed
* quantity (d_ckd_add_imax and its kin), each at the same tier; and
* d_sat_add_u64, d_sat_sub_u64 and d_sat_mul_u64 clamp to the range instead,
* for a count that may stop growing but must never wrap.
*
* HOW TO USE
* ----------
*   Include it, and compute each size through it once, before the call that
* uses it:
*         size_t bytes;
*         if (d_ckd_mul(&bytes, count, element_size)) { return false; }
* It needs the framework root alone, and <stdckdint.h> at its top tier.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. env's D_ENV_C_HAS_STDCKDINT_H and
* D_ENV_COMPILER_HAS_OVERFLOW_BUILTINS choose the tier, and a build that defines
* either to 0 first gets a lower one.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/dckdint.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.04
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TIERS
    -----
    1.  The tier a build uses
         1.  D_CKD_TIER_STDCKDINT
         2.  D_CKD_TIER_BUILTINS
         3.  D_CKD_TIER_PORTABLE
         4.  D_CKD_TIER
2.  CHECKED ARITHMETIC
    ------------------
    1.  The operations
         1.  d_ckd_add
         2.  d_ckd_sub
         3.  d_ckd_mul
    2.  On uint64_t
    3.  On intmax_t
3.  SATURATING ARITHMETIC
    ---------------------
*/

#ifndef DJINTERP_C_DCKDINT_H
#define DJINTERP_C_DCKDINT_H 1

// djinterp
#include "./djinterp.h"  // framework root
// re_std
#include "../../re_std/c/cstdint/dstdint.h"  // uint64_t, intmax_t


//==============================================================================
// 1.  TIERS
//==============================================================================

// 1.1    The tier a build uses
//------------------------------------------------------------------------------
// 1.1.1
// D_CKD_TIER_STDCKDINT
//   constant: the best of the three tiers, C23's <stdckdint.h>.
#define D_CKD_TIER_STDCKDINT    3

// 1.1.2
// D_CKD_TIER_BUILTINS
//   constant: the middle tier, the compiler's checked builtins.
#define D_CKD_TIER_BUILTINS     2

// 1.1.3
// D_CKD_TIER_PORTABLE
//   constant: the last tier, the portable test, which every compiler has.
#define D_CKD_TIER_PORTABLE     1

// 1.1.4
// D_CKD_TIER
//   constant: the tier this build uses, the best env reports; a test reads
// it to say which one ran.
#if D_ENV_C_HAS_STDCKDINT_H
    #define D_CKD_TIER          D_CKD_TIER_STDCKDINT
#elif D_ENV_COMPILER_HAS_OVERFLOW_BUILTINS
    #define D_CKD_TIER          D_CKD_TIER_BUILTINS
#else
    #define D_CKD_TIER          D_CKD_TIER_PORTABLE
#endif  // D_ENV_C_HAS_STDCKDINT_H

// the top tier's operations
#if D_ENV_C_HAS_STDCKDINT_H
    #include <stdckdint.h>  // ckd_add, ckd_sub, ckd_mul
#endif  // D_ENV_C_HAS_STDCKDINT_H

// D_INTERNAL_CKD_SIZE_MAX
//   constant (internal): the largest size_t, spelled without <stdint.h>,
// which ISO C++98 does not have.
#define D_INTERNAL_CKD_SIZE_MAX ((size_t)-1)

// D_INTERNAL_CKD_U64_MAX
//   constant (internal): the largest uint64_t, spelled without a 64-bit
// literal, which ISO C++98 does not have.
#define D_INTERNAL_CKD_U64_MAX  ((uint64_t)-1)

//   C linkage for everything below, so that C and C++ see one set of names.
// Both spellings expand to nothing under a C compiler.
D_EXTERN_C_BEGIN


//==============================================================================
// 2.  CHECKED ARITHMETIC
//==============================================================================

// 2.1    The operations
//------------------------------------------------------------------------------
/**
 * @brief Adds two sizes, and says whether the sum fits in a size_t.
 *
 * @warning _result must point to a size_t; it may not be null.
 *
 * @param[out] _result  receives _a + _b; where the sum does not fit, it
 *                      receives the sum wrapped modulo SIZE_MAX + 1, as
 *                      unsigned addition gives it.
 * @param[in]  _a       the first addend.
 * @param[in]  _b       the second addend.
 * @return true when _a + _b exceeds SIZE_MAX, false when it fits.
 */
D_NODISCARD D_INLINE
bool
d_ckd_add(
    size_t* _result,
    size_t  _a,
    size_t  _b
)
{
#if (D_CKD_TIER == D_CKD_TIER_STDCKDINT)
    return ckd_add(_result,
                   _a,
                   _b);
#elif (D_CKD_TIER == D_CKD_TIER_BUILTINS)
    return D_ENV_COMPILER_ADD_OVERFLOW(_a,
                                       _b,
                                       _result);
#else
    *_result = _a + _b;

    return (*_result < _a);
#endif  // D_CKD_TIER
}

/**
 * @brief Subtracts one size from another, and says whether the difference
 *        fits in a size_t.
 *
 * @warning _result must point to a size_t; it may not be null.
 *
 * @param[out] _result  receives _a - _b; where _b exceeds _a, it receives the
 *                      difference wrapped modulo SIZE_MAX + 1, as unsigned
 *                      subtraction gives it.
 * @param[in]  _a       the minuend.
 * @param[in]  _b       the subtrahend.
 * @return true when _b exceeds _a, false when the difference fits.
 */
D_NODISCARD D_INLINE
bool
d_ckd_sub(
    size_t* _result,
    size_t  _a,
    size_t  _b
)
{
#if (D_CKD_TIER == D_CKD_TIER_STDCKDINT)
    return ckd_sub(_result,
                   _a,
                   _b);
#elif (D_CKD_TIER == D_CKD_TIER_BUILTINS)
    return D_ENV_COMPILER_SUB_OVERFLOW(_a,
                                       _b,
                                       _result);
#else
    *_result = _a - _b;

    return (_b > _a);
#endif  // D_CKD_TIER
}

/**
 * @brief Multiplies two sizes, and says whether the product fits in a
 *        size_t.
 *
 * @warning _result must point to a size_t; it may not be null.
 *
 * @param[out] _result  receives _a * _b; where the product does not fit, it
 *                      receives the product wrapped modulo SIZE_MAX + 1, as
 *                      unsigned multiplication gives it.
 * @param[in]  _a       the first factor: a count, typically.
 * @param[in]  _b       the second factor: an element's size, typically.
 * @return true when _a * _b exceeds SIZE_MAX, false when it fits.
 */
D_NODISCARD D_INLINE
bool
d_ckd_mul(
    size_t* _result,
    size_t  _a,
    size_t  _b
)
{
#if (D_CKD_TIER == D_CKD_TIER_STDCKDINT)
    return ckd_mul(_result,
                   _a,
                   _b);
#elif (D_CKD_TIER == D_CKD_TIER_BUILTINS)
    return D_ENV_COMPILER_MUL_OVERFLOW(_a,
                                       _b,
                                       _result);
#else
    *_result = _a * _b;

    // the division never produces the wrapped value it tests for
    return ( (_a != 0) &&
             (_b > (D_INTERNAL_CKD_SIZE_MAX / _a)) );
#endif  // D_CKD_TIER
}

// 2.2    On uint64_t
//------------------------------------------------------------------------------
/**
 * @brief Adds two 64-bit counts, and says whether the sum fits.
 *
 * @warning _result must point to a uint64_t; it may not be null.
 *
 * @param[out] _result  receives _a + _b, wrapped where it does not fit.
 * @param[in]  _a       the first addend.
 * @param[in]  _b       the second addend.
 * @return true when _a + _b exceeds UINT64_MAX, false when it fits.
 */
D_NODISCARD D_INLINE
bool
d_ckd_add_u64(
    uint64_t* _result,
    uint64_t  _a,
    uint64_t  _b
)
{
#if (D_CKD_TIER == D_CKD_TIER_STDCKDINT)
    return ckd_add(_result,
                   _a,
                   _b);
#elif (D_CKD_TIER == D_CKD_TIER_BUILTINS)
    return D_ENV_COMPILER_ADD_OVERFLOW(_a,
                                       _b,
                                       _result);
#else
    *_result = _a + _b;

    return (*_result < _a);
#endif  // D_CKD_TIER
}

/**
 * @brief Subtracts one 64-bit count from another, and says whether the
 *        difference fits.
 *
 * @warning _result must point to a uint64_t; it may not be null.
 *
 * @param[out] _result  receives _a - _b, wrapped where _b exceeds _a.
 * @param[in]  _a       the minuend.
 * @param[in]  _b       the subtrahend.
 * @return true when _b exceeds _a, false when the difference fits.
 */
D_NODISCARD D_INLINE
bool
d_ckd_sub_u64(
    uint64_t* _result,
    uint64_t  _a,
    uint64_t  _b
)
{
#if (D_CKD_TIER == D_CKD_TIER_STDCKDINT)
    return ckd_sub(_result,
                   _a,
                   _b);
#elif (D_CKD_TIER == D_CKD_TIER_BUILTINS)
    return D_ENV_COMPILER_SUB_OVERFLOW(_a,
                                       _b,
                                       _result);
#else
    *_result = _a - _b;

    return (_b > _a);
#endif  // D_CKD_TIER
}

/**
 * @brief Multiplies two 64-bit counts, and says whether the product fits.
 *
 * @warning _result must point to a uint64_t; it may not be null.
 *
 * @param[out] _result  receives _a * _b, wrapped where it does not fit.
 * @param[in]  _a       the first factor.
 * @param[in]  _b       the second factor.
 * @return true when _a * _b exceeds UINT64_MAX, false when it fits.
 */
D_NODISCARD D_INLINE
bool
d_ckd_mul_u64(
    uint64_t* _result,
    uint64_t  _a,
    uint64_t  _b
)
{
#if (D_CKD_TIER == D_CKD_TIER_STDCKDINT)
    return ckd_mul(_result,
                   _a,
                   _b);
#elif (D_CKD_TIER == D_CKD_TIER_BUILTINS)
    return D_ENV_COMPILER_MUL_OVERFLOW(_a,
                                       _b,
                                       _result);
#else
    *_result = _a * _b;

    // the division never produces the wrapped value it tests for
    return ( (_a != 0u) &&
             (_b > (D_INTERNAL_CKD_U64_MAX / _a)) );
#endif  // D_CKD_TIER
}

// 2.3    On intmax_t
//------------------------------------------------------------------------------
//   Only where the platform states intmax_t's limits: re_std leaves the type
// out where its `long long` is wider than a build can use. A result that
// does not fit is stored wrapped, as two's complement wraps it.
#if defined(INTMAX_MAX)

/**
 * @brief Adds two signed quantities, and says whether the sum fits in an
 *        intmax_t.
 *
 * @warning _result must point to an intmax_t; it may not be null.
 *
 * @param[out] _result  receives _a + _b, wrapped where it does not fit.
 * @param[in]  _a       the first addend.
 * @param[in]  _b       the second addend.
 * @return true when _a + _b is above INTMAX_MAX or below INTMAX_MIN, false
 *         when it fits.
 */
D_NODISCARD D_INLINE
bool
d_ckd_add_imax(
    intmax_t* _result,
    intmax_t  _a,
    intmax_t  _b
)
{
#if (D_CKD_TIER == D_CKD_TIER_STDCKDINT)
    return ckd_add(_result,
                   _a,
                   _b);
#elif (D_CKD_TIER == D_CKD_TIER_BUILTINS)
    return D_ENV_COMPILER_ADD_OVERFLOW(_a,
                                       _b,
                                       _result);
#else
    *_result = (intmax_t)((uintmax_t)_a + (uintmax_t)_b);

    return ( ( (_b > 0) &&
               (_a > (INTMAX_MAX - _b)) )  ||
             ( (_b < 0) &&
               (_a < (INTMAX_MIN - _b)) ) );
#endif  // D_CKD_TIER
}

/**
 * @brief Subtracts one signed quantity from another, and says whether the
 *        difference fits in an intmax_t.
 *
 * @warning _result must point to an intmax_t; it may not be null.
 *
 * @param[out] _result  receives _a - _b, wrapped where it does not fit.
 * @param[in]  _a       the minuend.
 * @param[in]  _b       the subtrahend.
 * @return true when _a - _b is above INTMAX_MAX or below INTMAX_MIN, false
 *         when it fits.
 */
D_NODISCARD D_INLINE
bool
d_ckd_sub_imax(
    intmax_t* _result,
    intmax_t  _a,
    intmax_t  _b
)
{
#if (D_CKD_TIER == D_CKD_TIER_STDCKDINT)
    return ckd_sub(_result,
                   _a,
                   _b);
#elif (D_CKD_TIER == D_CKD_TIER_BUILTINS)
    return D_ENV_COMPILER_SUB_OVERFLOW(_a,
                                       _b,
                                       _result);
#else
    *_result = (intmax_t)((uintmax_t)_a - (uintmax_t)_b);

    return ( ( (_b < 0) &&
               (_a > (INTMAX_MAX + _b)) )  ||
             ( (_b > 0) &&
               (_a < (INTMAX_MIN + _b)) ) );
#endif  // D_CKD_TIER
}

/**
 * @brief Multiplies two signed quantities, and says whether the product fits
 *        in an intmax_t.
 *
 * @warning _result must point to an intmax_t; it may not be null.
 *
 * @param[out] _result  receives _a * _b, wrapped where it does not fit.
 * @param[in]  _a       the first factor.
 * @param[in]  _b       the second factor.
 * @return true when _a * _b is above INTMAX_MAX or below INTMAX_MIN, false
 *         when it fits; exact at every pair, INTMAX_MIN's among them.
 */
D_NODISCARD D_INLINE
bool
d_ckd_mul_imax(
    intmax_t* _result,
    intmax_t  _a,
    intmax_t  _b
)
{
#if (D_CKD_TIER == D_CKD_TIER_STDCKDINT)
    return ckd_mul(_result,
                   _a,
                   _b);
#elif (D_CKD_TIER == D_CKD_TIER_BUILTINS)
    return D_ENV_COMPILER_MUL_OVERFLOW(_a,
                                       _b,
                                       _result);
#else
    *_result = (intmax_t)((uintmax_t)_a * (uintmax_t)_b);

    // each pair of signs bounded by a division that cannot itself overflow
    if (_a > 0)
    {
        return (_b > 0)
               ? (_a > (INTMAX_MAX / _b))
               : (_b < (INTMAX_MIN / _a));
    }

    // a negative or zero first factor
    return (_b > 0)
           ? (_a < (INTMAX_MIN / _b))
           : ( (_a != 0) &&
               (_b < (INTMAX_MAX / _a)) );
#endif  // D_CKD_TIER
}

#endif  // INTMAX_MAX


//==============================================================================
// 3.  SATURATING ARITHMETIC
//==============================================================================
//   A result past the range stops at its edge, for a count that may stop
// growing but must never wrap: a number of parses, a weight, a total kept in
// statistics.

/**
 * @brief Adds two 64-bit counts, stopping at UINT64_MAX.
 *
 * @param[in] _a  the first addend.
 * @param[in] _b  the second addend.
 * @return _a + _b, or UINT64_MAX when the sum does not fit.
 */
D_NODISCARD D_INLINE
uint64_t
d_sat_add_u64(
    uint64_t _a,
    uint64_t _b
)
{
    uint64_t sum = 0u;

    return d_ckd_add_u64(&sum,
                         _a,
                         _b)
           ? D_INTERNAL_CKD_U64_MAX
           : sum;
}

/**
 * @brief Subtracts one 64-bit count from another, stopping at 0.
 *
 * @param[in] _a  the minuend.
 * @param[in] _b  the subtrahend.
 * @return _a - _b, or 0 when _b exceeds _a.
 */
D_NODISCARD D_INLINE
uint64_t
d_sat_sub_u64(
    uint64_t _a,
    uint64_t _b
)
{
    return (_b > _a) ? 0u : (_a - _b);
}

/**
 * @brief Multiplies two 64-bit counts, stopping at UINT64_MAX.
 *
 * @param[in] _a  the first factor.
 * @param[in] _b  the second factor.
 * @return _a * _b, or UINT64_MAX when the product does not fit; 0 when either
 *         is 0.
 */
D_NODISCARD D_INLINE
uint64_t
d_sat_mul_u64(
    uint64_t _a,
    uint64_t _b
)
{
    uint64_t product = 0u;

    return d_ckd_mul_u64(&product,
                         _a,
                         _b)
           ? D_INTERNAL_CKD_U64_MAX
           : product;
}

D_EXTERN_C_END


#endif  // DJINTERP_C_DCKDINT_H
