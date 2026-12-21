/*******************************************************************************
* djinterp [utility]                                            archive_detect.h
*
* Probes of a container's structure, over its bytes alone: whether a blob is a
* whole zip (its front signature and a findable end-of-central-directory), how
* many members a zip's directory claims, which method each of its members
* used, whether a blob carries the gzip framing or the ustar magic, and
* whether a tar ends with its two zero blocks.
*   They answer "this looks like format X with N members", not exactness to
* the bit, and need no backend: a test, a sniffer or a diagnostic can ask them
* of any bytes. The kernel's recognition rules are d_format_signature_matches
* and d_format_detect (archive_common.h); the C++ face, archive_detect.hpp,
* is these probes over a std::string.
*
* HOW TO USE
* ----------
*     d_archive_looks_like_zip(blob, size);
*     d_archive_zip_total_entries(blob, size);    // -1 with no directory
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
* path:      /inc/djinterp/c/util/archive/archive_detect.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE PROBES
    ----------
2.  INTERNAL: THE LITTLE-ENDIAN READERS
    -----------------------------------
*/

#ifndef DJINTERP_C_UTIL_ARCHIVE_DETECT_H
#define DJINTERP_C_UTIL_ARCHIVE_DETECT_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../djinterp.h"  // framework root
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE PROBES
//==============================================================================
//   lenient probes of structure, over the bytes alone. Two are not the
// kernel's answers, on purpose: d_archive_looks_like_zip demands a findable
// end-of-central-directory (d_format_signature_matches answers on the first
// four bytes, so it takes a truncated zip), and
// d_archive_tar_has_ustar_magic asks only about the magic (the kernel wants a
// whole 512-byte record before it answers for tar).

// D_ARCHIVE_NOT_FOUND
//   constant: what d_archive_zip_find_eocd gives when there is no
// end-of-central-directory.
#define D_ARCHIVE_NOT_FOUND  ((size_t)-1)

/**
 * @brief Finds the zip end-of-central-directory record, scanning backward for
 *        its "PK\5\6" signature from the last place a 22-byte record can
 *        begin.
 *
 * @param[in] _data  the candidate archive.
 * @param[in] _size  its size.
 * @return the record's offset, or D_ARCHIVE_NOT_FOUND.
 */
size_t
d_archive_zip_find_eocd(
    const void* _data,
    size_t      _size
);

/**
 * @brief Says whether the bytes look like a whole zip: its front signature
 *        and a findable end-of-central-directory.
 *
 * @param[in] _data  the bytes.
 * @param[in] _size  how many.
 * @return `true` when both are there; a zip cut before its directory is not.
 */
bool
d_archive_looks_like_zip(
    const void* _data,
    size_t      _size
);

/**
 * @brief Says whether the bytes carry the gzip framing (1F 8B 08): the
 *        kernel's answer.
 *
 * @param[in] _data  the bytes.
 * @param[in] _size  how many.
 * @return `true` when they do.
 */
bool
d_archive_looks_like_gzip(
    const void* _data,
    size_t      _size
);

/**
 * @brief Gives the member count a zip's end-of-central-directory claims (its
 *        "total entries"), so a suite can hold a writer to how many files it
 *        wrote without extracting.
 *
 * @param[in] _data  the zip.
 * @param[in] _size  its size.
 * @return the count, or -1 when there is no end-of-central-directory.
 */
long
d_archive_zip_total_entries(
    const void* _data,
    size_t      _size
);

/**
 * @brief Walks a zip's local file headers from the front, giving each
 *        member's compression method (0 stored, 8 deflate), as far as the
 *        central directory.
 *
 * @param[in]  _data       the zip.
 * @param[in]  _size       its size.
 * @param[out] _out        the methods, in order; `NULL` with a `_capacity`
 *                         of 0 only counts.
 * @param[in]  _capacity   how many `_out` holds; those past it are counted,
 *                         not kept.
 * @param[out] _out_count  how many local headers there were; `NULL` is
 *                         accepted.
 * @return `true` when the chain of local headers parsed without running past
 *         the end.
 */
bool
d_archive_zip_local_methods(
    const void*   _data,
    size_t        _size,
    unsigned int* _out,
    size_t        _capacity,
    size_t*       _out_count
);

/**
 * @brief Says whether the bytes carry the ustar magic at byte 257, and
 *        nothing more: a 300-byte fragment holding it answers `true`.
 *
 * @param[in] _data  the bytes.
 * @param[in] _size  how many.
 * @return `true` when the magic is there.
 */
bool
d_archive_tar_has_ustar_magic(
    const void* _data,
    size_t      _size
);

/**
 * @brief Says whether a tar ends with the two 512-byte zero blocks it must
 *        end with.
 *
 * @param[in] _data  the tar.
 * @param[in] _size  its size.
 * @return `true` when its last 1024 bytes are all zero.
 */
bool
d_archive_tar_is_terminated(
    const void* _data,
    size_t      _size
);


//==============================================================================
// 2.  INTERNAL: THE LITTLE-ENDIAN READERS
//==============================================================================
//   a zip's fields are little-endian on every host, so the probes decode
// byte by byte rather than casting. They are inline here, not static in the
// source, so the C++ face reads through the same two.

/**
 * @brief Reads a 16-bit little-endian value at `_at`; the caller holds
 *        `_at + 2` within the bytes.
 *
 * @param[in] _p   the bytes.
 * @param[in] _at  the low byte's offset.
 * @return the value.
 */
D_INLINE
uint32_t
d_internal_archive_read_u16_le(
    const unsigned char* _p,
    size_t               _at
)
{
    return ( (uint32_t)_p[_at] |
             ((uint32_t)_p[_at + 1u] << 8) );
}

/**
 * @brief Reads a 32-bit little-endian value at `_at`; the caller holds
 *        `_at + 4` within the bytes.
 *
 * @param[in] _p   the bytes.
 * @param[in] _at  the low byte's offset.
 * @return the value.
 */
D_INLINE
uint32_t
d_internal_archive_read_u32_le(
    const unsigned char* _p,
    size_t               _at
)
{
    return ( (uint32_t)_p[_at]                |
             ((uint32_t)_p[_at + 1u] << 8)    |
             ((uint32_t)_p[_at + 2u] << 16)   |
             ((uint32_t)_p[_at + 3u] << 24) );
}

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_ARCHIVE_DETECT_H
