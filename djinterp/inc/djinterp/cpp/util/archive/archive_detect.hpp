/*******************************************************************************
* djinterp [utility]                                          archive_detect.hpp
*
* Container recognition: "what format are these bytes, and how many members does
* the directory claim?" The archive counterpart of compress_detect.hpp.
*
*   Why it is not part of archive.hpp. Recognition reads bytes. It calls no
* backend, so a caller that only wants to identify or count - a bundler choosing
* an extension, a report writer checking what it just wrote, a suite asserting
* another module emitted the container it claimed - should not link the format
* dispatcher it never invokes. Same split, same reason, as compress_options.hpp
* and compress_detect.hpp.
*
*   Linkage, stated plainly. Requires archive_common.c for the signature table
* and archive_detect.c for the probes. Does not require archive.cpp or any
* format backend.
*
*   Two kinds of question live here. The format predicates forward to the
* kernel, so the framing rule stays with the format. The ZIP directory probes do
* not: scanning back for an end-of-central-directory record and reading its
* member count is structural inspection with no kernel equivalent that avoids a
* backend - d_archive_measure dispatches. Those live in C, in archive_detect.h,
* deliberately lenient, and this header puts them over a std::string. They
* answer "this looks like format X and claims N members", not byte-for-byte
* exactness, which belongs to a suite that knows what it wrote.
*
*   tar has no magic at offset 0 - `ustar` sits at byte 257 - so recognising a
* tar needs a full 512-byte record. d_format_signature_length reports that
* rather than a nominal small number.
*
*   Portability. Target floor is C++98. The effective floor today is C++11, and
* not because of anything in this header - djinterp.hpp gates below it outright
* ("djinterp requires C++11 or later"), so no header that includes it can
* compile at C++98 regardless of what it uses. Nothing here needs C++11 in its
* own right, so this returns to the target floor the day the gate moves.
* Verified building at C++11, C++17 and C++20.
*
* HOW TO USE
* ----------
*   Ask what framing a blob carries, or what its ZIP directory claims:
*
*     format_id f;
*
*     if (detect_format(blob, &f))
*     {
*         // f is the container
*     }
*     long n = zip_total_entries(blob);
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
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/util/archive/archive_detect.hpp
* link(s):   archive_common.c, archive_detect.c
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.04
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL: LITTLE-ENDIAN READ HELPERS
    ------------------------------------
2.  FORMAT PREDICATES
    -----------------
3.  GENERAL SIGNATURE QUERY AND DETECTION
    -------------------------------------
4.  ZIP DIRECTORY AND TAR STRUCTURE PROBES
    --------------------------------------
*/

#ifndef DJINTERP_UTIL_ARCHIVE_DETECT_HPP
#define DJINTERP_UTIL_ARCHIVE_DETECT_HPP 1

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../djinterp.hpp"                        // framework root
#include "../../../c/util/archive/archive_common.h"  // the signature table
#include "../../../c/util/archive/archive_detect.h"  // the probes


NS_DJINTERP


//==============================================================================
// 1.  INTERNAL: LITTLE-ENDIAN READ HELPERS
//==============================================================================
//   ZIP records are little-endian regardless of host byte order, so the probes
// decode explicitly rather than casting. Both read through archive_detect.h's
// readers, which the C probes use too.

namespace archive_detect_internal
{
    /**
     * @brief Reads a 16-bit little-endian value.
     *
     * @param[in] _p   the bytes.
     * @param[in] _at  the low byte's offset; `_at` + 2 must not pass their end.
     * @return the value.
     */
    D_INLINE
    unsigned int
    read_u16_le(
        const char* _p,
        std::size_t _at
    )
    {
        return (unsigned int)d_internal_archive_read_u16_le(
                   (const unsigned char*)_p,
                   _at);
    }

    /**
     * @brief Reads a 32-bit little-endian value.
     *
     * @param[in] _p   the bytes.
     * @param[in] _at  the low byte's offset; `_at` + 4 must not pass their end.
     * @return the value.
     */
    D_INLINE
    unsigned long
    read_u32_le(
        const char* _p,
        std::size_t _at
    )
    {
        return (unsigned long)d_internal_archive_read_u32_le(
                   (const unsigned char*)_p,
                   _at);
    }
}   // namespace archive_detect_internal


//==============================================================================
// 2.  FORMAT PREDICATES
//==============================================================================
//   Each forwards to the kernel, so the framing rule lives with the format.

/**
 * @brief Tells whether bytes carry a format's signature.
 *
 * @param[in] _format  the format.
 * @param[in] _data    the bytes.
 * @param[in] _size    how many; fewer than the signature answers false rather
 *                     than reading past them.
 * @return true if they carry it.
 */
inline
bool
format_magic_at(
    enum dj_format_id _format,
    const void*       _data,
    std::size_t       _size
)
{
    return (d_format_signature_matches(_format,
                                       _data,
                                       _size) != 0);
}

/**
 * @brief Tells whether bytes carry gzip's framing: the kernel checks the same
 *        three bytes, 1F 8B 08, at the same minimum size.
 *
 * @param[in] _b  the bytes.
 * @return true if they do.
 */
inline
bool
looks_like_gzip(
    const std::string& _b
)
{
    return d_archive_looks_like_gzip(_b.data(),
                                     _b.size());
}

