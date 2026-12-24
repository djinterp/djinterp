/*******************************************************************************
* djinterp [memory]                                                    dmemory.h
*
* The C library's memory operations, the same on every platform: copying,
* duplicating and filling bytes, each plain and bounded.
*   d_memcpy and d_memset are memcpy and memset that refuse a NULL pointer.
* d_memcpy_s and d_memset_s are Annex K's memcpy_s and memset_s, which most C
* libraries leave out, and d_memdup and d_memdup_s copy into memory they
* allocate, which ISO C has no function for. The libraries differ this much:
*
* +---------------+--------+----------+--------+----------+--------+----------+
* | Env / libc    | memcpy | memcpy_s | memdup | memdup_s | memset | memset_s |
* +---------------+--------+----------+--------+----------+--------+----------+
* | ISO C90-C99   |  yes   |    no    |   no   |    no    |  yes   |    no    |
* | ISO C11-C23   |  yes   |   opt.   |   no   |    no    |  yes   |   opt.   |
* | MSVC / UCRT   |  yes   |   yes    |   no   |    no    |  yes   |    no    |
* | GCC / glibc   |  yes   |    no    |   no   |    no    |  yes   |    no    |
* | Clang / glibc |  yes   |    no    |   no   |    no    |  yes   |    no    |
* | GCC/MinGW-w64 |  yes   |   yes    |   no   |    no    |  yes   |    no    |
* | Clang/MinGW   |  yes   |   yes    |   no   |    no    |  yes   |    no    |
* | Apple libc    |  yes   |    no    |   no   |    no    |  yes   |   yes    |
* | Solaris libc  |  yes   |   yes    |   no   |    no    |  yes   |   yes    |
* +---------------+--------+----------+--------+----------+--------+----------+
*
*   Microsoft's UCRT has memcpy_s but not memset_s, and most GCC and Clang
* environments have neither, nor Annex K's errno_t, rsize_t and RSIZE_MAX.
* d_memcpy_s uses the platform's memcpy_s where there is one and does the work
* itself elsewhere. d_memset_s always writes through volatile, so a compiler
* cannot drop the clearing of a buffer that is never read again, as it may
* drop a memset. Section 1 says why none of Annex K's own names is declared.
*
* HOW TO USE
* ----------
*   Call the bounded functions where a size comes from outside, and check
* their result: 0, or an <errno.h> code.
*
*     if (d_memcpy_s(buffer, sizeof(buffer), _input, _length) != 0)
*     {
*         // refused: buffer is cleared, or untouched for a bad pointer
*     }
*
*     d_memset_s(key, sizeof(key), 0, sizeof(key));  // not optimized away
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
* path:      /inc/djinterp/c/memory/dmemory.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.03.03
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ERROR CODES AND LIMITS
    ----------------------
2.  MEMORY OPERATIONS
    -----------------
    1.  Copying
    2.  Duplicating
    3.  Filling
*/

#ifndef DJINTERP_C_MEMORY_DMEMORY_H
#define DJINTERP_C_MEMORY_DMEMORY_H 1

// std
#include <errno.h>        // ERANGE, and EINVAL and EOVERFLOW if defined
#include <stddef.h>       // size_t
// djinterp
#include "../djinterp.h"                 // framework root
#include "../../env/c/env_attributes.h"  // D_NODISCARD
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // SIZE_MAX, uintptr_t


//==============================================================================
// 1.  ERROR CODES AND LIMITS
//==============================================================================
// the bounded functions report failure through <errno.h>'s codes. This header
// declares none of Annex K's names (errno_t, rsize_t, RSIZE_MAX): a typedef is
// invisible to the preprocessor, so no header can tell whether the C library
// already declared one, and declaring it twice is an error before C11 (macOS,
// MinGW-w64 and MSVC all declare both). The bounded functions take size_t and
// return int, the types those names stand for everywhere, and
// D_MEMORY_RSIZE_MAX stands in for RSIZE_MAX.

// EINVAL
//   constant: fallback for the error code of an invalid argument, for a C
// library whose <errno.h> lacks it (ISO C guarantees only ERANGE of the three).
#ifndef EINVAL
    #define EINVAL 22
#endif  // EINVAL

// EOVERFLOW
//   constant: fallback for the error code of a value too large for its type.
#ifndef EOVERFLOW
    #define EOVERFLOW 75
#endif  // EOVERFLOW

// D_MEMORY_RSIZE_MAX
//   constant: the largest size the bounded functions accept: RSIZE_MAX where
// the C library defines it, otherwise SIZE_MAX / 2, as Annex K recommends, so
// that a negative size converted to size_t is refused rather than obeyed.
#if defined(RSIZE_MAX)
    #define D_MEMORY_RSIZE_MAX RSIZE_MAX
#else
    #define D_MEMORY_RSIZE_MAX (SIZE_MAX >> 1)
#endif  // RSIZE_MAX

D_EXTERN_C_BEGIN


//==============================================================================
// 2.  MEMORY OPERATIONS
//==============================================================================

// 2.1    Copying
//------------------------------------------------------------------------------
/**
 * @brief Copies bytes, as memcpy does, refusing a `NULL` pointer.
 *
 * @param[out] _destination  where the bytes go.
 * @param[in]  _source       the bytes to copy.
 * @param[in]  _amount       how many bytes.
 * @pre the two regions do not overlap.
 * @return `_destination`, or `NULL` when either pointer is `NULL`, and then
 *         nothing is copied.
 */
void*
d_memcpy(
    void*       _destination,
    const void* _source,
    size_t      _amount
);

/**
 * @brief Copies bytes when they fit in the destination, as Annex K's
 *        memcpy_s does.
 *
 * @note After a failure with a destination of an admissible size, the
 *       destination is cleared, so it never holds part of a copy.
 *
 * @param[out] _destination       where the bytes go.
 * @param[in]  _destination_size  its size in bytes.
 * @param[in]  _source            the bytes to copy.
 * @param[in]  _amount            how many bytes.
 * @return 0; `EINVAL` for a `NULL` pointer, a size above D_MEMORY_RSIZE_MAX
 *         (nothing written) or regions that overlap; or `ERANGE` when
 *         `_amount` exceeds `_destination_size`.
 */
int
d_memcpy_s(
    void*       _destination,
    size_t      _destination_size,
    const void* _source,
    size_t      _amount
);

// 2.2    Duplicating
//------------------------------------------------------------------------------
/**
 * @brief Copies bytes into memory it allocates.
 *
 * @warning Allocates: the caller frees the copy with free.
 *
 * @param[in] _source  the bytes to copy.
 * @param[in] _size    how many bytes.
 * @return the copy, or `NULL` when `_source` is `NULL` or the allocation
 *         fails.
 */
D_NODISCARD
void*
d_memdup(
    const void* _source,
    size_t      _size
);

/**
 * @brief Copies bytes into memory it allocates, through d_memcpy_s.
 *
 * @warning Allocates: the caller frees the copy with free.
 *
 * @param[in] _source  the bytes to copy.
 * @param[in] _size    how many bytes; not 0.
 * @return the copy, or `NULL` when `_source` is `NULL`, when `_size` is 0 or
 *         above D_MEMORY_RSIZE_MAX (refused before anything is allocated),
 *         or when the allocation or the copy fails.
 */
D_NODISCARD
void*
d_memdup_s(
    const void* _source,
    size_t      _size
);

// 2.3    Filling
//------------------------------------------------------------------------------
/**
 * @brief Fills bytes with a value, as memset does, refusing a `NULL`
 *        pointer.
 *
 * @param[out] _ptr     the bytes to fill.
 * @param[in]  _value   the value, converted to unsigned char.
 * @param[in]  _amount  how many bytes.
 * @return `_ptr`, or `NULL` when `_ptr` is `NULL`.
 */
void*
d_memset(
    void*  _ptr,
    int    _value,
    size_t _amount
);

/**
 * @brief Fills bytes through volatile writes, which the compiler may not
 *        remove, as Annex K's memset_s does.
 *
 * @note Clear a secret with it: a memset of a buffer that is never read
 *       again may be dropped as a dead store, and this fill may not.
 *
 * @param[out] _destination       the bytes to fill.
 * @param[in]  _destination_size  their size in bytes.
 * @param[in]  _ch                the value, converted to unsigned char.
 * @param[in]  _count             how many bytes to fill.
 * @return 0; `EINVAL` for a `NULL` destination or a size above
 *         D_MEMORY_RSIZE_MAX, with nothing written; or `ERANGE` when `_count`
 *         exceeds `_destination_size`, after the whole destination is filled.
 */
int
d_memset_s(
    void*  _destination,
    size_t _destination_size,
    int    _ch,
    size_t _count
);

D_EXTERN_C_END


#endif  // DJINTERP_C_MEMORY_DMEMORY_H