/**
 * @brief Tells whether bytes are a plausible ZIP: the front signature and a
 *        findable end-of-central-directory.
 *
 * @note Not a pure forward of the kernel's recognition, deliberately: that
 *       answers on the leading four bytes alone, so it says yes to a ZIP cut
 *       before its directory, which is not a plausible container. The kernel's
 *       front-only answer is format_signature_matches(D_FORMAT_ID_ZIP, blob).
 *
 * @param[in] _b  the bytes.
 * @return true if they are.
 */
inline
bool
looks_like_zip(
    const std::string& _b
)
{
    return d_archive_looks_like_zip(_b.data(),
                                    _b.size());
}

/**
 * @brief Tells whether bytes carry the `ustar` magic at byte 257, and nothing
 *        more.
 *
 * @note Not the kernel's recognition either: the kernel answers for tar only on
 *       a full 512-byte record, the right rule for recognising one, so a
 *       300-byte fragment with the magic answers true here and false there.
 *       format_signature_matches(D_FORMAT_ID_TAR, blob) is the recognition.
 *
 * @param[in] _b  the bytes.
 * @return true if the magic is there.
 */
inline
bool
tar_has_ustar_magic(
    const std::string& _b
)
{
    return d_archive_tar_has_ustar_magic(_b.data(),
                                         _b.size());
}


//==============================================================================
// 3.  GENERAL SIGNATURE QUERY AND DETECTION
//==============================================================================

/**
 * @brief Tells whether bytes carry a format's signature.
 *
 * @param[in] _format  the format.
 * @param[in] _blob    the bytes.
 * @return true if they do.
 */
inline
bool
format_signature_matches(
    enum dj_format_id  _format,
    const std::string& _blob
)
{
    return format_magic_at(_format,
                           _blob.data(),
                           _blob.size());
}

/**
 * @brief Gives how many leading bytes must be present to answer for a format;
 *        for tar, a full record, not a short magic.
 *
 * @param[in] _format  the format.
 * @return the count.
 */
inline
int
format_signature_length(
    enum dj_format_id _format
)
{
    return d_format_signature_length(_format);
}

/**
 * @brief Identifies a container's framing.
 *
 * @param[in]  _data        the bytes.
 * @param[in]  _size        how many.
 * @param[out] _out_format  the format; untouched when nothing matches.
 * @return true if a format matched.
 */
inline
bool
detect_format(
    const void*        _data,
    std::size_t        _size,
    enum dj_format_id* _out_format
)
{
    return (d_format_detect(_data,
                            _size,
                            _out_format) != 0);
}

/**
 * @brief Identifies a container's framing.
 *
 * @param[in]  _blob        the bytes.
 * @param[out] _out_format  the format; untouched when nothing matches.
 * @return true if a format matched.
 */
inline
bool
detect_format(
    const std::string& _blob,
    enum dj_format_id* _out_format
)
{
    return detect_format(_blob.data(),
                         _blob.size(),
                         _out_format);
}


//==============================================================================
// 4.  ZIP DIRECTORY AND TAR STRUCTURE PROBES
//==============================================================================
//   Forwards to archive_detect.h's probes. They have no kernel equivalent that
// avoids a backend, which is why they are probes and not the kernel's
// recognition rules.

/**
 * @brief Finds a ZIP's end-of-central-directory record, scanning back for its
 *        "PK\5\6" signature; with no archive comment, which the built-in writer
 *        never writes, it lies in the last 22 bytes.
 *
 * @param[in] _blob  the bytes.
 * @return the record's offset, or (std::size_t)-1 if there is none.
 */
inline
std::size_t
zip_find_eocd(
    const std::string& _blob
)
{
    return d_archive_zip_find_eocd(_blob.data(),
                                   _blob.size());
}

/**
 * @brief Reads how many members a ZIP's end-of-central-directory record
 *        advertises, so a caller can check what a producer wrote without
 *        extracting it.
 *
 * @param[in] _blob  the bytes.
 * @return the count, or -1 if there is no record.
 */
D_INLINE
long
zip_total_entries(
    const std::string& _blob
)
{
    return d_archive_zip_total_entries(_blob.data(),
                                       _blob.size());
}

/**
 * @brief Walks a ZIP's local file headers from the front to the central
 *        directory, collecting each entry's compression method, to confirm
 *        compression engaged or store was forced.
 *
 * @param[in]  _blob  the bytes.
 * @param[out] _out   one method a header, 0 stored and 8 deflate; cleared
 *                    first.
 * @return true if the chain parsed without running past the end.
 */
D_INLINE
bool
zip_local_methods(
    const std::string&         _blob,
    std::vector<unsigned int>& _out
)
{
    std::size_t count = 0;
    bool        whole = false;

    // count, then fill: the C probe keeps at most what it is given room for
    (void)d_archive_zip_local_methods(_blob.data(),
                                      _blob.size(),
                                      NULL,
                                      0u,
                                      &count);
    _out.assign(count,
                0u);
    whole = d_archive_zip_local_methods(_blob.data(),
                                        _blob.size(),
                                        _out.empty() ? NULL : &_out[0],
                                        _out.size(),
                                        &count);
    _out.resize(count);

    return whole;
}

/**
 * @brief Tells whether a tar stream ends with the two 512-byte zero blocks it
 *        must.
 *
 * @param[in] _blob  the bytes.
 * @return true if the last 1024 bytes are zero.
 */
D_INLINE
bool
tar_is_terminated(
    const std::string& _blob
)
{
    return d_archive_tar_is_terminated(_blob.data(),
                                       _blob.size());
}

NS_END  // djinterp


#endif  // DJINTERP_UTIL_ARCHIVE_DETECT_HPP
